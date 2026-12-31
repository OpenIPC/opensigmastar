#include <math.h>
#include <string.h>
#include <time.h>
#include "camlog.h"
#include "drv_ms_rwcfg.h"
#include "iq_offset.h"
#include "iq_paraprint.h"
#include "iq_regset.h"
#include "iq_utility.h"
#include "isp_log.h"
#include "isp_sys_api.h"

#define CFG_BUF_SIZE 8192
#define CFG_BUF_SIZE_MAX (61 * 69 * 3 * sizeof(u16)) /* the lens shading tables */
#define CCT_L_DEF 2500
#define CCT_M_DEF 3500
#define CCT_H_DEF 5000

typedef u16 __attribute__((may_alias)) u16_data;
typedef s16 __attribute__((may_alias)) s16_data;
typedef u32 __attribute__((may_alias)) u32_data;

#define U16_AT(cfg, pos) (*(u16_data *)&(cfg)->data[pos])
#define S16_AT(cfg, pos) (*(s16_data *)&(cfg)->data[pos])
#define U32_AT(cfg, pos) (*(u32_data *)&(cfg)->data[pos])

/* Number of parameters of a group. */
#define ITEM_NUM(name) (DBG_IQ_##name##_END - DBG_IQ_##name##_START - 1)
/* Interpolation switches of a group. */
#define INTER_SWITCH(handle, name) \
	(&(handle)->iq_interp.interEn.data[iq_ITP_offset[DBG_IQ_ITP_##name - DBG_IQ_ITP_START - 1]])

#define PARA_SHOW(handle, id) ((handle)->uIQPPen == 1 ? (handle)->uIQPPdo_BlkId == (id) : 0)

/* Parameter switches: number and values. */
typedef struct {
	u8 s;
	u8 *m;
} INTER_EN;

/* Current and neighbouring gain steps with the parameters that belong to them. */
#define INTERPA_TYPE(name) \
typedef struct { \
	IQ_##name##_CFG paraL; \
	IQ_##name##_CFG paraR; \
	u8 isoind; \
	u8 blkind; \
	u32 GainArr[3]; \
} INTERPA_##name##_t

/* The same with the colour temperature. */
#define INTERPA_CCT_TYPE(name) \
typedef struct { \
	IQ_##name##_CFG paraL; \
	IQ_##name##_CFG paraR; \
	u8 isoind; \
	u8 blkind; \
	u8 cctind; \
	u32 GainArr[3]; \
	u32 CctArr[3]; \
} INTERPA_##name##_t

typedef struct {
	IQ2_TEMPTURE_CFG paraL;
	IQ2_TEMPTURE_CFG paraR;
	u32 TempArr[3];
	u32 TempMin;
} INTERPA_TCtrl_t;

INTERPA_TYPE(HDR16to12);
INTERPA_TYPE(FPN);
INTERPA_TYPE(SDC);
INTERPA_TYPE(DPC);
INTERPA_TYPE(GE);
INTERPA_TYPE(ANTICT);
INTERPA_TYPE(RGBIR);
INTERPA_TYPE(OBC);
INTERPA_TYPE(GAMA_C2A_ISP);
INTERPA_CCT_TYPE(LSC);
INTERPA_CCT_TYPE(ALSC);
INTERPA_TYPE(BDNR);
INTERPA_TYPE(SpikeNR);
INTERPA_TYPE(BSNR);
INTERPA_TYPE(NM);
INTERPA_TYPE(DM);
INTERPA_TYPE(PostDN);
INTERPA_TYPE(FalseColor);
INTERPA_TYPE(GAMA_A2A_ISP);
INTERPA_TYPE(MCNR);
INTERPA_TYPE(NLM);
INTERPA_TYPE(XNR);
INTERPA_TYPE(LDC);
INTERPA_TYPE(GAMA_A2C_SC);

typedef struct {
	IQ_CCM_CFG ccmL;
	IQ_CCM_CFG ccmR;
	u8 isoind;
	u8 blkind;
	u8 cctind;
	u8 cctindNew;
	u32 GainArr[3];
	u32 CctArr[3];
} INTERPA_CCM_t;

typedef struct {
	IQ_HSV_CFG paraL;
	IQ_HSV_CFG paraR;
	u8 isoind;
	u8 blkind;
	u32 GainArr[3];
	u32 CctArr[3];
} INTERPA_HSV_t;

INTERPA_TYPE(GAMA_C2A_SC);
INTERPA_TYPE(R2Y);
INTERPA_TYPE(TwoDPK);
INTERPA_TYPE(LCE);
INTERPA_TYPE(DLC);
INTERPA_TYPE(UVC);

typedef struct {
	IQ_IHC_CFG paraL;
	IQ_IHC_CFG paraR;
	IQ_IHCICC_CFG para2L;
	IQ_IHCICC_CFG para2R;
	u8 isoind;
	u8 blkind;
	u32 GainArr[3];
} INTERPA_IHC_t;

INTERPA_TYPE(ICC);
INTERPA_TYPE(IBC);
INTERPA_TYPE(FCC);
INTERPA_TYPE(ACK);
INTERPA_TYPE(YEE);
INTERPA_TYPE(ACLUT);
INTERPA_TYPE(WDR_GBL);
INTERPA_TYPE(WDR_LOC);
INTERPA_TYPE(ADJUV);
INTERPA_TYPE(MXNR);
INTERPA_TYPE(YUVGAMA);
INTERPA_TYPE(YCUVM10);
INTERPA_TYPE(COLORTRANS);

void pIQ_Profiling(PROF_t *strTS, char *pItemName)
{
	u8 uTSPrev = strTS->u4TSIdx;
	u8 uTSIdx = (strTS->u4TSIdx + 1) % 2;
	long long timeNow, timePre, time_diff;

	strTS->u4TSIdx = uTSIdx;
	clock_gettime(CLOCK_REALTIME, &strTS->ts[uTSIdx]);
	timePre = (long long)strTS->ts[uTSPrev].tv_sec * 1000000 + strTS->ts[uTSPrev].tv_nsec / 1000;
	timeNow = (long long)strTS->ts[uTSIdx].tv_sec * 1000000 + strTS->ts[uTSIdx].tv_nsec / 1000;
	time_diff = timeNow - timePre;
	if (timePre == 0)
		ISP_VERBOSE("[%s] --%s(s)--(%lld, %lld) \n", __FUNCTION__, pItemName, timePre, timeNow);
	else
		ISP_VERBOSE("[%s] --%s(E)--(%lld, %lld) USec:%lld\n", __FUNCTION__, pItemName, timePre, timeNow, time_diff);
}

int IPLOG_Print(iq_handle_t *handle, u8 blkid, u8 isoind, u8 paralev, u8 mode)
{
	IQ_Print_IQOPMODE(blkid, mode);
	IQ_Para_Print_ALL(handle, blkid, isoind, paralev);
	return 0;
}

#define WDR_WIN_W 18
#define WDR_WIN_H 18

void PrintWDR_table_log(iq_handle_t *handle)
{
	IQ_WDR_LOC_CFG *loc = &handle->iq_sub.IQ_WDR_LOC;
	u16_data *pIQ_WDR_LOC_EN = &U16_AT(loc, 42);
	u16_data *Hist = &U16_AT(loc, 52);
	u16_data *max_wdr_shade_gain = &U16_AT(loc, 100);
	u16_data *u4wdr_shade_gain_extend = &U16_AT(loc, 182);
	u16_data *u4wdr_shade_tar_extend = &U16_AT(loc, 1478);
	u16 u4NumX_Test = U16_AT(loc, 44);
	u16 u4NumY_Test = U16_AT(loc, 46);
	u16 Curve[4][5];
	u16 UVTable[2][9];
	char strTemp[WDR_WIN_W * 5 + 1];
	char str1[10];
	int j;

	memcpy(Curve, &loc->data[60], sizeof(Curve));
	memcpy(UVTable[0], &loc->data[128], sizeof(UVTable[0]));
	memcpy(UVTable[1], &loc->data[162], sizeof(UVTable[1]));

	ISP_VERBOSE("WDR_LOC_EN = %d\n", *pIQ_WDR_LOC_EN);
	ISP_VERBOSE("Hist = %d, %d, %d, %d\r\n", Hist[0], Hist[1], Hist[2], Hist[3]);
	ISP_VERBOSE("tmp_max_gain = %d\n", *max_wdr_shade_gain);
	ISP_VERBOSE("win width = %d\n", u4NumX_Test);
	ISP_VERBOSE("win height = %d\n", u4NumY_Test);
	ISP_VERBOSE("Curve 0 = %d, %d, %d, %d, %d \n",
		    Curve[0][0], Curve[0][1], Curve[0][2], Curve[0][3], Curve[0][4]);
	ISP_VERBOSE("Curve 1 = %d, %d, %d, %d, %d \n",
		    Curve[1][0], Curve[1][1], Curve[1][2], Curve[1][3], Curve[1][4]);
	ISP_VERBOSE("Curve 2 = %d, %d, %d, %d, %d \n",
		    Curve[2][0], Curve[2][1], Curve[2][2], Curve[2][3], Curve[2][4]);
	ISP_VERBOSE("Curve 3 = %d, %d, %d, %d, %d \n",
		    Curve[3][0], Curve[3][1], Curve[3][2], Curve[3][3], Curve[3][4]);
	ISP_VERBOSE("UVTable 0 = %4d, %4d, %4d, %4d, %4d, %4d, %4d, %4d, %4d \n",
		    UVTable[0][0], UVTable[0][1], UVTable[0][2], UVTable[0][3], UVTable[0][4],
		    UVTable[0][5], UVTable[0][6], UVTable[0][7], UVTable[0][8]);
	ISP_VERBOSE("UVTable 1 = %4d, %4d, %4d, %4d, %4d, %4d, %4d, %4d, %4d \n",
		    UVTable[1][0], UVTable[1][1], UVTable[1][2], UVTable[1][3], UVTable[1][4],
		    UVTable[1][5], UVTable[1][6], UVTable[1][7], UVTable[1][8]);

	memset(strTemp, 0, WDR_WIN_W * 5);
	ISP_VERBOSE("\r\n");
	ISP_VERBOSE("Cur Y Table =\n");
	for (j = 0; j < WDR_WIN_W * WDR_WIN_H; j++) {
		sprintf(str1, "%4d,", u4wdr_shade_gain_extend[j]);
		strcat(strTemp, str1);
		if ((j + 1) % WDR_WIN_W == 0) {
			ISP_VERBOSE("%s\r\n", strTemp);
			memset(strTemp, 0, WDR_WIN_W * 5);
		}
	}
	ISP_VERBOSE("\r\n");

	ISP_VERBOSE("Target Table =\n");
	memset(strTemp, 0, WDR_WIN_W * 5);
	for (j = 0; j < WDR_WIN_W * WDR_WIN_H; j++) {
		sprintf(str1, "%4d,", u4wdr_shade_tar_extend[j]);
		strcat(strTemp, str1);
		if ((j + 1) % WDR_WIN_W == 0) {
			ISP_VERBOSE("%s\r\n", strTemp);
			memset(strTemp, 0, WDR_WIN_W * 5);
		}
	}
	ISP_VERBOSE("\r\n");
}

#define SHADING_W 61
#define SHADING_H 69

int getMirrorFlipTable(u16 *src, u16 *dst, CUS_CAMSENSOR_ORIT orit)
{
	u16 tmp[SHADING_W * SHADING_H];
	int i, j;

	switch (orit) {
	case CUS_ORIT_M0F0:
		memcpy(dst, src, sizeof(tmp));
		break;
	case CUS_ORIT_M1F0:
		for (i = 0; i < SHADING_H; i++) {
			for (j = 0; j < SHADING_W; j++)
				dst[i * SHADING_W + j] = src[i * SHADING_W + SHADING_W - 1 - j];
		}
		break;
	case CUS_ORIT_M0F1:
		for (i = 0; i < SHADING_H; i++) {
			for (j = 0; j < SHADING_W; j++)
				dst[i * SHADING_W + j] = src[(SHADING_H - 1 - i) * SHADING_W + j];
		}
		break;
	case CUS_ORIT_M1F1:
		memset(tmp, 0, sizeof(tmp));
		for (i = 0; i < SHADING_H; i++) {
			for (j = 0; j < SHADING_W; j++)
				tmp[i * SHADING_W + j] = src[i * SHADING_W + SHADING_W - 1 - j];
		}
		for (i = 0; i < SHADING_H; i++)
			memcpy(&dst[i * SHADING_W], &tmp[(SHADING_H - 1 - i) * SHADING_W], SHADING_W * 2);
		break;
	}
	return 1;
}

int twos_complement_to_inter(int in)
{
	int out = in;

	if (in & 0x1000)
		out = -((~in & 0xfff) + 1);
	return out;
}

int interto_twos_complement(int in)
{
	int out = in;

	if (in < 0)
		out = (in & 0xfff) + 0x1000;
	return out;
}

/*
 * Value at xin between (xinL, yinL) and (xinR, yinR). The low two bits of interid choose the method:
 * 1 is linear in floating point, 2 steps through 16 parts with shifts, 0 keeps the right value.
 * interid >> 2 == 1 turns the messages on.
 */
u32 para_inter(u32 showMSG, u32 doInter, u32 xin, u32 xinL, u32 xinR, u32 yinL, u32 yinR, u8 interid)
{
	double out;
	u32 out2 = 0;
	u8 caseid = 0;
	u32 scale, result;
	s32 rangeY, shift;
	u8 pos, i, j, done;

	if ((interid >> 2) == 1)
		showMSG = 1;

	if (doInter == 1) {
		if (yinL == yinR) {
			out2 = yinL;
			caseid = 1;
		} else if (xin > xinR) {
			out2 = yinR;
			caseid = 2;
		} else if (xin < xinL) {
			out2 = yinL;
			caseid = 3;
		} else if ((interid & 3) == 1) {
			out = (double)yinL + ((double)xin - (double)xinL) / ((double)xinR - (double)xinL)
				* ((double)yinR - (double)yinL) + 0.5;
			out2 = (u32)out;
		} else if ((interid & 3) == 2) {
			scale = (xinR - xinL) >> 4;
			result = xin - xinL;
			rangeY = yinR - yinL;
			done = 0;
			for (i = 0; i <= 16; i++) {
				if (!done && result >= scale) {
					result -= scale;
				} else if (!done && result < scale) {
					done = 1;
					pos = i;
					if (showMSG == 1)
						ISP_VERBOSE("//** pos(%d)\n", pos);
					if (pos == 0) {
						out2 = yinL;
					} else if (pos == 16) {
						out2 = yinR;
					} else if (pos == 8) {
						out2 = yinL + ((rangeY + 1) >> 1);
					} else {
						j = pos > 8 ? 16 - pos : pos;
						shift = 0;
						if (j > 4) {
							j -= 4;
							shift = (rangeY + 2) >> 2;
						}
						if (j == 3)
							shift += ((rangeY + 8) >> 4) + ((rangeY + 4) >> 3);
						else if (j == 4)
							shift += (rangeY + 2) >> 2;
						else if (j == 2)
							shift += (rangeY + 4) >> 3;
						else
							shift += (rangeY + 8) >> 4;
						out2 = pos > 8 ? yinR - shift : yinL + shift;
					}
				}
			}
		} else if ((interid & 3) == 0) {
			out2 = yinR;
			caseid = 5;
		}
	} else {
		out2 = yinR;
		caseid = 4;
	}

	if (showMSG == 1) {
		switch (caseid) {
		case 0:
			ISP_VERBOSE("//** [id:%d, do:%d]:(x) %d->%d->%d; (y) %d->%d->%d\n",
				    interid, (int)doInter, (int)xinL, (int)xin, (int)xinR,
				    (int)yinL, (int)out2, (int)yinR);
			break;
		case 1:
			ISP_VERBOSE("//******[no inter: yL(%d)=yR(%d)]******//\n", (int)yinL, (int)yinR);
			break;
		case 2:
			ISP_VERBOSE("//******[no inter: xin(%d)>xR(%d)]******//\n", (int)xin, (int)xinR);
			break;
		case 3:
			ISP_VERBOSE("//******[no inter: xin(%d)<xL(%d)]******//\n", (int)xin, (int)xinL);
			break;
		case 4:
			ISP_VERBOSE("//******[no inter: OFF]******//\n");
			break;
		case 5:
			ISP_VERBOSE("//******[no inter: setpropOFF]******//\n");
			break;
		}
	}
	return out2;
}

/* Hue is stored as sign and seven bits. */
u32 hsv_hue_inter(u32 showMSG, u32 doInter, u32 xin, u32 xinL, u32 xinR, u32 yinL, u32 yinR)
{
	s32 yinL2 = yinL > 128 ? 128 - yinL : yinL;
	s32 yinR2 = yinR > 128 ? 128 - yinR : yinR;
	double temp;
	s32 out;
	u32 out2;

	if (showMSG == 1) {
		ISP_VERBOSE("\n//******[%s do: %d](S)******//\n", __FUNCTION__, (int)doInter);
		ISP_VERBOSE("//** x = %d->%d->%d\n", (int)xinL, (int)xin, (int)xinR);
		ISP_VERBOSE("//** y = %d->X->%d\n", (int)yinL2, (int)yinR2);
	}

	if (doInter != 1) {
		out2 = yinR;
	} else if (yinL == yinR) {
		out2 = yinL;
	} else if (xin > xinR) {
		out2 = yinR;
	} else if (xin < xinL) {
		out2 = yinL;
	} else {
		if (yinR2 >= yinL2)
			temp = (double)yinL2 + ((double)xin - (double)xinL) / ((double)xinR - (double)xinL)
				* ((double)yinR2 - (double)yinL2) + 0.5;
		else
			temp = (double)yinL2 + ((double)xin - (double)xinL) / ((double)xinR - (double)xinL)
				* ((double)yinR2 - (double)yinL2) - 0.5;
		out = (s32)temp;
		out2 = out < 0 ? (u32)-out | 128 : (u32)out;
	}

	if (showMSG == 1) {
		ISP_VERBOSE("//** y = %d->%d->%d\n", (int)yinL, (int)out2, (int)yinR);
		ISP_VERBOSE("//******[%s](E)******//\n\n", __FUNCTION__);
	}
	return out2;
}

/* The coefficients are 13 bit two's complement. */
u32 ccm_inter(u32 showMSG, u32 doInter, u32 xin, u32 xinL, u32 xinR, u32 yinL, u32 yinR)
{
	s32 yinL2 = yinL > 4096 ? yinL - 8192 : yinL;
	s32 yinR2 = yinR > 4096 ? yinR - 8192 : yinR;
	double out;
	u32 out2;

	if (showMSG == 1) {
		ISP_VERBOSE("\n//******[%s do: %d](S)******//\n", __FUNCTION__, (int)doInter);
		ISP_VERBOSE("//** x = %d->%d->%d\n", (int)xinL, (int)xin, (int)xinR);
		ISP_VERBOSE("//** y = %d->X->%d\n", (int)yinL2, (int)yinR2);
	}

	if (doInter != 1) {
		out2 = yinR;
	} else if (yinL == yinR) {
		out2 = yinL;
	} else if (xin > xinR) {
		out2 = yinR;
	} else if (xin < xinL) {
		out2 = yinL;
	} else {
		out = (double)yinL2 + ((double)xin - (double)xinL) / ((double)xinR - (double)xinL)
			* ((double)yinR2 - (double)yinL2) + 0.5;
		if (out < 0)
			out += 8192;
		out2 = (u32)out;
	}

	if (showMSG == 1) {
		ISP_VERBOSE("//** y = %d->%d->%d\n", (int)yinL, (int)out2, (int)yinR);
		ISP_VERBOSE("//******[%s](E)******//\n\n", __FUNCTION__);
	}
	return out2;
}

/* Bytes of one element of a configuration type. */
int IQ_PARAMETER_TYPE(int type)
{
	if (type == eDBG_ITEM_TYPE_U16 || type == eDBG_ITEM_TYPE_S16 || type == eDBG_ITEM_TYPE_U16_ARRAY ||
	    type == eDBG_ITEM_TYPE_S16_ARRAY || type == eDBG_ITEM_TYPE_U16_MATRIX || type == eDBG_ITEM_TYPE_S16_MATRIX)
		return 2;
	if (type == eDBG_ITEM_TYPE_U32 || type == eDBG_ITEM_TYPE_S32 || type == eDBG_ITEM_TYPE_U32_ARRAY)
		return 4;
	if (type == eDBG_ITEM_TYPE_S32_ARRAY || type == eDBG_ITEM_TYPE_U32_MATRIX || type == eDBG_ITEM_TYPE_S32_MATRIX)
		return 4;
	return 1;
}

/* How many gain steps a parameter has. */
int get_cfgcnt(int tag)
{
	int cnt;

	if ((tag > DBG_IQ_LSC_START && tag < DBG_IQ_LSC_END) || (tag > DBG_IQ_ALSC_START && tag < DBG_IQ_ALSC_END))
		cnt = 3;
	else if ((tag > DBG_IQ_LDC_START && tag < DBG_IQ_LDC_END) ||
		 (tag > DBG_IQ_R2Y_START && tag < DBG_IQ_R2Y_END) ||
		 (tag > DBG_IQ_LCE_START && tag < DBG_IQ_LCE_END) ||
		 (tag > DBG_IQ_DLC_START && tag < DBG_IQ_DLC_END) ||
		 (tag > DBG_IQ_WDR_GBL_START && tag < DBG_IQ_WDR_GBL_END) ||
		 (tag > DBG_IQ_WDR_LOC_START && tag < DBG_IQ_WDR_LOC_END) ||
		 (tag > DBG_IQ_COLORTRANS_START && tag < DBG_IQ_COLORTRANS_END) ||
		 (tag > DBG_IQ_GAMA_A2A_ISP_START && tag < DBG_IQ_GAMA_A2A_ISP_END) ||
		 (tag > DBG_IQ_GAMA_A2C_SC_START && tag < DBG_IQ_GAMA_A2C_SC_END) ||
		 (tag > DBG_IQ_ITP_START && tag < DBG_IQ_ITP_END))
		cnt = 1;
	else
		cnt = 16;
	return cnt;
}

/* Reads a parameter into the blocks of all its gain steps, which are "offset" bytes apart. */
void get_cfgdata(int tag, void *dst, void *src, int offset)
{
	iq_cfg_info info;
	int cnt, i;

	cfg_getcfg_info_byenum(tag, src, &info);
	cfg_getcfgbyenum(tag, src);
	cnt = get_cfgcnt(tag);

	switch (info.type) {
	case eDBG_ITEM_TYPE_U8:
		for (i = 0; i < cnt; i++) {
			*(u8 *)dst = *(u8 *)src;
			dst += offset;
		}
		break;
	case eDBG_ITEM_TYPE_S16:
	case eDBG_ITEM_TYPE_U16:
		for (i = 0; i < cnt; i++) {
			*(u16_data *)dst = *(u16_data *)src;
			dst += offset;
		}
		break;
	case eDBG_ITEM_TYPE_S32:
	case eDBG_ITEM_TYPE_U32:
		for (i = 0; i < cnt; i++) {
			*(u32_data *)dst = *(u32_data *)src;
			dst += offset;
		}
		break;
	case eDBG_ITEM_TYPE_U8_ARRAY:
		for (i = 0; i < cnt; i++) {
			memcpy(dst, src, info.col);
			dst += offset;
		}
		break;
	case eDBG_ITEM_TYPE_S16_ARRAY:
	case eDBG_ITEM_TYPE_U16_ARRAY:
		for (i = 0; i < cnt; i++) {
			memcpy(dst, src, info.col * sizeof(u16));
			dst += offset;
		}
		break;
	case eDBG_ITEM_TYPE_S32_ARRAY:
	case eDBG_ITEM_TYPE_U32_ARRAY:
		for (i = 0; i < cnt; i++) {
			memcpy(dst, src, info.col * sizeof(u32));
			dst += offset;
		}
		break;
	case eDBG_ITEM_TYPE_U8_MATRIX:
		for (i = 0; i < cnt; i++) {
			memcpy(dst, src, info.col);
			dst += offset;
			src += info.col;
		}
		break;
	case eDBG_ITEM_TYPE_S16_MATRIX:
	case eDBG_ITEM_TYPE_U16_MATRIX:
		for (i = 0; i < cnt; i++) {
			memcpy(dst, src, info.col * sizeof(u16));
			dst += offset;
			src += info.col * sizeof(u16);
		}
		break;
	case eDBG_ITEM_TYPE_S32_MATRIX:
	case eDBG_ITEM_TYPE_U32_MATRIX:
		for (i = 0; i < cnt; i++) {
			memcpy(dst, src, info.col * sizeof(u32));
			dst += offset;
			src += info.col * sizeof(u32);
		}
		break;
	}
}

/* Writes a parameter of 16 gain steps, which are "offset" bytes apart, or of one step. */
void set_cfgdata(int tag, void *src, int offset)
{
	u8 dst[CFG_BUF_SIZE_MAX];
	iq_cfg_info info;
	int i, pos;

	cfg_getcfg_info_byenum(tag, src, &info);
	get_cfgcnt(tag);

	switch (info.type) {
	case eDBG_ITEM_TYPE_U8:
		*(u8 *)dst = *(u8 *)src;
		break;
	case eDBG_ITEM_TYPE_S16:
	case eDBG_ITEM_TYPE_U16:
		*(u16_data *)dst = *(u16_data *)src;
		break;
	case eDBG_ITEM_TYPE_S32:
	case eDBG_ITEM_TYPE_U32:
		*(u32_data *)dst = *(u32_data *)src;
		break;
	case eDBG_ITEM_TYPE_U8_ARRAY:
		memcpy(dst, src, info.col);
		break;
	case eDBG_ITEM_TYPE_S16_ARRAY:
	case eDBG_ITEM_TYPE_U16_ARRAY:
		memcpy(dst, src, info.col * sizeof(u16));
		break;
	case eDBG_ITEM_TYPE_S32_ARRAY:
	case eDBG_ITEM_TYPE_U32_ARRAY:
		memcpy(dst, src, info.col * sizeof(u32));
		break;
	case eDBG_ITEM_TYPE_U8_MATRIX:
		for (i = 0; i < 16; i++) {
			memcpy(&dst[i * info.col], src, info.col);
			src += offset;
		}
		break;
	/* The rows are written with gaps, so only the first one ends up at its place. */
	case eDBG_ITEM_TYPE_S16_MATRIX:
	case eDBG_ITEM_TYPE_U16_MATRIX:
		for (i = 0; i < 16; i++) {
			pos = i * info.col * 4;
			if (pos + info.col * (int)sizeof(u16) > (int)sizeof(dst))
				break;
			memcpy(&dst[pos], src, info.col * sizeof(u16));
			src += offset;
		}
		break;
	case eDBG_ITEM_TYPE_S32_MATRIX:
	case eDBG_ITEM_TYPE_U32_MATRIX:
		for (i = 0; i < 16; i++) {
			pos = i * info.col * 16;
			if (pos + info.col * (int)sizeof(u32) > (int)sizeof(dst))
				break;
			memcpy(&dst[pos], src, info.col * sizeof(u32));
			src += offset;
		}
		break;
	}
	cfg_setcfgbyenum(tag, dst);
}

int CFG_PARSE_InterpSet(iq_handle_t *handle, u8 mode)
{
	IQ_ITP_CFG data_tmp;
	u8 para[CFG_BUF_SIZE];
	int i;

	memset(&data_tmp, 0, sizeof(data_tmp));
	memset(para, 0, sizeof(para));
	if (mode != IQ_OP_TUN)
		return -1;
	for (i = 0; i < ITEM_NUM(ITP); i++)
		get_cfgdata(DBG_IQ_ITP_START + 1 + i, &data_tmp.data[iq_ITP_offset[i]], para, sizeof(data_tmp));
	memcpy(&handle->iq_interp.interEn, &data_tmp, sizeof(data_tmp));
	return 0;
}

#define READ_ITEMS(name, block) \
	for (i = 0; i < ITEM_NUM(name); i++) \
		get_cfgdata(DBG_IQ_##name##_START + 1 + i, &(block).data[iq_##name##_offset[i]], para, \
			    sizeof(IQ_##name##_CFG))

/* Loads a group with one parameter set per gain step. */
#define CFG_PARSE_STEPS(name) CFG_PARSE_TABLE(name, 16)
#define CFG_PARSE_TABLE(name, num) \
int CFG_PARSE_##name(iq_handle_t *handle, u8 mode) \
{ \
	IQ_##name##_CFG data_tmp[num]; \
	u8 para[CFG_BUF_SIZE]; \
	int i; \
\
	memset(data_tmp, 0, sizeof(data_tmp)); \
	memset(para, 0, sizeof(para)); \
	if (mode != IQ_OP_TUN) \
		return -1; \
	READ_ITEMS(name, data_tmp[0]); \
	memcpy(handle->iq.IQ_##name, data_tmp, sizeof(handle->iq.IQ_##name)); \
	memcpy(&handle->iq_sub.IQ_##name, data_tmp, sizeof(IQ_##name##_CFG)); \
	return 0; \
}

/* Loads a group with one parameter set for all gain steps. */
#define CFG_PARSE_SINGLE(name) \
int CFG_PARSE_##name(iq_handle_t *handle, u8 mode) \
{ \
	IQ_##name##_CFG data_tmp; \
	u8 para[CFG_BUF_SIZE]; \
	int i; \
\
	memset(&data_tmp, 0, sizeof(data_tmp)); \
	memset(para, 0, sizeof(para)); \
	if (mode != IQ_OP_TUN) \
		return -1; \
	READ_ITEMS(name, data_tmp); \
	memcpy(&handle->iq.IQ_##name, &data_tmp, sizeof(data_tmp)); \
	memcpy(&handle->iq_sub.IQ_##name, &data_tmp, sizeof(data_tmp)); \
	return 0; \
}

/* Loads a big group straight into the handle. */
#define CFG_PARSE_DIRECT(name, size) \
int CFG_PARSE_##name(iq_handle_t *handle, u8 mode) \
{ \
	u8 para[size]; \
	int i; \
\
	memset(para, 0, sizeof(para)); \
	if (mode != IQ_OP_TUN) \
		return -1; \
	READ_ITEMS(name, handle->iq.IQ_##name[0]); \
	memcpy(&handle->iq_sub.IQ_##name, handle->iq.IQ_##name, sizeof(IQ_##name##_CFG)); \
	return 0; \
}

int CFG_PARSE_TempCtrl(iq_handle_t *handle, u8 mode)
{
	IQ2_TEMPTURE_CFG tempture_tmp[16];
	bool para_b[16];
	u32 para_u32[16];
	u8 para_u8[16];
	u8 para_u8Arr1[16][2];
	u8 para_u8Arr2[16][3];
	int i;

	memset(tempture_tmp, 0, sizeof(tempture_tmp));
	memset(para_b, 0, sizeof(para_b));
	memset(para_u8, 0, sizeof(para_u8));
	memset(para_u32, 0, sizeof(para_u32));
	memset(para_u8Arr1, 0, sizeof(para_u8Arr1));
	memset(para_u8Arr2, 0, sizeof(para_u8Arr2));
	if (mode != IQ_OP_TUN)
		return -1;

	memset(para_b, 0, sizeof(para_b));
	cfg_getcfgbyenum(DBG_IQ_TC_EN, para_b);
	for (i = 0; i < 16; i++)
		tempture_tmp[i].bEnable = para_b[i];

	memset(para_u32, 0, sizeof(para_u32));
	cfg_getcfgbyenum(DBG_IQ_TC_GAIN, para_u32);
	for (i = 0; i < 16; i++)
		tempture_tmp[i].u32Gain = para_u32[i];

	memset(para_u8, 0, sizeof(para_u8));
	cfg_getcfgbyenum(DBG_IQ_TC_TEMPTURE, para_u8);
	for (i = 0; i < 16; i++)
		tempture_tmp[i].u8Tempture = para_u8[i];

	memset(para_u8, 0, sizeof(para_u8));
	cfg_getcfgbyenum(DBG_IQ_TC_SATURATION, para_u8);
	for (i = 0; i < 16; i++)
		tempture_tmp[i].u8sat = para_u8[i];

	memset(para_u8, 0, sizeof(para_u8));
	cfg_getcfgbyenum(DBG_IQ_TC_OB, para_u8);
	for (i = 0; i < 16; i++)
		tempture_tmp[i].u8ob = para_u8[i];

	memset(para_u8, 0, sizeof(para_u8));
	cfg_getcfgbyenum(DBG_IQ_TC_CROSSTALK, para_u8);
	for (i = 0; i < 16; i++)
		tempture_tmp[i].u8ge = para_u8[i];

	memset(para_u8, 0, sizeof(para_u8));
	cfg_getcfgbyenum(DBG_IQ_TC_DYNAMICDP, para_u8);
	for (i = 0; i < 16; i++)
		tempture_tmp[i].u8spike = para_u8[i];

	memset(para_u8, 0, sizeof(para_u8));
	cfg_getcfgbyenum(DBG_IQ_TC_NR3D, para_u8);
	for (i = 0; i < 16; i++)
		tempture_tmp[i].u8nr3d = para_u8[i];

	memset(para_u8Arr1, 0, sizeof(para_u8Arr1));
	cfg_getcfgbyenum(DBG_IQ_TC_NR2D, para_u8Arr1);
	for (i = 0; i < 16; i++) {
		tempture_tmp[i].u8nr2d[0] = para_u8Arr1[i][0];
		tempture_tmp[i].u8nr2d[1] = para_u8Arr1[i][1];
	}

	memset(para_u8Arr2, 0, sizeof(para_u8Arr2));
	cfg_getcfgbyenum(DBG_IQ_TC_SHARPNESS, para_u8Arr2);
	for (i = 0; i < 16; i++) {
		tempture_tmp[i].u8sharpness[0] = para_u8Arr2[i][0];
		tempture_tmp[i].u8sharpness[1] = para_u8Arr2[i][1];
		tempture_tmp[i].u8sharpness[2] = para_u8Arr2[i][2];
	}

	memset(para_u8Arr2, 0, sizeof(para_u8Arr2));
	cfg_getcfgbyenum(DBG_IQ_TC_COLORTONE, para_u8Arr2);
	for (i = 0; i < 16; i++) {
		tempture_tmp[i].u8colortone[0] = para_u8Arr2[i][0];
		tempture_tmp[i].u8colortone[1] = para_u8Arr2[i][1];
		tempture_tmp[i].u8colortone[2] = para_u8Arr2[i][2];
	}

	memcpy(handle->iq.IQ2_TEMPTURE, tempture_tmp, sizeof(tempture_tmp));
	return 0;
}

CFG_PARSE_SINGLE(DECOMP)
CFG_PARSE_STEPS(HDR16to12)
CFG_PARSE_DIRECT(FPN, CFG_BUF_SIZE)
CFG_PARSE_STEPS(SDC)
CFG_PARSE_STEPS(DPC)
CFG_PARSE_STEPS(GE)
CFG_PARSE_STEPS(ANTICT)
CFG_PARSE_STEPS(RGBIR)
CFG_PARSE_STEPS(OBC)
CFG_PARSE_STEPS(GAMA_C2A_ISP)
CFG_PARSE_TABLE(LSC, 3)
CFG_PARSE_DIRECT(ALSC, CFG_BUF_SIZE_MAX)
CFG_PARSE_STEPS(BDNR)
CFG_PARSE_STEPS(SpikeNR)
CFG_PARSE_STEPS(BSNR)
CFG_PARSE_STEPS(NM)
CFG_PARSE_STEPS(DM)
CFG_PARSE_STEPS(PostDN)
CFG_PARSE_STEPS(FalseColor)
CFG_PARSE_SINGLE(GAMA_A2A_ISP)
CFG_PARSE_STEPS(MCNR)
CFG_PARSE_STEPS(NLM)
CFG_PARSE_STEPS(XNR)
CFG_PARSE_SINGLE(LDC)

/* The working copy is cleared when nothing was read. */
int CFG_PARSE_GAMA_A2C_SC(iq_handle_t *handle, u8 mode)
{
	IQ_GAMA_A2C_SC_CFG data_tmp;
	u8 para[CFG_BUF_SIZE];
	int i;

	memset(&data_tmp, 0, sizeof(data_tmp));
	memset(para, 0, sizeof(para));
	if (mode != IQ_OP_TUN) {
		memcpy(&handle->iq_sub.IQ_GAMA_A2C_SC, &data_tmp, sizeof(data_tmp));
		return -1;
	}
	READ_ITEMS(GAMA_A2C_SC, data_tmp);
	memcpy(&handle->iq.IQ_GAMA_A2C_SC, &data_tmp, sizeof(data_tmp));
	memcpy(&handle->iq_sub.IQ_GAMA_A2C_SC, &data_tmp, sizeof(data_tmp));
	return 0;
}

int CFG_PARSE_CCM(iq_handle_t *handle, u8 mode)
{
	IQ_CCM_CFG data_tmp[16];
	u8 para[CFG_BUF_SIZE];
	u16_data *thr = &U16_AT(&data_tmp[0], 22);
	u16 checksum = 0;
	int i;

	memset(data_tmp, 0, sizeof(data_tmp));
	memset(para, 0, sizeof(para));
	if (mode != IQ_OP_TUN)
		return -1;
	READ_ITEMS(CCM, data_tmp[0]);

	for (i = 0; i < 16; i++)
		checksum += thr[i];
	if (checksum == 0) {
		thr[0] = CCT_L_DEF;
		thr[1] = CCT_M_DEF;
		thr[2] = CCT_H_DEF;
		ISP_VERBOSE("[%s] Parse u16CCTthr Error!!! (def: %d, %d, %d)\n", __FUNCTION__,
			    CCT_L_DEF, CCT_M_DEF, CCT_H_DEF);
	} else if (thr[1] <= thr[0] || thr[1] > thr[2]) {
		thr[0] = CCT_L_DEF;
		thr[1] = CCT_M_DEF;
		thr[2] = CCT_H_DEF;
		ISP_VERBOSE("[%s] Check CCT thr to be L<M<H!!! (def: %d, %d, %d)\n", __FUNCTION__,
			    CCT_L_DEF, CCT_M_DEF, CCT_H_DEF);
	} else {
		for (i = 3; i < 16; i++) {
			if (thr[i] < thr[0]) {
				ISP_VERBOSE("[%s] Check CCT thr[%d](%d) < L(%d)!!! (def: 0, disabled)\n",
					    __FUNCTION__, i, thr[i], thr[0]);
				thr[i] = 0;
			} else if (thr[i] > thr[2]) {
				ISP_VERBOSE("[%s] Check CCT thr[%d](%d) > H(%d)!!! (def: 0, disabled)\n",
					    __FUNCTION__, i, thr[i], thr[2]);
				thr[i] = 0;
			}
		}
	}
	memcpy(handle->iq.IQ_CCM, data_tmp, sizeof(data_tmp));
	memcpy(&handle->iq_sub.IQ_CCM, data_tmp, sizeof(IQ_CCM_CFG));
	return 0;
}

CFG_PARSE_STEPS(HSV)

int CFG_PARSE_GAMA_C2A_SC(iq_handle_t *handle, u8 mode)
{
	IQ_GAMA_C2A_SC_CFG data_tmp[16];
	u8 para[CFG_BUF_SIZE];
	int i;

	memset(data_tmp, 0, sizeof(data_tmp));
	memset(para, 0, sizeof(para));
	if (mode != IQ_OP_TUN) {
		memcpy(&handle->iq_sub.IQ_GAMA_C2A_SC, data_tmp, sizeof(IQ_GAMA_C2A_SC_CFG));
		return -1;
	}
	READ_ITEMS(GAMA_C2A_SC, data_tmp[0]);
	memcpy(handle->iq.IQ_GAMA_C2A_SC, data_tmp, sizeof(data_tmp));
	memcpy(&handle->iq_sub.IQ_GAMA_C2A_SC, data_tmp, sizeof(IQ_GAMA_C2A_SC_CFG));
	return 0;
}

CFG_PARSE_SINGLE(R2Y)
CFG_PARSE_STEPS(TwoDPK)
CFG_PARSE_SINGLE(LCE)
CFG_PARSE_SINGLE(DLC)

int CFG_PARSE_HIST(iq_handle_t *handle, u8 mode)
{
	return 0;
}

CFG_PARSE_STEPS(UVC)

int CFG_PARSE_IHC(iq_handle_t *handle, u8 mode)
{
	IQ_IHC_CFG data_tmp[16];
	IQ_IHCICC_CFG data_tmp1[16];
	u8 para[CFG_BUF_SIZE];
	int i;

	memset(data_tmp, 0, sizeof(data_tmp));
	memset(data_tmp1, 0, sizeof(data_tmp1));
	memset(para, 0, sizeof(para));
	if (mode != IQ_OP_TUN)
		return -1;
	READ_ITEMS(IHC, data_tmp[0]);
	READ_ITEMS(IHCICC, data_tmp1[0]);
	memcpy(handle->iq.IQ_IHC, data_tmp, sizeof(data_tmp));
	memcpy(handle->iq.IQ_IHCICC, data_tmp1, sizeof(data_tmp1));
	memcpy(&handle->iq_sub.IQ_IHC, data_tmp, sizeof(IQ_IHC_CFG));
	memcpy(&handle->iq_sub.IQ_IHCICC, data_tmp1, sizeof(IQ_IHCICC_CFG));
	return 0;
}

CFG_PARSE_STEPS(ICC)
CFG_PARSE_STEPS(IBC)
CFG_PARSE_STEPS(IHCICC)
CFG_PARSE_STEPS(FCC)
CFG_PARSE_STEPS(ACK)
CFG_PARSE_STEPS(YEE)
CFG_PARSE_STEPS(ACLUT)
CFG_PARSE_SINGLE(WDR_GBL)
CFG_PARSE_SINGLE(WDR_LOC)
CFG_PARSE_STEPS(ADJUV)
CFG_PARSE_STEPS(MXNR)
CFG_PARSE_STEPS(YUVGAMA)
CFG_PARSE_STEPS(YCUVM10)
CFG_PARSE_SINGLE(COLORTRANS)

/* Neighbours of the current gain step; mode 3 takes the values made by the API functions. */
#define GAIN_NEIGHBOURS() \
	do { \
		PAinter->GainArr[0] = iq3a->GainTbl[indL]; \
		PAinter->GainArr[1] = iq3a->iq_step_now; \
		PAinter->GainArr[2] = iq3a->GainTbl[blkind]; \
		PAinter->isoind = isoind; \
		PAinter->blkind = blkind; \
	} while (0)

#define INTERPA_GET(name, load) \
int IQ_INTERPA_GET_##name(iq_handle_t *handle, INTERPA_##name##_t *PAinter, u8 isoind, u8 blkind, u8 mode) \
{ \
	MSTAR_IQ *iq = &handle->iq; \
	API20_IQ_CFG *iq_api = &handle->iq_api20; \
	IQ_AAA_INFO *iq3a = &handle->iq_info3a; \
	u32 indL = blkind == 0 ? 0 : blkind - 1; \
\
	(void)iq_api; \
	load \
	GAIN_NEIGHBOURS(); \
	return 0; \
}

#define LOAD_STEPS(name, api) \
	if (mode == IQ_OP_API20) { \
		memcpy(&PAinter->paraL, &iq_api->api[indL], sizeof(PAinter->paraL)); \
		memcpy(&PAinter->paraR, &iq_api->api[blkind], sizeof(PAinter->paraR)); \
	} else { \
		memcpy(&PAinter->paraL, &iq->IQ_##name[indL], sizeof(PAinter->paraL)); \
		memcpy(&PAinter->paraR, &iq->IQ_##name[blkind], sizeof(PAinter->paraR)); \
	}

#define LOAD_IQ_STEPS(name) \
	memcpy(&PAinter->paraL, &iq->IQ_##name[indL], sizeof(PAinter->paraL)); \
	memcpy(&PAinter->paraR, &iq->IQ_##name[blkind], sizeof(PAinter->paraR));

#define LOAD_IQ_SINGLE(name) \
	memcpy(&PAinter->paraL, &iq->IQ_##name, sizeof(PAinter->paraL)); \
	memcpy(&PAinter->paraR, &iq->IQ_##name, sizeof(PAinter->paraR));

#define LOAD_SINGLE(name, l, r) \
	if (mode == IQ_OP_API20) { \
		memcpy(&PAinter->paraL, &l, sizeof(PAinter->paraL)); \
		memcpy(&PAinter->paraR, &r, sizeof(PAinter->paraR)); \
	} else { \
		LOAD_IQ_SINGLE(name) \
	}

int IQ_INTERPA_GET_TempCtrl(iq_handle_t *handle, INTERPA_TCtrl_t *PAinter, u8 tind, u8 mode)
{
	MSTAR_IQ *iq = &handle->iq;
	u32 indL = tind == 0 ? 0 : tind - 1;

	memcpy(&PAinter->paraL, &iq->IQ2_TEMPTURE[indL], sizeof(PAinter->paraL));
	memcpy(&PAinter->paraR, &iq->IQ2_TEMPTURE[tind], sizeof(PAinter->paraR));
	PAinter->TempArr[0] = iq->IQ2_TEMPTURE[indL].u8Tempture;
	PAinter->TempArr[1] = handle->iq_info3a.temp_now;
	PAinter->TempArr[2] = iq->IQ2_TEMPTURE[tind].u8Tempture;
	PAinter->TempMin = iq->IQ2_TEMPTURE[0].u8Tempture;
	return 0;
}

INTERPA_GET(HDR16to12, LOAD_STEPS(HDR16to12, HDR16to12))
INTERPA_GET(FPN, LOAD_STEPS(FPN, FPN))
INTERPA_GET(SDC, LOAD_IQ_STEPS(SDC))
INTERPA_GET(DPC, LOAD_STEPS(DPC, DPC))
INTERPA_GET(GE, LOAD_STEPS(GE, GE_0))
INTERPA_GET(ANTICT, LOAD_STEPS(ANTICT, GE_1))
INTERPA_GET(RGBIR, LOAD_STEPS(RGBIR, RGBIR))
INTERPA_GET(OBC, LOAD_STEPS(OBC, OBC))
INTERPA_GET(GAMA_C2A_ISP, LOAD_IQ_STEPS(GAMA_C2A_ISP))

int IQ_INTERPA_GET_LSC(iq_handle_t *handle, INTERPA_LSC_t *PAinter, u8 isoind, u8 blkind, u8 cctind, u8 mode)
{
	return -1;
}

int IQ_INTERPA_GET_ALSC(iq_handle_t *handle, INTERPA_ALSC_t *PAinter, u8 isoind, u8 blkind, u8 cctind, u8 mode)
{
	return -1;
}

INTERPA_GET(BDNR, LOAD_STEPS(BDNR, BDNR))
INTERPA_GET(SpikeNR, LOAD_STEPS(SpikeNR, SpikeNR))
INTERPA_GET(BSNR, LOAD_STEPS(BSNR, BSNR))
INTERPA_GET(NM, LOAD_IQ_STEPS(NM))
INTERPA_GET(DM, LOAD_IQ_STEPS(DM))
INTERPA_GET(PostDN, LOAD_IQ_STEPS(PostDN))
INTERPA_GET(FalseColor, LOAD_STEPS(FalseColor, FCOLOR_0))
INTERPA_GET(GAMA_A2A_ISP, LOAD_IQ_SINGLE(GAMA_A2A_ISP))
INTERPA_GET(MCNR, LOAD_STEPS(MCNR, MCNR))
INTERPA_GET(NLM, LOAD_STEPS(NLM, NLM))
INTERPA_GET(XNR, LOAD_STEPS(XNR, XNR))

int IQ_INTERPA_GET_LDC(iq_handle_t *handle, INTERPA_LDC_t *PAinter, u8 isoind, u8 blkind, u8 mode)
{
	return -1;
}

INTERPA_GET(GAMA_A2C_SC, LOAD_IQ_SINGLE(GAMA_A2C_SC))

int IQ_INTERPA_GET_CCM(iq_handle_t *handle, INTERPA_CCM_t *CCMinter, u8 isoind, u8 blkind, u8 cctind, u8 mode)
{
	MSTAR_IQ *iq = &handle->iq;
	API20_IQ_CFG *iq_api = &handle->iq_api20;
	IQ_AAA_INFO *iq3a = &handle->iq_info3a;
	u32 indL = blkind == 0 ? 0 : blkind - 1;
	u32 cctindL = iq3a->cct_newLow;
	u32 cctindNew = iq3a->cct_indm[cctind];

	if (cctindL < cctind)
		cctindL = cctind - 1;

	if (mode == IQ_OP_API20) {
		memcpy(&CCMinter->ccmL, &iq_api->CCM[cctindL], sizeof(CCMinter->ccmL));
		memcpy(&CCMinter->ccmR, &iq_api->CCM[cctind], sizeof(CCMinter->ccmR));
	} else {
		memcpy(&CCMinter->ccmL, &iq->IQ_CCM[cctindL], sizeof(CCMinter->ccmL));
		memcpy(&CCMinter->ccmR, &iq->IQ_CCM[cctind], sizeof(CCMinter->ccmR));
		/* The saturation goes with the gain, not with the colour temperature. */
		U16_AT(&CCMinter->ccmL, 20) = U16_AT(&iq->IQ_CCM[indL], 20);
		U16_AT(&CCMinter->ccmR, 20) = U16_AT(&iq->IQ_CCM[blkind], 20);
	}
	CCMinter->CctArr[0] = iq3a->cct_thr[cctindL];
	CCMinter->CctArr[1] = iq3a->cct_smo;
	CCMinter->CctArr[2] = iq3a->cct_thr[cctind];
	CCMinter->GainArr[0] = iq3a->GainTbl[indL];
	CCMinter->GainArr[1] = iq3a->iq_step_now;
	CCMinter->GainArr[2] = iq3a->GainTbl[blkind];
	CCMinter->isoind = isoind;
	CCMinter->blkind = blkind;
	CCMinter->cctind = cctind;
	CCMinter->cctindNew = cctindNew;
	return 0;
}

int IQ_INTERPA_GET_CCM2(iq_handle_t *handle, INTERPA_CCM_t *CCMinter, u8 isoind, u8 blkind, u8 cctind, u8 mode)
{
	MSTAR_IQ *iq = &handle->iq;
	API20_IQ_CFG *iq_api = &handle->iq_api20;
	IQ_AAA_INFO *iq3a = &handle->iq_info3a;
	u16 UCM[9] = { 1024, 0, 0, 0, 1024, 0, 0, 0, 1024 };
	u32 indL = blkind == 0 ? 0 : blkind - 1;
	u32 cctindL = iq3a->cct_newLow;
	u32 cctindNew, gL, g, gR, sat;
	int i;

	if (cctindL < cctind)
		cctindL = cctind - 1;
	cctindNew = iq3a->cct_indm[cctind];
	gL = iq3a->GainTbl[indL];
	g = iq3a->iq_step_now;
	gR = iq3a->GainTbl[blkind];
	sat = iq_api->CCM2_CCMSat[blkind];

	if (mode == IQ_OP_API20) {
		if (indL != blkind) {
			sat = (sat - (gR - g) * (sat - iq_api->CCM2_CCMSat[indL]) / (gR - gL)) & 0xff;
			if (sat >= 100)
				sat = 100;
		}
		/* Between the unit matrix (0) and the matrix of the colour temperature (100). */
		if (sat != 100) {
			if (sat == 0) {
				for (i = 0; i < 9; i++) {
					U16_AT(&iq_api->CCM2[cctind], 2 + i * 2) = UCM[i];
					U16_AT(&iq_api->CCM2[cctindL], 2 + i * 2) = UCM[i];
				}
			} else {
				for (i = 0; i < 9; i++) {
					U16_AT(&iq_api->CCM2[cctind], 2 + i * 2) =
						ccm_inter(0, 1, sat, 0, 100, UCM[i],
							  U16_AT(&iq_api->CCM2[cctind], 2 + i * 2));
					U16_AT(&iq_api->CCM2[cctindL], 2 + i * 2) =
						ccm_inter(0, 1, sat, 0, 100, UCM[i],
							  U16_AT(&iq_api->CCM2[cctindL], 2 + i * 2));
				}
			}
		}
		memcpy(&CCMinter->ccmL, &iq_api->CCM2[cctindL], sizeof(CCMinter->ccmL));
		memcpy(&CCMinter->ccmR, &iq_api->CCM2[cctind], sizeof(CCMinter->ccmR));
	} else {
		memcpy(&CCMinter->ccmL, &iq->IQ_CCM[cctindL], sizeof(CCMinter->ccmL));
		memcpy(&CCMinter->ccmR, &iq->IQ_CCM[cctind], sizeof(CCMinter->ccmR));
		U16_AT(&CCMinter->ccmL, 20) = U16_AT(&iq->IQ_CCM[indL], 20);
		U16_AT(&CCMinter->ccmR, 20) = U16_AT(&iq->IQ_CCM[blkind], 20);
	}
	CCMinter->CctArr[0] = iq3a->cct_thr[cctindL];
	CCMinter->CctArr[1] = iq3a->cct_smo;
	CCMinter->CctArr[2] = iq3a->cct_thr[cctind];
	CCMinter->GainArr[0] = gL;
	CCMinter->GainArr[1] = g;
	CCMinter->GainArr[2] = gR;
	CCMinter->isoind = isoind;
	CCMinter->blkind = blkind;
	CCMinter->cctind = cctind;
	CCMinter->cctindNew = cctindNew;
	return 0;
}

int IQ_INTERPA_GET_HSV(iq_handle_t *handle, INTERPA_HSV_t *PAinter, u8 isoind, u8 blkind, u8 cctind, u8 mode)
{
	MSTAR_IQ *iq = &handle->iq;
	API20_IQ_CFG *iq_api = &handle->iq_api20;
	IQ_AAA_INFO *iq3a = &handle->iq_info3a;
	u32 indL = blkind == 0 ? 0 : blkind - 1;
	u32 cctindL = iq3a->cct_newLow;
	u32 cctindNew = iq3a->cct_indm[cctind];

	if (cctindL < cctind)
		cctindL = cctind - 1;

	if (mode == IQ_OP_API20) {
		memcpy(&PAinter->paraL, &iq_api->HSV[cctindL], sizeof(PAinter->paraL));
		memcpy(&PAinter->paraR, &iq_api->HSV[cctind], sizeof(PAinter->paraR));
	} else {
		memcpy(&PAinter->paraL, &iq->IQ_HSV[iq3a->cct_indm[cctindL]], sizeof(PAinter->paraL));
		memcpy(&PAinter->paraR, &iq->IQ_HSV[cctindNew], sizeof(PAinter->paraR));
	}
	PAinter->CctArr[0] = iq3a->cct_thr[cctindL];
	PAinter->CctArr[1] = iq3a->cct_smo;
	PAinter->CctArr[2] = iq3a->cct_thr[cctind];
	GAIN_NEIGHBOURS();
	return 0;
}

/* Sum of two hues, limited to a quarter turn. */
static inline u8 hue_add(s32 hue, s32 hue_iso)
{
	s32 sum;

	if (hue > 128)
		hue = 128 - hue;
	sum = hue + hue_iso;
	if (sum > 64)
		sum = 64;
	if (sum < -64)
		sum = -64;
	return sum < 0 ? -sum | 128 : sum;
}

static inline u8 sat_mul(u32 sat, u32 sat_iso)
{
	return sat * sat_iso > 0x3fff ? 255 : sat * sat_iso / 64;
}

int IQ_INTERPA_GET_HSV2(iq_handle_t *handle, INTERPA_HSV_t *PAinter, u8 isoind, u8 blkind, u8 cctind, u8 mode)
{
	MSTAR_IQ *iq = &handle->iq;
	API20_IQ_CFG *iq_api = &handle->iq_api20;
	IQ_AAA_INFO *iq3a = &handle->iq_info3a;
	u32 indL = blkind == 0 ? 0 : blkind - 1;
	u32 cctindL = iq3a->cct_newLow;
	u32 cctindNew, gL, g, gR, sat;
	u32 hueL, hueR, satL, satR, iso;
	int i;

	if (cctindL < cctind)
		cctindL = cctind - 1;
	cctindNew = iq3a->cct_indm[cctind];
	gL = iq3a->GainTbl[indL];
	g = iq3a->iq_step_now;
	gR = iq3a->GainTbl[blkind];
	sat = iq_api->CCM2_CCMSat[blkind];

	if (mode == IQ_OP_API20) {
		if (indL != blkind) {
			sat = (sat - (gR - g) * (sat - iq_api->CCM2_CCMSat[indL]) / (gR - gL)) & 0xff;
			if (sat >= 100)
				sat = 100;
		}
		for (i = 0; i < 24; i++) {
			if (sat == 100) {
				hueR = iq_api->HSV2[cctind].data[2 + i];
				hueL = iq_api->HSV2[cctindL].data[2 + i];
				satR = iq_api->HSV2[cctind].data[50 + i];
				satL = iq_api->HSV2[cctindL].data[50 + i];
			} else if (sat == 0) {
				hueR = iq_api->HSV2_UnitCCM[cctind].data[2 + i];
				hueL = iq_api->HSV2_UnitCCM[cctindL].data[2 + i];
				satR = iq_api->HSV2_UnitCCM[cctind].data[50 + i];
				satL = iq_api->HSV2_UnitCCM[cctindL].data[50 + i];
			} else {
				hueR = hsv_hue_inter(0, 1, sat, 0, 100, iq_api->HSV2_UnitCCM[cctind].data[2 + i],
						     iq_api->HSV2[cctind].data[2 + i]);
				hueL = hsv_hue_inter(0, 1, sat, 0, 100, iq_api->HSV2_UnitCCM[cctindL].data[2 + i],
						     iq_api->HSV2[cctindL].data[2 + i]);
				satR = para_inter(0, 1, sat, 0, 100, iq_api->HSV2_UnitCCM[cctind].data[50 + i],
						  iq_api->HSV2[cctind].data[50 + i], 1);
				satL = para_inter(0, 1, sat, 0, 100, iq_api->HSV2_UnitCCM[cctindL].data[50 + i],
						  iq_api->HSV2[cctindL].data[50 + i], 1);
			}
			iso = hsv_hue_inter(0, 1, g, gL, gR, iq_api->HSV2_byISO[indL].data[2 + i],
					    iq_api->HSV2_byISO[blkind].data[2 + i]);
			if ((s32)iso > 128)
				iso = 128 - iso;
			iq_api->HSV2[cctind].data[2 + i] = hue_add(hueR, iso);
			iq_api->HSV2[cctindL].data[2 + i] = hue_add(hueL, iso);

			iso = para_inter(0, 1, g, gL, gR, iq_api->HSV2_byISO[indL].data[50 + i],
					 iq_api->HSV2_byISO[blkind].data[50 + i], 1);
			iq_api->HSV2[cctind].data[50 + i] = sat_mul(satR, iso);
			iq_api->HSV2[cctindL].data[50 + i] = sat_mul(satL, iso);
		}
		memcpy(&PAinter->paraL, &iq_api->HSV2[cctindL], sizeof(PAinter->paraL));
		memcpy(&PAinter->paraR, &iq_api->HSV2[cctind], sizeof(PAinter->paraR));
	} else {
		memcpy(&PAinter->paraL, &iq->IQ_HSV[iq3a->cct_indm[cctindL]], sizeof(PAinter->paraL));
		memcpy(&PAinter->paraR, &iq->IQ_HSV[cctindNew], sizeof(PAinter->paraR));
	}
	PAinter->CctArr[0] = iq3a->cct_thr[cctindL];
	PAinter->CctArr[1] = iq3a->cct_smo;
	PAinter->CctArr[2] = iq3a->cct_thr[cctind];
	GAIN_NEIGHBOURS();
	return 0;
}
INTERPA_GET(GAMA_C2A_SC, LOAD_STEPS(GAMA_C2A_SC, GAMA_C2A_SC))
INTERPA_GET(R2Y, LOAD_IQ_SINGLE(R2Y))
INTERPA_GET(TwoDPK, LOAD_STEPS(TwoDPK, TwoDPK))
INTERPA_GET(LCE, LOAD_IQ_SINGLE(LCE))
INTERPA_GET(DLC, LOAD_IQ_SINGLE(DLC))
INTERPA_GET(UVC, LOAD_IQ_STEPS(UVC))

int IQ_INTERPA_GET_IHC(iq_handle_t *handle, INTERPA_IHC_t *PAinter, u8 isoind, u8 blkind, u8 mode)
{
	MSTAR_IQ *iq = &handle->iq;
	API20_IQ_CFG *iq_api = &handle->iq_api20;
	IQ_AAA_INFO *iq3a = &handle->iq_info3a;
	u32 indL = blkind == 0 ? 0 : blkind - 1;

	if (mode == IQ_OP_API20) {
		memcpy(&PAinter->paraL, &iq_api->IHC[indL], sizeof(PAinter->paraL));
		memcpy(&PAinter->paraR, &iq_api->IHC[blkind], sizeof(PAinter->paraR));
		memcpy(&PAinter->para2L, &iq_api->IHCICC[indL], sizeof(PAinter->para2L));
		memcpy(&PAinter->para2R, &iq_api->IHCICC[blkind], sizeof(PAinter->para2R));
	} else {
		memcpy(&PAinter->paraL, &iq->IQ_IHC[indL], sizeof(PAinter->paraL));
		memcpy(&PAinter->paraR, &iq->IQ_IHC[blkind], sizeof(PAinter->paraR));
		memcpy(&PAinter->para2L, &iq->IQ_IHCICC[indL], sizeof(PAinter->para2L));
		memcpy(&PAinter->para2R, &iq->IQ_IHCICC[blkind], sizeof(PAinter->para2R));
	}
	GAIN_NEIGHBOURS();
	return 0;
}

INTERPA_GET(ICC, LOAD_STEPS(ICC, ICC))
INTERPA_GET(IBC, LOAD_STEPS(IBC, IBC))
INTERPA_GET(FCC, LOAD_IQ_STEPS(FCC))
INTERPA_GET(ACK, LOAD_STEPS(ACK, ACK))
INTERPA_GET(YEE, LOAD_STEPS(YEE, YEE))
INTERPA_GET(ACLUT, LOAD_STEPS(ACLUT, ACLUT))
INTERPA_GET(WDR_GBL, LOAD_IQ_SINGLE(WDR_GBL))
INTERPA_GET(WDR_LOC, LOAD_SINGLE(WDR_LOC, handle->iq_api20.WDR_LOC[indL], handle->iq_api20.WDR_LOC[blkind]))
INTERPA_GET(ADJUV, LOAD_STEPS(ADJUV, ADJUV))
INTERPA_GET(MXNR, LOAD_IQ_STEPS(MXNR))
INTERPA_GET(YUVGAMA, LOAD_STEPS(YUVGAMA, YUVGAMA))
INTERPA_GET(YCUVM10, LOAD_STEPS(YCUVM10, YCUVM10))
INTERPA_GET(COLORTRANS, LOAD_SINGLE(COLORTRANS, handle->iq_api20.COLORTRANS, handle->iq_api20.COLORTRANS))

/* First element of doInter switches a whole group, the others its parameters. */
int INTER_EN_GET(u8 *m, u8 *doInter, u8 InterNo)
{
	int i;

	for (i = 0; i < InterNo; i++)
		m[i] = 0;
	if (InterNo == 0)
		return 0;
	if (doInter[0] == 0) {
		for (i = 1; i < InterNo; i++)
			doInter[i] = 0;
	} else {
		for (i = 1; i < InterNo; i++)
			m[i] = doInter[i];
	}
	return 0;
}

#define INTER_ALLOC(num) \
	doInter2.s = num; \
	doInter2.m = IspSysMalloc(doInter2.s); \
	memset(doInter2.m, 0, doInter2.s)

#define INTER_BEGIN() INTER_BEGIN_EN(INTER_EN_GET(doInter2.m, doInter, doInter2.s))
#define INTER_BEGIN_EN(en_get) \
	parashow = interid >> 2; \
	en_get; \
	if (parashow == 1) \
		ISP_VERBOSE("\n//******[%s: intershow](S)******//\n", __FUNCTION__)

#define INTER_END() \
	if (parashow == 1) \
		ISP_VERBOSE("\n//******[%s: intershow](E)******//\n", __FUNCTION__); \
	IspSysFree(doInter2.m)

#define IQ_DOINTER(name) IQ_DOINTER_EN(name, INTER_EN_GET(doInter2.m, doInter, doInter2.s))
#define IQ_DOINTER_EN(name, en_get) \
int IQ_DOINTER_##name(INTERPA_##name##_t PAinter, u8 *doInter, IQ_##name##_CFG *para, u8 interid) \
{ \
	iq_cfg_info info; \
	INTER_EN doInter2; \
	u8 parashow; \
	u32 offset; \
	u32 gL, g, gR; \
	int i, j, type; \
\
	INTER_ALLOC(ITEM_NUM(name) + 1); \
	gL = PAinter.GainArr[0]; \
	g = PAinter.GainArr[1]; \
	gR = PAinter.GainArr[2]; \
	INTER_BEGIN_EN(en_get); \
	for (i = 0; i < ITEM_NUM(name); i++) { \
		cfg_getcfg_info_byenum(DBG_IQ_##name##_START + 1 + i, NULL, &info); \
		for (j = 0; j < info.col; j++) { \
			type = IQ_PARAMETER_TYPE(info.type); \
			offset = iq_##name##_offset[i] + type * j; \
			if (type == 2) \
				U16_AT(para, offset) = para_inter(0, doInter2.m[i + 1], g, gL, gR, \
								  U16_AT(&PAinter.paraL, offset), \
								  U16_AT(&PAinter.paraR, offset), interid); \
			else \
				para->data[offset] = para_inter(0, doInter2.m[i + 1], g, gL, gR, \
								PAinter.paraL.data[offset], \
								PAinter.paraR.data[offset], interid); \
		} \
	} \
	INTER_END(); \
	return 0; \
}

int IQ_DOINTER_TempCtrl(INTERPA_TCtrl_t PAinter, u8 *doInter, IQ2_TEMPTURE_CFG *para, u8 interid)
{
	u8 doInter2[12] = { 0 };
	u8 parashow;
	u32 gL = PAinter.TempArr[0], g = PAinter.TempArr[1], gR = PAinter.TempArr[2];
	int i;

	INTER_EN_GET(doInter2, doInter, 12);
	parashow = interid >> 2;
	if (parashow == 1)
		ISP_VERBOSE("\n//******[%s: intershow](S)******//\n", __FUNCTION__);

	if (g < PAinter.TempMin)
		para->bEnable = FALSE;
	else
		para->bEnable = para_inter(0, doInter2[1], g, gL, gR, PAinter.paraL.bEnable, PAinter.paraR.bEnable,
					   interid);
	para->u8Tempture = para_inter(0, doInter2[3], g, gL, gR, PAinter.paraL.u8Tempture,
				      PAinter.paraR.u8Tempture, interid);
	para->u8sat = para_inter(0, doInter2[4], g, gL, gR, PAinter.paraL.u8sat, PAinter.paraR.u8sat, interid);
	para->u8ob = para_inter(0, doInter2[5], g, gL, gR, PAinter.paraL.u8ob, PAinter.paraR.u8ob, interid);
	para->u8ge = para_inter(0, doInter2[6], g, gL, gR, PAinter.paraL.u8ge, PAinter.paraR.u8ge, interid);
	para->u8spike = para_inter(0, doInter2[7], g, gL, gR, PAinter.paraL.u8spike, PAinter.paraR.u8spike, interid);
	para->u8nr3d = para_inter(0, doInter2[8], g, gL, gR, PAinter.paraL.u8nr3d, PAinter.paraR.u8nr3d, interid);
	for (i = 0; i < 2; i++)
		para->u8nr2d[i] = para_inter(0, doInter2[9], g, gL, gR, PAinter.paraL.u8nr2d[i],
					     PAinter.paraR.u8nr2d[i], interid);
	for (i = 0; i < 3; i++) {
		para->u8sharpness[i] = para_inter(0, doInter2[10], g, gL, gR, PAinter.paraL.u8sharpness[i],
						  PAinter.paraR.u8sharpness[i], interid);
		para->u8colortone[i] = para_inter(0, doInter2[11], g, gL, gR, PAinter.paraL.u8colortone[i],
						  PAinter.paraR.u8colortone[i], interid);
	}
	if (parashow == 1)
		ISP_VERBOSE("//******[%s: intershow](E)******//\n\n", __FUNCTION__);
	return 0;
}

IQ_DOINTER(HDR16to12)
IQ_DOINTER(FPN)
IQ_DOINTER(SDC)
IQ_DOINTER(DPC)
IQ_DOINTER(GE)
IQ_DOINTER(ANTICT)
IQ_DOINTER(RGBIR)
IQ_DOINTER(OBC)
IQ_DOINTER(GAMA_C2A_ISP)

int IQ_DOINTER_LSC(INTERPA_LSC_t PAinter, u8 *doInter, IQ_LSC_CFG *para, u8 interid)
{
	return -1;
}

int IQ_DOINTER_ALSC(INTERPA_ALSC_t PAinter, u8 *doInter, IQ_ALSC_CFG *para, u8 interid)
{
	return -1;
}

IQ_DOINTER(BDNR)
IQ_DOINTER(SpikeNR)
IQ_DOINTER(BSNR)
IQ_DOINTER(NM)
IQ_DOINTER(DM)
IQ_DOINTER(PostDN)
IQ_DOINTER(FalseColor)
IQ_DOINTER(GAMA_A2A_ISP)
IQ_DOINTER(MCNR)
IQ_DOINTER(NLM)
IQ_DOINTER(XNR)

int IQ_DOINTER_LDC(INTERPA_LDC_t PAinter, u8 *doInter, IQ_LDC_CFG *para, u8 interid)
{
	return -1;
}

IQ_DOINTER(GAMA_A2C_SC)

int IQ_DOINTER_CCM(INTERPA_CCM_t PAinter, u8 *doInter, IQ_CCM_CFG *para, u8 interid)
{
	iq_cfg_info info;
	INTER_EN doInter2;
	u8 parashow;
	u32 offset;
	u32 hL, h, hR;
	int i, j, type;

	INTER_ALLOC(ITEM_NUM(CCM) + 1);
	hL = PAinter.CctArr[0];
	h = PAinter.CctArr[1];
	hR = PAinter.CctArr[2];
	INTER_BEGIN();
	for (i = 0; i < ITEM_NUM(CCM); i++) {
		cfg_getcfg_info_byenum(DBG_IQ_CCM_START + 1 + i, NULL, &info);
		if (i == 1) {
			for (j = 0; j < info.col; j++)
				U16_AT(para, 2 + j * 2) = ccm_inter(0, doInter2.m[2], h, hL, hR,
								    U16_AT(&PAinter.ccmL, 2 + j * 2),
								    U16_AT(&PAinter.ccmR, 2 + j * 2));
			continue;
		}
		for (j = 0; j < info.col; j++) {
			type = IQ_PARAMETER_TYPE(info.type);
			offset = iq_CCM_offset[i] + type * j;
			if (type == 2)
				U16_AT(para, offset) = para_inter(0, doInter2.m[i + 1], h, hL, hR,
								  U16_AT(&PAinter.ccmL, offset),
								  U16_AT(&PAinter.ccmR, offset), interid);
			else
				para->data[offset] = para_inter(0, doInter2.m[i + 1], h, hL, hR,
								PAinter.ccmL.data[offset],
								PAinter.ccmR.data[offset], interid);
		}
	}

	/* The saturation follows the gain. */
	hL = PAinter.GainArr[0];
	h = PAinter.GainArr[1];
	hR = PAinter.GainArr[2];
	cfg_getcfg_info_byenum(DBG_IQ_CCM_START + 3, NULL, &info);
	for (j = 0; j < info.col; j++) {
		type = IQ_PARAMETER_TYPE(info.type);
		offset = iq_CCM_offset[2] + type * j;
		if (type == 2)
			U16_AT(para, offset) = para_inter(0, doInter2.m[3], h, hL, hR, U16_AT(&PAinter.ccmL, offset),
							  U16_AT(&PAinter.ccmR, offset), interid);
		else
			para->data[offset] = para_inter(0, doInter2.m[3], h, hL, hR, PAinter.ccmL.data[offset],
							PAinter.ccmR.data[offset], interid);
	}
	INTER_END();
	return 0;
}

int IQ_DOINTER_HSV(INTERPA_HSV_t PAinter, u8 *doInter, IQ_HSV_CFG *para, u8 interid)
{
	iq_cfg_info info;
	INTER_EN doInter2;
	u8 parashow;
	u32 offset;
	u32 hL, h, hR;
	int i, j, type;

	INTER_ALLOC(ITEM_NUM(HSV) + 1);
	hL = PAinter.CctArr[0];
	h = PAinter.CctArr[1];
	hR = PAinter.CctArr[2];
	INTER_BEGIN();
	for (i = 0; i < ITEM_NUM(HSV); i++) {
		cfg_getcfg_info_byenum(DBG_IQ_HSV_START + 1 + i, NULL, &info);
		for (j = 0; j < info.col; j++) {
			type = IQ_PARAMETER_TYPE(info.type);
			offset = iq_HSV_offset[i] + type * j;
			if (type == 2)
				U16_AT(para, offset) = para_inter(0, doInter2.m[i + 1], h, hL, hR,
								  U16_AT(&PAinter.paraL, offset),
								  U16_AT(&PAinter.paraR, offset), interid);
			else if (i == 1)
				para->data[offset] = hsv_hue_inter(0, doInter2.m[2], h, hL, hR,
								   PAinter.paraL.data[offset],
								   PAinter.paraR.data[offset]);
			else
				para->data[offset] = para_inter(0, doInter2.m[i + 1], h, hL, hR,
								PAinter.paraL.data[offset],
								PAinter.paraR.data[offset], interid);
		}
	}
	INTER_END();
	return 0;
}

IQ_DOINTER(GAMA_C2A_SC)
IQ_DOINTER(R2Y)
IQ_DOINTER(TwoDPK)
/* The switches are not read here, so this group is never interpolated. */
IQ_DOINTER_EN(LCE, )
IQ_DOINTER(DLC)
IQ_DOINTER(UVC)

/* Turns the negative hues (0..63) round, so that all hues are in order for the interpolation, and back. */
#define HUE_SWAP(hue) \
	((hue) = (hue) < 64 ? 63 - (hue) : (hue))

int IQ_DOINTER_IHC(INTERPA_IHC_t PAinter, u8 *doInter, IQ_IHC_CFG *para, IQ_IHCICC_CFG *para2, u8 interid)
{
	iq_cfg_info info;
	INTER_EN doInter2;
	u8 parashow;
	u32 offset;
	u32 gL, g, gR;
	int i, j, type;

	INTER_ALLOC(ITEM_NUM(IHC) + 1);
	gL = PAinter.GainArr[0];
	g = PAinter.GainArr[1];
	gR = PAinter.GainArr[2];
	for (i = 0; i < 16; i++) {
		HUE_SWAP(U16_AT(&PAinter.paraL, 4 + i * 2));
		HUE_SWAP(U16_AT(&PAinter.paraR, 4 + i * 2));
	}
	INTER_BEGIN();

	for (i = 0; i < ITEM_NUM(IHC); i++) {
		cfg_getcfg_info_byenum(DBG_IQ_IHC_START + 1 + i, NULL, &info);
		for (j = 0; j < info.col; j++) {
			type = IQ_PARAMETER_TYPE(info.type);
			offset = iq_IHC_offset[i] + type * j;
			if (type == 2)
				U16_AT(para, offset) = para_inter(0, doInter2.m[i + 1], g, gL, gR,
								  U16_AT(&PAinter.paraL, offset),
								  U16_AT(&PAinter.paraR, offset), interid);
			else
				para->data[offset] = para_inter(0, doInter2.m[i + 1], g, gL, gR,
								PAinter.paraL.data[offset],
								PAinter.paraR.data[offset], interid);
		}
	}
	for (i = 0; i < 16; i++)
		HUE_SWAP(U16_AT(para, 4 + i * 2));
	INTER_END();
	return 0;
}

#define ICC_SIGN 6
#define ICC_COLOR 12

/* Saturations are four bits with a separate sign word; with one offset they can be interpolated. */
static inline u8 icc_unsign(u8 sa, u16 sign, int j)
{
	return ((sign & (1 << j)) >> j) == 1 ? 15 - sa : sa + 16;
}

int IQ_DOINTER_ICC(INTERPA_ICC_t PAinter, u8 *doInter, IQ_ICC_CFG *para, u8 interid)
{
	iq_cfg_info info;
	INTER_EN doInter2;
	bool bSignTransform = FALSE;
	u8 parashow;
	u32 offset;
	u32 gL, g, gR;
	int i, j, type;

	INTER_ALLOC(ITEM_NUM(ICC) + 1);
	gL = PAinter.GainArr[0];
	g = PAinter.GainArr[1];
	gR = PAinter.GainArr[2];
	if (U16_AT(&PAinter.paraL, ICC_SIGN) != U16_AT(&PAinter.paraR, ICC_SIGN)) {
		cfg_getcfg_info_byenum(DBG_IQ_ICC_SA_USER_COLOR, NULL, &info);
		for (j = 0; j < info.col; j++) {
			PAinter.paraL.data[ICC_COLOR + j] =
				icc_unsign(PAinter.paraL.data[ICC_COLOR + j], U16_AT(&PAinter.paraL, ICC_SIGN), j);
			PAinter.paraR.data[ICC_COLOR + j] =
				icc_unsign(PAinter.paraR.data[ICC_COLOR + j], U16_AT(&PAinter.paraR, ICC_SIGN), j);
		}
		bSignTransform = TRUE;
	}
	INTER_BEGIN();

	for (i = 0; i < ITEM_NUM(ICC); i++) {
		cfg_getcfg_info_byenum(DBG_IQ_ICC_START + 1 + i, NULL, &info);
		for (j = 0; j < info.col; j++) {
			type = IQ_PARAMETER_TYPE(info.type);
			offset = iq_ICC_offset[i] + type * j;
			switch (type) {
			case 4:
				U32_AT(para, offset) =
					para_inter(0, doInter2.m[i + 1], g, gL, gR,
						   U32_AT(&PAinter.paraL, offset),
						   U32_AT(&PAinter.paraR, offset), interid);
				break;
			case 2:
				U16_AT(para, offset) = para_inter(0, doInter2.m[i + 1], g, gL, gR,
								  U16_AT(&PAinter.paraL, offset),
								  U16_AT(&PAinter.paraR, offset), interid);
				/* fall through: the low byte is made once more from the low bytes */
			default:
				para->data[offset] = para_inter(0, doInter2.m[i + 1], g, gL, gR,
								PAinter.paraL.data[offset],
								PAinter.paraR.data[offset], interid);
				break;
			}
		}
	}

	if (bSignTransform) {
		U16_AT(para, ICC_SIGN) = 0;
		cfg_getcfg_info_byenum(DBG_IQ_ICC_SA_USER_COLOR, NULL, &info);
		for (j = 0; j < info.col; j++) {
			U16_AT(para, ICC_SIGN) |= (para->data[ICC_COLOR + j] < 16 ? 1 : 0) << j;
			para->data[ICC_COLOR + j] = para->data[ICC_COLOR + j] < 16 ?
				15 - para->data[ICC_COLOR + j] : para->data[ICC_COLOR + j] - 16;
		}
	}
	INTER_END();
	return 0;
}

IQ_DOINTER(IBC)
IQ_DOINTER(FCC)
IQ_DOINTER(ACK)
IQ_DOINTER(YEE)
IQ_DOINTER(ACLUT)
IQ_DOINTER(WDR_GBL)
IQ_DOINTER(WDR_LOC)
IQ_DOINTER(ADJUV)
IQ_DOINTER(MXNR)
IQ_DOINTER(YUVGAMA)
IQ_DOINTER(YCUVM10)
IQ_DOINTER(COLORTRANS)

/* Registers of the output pipe. */
int PAR_MAPHAL_LDC(IQ_LDC_CFG *ldc_iq, IQVIP_LDC_CFG *ldc_hal)
{
	ldc_hal->vip_ldc.stEn.bEn_ldc = ldc_iq->data[0] & 1;
	ldc_hal->vip_ldc.stmd.en422to444 = ldc_iq->data[2] & 1;
	ldc_hal->vip_ldc.stmd.en444to422 = ldc_iq->data[4] & 1;
	return 0;
}

int PAR_MAPHAL_NLM(IQ_NLM_CFG *nlm_iq, IQVIP_NLM_CFG *nlm_hal, bool do_ALSC, u16 *u16GainGLut)
{
	u8 region_en;
	int i;

	region_en = do_ALSC == TRUE ? 16 : 0;
	if (nlm_iq->data[148] != 1)
		region_en = 0;
	nlm_hal->vip_nlm.stNLM.bNlm_en = nlm_iq->data[0] & 1;
	nlm_hal->vip_nlm.stNLM.bnlm_bdry_en = 4;
	nlm_hal->vip_nlm.stNLM.enAvgmode = (nlm_iq->data[16] & 1) << 1;
	nlm_hal->vip_nlm.stNLM.bnlm_post_luma_adap_en = nlm_iq->data[238] & 1;
	nlm_hal->vip_nlm.stNLM.bnlm_luma_adap_en = (nlm_iq->data[18] & 1) << 1;
	nlm_hal->vip_nlm.stNLM.bnlm_dsw_adap_en = (nlm_iq->data[12] & 1) << 2;
	nlm_hal->vip_nlm.stNLM.bnlmdsw_lpf_en = (nlm_iq->data[14] & 1) << 3;
	nlm_hal->vip_nlm.stNLM.bnlm_bypass_en = 0;
	nlm_hal->vip_nlm.stNLM.u8nlm_region_adap_size_config = (nlm_iq->data[150] & 1) << 5;
	nlm_hal->vip_nlm.stNLM.u8nlm_fin_gain = nlm_iq->data[304] & 0x3f;
	nlm_hal->vip_nlm.stNLM.u8nlm_sad_shift = nlm_iq->data[154] & 0xf;
	nlm_hal->vip_nlm.stNLM.u8nlm_sad_gain = nlm_iq->data[152] & 0x3f;
	nlm_hal->vip_nlm.stNLM.u8nlm_dsw_ratio = nlm_iq->data[10] & 0x3f;
	nlm_hal->vip_nlm.stNLM.u8nlm_dsw_offset = nlm_iq->data[6] & 0x1f;
	nlm_hal->vip_nlm.stNLM.u8nlm_dsw_shift = (nlm_iq->data[8] & 3) << 5;
	nlm_hal->vip_nlm.stNLM.bnlm_region_adap_en = region_en;
	for (i = 0; i < 32; i++)
		nlm_hal->vip_nlm.stNLM.u8nlm_weight_lut[i] = nlm_iq->data[174 + i] & 0x3f;
	for (i = 0; i < 64; i++)
		nlm_hal->vip_nlm.stNLM.u8nlm_luma_adap_gain_lut[i] = nlm_iq->data[20 + i] & 0x1f;
	for (i = 0; i < 16; i++)
		nlm_hal->vip_nlm.stNLM.u8nlm_post_luma_adap_gain_lut[i] = nlm_iq->data[240 + i] & 0x3f;
	for (i = 0; i < 9; i++)
		nlm_hal->vip_nlm.stNLM.u8nlm_dist_weight_7x7_lut[i] = nlm_iq->data[156 + i] & 0x1f;
	for (i = 0; i < 16; i++)
		nlm_hal->vip_nlm.stNLM.u8nlm_main_snr_lut[i] = nlm_iq->data[308 + i] & 0x1f;
	for (i = 0; i < 16; i++)
		nlm_hal->vip_nlm.stNLM.u8nlm_wb_snr_lut[i] = nlm_iq->data[340 + i] & 0x1f;
	if (region_en)
		nlm_hal->stSRAM = NLM_RegionGain_Autodownload(u16GainGLut);
	nlm_hal->vip_nlm.stNLM.bnlm_histIIR_en = (nlm_iq->data[2] & 1) << 6;
	nlm_hal->vip_nlm.stNLM.u8nlm_histIIR = nlm_iq->data[4];
	return 0;
}

int PAR_MAPHAL_FCC(IQ_FCC_CFG *fcc_iq, IQVIP_FCC_CFG *fcc_hal)
{
	u8 win;
	int i, j;

	if (fcc_iq->data[0] == 0) {
		for (i = 0; i < 8; i++)
			fcc_hal->vip_fcc.stT[i].bEn = 0;
		fcc_hal->vip_fcc.stT9.bEn = 0;
	} else {
		for (i = 0; i < 8; i++)
			fcc_hal->vip_fcc.stT[i].bEn = (fcc_iq->data[10 + i] & 1) << i;
		fcc_hal->vip_fcc.stT9.bEn = fcc_iq->data[18] & 1;
	}
	fcc_hal->vip_fcc.stfr.bfcc_fr_en = 1;
	for (i = 0; i < 8; i++) {
		fcc_hal->vip_fcc.stT[i].u16FullRange[0] = U16_AT(fcc_iq, 28 + i * 2) & 0x3ff;
		fcc_hal->vip_fcc.stT[i].u16FullRange[1] = U16_AT(fcc_iq, 46 + i * 2) & 0x3ff;
		fcc_hal->vip_fcc.stT[i].u16FullRange[2] = U16_AT(fcc_iq, 64 + i * 2) & 0x3ff;
		fcc_hal->vip_fcc.stT[i].u16FullRange[3] = U16_AT(fcc_iq, 82 + i * 2) & 0x3ff;
		for (j = 0; j < 4; j++)
			fcc_hal->vip_fcc.stT[i].u8Range[j] = 0;
		fcc_hal->vip_fcc.stT[i].u8Cb = U16_AT(fcc_iq, 118 + i * 2) >> 2;
		fcc_hal->vip_fcc.stT[i].u8Cr = U16_AT(fcc_iq, 136 + i * 2) >> 2;
		fcc_hal->vip_fcc.stT[i].u8LSB_Cb = fcc_iq->data[118 + i * 2] & 3;
		fcc_hal->vip_fcc.stT[i].u8LSB_Cr = fcc_iq->data[136 + i * 2] & 3;
		fcc_hal->vip_fcc.stT[i].u8K = (fcc_iq->data[100 + i] & 0xf) << (i % 2 ? 4 : 0);
	}

	fcc_hal->vip_fcc.stT9.bfirstEn = 0;
	fcc_hal->vip_fcc.stT9.u16FullRange[0] = U16_AT(fcc_iq, 44) & 0x3ff;
	fcc_hal->vip_fcc.stT9.u16FullRange[1] = U16_AT(fcc_iq, 62) & 0x3ff;
	fcc_hal->vip_fcc.stT9.u16FullRange[2] = U16_AT(fcc_iq, 80) & 0x3ff;
	fcc_hal->vip_fcc.stT9.u16FullRange[3] = U16_AT(fcc_iq, 98) & 0x3ff;
	fcc_hal->vip_fcc.stT9.u8Cb = U16_AT(fcc_iq, 134) >> 2;
	fcc_hal->vip_fcc.stT9.u8Cr = U16_AT(fcc_iq, 152) >> 2;
	/* u8frCr is never set, its value goes to u8frCb. */
	fcc_hal->vip_fcc.stT9.u8frCb = U16_AT(fcc_iq, 152) >> 2;
	fcc_hal->vip_fcc.stT9.u8LSB_Cb = fcc_iq->data[134] & 3;
	fcc_hal->vip_fcc.stT9.u8LSB_Cr = fcc_iq->data[152] & 3;
	fcc_hal->vip_fcc.stT9.u8K = fcc_iq->data[108] & 0xf;

	for (i = 0; i < 4; i++) {
		fcc_hal->vip_fcc.stfr.bEn[i] = (fcc_iq->data[154 + i] & 1) << i;
		win = fcc_iq->data[162 + i] < 8 ? fcc_iq->data[162 + i] : 8;
		fcc_hal->vip_fcc.stfr.u8YWinNum[i] = win << (i % 2 ? 4 : 0);
	}
	/* All points of a curve get the value of the first one. */
	for (i = 0; i < 17; i++)
		for (j = 0; j < 4; j++)
			fcc_hal->vip_fcc.stfr.u8Ywin_LUT[j].u8fcc_adp_Y_LUT[i] = fcc_iq->data[174 + j * 34] & 0x3f;
	return 0;
}

int PAR_MAPHAL_IHC(IQ_IHC_CFG *ihc_iq, IQ_IHCICC_CFG *ihcicc_iq, IQVIP_IHC_CFG *ihc_hal)
{
	int i;

	ihc_hal->vip_ihc.stOnOff.bIHC_en = ihc_iq->data[0] << 7;
	ihc_hal->vip_ihc.stYmd.bIHC_y_mode_en = ihc_iq->data[36] << 7;
	ihc_hal->vip_ihc.stYmd.bIHC_y_mode_diff_color_en = (ihc_iq->data[38] & 1) << 1;
	ihc_hal->vip_ihc.stDither.bIHC_dither_en = 0;
	for (i = 0; i < 16; i++) {
		ihc_hal->vip_ihc.stset.stIHC_color[i].u8hue_user_color = ihc_iq->data[4 + i * 2] & 0x7f;
		ihc_hal->vip_ihc.stset.stIHC_color[i].u8hue_user_color_sec0 = ihc_iq->data[40 + i * 2] & 0x7f;
		ihc_hal->vip_ihc.stset.stIHC_color[i].u8hue_user_color_sec1 = ihc_iq->data[72 + i * 2] & 0x7f;
		ihc_hal->vip_ihc.stset.stIHC_color[i].u8hue_user_color_sec2 = ihc_iq->data[104 + i * 2] & 0x7f;
		ihc_hal->vip_ihcicc.stYmdset.stYmode_Yvalue_color[i].u8ihc_icc_color_sec0 = U16_AT(ihcicc_iq, 8 + i * 2);
		ihc_hal->vip_ihcicc.stYmdset.stYmode_Yvalue_color[i].u8ihc_icc_color_sec1 = U16_AT(ihcicc_iq, 40 + i * 2);
		ihc_hal->vip_ihcicc.stYmdset.stYmode_Yvalue_color[i].u8ihc_icc_color_sec2 = U16_AT(ihcicc_iq, 72 + i * 2);
		ihc_hal->vip_ihcicc.stYmdset.stYmode_Yvalue_color[i].u8ihc_icc_color_sec3 = U16_AT(ihcicc_iq, 104 + i * 2);
	}
	for (i = 0; i < 4; i++)
		ihc_hal->vip_ihcicc.stYmdall.u8ihc_icc_y[i] = U16_AT(ihcicc_iq, i * 2);
	return 0;
}

/* Sign of colour i, at its place in one of two registers. */
#define SIGN_BIT(icc, pos, i) (((U16_AT(icc, pos) >> (i)) & 1) << ((i) % 8))

int PAR_MAPHAL_ICC(IQ_ICC_CFG *icc_iq, IQVIP_ICC_CFG *icc_hal, u8 forceICC)
{
	int i;

	icc_hal->vip_icc.stEn.bICC_en = (icc_iq->data[0] & 1) << 6;
	icc_hal->vip_icc.stEn.bcbcr_to_uv_en = icc_iq->data[0] == 1 || forceICC == 4 ? 0x80 : 0;
	icc_hal->vip_icc.stEn.u8common_minus_gain = icc_iq->data[10] & 0x1f;
	icc_hal->vip_icc.stEn.u8sa_min = icc_iq->data[146] & 0x7f;
	icc_hal->vip_icc.stEn.u16step_sa_user = U16_AT(icc_iq, 8);
	icc_hal->vip_icc.stYmd.icc_y_mode_en = icc_iq->data[2] << 7;
	icc_hal->vip_icc.stYmd.icc_y_mode_diff_color_en = (icc_iq->data[4] & 1) << 1;
	for (i = 0; i < 16; i++) {
		icc_hal->vip_icc.stYmd.stICC_color[i].u8sa_user_color_sec0 = icc_iq->data[44 + i] & 0xf;
		icc_hal->vip_icc.stYmd.stICC_color[i].u8sa_user_color_sec1 = icc_iq->data[76 + i] & 0xf;
		icc_hal->vip_icc.stYmd.stICC_color[i].u8sa_user_color_sec2 = icc_iq->data[108 + i] & 0xf;
		icc_hal->vip_icc.stYmd.stICC_color[i].u8sign_sa_user_color_sec0 = SIGN_BIT(icc_iq, 140, i);
		icc_hal->vip_icc.stYmd.stICC_color[i].u8sign_sa_user_color_sec1 = SIGN_BIT(icc_iq, 142, i);
		icc_hal->vip_icc.stYmd.stICC_color[i].u8sign_sa_user_color_sec2 = SIGN_BIT(icc_iq, 144, i);
		icc_hal->vip_icc.stSet.stICC_color[i].u8sa_user_color = icc_iq->data[12 + i] & 0xf;
		icc_hal->vip_icc.stSet.stICC_color[i].u8sign_sa_user_color = SIGN_BIT(icc_iq, 6, i);
	}
	icc_hal->vip_icc.stDither.bICC_dither_en = 0;
	return 0;
}

int PAR_MAPHAL_IBC(IQ_IBC_CFG *ibc_iq, IQVIP_IBC_CFG *ibc_hal)
{
	int i;

	ibc_hal->vip_ibc.stEn.bIBC_en = ibc_iq->data[0] << 7;
	ibc_hal->vip_ibc.stEn.u8IBC_coring_thrd = ibc_iq->data[38] & 0xf;
	ibc_hal->vip_ibc.stEn.bIBC_y_adjust_lpf_en = (ibc_iq->data[40] & 1) << 5;
	ibc_hal->vip_ibc.stSet.u8weightcminlimit = ibc_iq->data[4] & 0xf;
	ibc_hal->vip_ibc.stSet.u8weightcmaxlimit = ibc_iq->data[2] << 4;
	for (i = 0; i < 16; i++)
		ibc_hal->vip_ibc.stSet.u8ycolor_adj[i] = ibc_iq->data[6 + i] & 0x3f;
	ibc_hal->vip_ibc.stDither.bIBC_dither_en = 0;
	return 0;
}

int PAR_MAPHAL_ACK(IQ_ACK_CFG *ack_iq, IQVIP_ACK_CFG *ack_hal)
{
	ack_hal->vip_ack.stACK.bYswitch_dithen = 16;
	ack_hal->vip_ack.stACK.backen = (ack_iq->data[0] & 1) << 6;
	ack_hal->vip_ack.stACK.bYswitchen = ack_iq->data[16] << 7;
	ack_hal->vip_ack.stACK.u8Uswitch = ack_iq->data[18] & 0x3f;
	ack_hal->vip_ack.stACK.u8Vswitch = ack_iq->data[20] & 0x3f;
	ack_hal->vip_ack.stACK.u8Ythrd = ack_iq->data[12] & 0xf;
	ack_hal->vip_ack.stACK.u8offset = ack_iq->data[14] << 4;
	ack_hal->vip_ack.stACK.u8yslot = ack_iq->data[10] & 0x1f;
	ack_hal->vip_ack.stACK.u8limit = ack_iq->data[8] & 0x7f;
	ack_hal->vip_ack.stACK.bCcompen = ack_iq->data[2] << 7;
	ack_hal->vip_ack.stACK.u8Cthrd = ack_iq->data[6] & 0xf;
	ack_hal->vip_ack.stACK.u8Crange = (ack_iq->data[4] & 3) << 5;
	ack_hal->vip_ack.stclip.bclamp_en = ack_iq->data[22] & 1;
	ack_hal->vip_ack.stclip.u16y_max_clamp = U16_AT(ack_iq, 32) & 0x3ff;
	ack_hal->vip_ack.stclip.u16y_min_clamp = U16_AT(ack_iq, 34) & 0x3ff;
	ack_hal->vip_ack.stclip.u16cb_max_clamp = U16_AT(ack_iq, 24) & 0x3ff;
	ack_hal->vip_ack.stclip.u16cb_min_clamp = U16_AT(ack_iq, 26) & 0x3ff;
	ack_hal->vip_ack.stclip.u16cr_max_clamp = U16_AT(ack_iq, 28) & 0x3ff;
	ack_hal->vip_ack.stclip.u16cr_min_clamp = U16_AT(ack_iq, 30) & 0x3ff;
	return 0;
}

int PAR_MAPHAL_UVC(IQ_UVC_CFG *uvc_iq, IQVIP_UVC_CFG *uvc_hal)
{
	uvc_hal->vip_uvc.stUVC.buvc_en = uvc_iq->data[0] & 1;
	uvc_hal->vip_uvc.stUVC.u8uvc_locate = (uvc_iq->data[2] & 1) << 1;
	uvc_hal->vip_uvc.stUVC.buvc_rgb_en = (uvc_iq->data[4] & 1) << 2;
	uvc_hal->vip_uvc.stUVC.u8uvc_gain_high_limit_msb = 0;
	uvc_hal->vip_uvc.stUVC.u8uvc_gain_high_limit_lsb = uvc_iq->data[48];
	uvc_hal->vip_uvc.stUVC.u8uvc_gain_low_limit_msb = 0;
	uvc_hal->vip_uvc.stUVC.u8uvc_gain_low_limit_lsb = uvc_iq->data[50];
	uvc_hal->vip_uvc.stUVC.buvc_adaptive_luma_en = uvc_iq->data[8] & 1;
	uvc_hal->vip_uvc.stUVC.u8uvc_adaptive_luma_y_input = (uvc_iq->data[24] & 1) << 1;
	uvc_hal->vip_uvc.stUVC.u8uvc_adaptive_luma_black_step = (uvc_iq->data[16] & 3) << 4;
	uvc_hal->vip_uvc.stUVC.u8uvc_adaptive_luma_white_step = uvc_iq->data[12] << 6;
	uvc_hal->vip_uvc.stUVC.u8uvc_adaptive_luma_black_th = uvc_iq->data[14];
	uvc_hal->vip_uvc.stUVC.u8uvc_adaptive_luma_white_th = uvc_iq->data[10];
	uvc_hal->vip_uvc.stUVC.u8uvc_adaptive_luma_gain_low = uvc_iq->data[18] & 0x1f;
	uvc_hal->vip_uvc.stUVC.u8uvc_adaptive_luma_gain_med = uvc_iq->data[20] & 0x1f;
	uvc_hal->vip_uvc.stUVC.u8uvc_adaptive_luma_gain_high = uvc_iq->data[22] & 0x1f;
	uvc_hal->vip_uvc.stUVC.enAdp_Ysel = uvc_iq->data[38] << 6;
	uvc_hal->vip_uvc.stUVC.buvc_low_y_sat_prot_en = uvc_iq->data[26] << 7;
	uvc_hal->vip_uvc.stUVC.buvc_low_y_prot_en = (uvc_iq->data[36] & 1) << 4;
	uvc_hal->vip_uvc.stUVC.buvc_low_sat_prot_en = (uvc_iq->data[28] & 1) << 5;
	uvc_hal->vip_uvc.stUVC.buvc_lpf_en = (uvc_iq->data[46] & 1) << 6;
	uvc_hal->vip_uvc.stUVC.u8uvc_low_sat_prot_thrd = uvc_iq->data[30];
	uvc_hal->vip_uvc.stUVC.u8uvc_low_sat_min_strength = uvc_iq->data[32] & 0xf;
	uvc_hal->vip_uvc.stUVC.u8uvc_low_sat_prot_slope = uvc_iq->data[34] & 0x3f;
	uvc_hal->vip_uvc.stUVC.u8uvc_low_y_prot_thrd = uvc_iq->data[40];
	uvc_hal->vip_uvc.stUVC.u8uvc_low_y_min_strength = uvc_iq->data[42] & 0xf;
	uvc_hal->vip_uvc.stUVC.u8uvc_low_y_prot_slope = uvc_iq->data[44] & 0x3f;
	uvc_hal->vip_uvc.stUVC.buvc_dlc_fullrange_en = (uvc_iq->data[6] & 1) << 3;
	return 0;
}

int PAR_MAPHAL_LCE(IQ_LCE_CFG *lce_iq, IQVIP_LCE_CFG *lce_hal)
{
	int i;

	lce_hal->vip_lce.stOnOff.u8ControlNum = 0xff;
	lce_hal->vip_lce.stOnOff.bLCE_En = lce_iq->data[0] & 1;
	lce_hal->vip_lce.stDITHER.bLCE_Dither_En = lce_iq->data[32] << 7;
	lce_hal->vip_lce.stSet.enLce_y_ave_sel = (lce_iq->data[2] & 1) << 4;
	lce_hal->vip_lce.stSet.bLce_dering_alpha_en = 0;
	lce_hal->vip_lce.stSet.bLce_3curve_en = (lce_iq->data[36] & 1) << 6;
	lce_hal->vip_lce.stSet.u8Lce_gain_complex = lce_iq->data[16];
	lce_hal->vip_lce.stSet.u8Lce_gain_max = U16_AT(lce_iq, 14);
	lce_hal->vip_lce.stSet.u8Lce_gain_min = lce_iq->data[12] & 0x7f;
	lce_hal->vip_lce.stSet.u8Lce_std_slop1 = lce_iq->data[6] & 0xf;
	lce_hal->vip_lce.stSet.u8Lce_std_slop2 = lce_iq->data[10] << 4;
	lce_hal->vip_lce.stSet.u8Lce_std_th1 = U16_AT(lce_iq, 4);
	lce_hal->vip_lce.stSet.u8Lce_std_th2 = lce_iq->data[8];
	lce_hal->vip_lce.stSet.bLCE_sodc_alpha_en = (lce_iq->data[24] & 1) << 1;
	lce_hal->vip_lce.stSet.u8Lce_sodc_low_alpha = lce_iq->data[30] & 0x3f;
	lce_hal->vip_lce.stSet.u8Lce_sodc_low_th = U16_AT(lce_iq, 28);
	lce_hal->vip_lce.stSet.u8Lce_sodc_slop = lce_iq->data[26] & 0xf;
	for (i = 0; i < 16; i++) {
		lce_hal->vip_lce.stCurve.u16Curve1[i] = U16_AT(lce_iq, 46 + i * 2) & 0x3ff;
		lce_hal->vip_lce.stCurve.u16Curve2[i] = U16_AT(lce_iq, 78 + i * 2) & 0x3ff;
		lce_hal->vip_lce.stCurve.u16Curve3[i] = U16_AT(lce_iq, 110 + i * 2) & 0x3ff;
	}
	lce_hal->vip_lce.stCurve.u8Curve_Thread[0] = U16_AT(lce_iq, 38);
	lce_hal->vip_lce.stCurve.u8Curve_Thread[1] = U16_AT(lce_iq, 40);
	lce_hal->vip_lce.stCurve.u8Curve_Thread[2] = U16_AT(lce_iq, 42);
	lce_hal->vip_lce.stCurve.u8Curve_Thread[3] = U16_AT(lce_iq, 44);
	lce_hal->vip_lce.stSet.u8Lce_diff_gain = lce_iq->data[142] & 0x3f;
	lce_hal->vip_lce.stSet.u8Lce_dsw_minsadgain = lce_iq->data[18] & 0x3f;
	lce_hal->vip_lce.stSet.u8Lce_dsw_gain = lce_iq->data[22] & 0xf;
	lce_hal->vip_lce.stSet.u8LCE_dsw_thrd = lce_iq->data[20] & 0x1f;
	return 0;
}

int PAR_MAPHAL_DLC(IQ_DLC_CFG *dlc_iq, IQVIP_DLC_CFG *dlc_hal)
{
	s16 tbl;
	int i;

	dlc_hal->vip_dlc_cfg.stGainOffset.u16Dlc_in_y_gain = U16_AT(dlc_iq, 270) & 0x7ff;
	dlc_hal->vip_dlc_cfg.stGainOffset.u16Dlc_in_c_gain = U16_AT(dlc_iq, 274) & 0x7ff;
	dlc_hal->vip_dlc_cfg.stGainOffset.u16Dlc_in_y_offset = U16_AT(dlc_iq, 272) & 0x1ff;
	dlc_hal->vip_dlc_cfg.stGainOffset.u16Dlc_in_c_offset = U16_AT(dlc_iq, 276) & 0x1ff;
	dlc_hal->vip_dlc_cfg.stGainOffset.u16Dlc_out_y_gain = U16_AT(dlc_iq, 278) & 0x7ff;
	dlc_hal->vip_dlc_cfg.stGainOffset.u16Dlc_out_c_gain = U16_AT(dlc_iq, 282) & 0x7ff;
	dlc_hal->vip_dlc_cfg.stGainOffset.u16Dlc_out_y_offset = U16_AT(dlc_iq, 280) & 0x1ff;
	dlc_hal->vip_dlc_cfg.stGainOffset.u16Dlc_out_c_offset = U16_AT(dlc_iq, 284) & 0x1ff;
	dlc_hal->vip_dlc_cfg.stEn.bcurve_fit_en = dlc_iq->data[0] << 7;
	dlc_hal->vip_dlc_cfg.stPC.bhis_y_rgb_mode_en = 0;
	dlc_hal->vip_dlc_cfg.stPC.bcurve_fit_rgb_en = 0;
	dlc_hal->vip_dlc_cfg.stEn.bcurve_fit_var_pw_en = dlc_iq->data[8] & 1;
	for (i = 0; i < 64; i++) {
		tbl = S16_AT(dlc_iq, 140 + i * 2);
		dlc_hal->vip_dlc_cfg.stEn.stCurve.u8InLuma[i] = tbl >> 2;
		dlc_hal->vip_dlc_cfg.stEn.stCurve.u8InLumaLSB[i] = (tbl & 3) << (i % 4 * 2);
	}
	tbl = S16_AT(dlc_iq, 138);
	if (tbl < 0) {
		tbl = -tbl;
		dlc_hal->vip_dlc_cfg.stEn.stCurve.ProgCfg.u8Tbln0sign = 0x40;
	} else {
		dlc_hal->vip_dlc_cfg.stEn.stCurve.ProgCfg.u8Tbln0sign = 0;
	}
	dlc_hal->vip_dlc_cfg.stEn.stCurve.ProgCfg.u8Tbln0 = (u16)tbl >> 2;
	dlc_hal->vip_dlc_cfg.stEn.stCurve.ProgCfg.u8Tbln0LSB = tbl & 3;
	dlc_hal->vip_dlc_cfg.stEn.stCurve.ProgCfg.u16Tbl64 = (S16_AT(dlc_iq, 268) >> 2) & 0x1ff;
	dlc_hal->vip_dlc_cfg.stEn.stCurve.ProgCfg.u8Tbl64LSB = dlc_iq->data[268] & 3;
	for (i = 0; i < 64; i++)
		dlc_hal->vip_dlc_cfg.stEn.stCurve.ProgCfg.u8VARCP[i] = U16_AT(dlc_iq, 12 + i * 2);
	dlc_hal->vip_dlc_cfg.stDither.bDLCdither_en = 0x20;
	dlc_hal->vip_dlc_cfg.stEn.bstatistic_en = 2;
	dlc_hal->vip_dlc_cfg.sthist.u8brange_en = 0;
	dlc_hal->vip_dlc_cfg.stHistH.u16statistic_h_start = 0;
	dlc_hal->vip_dlc_cfg.stHistH.u16statistic_h_end = 240;
	dlc_hal->vip_dlc_cfg.stHistV.u16statistic_v_start = 0;
	dlc_hal->vip_dlc_cfg.stHistV.u16statistic_v_end = 135;
	return 0;
}

int PAR_MAPHAL_TwoDPK(IQ_TwoDPK_CFG *dpk_iq, IQVIP_TwoDPK_CFG *dpk_hal)
{
	int i;

	dpk_hal->vip_dpk.stHLPF.u8main_y_lpf_coef = (dpk_iq->data[4] & 7) << 4;
	dpk_hal->vip_dpk.stVLPFcoef1.main_v_lpf_coef = dpk_iq->data[6] & 7;
	dpk_hal->vip_dpk.stHLPFDith.hlpf_dither_en = 0;
	dpk_hal->vip_dpk.stVLPFDith.vlpf_dither_en = 0;
	dpk_hal->vip_dpk.stVLPFcoef2.main_v_lpf_coef = (dpk_iq->data[8] & 7) << 4;
	dpk_hal->vip_dpk.stOnOff.bpost_peaking_en = dpk_iq->data[0] & 1;
	dpk_hal->vip_dpk.stOnOff.u8vps_sram_act = 0x80;
	dpk_hal->vip_dpk.stOnOff.u8band6_dia_filter_sel = 0x40;
	dpk_hal->vip_dpk.stOnOff.u8peaking_ac_yee_mode = dpk_iq->data[2] & 1;
	dpk_hal->vip_dpk.stBand.u8alpha_thrd = U16_AT(dpk_iq, 24);
	dpk_hal->vip_dpk.stPcor.u8coring_thrd_1 = dpk_iq->data[360] & 0xf;
	dpk_hal->vip_dpk.stPcor.u8coring_thrd_2 = dpk_iq->data[358] << 4;
	dpk_hal->vip_dpk.stPcor.u8coring_thrd_step = (dpk_iq->data[362] & 3) << 4;
	dpk_hal->vip_dpk.stAdpY.bcoring_adp_y_en = dpk_iq->data[364] & 1;
	dpk_hal->vip_dpk.stAdpY.bcoring_adp_y_alpha_lpf_en = (dpk_iq->data[366] & 1) << 1;
	dpk_hal->vip_dpk.stAdpY.u8coring_y_low_thrd = U16_AT(dpk_iq, 368);
	dpk_hal->vip_dpk.stAdpY.u8coring_adp_y_step = (dpk_iq->data[370] & 3) << 4;
	dpk_hal->vip_dpk.stGain.u8osd_sharpness_ctrl = dpk_iq->data[10] & 0x7f;
	dpk_hal->vip_dpk.stGain.bosd_sharpness_sep_hv_en = dpk_iq->data[12] << 7;
	dpk_hal->vip_dpk.stGain.u8osd_sharpness_ctrl_h = dpk_iq->data[14] & 0x7f;
	dpk_hal->vip_dpk.stGain.u8osd_sharpness_ctrl_v = dpk_iq->data[16] & 0x7f;
	dpk_hal->vip_dpk.stGainAdpY.bpk_adp_y_en = dpk_iq->data[388] & 1;
	dpk_hal->vip_dpk.stGainAdpY.bpk_adp_y_alpha_lpf_en = (dpk_iq->data[390] & 1) << 1;
	dpk_hal->vip_dpk.stGainAdpY.u8pk_y_low_thrd = U16_AT(dpk_iq, 392);
	dpk_hal->vip_dpk.stGainAdpY.u8pk_adp_y_step = (dpk_iq->data[394] & 3) << 4;
	for (i = 0; i < 8; i++) {
		dpk_hal->vip_dpk.stBand.bBand_En[i] = (dpk_iq->data[186 + i] & 1) << i;
		dpk_hal->vip_dpk.stAdp.badaptive_en[i] = (dpk_iq->data[162 + i] & 1) << i;
		dpk_hal->vip_dpk.stBand.u8Band_COEF[i] = dpk_iq->data[138 + i * 2] & 0x7f;
		dpk_hal->vip_dpk.stBand.u8Band_Over[i] = U16_AT(dpk_iq, 58 + i * 2);
		dpk_hal->vip_dpk.stBand.u8Band_Under[i] = U16_AT(dpk_iq, 74 + i * 2);
		dpk_hal->vip_dpk.stAdpY.u8coring_adp_y_alpha_lut[i] = dpk_iq->data[372 + i] & 0x3f;
		dpk_hal->vip_dpk.stAdp.u8low_diff_thrd_and_adaptive_gain_step[i * 2] = dpk_iq->data[210 + i] & 0x1f;
		dpk_hal->vip_dpk.stAdp.u8low_diff_thrd_and_adaptive_gain_step[i * 2 + 1] = dpk_iq->data[234 + i] << 5;
		dpk_hal->vip_dpk.stBand.u8Band_coring_thrd[i] = (dpk_iq->data[114 + i] & 0xf) << (i % 2 ? 4 : 0);
		dpk_hal->vip_dpk.stGainAdpY.u8pk_adp_y_alpha_lut[i] = (dpk_iq->data[396 + i] & 0xf) << (i % 2 ? 4 : 0);
	}
	for (i = 0; i < 8; i++)
		dpk_hal->vip_dpk.stBand.u8Band_COEF_STEP[i] = (dpk_iq->data[90 + i] & 3) << (i % 4 * 2);
	for (i = 0; i < 16; i++) {
		dpk_hal->vip_dpk.stAdp.u8hor_lut[i] = dpk_iq->data[290 + i] & 0x3f;
		dpk_hal->vip_dpk.stAdp.u8ver_lut[i] = dpk_iq->data[258 + i] & 0x3f;
		dpk_hal->vip_dpk.stAdp.u8dia_lut[i] = dpk_iq->data[322 + i] & 0x3f;
		dpk_hal->vip_dpk.stBand.u8peaking_term[i] = (dpk_iq->data[26 + i] & 0xf) << (i % 2 ? 4 : 0);
	}
	return 0;
}

/* Block numbers of the parameter display; the other functions of the pipe follow the same order. */
enum {
	BLK_FPN, BLK_SDC, BLK_DPC, BLK_GE, BLK_ANTICT, BLK_RGBIR, BLK_OBC, BLK_GAMA_C2A_ISP, BLK_LSC, BLK_ALSC,
	BLK_BDNR, BLK_SpikeNR, BLK_BSNR, BLK_NM, BLK_DM, BLK_PostDN, BLK_FalseColor, BLK_GAMA_A2A_ISP, BLK_MCNR,
	BLK_NLM, BLK_XNR, BLK_LDC, BLK_GAMA_A2C_SC, BLK_CCM, BLK_HSV, BLK_GAMA_C2A_SC, BLK_R2Y, BLK_TwoDPK, BLK_LCE,
	BLK_DLC, BLK_UVC, BLK_IHC, BLK_ICC, BLK_IBC, BLK_FCC = 35, BLK_ACK, BLK_YEE, BLK_ACLUT, BLK_WDR_GBL,
	BLK_WDR_LOC, BLK_ADJUV, BLK_MXNR, BLK_YUVGAMA, BLK_YCUVM10, BLK_COLORTRANS, BLK_DECOMP, BLK_HDR16to12, BLK_InterpSet,
	BLK_TempCtrl = 52,
};

#define MAX2(a, b) ((a) > (b) ? (a) : (b))

/* Scales the matrix by the saturation of each output colour, keeping the luminance and the sum of each row. */
int IQ_CCMSaturctionCalc(IQ_CCM_CFG *ccm, u16 *sat, bool doCT)
{
	s32 w[9] = { 316, 624, 84, 316, 624, 84, 316, 624, 84 };
	s32 w2[9] = { 316, 316, 316, 624, 624, 624, 84, 84, 84 };
	s32 SatW[9] = { 0 };
	u16 CMNew1[9] = { 0 };
	s16 CMNew2[9] = { 0 };
	s16 CMNew3[9];
	u16 satnow[3] = { sat[0], sat[1], sat[2] };
	u16 maxcoef, maxsat, sum;
	s32 satlimit, tmp, s;
	int i;

	maxcoef = MAX2(MAX2(U16_AT(ccm, 2), U16_AT(ccm, 10)), U16_AT(ccm, 18));
	maxsat = MAX2(MAX2(sat[0], sat[1]), sat[2]);
	satlimit = 4096.0 / maxcoef * 243.0;
	if (maxsat > satlimit) {
		ISP_VERBOSE("[IQ WARNING] CCM primary coef overflow (4095), and it will be normalized to max!!!!\n");
		satnow[0] = satlimit;
		satnow[1] = satlimit;
		satnow[2] = satlimit;
	}
	memcpy(CMNew1, &ccm->data[2], sizeof(CMNew1));
	if (doCT == TRUE)
		memcpy(w, w2, sizeof(w));

	for (i = 0; i < 9; i++) {
		s = satnow[i / 3] * 100 >> 8;
		SatW[i] = w[i] * (100 - s) >> 10;
		if (i % 4 == 0)
			SatW[i] += s;
		CMNew2[i] = CMNew1[i] > 4096 ? CMNew1[i] - 8192 : CMNew1[i];
	}
	if (doCT == FALSE) {
		for (i = 0; i < 9; i += 3) {
			sum = SatW[i] + SatW[i + 1] + SatW[i + 2];
			if (sum != 100)
				SatW[i / 3 * 4] += 100 - sum;
		}
	}

	/* In place, so the lower rows are made from the new upper ones. */
	for (i = 0; i < 9; i++) {
		if (doCT == FALSE)
			tmp = SatW[i / 3 * 3] * CMNew2[i % 3] + SatW[i / 3 * 3 + 1] * CMNew2[i % 3 + 3] +
			      SatW[i / 3 * 3 + 2] * CMNew2[i % 3 + 6];
		else
			tmp = SatW[i / 3] * CMNew2[i % 3] + SatW[i / 3 + 3] * CMNew2[i % 3 + 3] +
			      SatW[i / 3 + 6] * CMNew2[i % 3 + 6];
		CMNew2[i] = tmp / 100;
	}
	memcpy(CMNew3, CMNew2, sizeof(CMNew3));
	if (doCT == FALSE) {
		for (i = 0; i < 9; i += 3) {
			sum = CMNew3[i] + CMNew3[i + 1] + CMNew3[i + 2];
			if (sum != 1024)
				CMNew3[i / 3 * 4] += 1024 - sum;
		}
	}
	for (i = 0; i < 9; i++)
		U16_AT(ccm, 2 + i * 2) = CMNew3[i] < 0 ? CMNew3[i] + 8192 : CMNew3[i];
	return 0;
}

int IQ_UVCMSaturctionCalc(IQ_R2Y_CFG *uvcm, u16 sat)
{
	int val_u0, val_u1, val_u2, val_v0, val_v1, val_v2;

	val_u0 = twos_complement_to_inter(uvcm->data[0]);
	val_u1 = twos_complement_to_inter(uvcm->data[0]);
	val_u2 = twos_complement_to_inter(uvcm->data[0]);
	val_v0 = twos_complement_to_inter(uvcm->data[2]);
	val_v1 = twos_complement_to_inter(uvcm->data[0]);
	val_v2 = twos_complement_to_inter(uvcm->data[0]);

	if (sat > 512)
		sat = 512;
	/* All six are made from the first value. */
	val_u1 = val_u2 = val_v0 = val_v1 = val_v2 = val_u0 = val_u0 * sat >> 8;

	uvcm->data[0] = interto_twos_complement(val_u0);
	uvcm->data[0] = interto_twos_complement(val_u1);
	uvcm->data[0] = interto_twos_complement(val_u2);
	uvcm->data[2] = interto_twos_complement(val_v0);
	uvcm->data[0] = interto_twos_complement(val_v1);
	uvcm->data[0] = interto_twos_complement(val_v2);
	return 0;
}

#define SET_PARSE(name, blk) \
	do { \
		int retParse; \
\
		parashow = PARA_SHOW(handle, blk); \
		if (mode == IQ_OP_STOP) \
			return -1; \
		retParse = CFG_PARSE_##name(handle, mode); \
		if (retParse == 0 && parashow == 1) \
			ISP_VERBOSE("[%s] CFG Parsed!!!!\n", __FUNCTION__); \
	} while (0)

#define SET_INTER(name) \
	do { \
		memset(&PAinter, 0, sizeof(PAinter)); \
		IQ_INTERPA_GET_##name(handle, &PAinter, isoind, blkind, mode); \
		IQ_DOINTER_##name(PAinter, INTER_SWITCH(handle, name), &handle->iq_sub.IQ_##name, handle->uinter); \
	} while (0)

#define SET_SHOW(ind) \
	do { \
		if (parashow == 1) \
			IPLOG_Print(handle, handle->uIQPPdo_BlkId, ind, handle->uIQPPara_lev, mode); \
	} while (0)

#define SET_HAL(pipe, name) handle->pipe->pHal_IQ_##name##_Cfg(handle->pipe, handle->iq_sub.IQ_##name)

#define SET_FRAME(vip) \
	do { \
		handle->iq_hal.vip.stFCfg.bEn = 0; \
		handle->iq_hal.vip.stFCfg.u8framecnt = 0; \
	} while (0)

#define MLOAD(id, name, pos) \
	handle->isp->pHal_MLoadTableSet(handle->isp, eMLOAD_ID_##id, (u16 *)&handle->iq_sub.IQ_##name.data[pos])

/* Interpolated between two gain steps. */
#define IQ_SET(pipe, name) \
int IQ_Set_##name##_CFG(iq_handle_t *handle, IQ_##name##_CFG cfg, u8 isoind, u8 blkind, u8 mode) \
{ \
	INTERPA_##name##_t PAinter; \
	u8 parashow; \
\
	SET_PARSE(name, BLK_##name); \
	SET_INTER(name); \
	SET_HAL(pipe, name); \
	SET_SHOW(isoind); \
	return 0; \
}

/* Interpolated, and changed to the format of the driver. */
#define IQ_SET_MAP(name, hal, vip) \
int IQ_Set_##name##_CFG(iq_handle_t *handle, IQ_##name##_CFG cfg, u8 isoind, u8 blkind, u8 mode) \
{ \
	INTERPA_##name##_t PAinter; \
	u8 parashow; \
\
	SET_PARSE(name, BLK_##name); \
	SET_INTER(name); \
	PAR_MAPHAL_##name(&handle->iq_sub.IQ_##name, &handle->iq_hal.hal); \
	SET_FRAME(hal.vip); \
	handle->scl->pHal_IQ_##name##_Cfg(handle->scl, handle->iq_hal.hal); \
	SET_SHOW(isoind); \
	return 0; \
}

/* The same for all gain steps. */
#define IQ_SET_COPY(pipe, name) \
int IQ_Set_##name##_CFG(iq_handle_t *handle, IQ_##name##_CFG cfg, u8 isoind, u8 blkind, u8 mode) \
{ \
	u8 parashow; \
\
	SET_PARSE(name, BLK_##name); \
	memcpy(&handle->iq_sub.IQ_##name, &handle->iq.IQ_##name, sizeof(IQ_##name##_CFG)); \
	SET_HAL(pipe, name); \
	SET_SHOW(isoind); \
	return 0; \
}

int IQ_Set_InterpSet_CFG(iq_handle_t *handle, IQPARA_INTERP paInter, u8 mode)
{
	u8 parashow;
	int i;

	SET_PARSE(InterpSet, BLK_InterpSet);
	handle->iq_interp.inter3a_step = 256;
	handle->iq_interp.inter3a = 0;
	for (i = 0; i < ITEM_NUM(ITP); i++)
		handle->iq_interp.inter3a += handle->iq_interp.interEn.data[iq_ITP_offset[i]];
	handle->iq_interp.interEn.data[iq_ITP_offset[DBG_IQ_ITP_CCM - DBG_IQ_ITP_START - 1]] = 1;
	handle->iq_interp.interEn.data[iq_ITP_offset[DBG_IQ_ITP_CCM - DBG_IQ_ITP_START - 1] + 2] = 1;
	ISP_VERBOSE("[%s] CCM COEF is forced to do interpolation!!!", __FUNCTION__);
	SET_SHOW(0);
	return 0;
}

int IQ_Set_TempCtrl_CFG(iq_handle_t *handle, IQ2_TEMPTURE_CFG tempture, u8 tind, u8 mode)
{
	MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
	IQ_AAA_INFO *iq3a = &handle->iq_info3a;
	INTERPA_TCtrl_t PAinter;
	u8 parashow;

	SET_PARSE(TempCtrl, BLK_TempCtrl);
	iq_sub->IQ2_TEMPTURE = tempture;
	if (iq3a->AEGain_now >= iq_sub->IQ2_TEMPTURE.u32Gain) {
		memset(&PAinter, 0, sizeof(PAinter));
		IQ_INTERPA_GET_TempCtrl(handle, &PAinter, tind, mode);
		IQ_DOINTER_TempCtrl(PAinter, INTER_SWITCH(handle, TEMPTURE), &iq_sub->IQ2_TEMPTURE, handle->uinter);
	} else {
		iq_sub->IQ2_TEMPTURE.bEnable = FALSE;
	}

	/* 50 means no change. */
	if (iq_sub->IQ2_TEMPTURE.bEnable == TRUE) {
		handle->user_iq.do_temp_ctrl = 1;
		if (iq_sub->IQ2_TEMPTURE.u8sat != 50)
			iq3a->doAPI[4] = 1;
		if (iq_sub->IQ2_TEMPTURE.u8ob != 50)
			iq3a->doAPI[5] = 1;
		if (iq_sub->IQ2_TEMPTURE.u8ge != 50)
			iq3a->doAPI[8] = 1;
		if (iq_sub->IQ2_TEMPTURE.u8spike != 50)
			iq3a->doAPI[9] = 1;
		if (iq_sub->IQ2_TEMPTURE.u8nr3d != 50)
			iq3a->doAPI[12] = 1;
		if (iq_sub->IQ2_TEMPTURE.u8nr2d[0] != 50 || iq_sub->IQ2_TEMPTURE.u8nr2d[1] != 50) {
			iq3a->doAPI[2] = 1;
			iq3a->doAPI[9] = 1;
			iq3a->doAPI[19] = 1;
		}
		if (iq_sub->IQ2_TEMPTURE.u8sharpness[0] != 50 || iq_sub->IQ2_TEMPTURE.u8sharpness[1] != 50 ||
		    iq_sub->IQ2_TEMPTURE.u8sharpness[2] != 50)
			iq3a->doAPI[10] = 1;
	} else {
		handle->user_iq.do_temp_ctrl = 0;
	}
	SET_SHOW(tind);
	return 0;
}

int IQ_Set_DECOMP_CFG(iq_handle_t *handle, IQ_DECOMP_CFG decomp, u8 isoind, u8 blkind, u8 mode)
{
	MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
	u8 *data = iq_sub->IQ_DECOMP.data;
	u8 parashow;
	int bitShift;

	SET_PARSE(DECOMP, BLK_DECOMP);
	memcpy(&iq_sub->IQ_DECOMP, &handle->iq.IQ_DECOMP, sizeof(IQ_DECOMP_CFG));
	if (handle->iq.IQ_HDR16to12[0].data[0] == 0) {
		/* No compressed input: only shift it to 16 bits. */
		switch (handle->sensor->cus_sensor_handle->data_prec) {
		case CUS_DATAPRECISION_8:
			bitShift = 8;
			break;
		case CUS_DATAPRECISION_10:
			bitShift = 6;
			break;
		case CUS_DATAPRECISION_12:
			bitShift = 4;
			break;
		default:
			bitShift = 0;
			break;
		}
		data[0] = 1;
		U16_AT(&iq_sub->IQ_DECOMP, 2) = 0;
		data[4] = bitShift;
		U16_AT(&iq_sub->IQ_DECOMP, 6) = 0;
		U16_AT(&iq_sub->IQ_DECOMP, 8) = 0;
		data[10] = bitShift;
		U16_AT(&iq_sub->IQ_DECOMP, 12) = 0;
		U16_AT(&iq_sub->IQ_DECOMP, 14) = 0;
		data[16] = bitShift;
		U16_AT(&iq_sub->IQ_DECOMP, 18) = 0;
		U16_AT(&iq_sub->IQ_DECOMP, 20) = 0;
		data[22] = bitShift;
		U16_AT(&iq_sub->IQ_DECOMP, 24) = 0;
		U16_AT(&iq_sub->IQ_DECOMP, 26) = 0;
		U16_AT(&iq_sub->IQ_DECOMP, 28) = 0;
		U16_AT(&iq_sub->IQ_DECOMP, 30) = 0;
	}
	SET_HAL(isp, DECOMP);
	SET_SHOW(isoind);
	return 0;
}

IQ_SET(isp, HDR16to12)

int IQ_Set_FPN_CFG(iq_handle_t *handle, IQ_FPN_CFG fpn, u8 isoind, u8 blkind, u8 mode)
{
	MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
	INTERPA_FPN_t PAinter;
	u16 pTable[2816];
	u32 sw_value;
	u8 parashow;
	int i;

	SET_PARSE(FPN, BLK_FPN);
	SET_INTER(FPN);
	if (iq_sub->IQ_FPN.data[20] == 1) {
		for (i = 0; i < 2816; i++) {
			sw_value = (U16_AT(&iq_sub->IQ_FPN, 22 + i * 2) * U16_AT(&iq_sub->IQ_FPN, 5654)) >> 10;
			pTable[i] = sw_value > 4095 ? 4095 : sw_value;
		}
	}
	SET_HAL(isp, FPN);
	handle->isp->pHal_MLoadTableSet(handle->isp, eMLOAD_ID_FPN_OFFSET, pTable);
	SET_SHOW(isoind);
	return 0;
}

IQ_SET(isp, SDC)
IQ_SET(isp, DPC)
IQ_SET(isp, GE)
IQ_SET(isp, ANTICT)

int IQ_Set_RGBIR_CFG(iq_handle_t *handle, IQ_RGBIR_CFG RGBIR, u8 isoind, u8 blkind, u8 mode)
{
	MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
	IQ_AAA_INFO *iq3a = &handle->iq_info3a;
	INTERPA_RGBIR_t PAinter;
	u8 parashow;

	SET_PARSE(RGBIR, BLK_RGBIR);
	if (iq3a->IQ_ParaMode == IQ_PMOD_NIG && iq_sub->IQ_RGBIR.data[0])
		memset(&iq_sub->IQ_RGBIR.data[22], 0, 36);
	else
		SET_INTER(RGBIR);
	SET_HAL(isp, RGBIR);
	SET_SHOW(isoind);
	return 0;
}

int IQ_Set_OBC_CFG(iq_handle_t *handle, IQ_OBC_CFG obc, u8 isoind, u8 blkind, u8 mode)
{
	MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
	IQ_AAA_INFO *iq3a = &handle->iq_info3a;
	INTERPA_OBC_t PAinter;
	u8 parashow;

	SET_PARSE(OBC, BLK_OBC);
	if (iq3a->IQ_ParaMode == IQ_PMOD_NOR && iq_sub->IQ_RGBIR.data[0]) {
		SET_INTER(OBC);
		/* The infrared part takes some of the black level; the gains fill the range again. */
		U16_AT(&iq_sub->IQ_OBC, 2) =
			(4096 - U16_AT(&iq_sub->IQ_RGBIR, 22)) * U16_AT(&iq_sub->IQ_OBC, 2) / 4096;
		U16_AT(&iq_sub->IQ_OBC, 4) =
			(4096 - U16_AT(&iq_sub->IQ_RGBIR, 34)) * U16_AT(&iq_sub->IQ_OBC, 4) / 4096;
		U16_AT(&iq_sub->IQ_OBC, 6) =
			(4096 - U16_AT(&iq_sub->IQ_RGBIR, 34)) * U16_AT(&iq_sub->IQ_OBC, 6) / 4096;
		U16_AT(&iq_sub->IQ_OBC, 8) =
			(4096 - U16_AT(&iq_sub->IQ_RGBIR, 46)) * U16_AT(&iq_sub->IQ_OBC, 8) / 4096;
		U16_AT(&iq_sub->IQ_OBC, 10) = 1024 * 4096 / (4096 - U16_AT(&iq_sub->IQ_OBC, 2));
		U16_AT(&iq_sub->IQ_OBC, 12) = 1024 * 4096 / (4096 - U16_AT(&iq_sub->IQ_OBC, 4));
		U16_AT(&iq_sub->IQ_OBC, 14) = 1024 * 4096 / (4096 - U16_AT(&iq_sub->IQ_OBC, 6));
		U16_AT(&iq_sub->IQ_OBC, 16) = 1024 * 4096 / (4096 - U16_AT(&iq_sub->IQ_OBC, 8));
	} else {
		SET_INTER(OBC);
	}
	SET_HAL(isp, OBC);
	SET_SHOW(isoind);
	return 0;
}

int IQ_Set_GAMA_C2A_ISP_CFG(iq_handle_t *handle, IQ_GAMA_C2A_ISP_CFG gama, u8 isoind, u8 blkind, u8 mode)
{
	INTERPA_GAMA_C2A_ISP_t PAinter;
	u8 parashow;

	SET_PARSE(GAMA_C2A_ISP, BLK_GAMA_C2A_ISP);
	SET_INTER(GAMA_C2A_ISP);
	SET_HAL(isp, GAMA_C2A_ISP);
	MLOAD(LN_GMA12TO10_R, GAMA_C2A_ISP, 2);
	MLOAD(LN_GMA12TO10_G, GAMA_C2A_ISP, 514);
	MLOAD(LN_GMA12TO10_B, GAMA_C2A_ISP, 1026);
	SET_SHOW(isoind);
	return 0;
}

int IQ_Set_LSC_CFG(iq_handle_t *handle, IQ_LSC_CFG lsc, u8 isoind, u8 blkind, u8 cctind, u8 mode)
{
	INTERPA_LSC_t PAinter;
	u8 parashow;

	SET_PARSE(LSC, BLK_LSC);
	memset(&PAinter, 0, sizeof(PAinter));
	IQ_INTERPA_GET_LSC(handle, &PAinter, isoind, cctind, blkind, mode);
	IQ_DOINTER_LSC(PAinter, INTER_SWITCH(handle, LSC), &handle->iq_sub.IQ_LSC, handle->uinter);
	SET_HAL(isp, LSC);
	SET_SHOW(isoind);
	return 0;
}

int IQ_Set_ALSC_CFG(iq_handle_t *handle, IQ_ALSC_CFG alsc, u8 isoind, u8 blkind, u8 cctind, u8 mode)
{
	INTERPA_ALSC_t PAinter;
	u8 parashow;

	SET_PARSE(ALSC, BLK_ALSC);
	memset(&PAinter, 0, sizeof(PAinter));
	IQ_INTERPA_GET_ALSC(handle, &PAinter, isoind, blkind, cctind, mode);
	IQ_DOINTER_ALSC(PAinter, INTER_SWITCH(handle, ALSC), &handle->iq_sub.IQ_ALSC, handle->uinter);
	memcpy(&handle->iq_sub.IQ_ALSC, &handle->iq.IQ_ALSC[cctind], sizeof(IQ_ALSC_CFG));
	SET_HAL(isp, ALSC);
	MLOAD(ALSC_R_TBL, ALSC, 22);
	MLOAD(ALSC_G_TBL, ALSC, 8440);
	MLOAD(ALSC_B_TBL, ALSC, 16858);
	SET_SHOW(isoind);
	return 0;
}

IQ_SET(isp, BDNR)
IQ_SET(isp, SpikeNR)
IQ_SET(isp, BSNR)
IQ_SET(isp, NM)
IQ_SET(isp, DM)
IQ_SET(isp, PostDN)
IQ_SET(isp, FalseColor)

int IQ_Set_GAMA_A2A_ISP_CFG(iq_handle_t *handle, IQ_GAMA_A2A_ISP_CFG cfg, u8 isoind, u8 blkind, u8 mode)
{
	u8 parashow;

	SET_PARSE(GAMA_A2A_ISP, BLK_GAMA_A2A_ISP);
	memcpy(&handle->iq_sub.IQ_GAMA_A2A_ISP, &handle->iq.IQ_GAMA_A2A_ISP, sizeof(IQ_GAMA_A2A_ISP_CFG));
	SET_HAL(isp, GAMA_A2A_ISP);
	MLOAD(LN_GMA10TO10_R, GAMA_A2A_ISP, 2);
	MLOAD(LN_GMA10TO10_G, GAMA_A2A_ISP, 514);
	MLOAD(LN_GMA10TO10_B, GAMA_A2A_ISP, 1026);
	SET_SHOW(isoind);
	return 0;
}

IQ_SET(scl, MCNR)

int IQ_Set_NLM_CFG(iq_handle_t *handle, IQ_NLM_CFG cfg, u8 isoind, u8 blkind, u8 mode)
{
	INTERPA_NLM_t PAinter;
	u16 u16GainGLut[4209];
	u8 parashow;

	SET_PARSE(NLM, BLK_NLM);
	SET_INTER(NLM);
	memcpy(u16GainGLut, &handle->iq_sub.IQ_ALSC.data[8440], sizeof(u16GainGLut));
	PAR_MAPHAL_NLM(&handle->iq_sub.IQ_NLM, &handle->iq_hal.nlm_hal, FALSE, u16GainGLut);
	SET_SHOW(isoind);
	SET_FRAME(nlm_hal.vip_nlm);
	handle->scl->pHal_IQ_NLM_Cfg(handle->scl, handle->iq_hal.nlm_hal);
	return 0;
}

IQ_SET(scl, XNR)

int IQ_Set_LDC_CFG(iq_handle_t *handle, IQ_LDC_CFG cfg, u8 isoind, u8 blkind, u8 mode)
{
	u8 parashow;

	SET_PARSE(LDC, BLK_LDC);
	memcpy(&handle->iq_sub.IQ_LDC, &handle->iq.IQ_LDC, sizeof(IQ_LDC_CFG));
	SET_SHOW(isoind);
	return 0;
}

/* Copies the matrix with the saturation of the matrix block, 256 is 100 %. */
#define IQ_SET_CCM(name) \
int IQ_Set_##name##_CFG(iq_handle_t *handle, IQ_CCM_CFG cfg, u8 isoind, u8 blkind, u8 cctind, u8 mode) \
{ \
	MSTAR_IQ_SUB *iq_sub = &handle->iq_sub; \
	INTERPA_CCM_t PAinter; \
	u16 sat_tmp[3] = { 256, 256, 256 }; \
	u8 parashow; \
	int i; \
\
	SET_PARSE(CCM, BLK_CCM); \
	memset(&PAinter, 0, sizeof(PAinter)); \
	IQ_INTERPA_GET_##name(handle, &PAinter, isoind, blkind, cctind, mode); \
	IQ_DOINTER_CCM(PAinter, INTER_SWITCH(handle, CCM), &iq_sub->IQ_CCM, handle->uinter); \
	for (i = 0; i < 3; i++) \
		sat_tmp[i] = sat_tmp[i] * U16_AT(&iq_sub->IQ_CCM, 20) >> 8; \
	IQ_CCMSaturctionCalc(&iq_sub->IQ_CCM, sat_tmp, FALSE); \
	SET_HAL(scl, CCM); \
	SET_SHOW(isoind); \
	return 0; \
}

IQ_SET_CCM(CCM)
IQ_SET_CCM(CCM2)

#define IQ_SET_HSV(name) \
int IQ_Set_##name##_CFG(iq_handle_t *handle, IQ_HSV_CFG cfg, u8 isoind, u8 blkind, u8 cctind, u8 mode) \
{ \
	INTERPA_HSV_t PAinter; \
	u8 parashow; \
\
	SET_PARSE(HSV, BLK_HSV); \
	memset(&PAinter, 0, sizeof(PAinter)); \
	IQ_INTERPA_GET_##name(handle, &PAinter, isoind, blkind, cctind, mode); \
	IQ_DOINTER_HSV(PAinter, INTER_SWITCH(handle, HSV), &handle->iq_sub.IQ_HSV, handle->uinter); \
	SET_HAL(scl, HSV); \
	SET_SHOW(isoind); \
	return 0; \
}

IQ_SET_HSV(HSV)
IQ_SET_HSV(HSV2)
IQ_SET(scl, GAMA_C2A_SC)
IQ_SET_COPY(scl, GAMA_A2C_SC)
IQ_SET_COPY(scl, R2Y)
IQ_SET_MAP(TwoDPK, dpk_hal, vip_dpk)
IQ_SET_MAP(LCE, lce_hal, vip_lce)

int IQ_Set_DLC_CFG(iq_handle_t *handle, IQ_DLC_CFG cfg, u8 isoind, u8 blkind, u8 mode)
{
	MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
	u8 parashow;
	int i;

	SET_PARSE(DLC, BLK_DLC);
	memcpy(&iq_sub->IQ_DLC, &handle->iq.IQ_DLC, sizeof(IQ_DLC_CFG));
	iq_sub->IQ_DLC.data[0] = handle->feature_iq.wdr.WDR_enable;
	for (i = 1; i < 65; i++)
		S16_AT(&iq_sub->IQ_DLC, 138 + i * 2) = handle->wdr_para.WDR_Para[i];
	PAR_MAPHAL_DLC(&iq_sub->IQ_DLC, &handle->iq_hal.dlc_hal);
	SET_FRAME(dlc_hal.vip_hist_cfg);
	SET_FRAME(dlc_hal.vip_dlc_cfg);
	handle->scl->pHal_IQ_DLC_Cfg(handle->scl, handle->iq_hal.dlc_hal);
	SET_SHOW(isoind);
	return 0;
}

int IQ_Set_HIST_CFG(iq_handle_t *handle, IQ_DLC_CFG dlc, u8 isoind, u8 blkind, u8 mode)
{
	MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
	u8 parashow;

	SET_PARSE(DLC, BLK_DLC);
	memcpy(&iq_sub->IQ_DLC, &dlc, sizeof(IQ_DLC_CFG));
	memcpy(&handle->iq.IQ_DLC, &iq_sub->IQ_DLC, sizeof(IQ_DLC_CFG));
	PAR_MAPHAL_DLC(&iq_sub->IQ_DLC, &handle->iq_hal.dlc_hal);
	SET_FRAME(dlc_hal.vip_hist_cfg);
	SET_FRAME(dlc_hal.vip_dlc_cfg);
	handle->scl->pHal_IQ_HIST_Cfg(handle->scl, handle->iq_hal.dlc_hal);
	return 0;
}

IQ_SET_MAP(UVC, uvc_hal, vip_uvc)

int IQ_Set_IHC_CFG(iq_handle_t *handle, IQ_IHC_CFG cfg, IQ_IHCICC_CFG cfg1, u8 isoind, u8 blkind, u8 mode)
{
	MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
	INTERPA_IHC_t PAinter;
	u8 parashow;

	SET_PARSE(IHC, BLK_IHC);
	memset(&PAinter, 0, sizeof(PAinter));
	IQ_INTERPA_GET_IHC(handle, &PAinter, isoind, blkind, mode);
	IQ_DOINTER_IHC(PAinter, INTER_SWITCH(handle, IHC), &iq_sub->IQ_IHC, &iq_sub->IQ_IHCICC, handle->uinter);
	PAR_MAPHAL_IHC(&iq_sub->IQ_IHC, &iq_sub->IQ_IHCICC, &handle->iq_hal.ihc_hal);
	SET_FRAME(ihc_hal.vip_ihc);
	SET_FRAME(ihc_hal.vip_ihcicc);
	handle->scl->pHal_IQ_IHC_Cfg(handle->scl, handle->iq_hal.ihc_hal);
	SET_SHOW(isoind);
	return 0;
}

int IQ_Set_ICC_CFG(iq_handle_t *handle, IQ_ICC_CFG cfg, u8 isoind, u8 blkind, u8 mode, u8 forceICC)
{
	INTERPA_ICC_t PAinter;
	u8 parashow;

	SET_PARSE(ICC, BLK_ICC);
	SET_INTER(ICC);
	PAR_MAPHAL_ICC(&handle->iq_sub.IQ_ICC, &handle->iq_hal.icc_hal, forceICC);
	SET_FRAME(icc_hal.vip_icc);
	handle->scl->pHal_IQ_ICC_Cfg(handle->scl, handle->iq_hal.icc_hal);
	SET_SHOW(isoind);
	return 0;
}

IQ_SET_MAP(IBC, ibc_hal, vip_ibc)
IQ_SET_MAP(FCC, fcc_hal, vip_fcc)
IQ_SET_MAP(ACK, ack_hal, vip_ack)
IQ_SET(scl, YEE)
IQ_SET(scl, ACLUT)
IQ_SET_COPY(scl, WDR_GBL)

int IQ_Set_WDR_LOC_CFG(iq_handle_t *handle, IQ_WDR_LOC_CFG cfg, u8 isoind, u8 blkind, u8 mode)
{
	MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
	INTERPA_WDR_LOC_t PAinter;
	ISP_AE_AVGS *pAEStatis = NULL;
	u8 parashow;

	SET_PARSE(WDR_LOC, BLK_WDR_LOC);
	SET_INTER(WDR_LOC);
	handle->isp->pHal_AE_GetStatsAddr(handle->isp, &pAEStatis);
	if (pAEStatis && iq_sub->IQ_WDR_LOC.data[42])
		GenWDRLocalTargetAndGainTbl(pAEStatis, &iq_sub->IQ_GAMA_C2A_SC, &iq_sub->IQ_DLC, &iq_sub->IQ_WDR_LOC);
	U16_AT(&iq_sub->IQ_WDR_LOC, 44) = handle->isp->isp_drv->ImgRect.width / 16;
	U16_AT(&iq_sub->IQ_WDR_LOC, 46) = handle->isp->isp_drv->ImgRect.height / 16;
	SET_HAL(scl, WDR_LOC);
	SET_SHOW(isoind);
	if (property_get_int("iq.debug.LocalWDR_TblShow", 0))
		PrintWDR_table_log(handle);
	return 0;
}

IQ_SET(scl, ADJUV)
IQ_SET(scl, MXNR)
IQ_SET(scl, YUVGAMA)
IQ_SET(scl, YCUVM10)

int IQ_Set_COLORTRANS_CFG(iq_handle_t *handle, IQ_COLORTRANS_CFG cfg, u8 isoind, u8 blkind, u8 mode)
{
	INTERPA_COLORTRANS_t PAinter;
	u8 parashow;

	SET_PARSE(COLORTRANS, BLK_COLORTRANS);
	SET_INTER(COLORTRANS);
	SET_HAL(scl, COLORTRANS);
	SET_SHOW(isoind);
	return 0;
}

#define WRITE_ITEMS(name, block) \
	do { \
		for (j = 0; j < ITEM_NUM(name); j++) \
			set_cfgdata(DBG_IQ_##name##_START + 1 + j, &(block).data[iq_##name##_offset[j]], \
				    sizeof(IQ_##name##_CFG)); \
	} while (0)

#define IQ_GET(name) \
int IQ_Get_##name##_CFG(iq_handle_t *handle, IQ_##name##_CFG *cfg, u8 blkind, u8 mode) \
{ \
	int i, j; \
\
	if (mode == IQ_OP_STOP) \
		return -1; \
	if (mode == IQ_OP_TUN) \
		for (i = 0; i < 16; i++) \
			WRITE_ITEMS(name, handle->iq.IQ_##name[i]); \
	memcpy(cfg, &handle->iq.IQ_##name[blkind], sizeof(IQ_##name##_CFG)); \
	return 0; \
}

#define IQ_GET_SINGLE(name, times) \
int IQ_Get_##name##_CFG(iq_handle_t *handle, IQ_##name##_CFG *cfg, u8 blkind, u8 mode) \
{ \
	int i, j; \
\
	if (mode == IQ_OP_STOP) \
		return -1; \
	if (mode == IQ_OP_TUN) \
		for (i = 0; i < times; i++) \
			WRITE_ITEMS(name, handle->iq.IQ_##name); \
	memcpy(cfg, &handle->iq.IQ_##name, sizeof(IQ_##name##_CFG)); \
	return 0; \
}

IQ_GET(DPC)
IQ_GET(GAMA_C2A_ISP)
IQ_GET(OBC)
IQ_GET(GE)
IQ_GET(ANTICT)
IQ_GET(RGBIR)

int IQ_Get_LSC_CFG(iq_handle_t *handle, IQ_LSC_CFG *cfg, u8 blkind, u8 cctind, u8 mode)
{
	int i, j;

	if (mode == IQ_OP_STOP)
		return -1;
	if (mode == IQ_OP_TUN)
		for (i = 0; i < 16; i++)
			WRITE_ITEMS(LSC, ((IQ_LSC_CFG *)handle->iq.IQ_LSC)[i]);
	memcpy(cfg, (IQ_LSC_CFG *)handle->iq.IQ_LSC + blkind, sizeof(IQ_LSC_CFG));
	return 0;
}

int IQ_Get_ALSC_CFG(iq_handle_t *handle, IQ_ALSC_CFG *cfg, u8 blkind, u8 cctind, u8 mode)
{
	int i, j;

	if (mode == IQ_OP_STOP)
		return -1;
	if (mode == IQ_OP_TUN)
		for (i = 0; i < 16; i++)
			WRITE_ITEMS(ALSC, ((IQ_ALSC_CFG *)handle->iq.IQ_ALSC)[i]);
	memcpy(cfg, (IQ_ALSC_CFG *)handle->iq.IQ_ALSC + cctind, sizeof(IQ_ALSC_CFG));
	return 0;
}

IQ_GET(BDNR)
IQ_GET(SpikeNR)
IQ_GET(BSNR)
IQ_GET(NM)
IQ_GET(DM)
IQ_GET(PostDN)
IQ_GET(FalseColor)
IQ_GET_SINGLE(GAMA_A2A_ISP, 16)
IQ_GET(MCNR)
IQ_GET(NLM)
IQ_GET(XNR)
IQ_GET_SINGLE(LDC, 16)
IQ_GET_SINGLE(GAMA_A2C_SC, 16)
IQ_GET(CCM)
IQ_GET(HSV)
IQ_GET(GAMA_C2A_SC)
IQ_GET_SINGLE(R2Y, 1)
IQ_GET(TwoDPK)
IQ_GET_SINGLE(LCE, 1)
IQ_GET_SINGLE(DLC, 1)
IQ_GET(UVC)

int IQ_Get_IHC_CFG(iq_handle_t *handle, IQ_IHC_CFG *cfg, IQ_IHCICC_CFG *cfg1, u8 blkind, u8 mode)
{
	int i, j;

	if (mode == IQ_OP_STOP)
		return -1;
	if (mode == IQ_OP_TUN) {
		for (i = 0; i < 16; i++)
			WRITE_ITEMS(IHC, handle->iq.IQ_IHC[i]);
		for (i = 0; i < 16; i++)
			WRITE_ITEMS(IHCICC, handle->iq.IQ_IHCICC[i]);
	}
	/* The second part goes to cfg as well, not to cfg1. */
	memcpy(cfg, &handle->iq.IQ_IHC[blkind], sizeof(IQ_IHC_CFG));
	memcpy(cfg, &handle->iq.IQ_IHCICC[blkind], sizeof(IQ_IHCICC_CFG));
	return 0;
}

IQ_GET(ICC)
IQ_GET(IBC)
IQ_GET(FCC)
IQ_GET(ACK)
IQ_GET(YEE)
IQ_GET(ACLUT)
IQ_GET_SINGLE(WDR_GBL, 1)
IQ_GET_SINGLE(WDR_LOC, 1)
IQ_GET(ADJUV)
IQ_GET(MXNR)
IQ_GET(YUVGAMA)
IQ_GET(YCUVM10)
IQ_GET_SINGLE(COLORTRANS, 1)
IQ_GET_SINGLE(DECOMP, 1)
IQ_GET(HDR16to12)
IQ_GET(FPN)
IQ_GET(SDC)
