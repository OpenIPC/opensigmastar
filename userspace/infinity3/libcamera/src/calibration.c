#include <ctype.h>
#include <cutils/properties.h>
#include <math.h>
#include <stdlib.h>
#include <unistd.h>
#include "camera_priv.h"
#include "calibration.h"
#include "RawUtils.h"
#include "iq_regset.h"
#include "cus_3a_mid_layer.h"
#include "msiomap.h"
#include "drv_ms_ispcfg.h"

#define ERR(...) __android_log_print(ANDROID_LOG_ERROR, NULL, __VA_ARGS__)

#define RAW_FILE_PATH "/tmp"
#define DUMP_PATH "/system/vendor"

#define SOURCE_RAW 0
#define SOURCE_AE 1

#define WAIT_VEND_MS 1000
#define WAIT_AE_MS 3000
#define AE_STABLE_VD_MAX 32

#define GAIN_1X 0x400
#define LINEARITY_POINT_MAX 256
#define SHUTTER_POINT_MAX 64
#define INTERVAL_TBL_SIZE 16
#define GAIN_REMOVE_MAX 16

#define LSC_GRID_X 61
#define LSC_GRID_Y 69
#define LSC_GRID_NUM (LSC_GRID_X * LSC_GRID_Y)
#define LSC_RATIO_POINTS 9
#define LSC_RATIO_STEPS 64
#define LSC_FULL_W 1920
#define LSC_FULL_H 1080

#define DPC_TBL_MAX 256
#define SDC_TBL_MAX 256
#define SDC_CHANNEL_MAX 64
#define SDC_DATA_MAX 0x400
#define SDC_FLAG_CLUSTER 0x1
#define SDC_FLAG_DUMP_RESULT 0x100
#define SDC_FLAG_TIME 0x200
#define SDC_FLAG_DUMP_RAW 0x400
#define SDC_FLAG_MESSAGE 0x10000
#define SDC_FLAG_HISTOGRAM 0x20000

#define LSC_TBL_BYTES (LSC_GRID_NUM * sizeof(u16))
#define ALSC_CCT_NUM 3
#define ALSC_CCT_OFFSET 0x14
#define ALSC_R_OFFSET 0x16
#define ALSC_G_OFFSET (ALSC_R_OFFSET + LSC_TBL_BYTES)
#define ALSC_B_OFFSET (ALSC_G_OFFSET + LSC_TBL_BYTES)
#define FPN_TBL_OFFSET 0x16
#define IQ_ISO_NUM 16
#define FPN_COL_MAX 2816

#define ABS(a) ((a) < 0 ? -(a) : (a))
#define MIN2(a, b) ((a) < (b) ? (a) : (b))
#define MAX2(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : (v) > (hi) ? (hi) : (v))

static calibration_handle_t *calib_singleton;
static u32 g_CaliFlag;
static CalibMemIfo g_CalibMemInfo[2];
static u32 g_CalibFrameCounts;

void FreeImageBuffer(void)
{
	MsFreePhyVirBuffer((DMA_MEM_INFO *)g_CalibMemInfo);
}

u32 InitImageBuffer(void)
{
	u32 width = calib_singleton->pSupportRes->width;
	u32 height = calib_singleton->pSupportRes->height;
	u32 rc;

	printf("[%s] width x height = image size --> %04d x %04d = %07d\n", __FUNCTION__, width, height, width * height);
	g_CalibMemInfo[0].meminfo.length = width * height * 2;
	strcpy(g_CalibMemInfo[0].meminfo.name, "Calibration");
	rc = MsInitPhyVirBuffer((DMA_MEM_INFO *)g_CalibMemInfo);
	printf("g_CalibMemInfo[1].pPhyAddr(yuv)        : 0x%08x\n", g_CalibMemInfo[1].pPhyAddr);
	return rc;
}

void FreeLSCBuffer(calibration_handle_t *handle)
{
	int i;

	for (i = 0; i < 3; i++) {
		if (handle->pRGBData[i] != NULL)
			IspSysFree(handle->pRGBData[i]);
		if (handle->pRGBData_Grid[i] != NULL)
			IspSysFree(handle->pRGBData_Grid[i]);
		handle->pRGBData[i] = NULL;
		handle->pRGBData_Grid[i] = NULL;
	}
	if (handle->lsc_data.pRgain != NULL)
		IspSysFree(handle->lsc_data.pRgain);
	if (handle->lsc_data.pGgain != NULL)
		IspSysFree(handle->lsc_data.pGgain);
	if (handle->lsc_data.pBgain != NULL)
		IspSysFree(handle->lsc_data.pBgain);
	handle->lsc_data.pRgain = NULL;
	handle->lsc_data.pGgain = NULL;
	handle->lsc_data.pBgain = NULL;
}

void InitLSCBuffer(calibration_handle_t *handle)
{
	u32 width = calib_singleton->pSupportRes->width;
	u32 height = calib_singleton->pSupportRes->height;

	ISP_VERBOSE("[%s] width x height = image size --> %04d x %04d = %07d\n", __FUNCTION__, width, height,
		    width * height);
	FreeLSCBuffer(handle);
	handle->pRGBData[0] = IspSysCalloc(width * height, sizeof(u16));
	handle->pRGBData[1] = IspSysCalloc(width * height, sizeof(u16));
	handle->pRGBData[2] = IspSysCalloc(width * height, sizeof(u16));
	handle->pRGBData_Grid[0] = IspSysCalloc(handle->lsc_data.grid_x * handle->lsc_data.grid_y, sizeof(u16));
	handle->pRGBData_Grid[1] = IspSysCalloc(handle->lsc_data.grid_x * handle->lsc_data.grid_y, sizeof(u16));
	handle->pRGBData_Grid[2] = IspSysCalloc(handle->lsc_data.grid_x * handle->lsc_data.grid_y, sizeof(u16));
	handle->lsc_data.pRgain = IspSysCalloc(handle->lsc_data.grid_x * handle->lsc_data.grid_y, sizeof(u16));
	handle->lsc_data.pGgain = IspSysCalloc(handle->lsc_data.grid_x * handle->lsc_data.grid_y, sizeof(u16));
	handle->lsc_data.pBgain = IspSysCalloc(handle->lsc_data.grid_x * handle->lsc_data.grid_y, sizeof(u16));
}

void FreeStatistBuffer(calibration_handle_t *handle)
{
	if (handle->pStatistics != NULL)
		IspSysFree(handle->pStatistics);
	handle->pStatistics = NULL;
}

void InitStatistBuffer(calibration_handle_t *handle)
{
	FreeStatistBuffer(handle);
	handle->pStatistics = IspSysCalloc(handle->grid_x * handle->grid_y, sizeof(u32));
}

void FreeCalibrationBuffer(calibration_handle_t *handle)
{
	FreeImageBuffer();
	ISP_VERBOSE("[%s] 1\n", __FUNCTION__);
	FreeStatistBuffer(handle);
	ISP_VERBOSE("[%s] 2\n", __FUNCTION__);
	FreeLSCBuffer(handle);
	ISP_VERBOSE("[%s] 3\n", __FUNCTION__);
	IspSysFree(handle->pAwbLightRG);
	handle->pAwbLightRG = NULL;
	IspSysFree(handle->pAwbLightBG);
	handle->pAwbLightBG = NULL;
	IspSysFree(handle->pAwbRGainRatio);
	handle->pAwbRGainRatio = NULL;
	IspSysFree(handle->pAwbBGainRatio);
	handle->pAwbBGainRatio = NULL;
}

void q_sort(int *numbers, int left, int right)
{
	int pivot = numbers[left];
	int l_hold = left;
	int r_hold = right;

	while (left < right) {
		while (numbers[right] >= pivot && left < right)
			right--;
		if (left != right) {
			numbers[left] = numbers[right];
			left++;
		}
		while (numbers[left] <= pivot && left < right)
			left++;
		if (left != right) {
			numbers[right] = numbers[left];
			right--;
		}
	}
	numbers[left] = pivot;
	pivot = left;
	left = l_hold;
	right = r_hold;
	if (left < pivot)
		q_sort(numbers, left, pivot - 1);
	if (right > pivot)
		q_sort(numbers, pivot + 1, right);
}

void quickSort(int *numbers, int array_size)
{
	q_sort(numbers, 0, array_size - 1);
}

static int compareDpcCoordinate(const void *p1, const void *p2)
{
	const ISP_CALI_INFO *c = p1;
	const ISP_CALI_INFO *d = p2;

	if (c->y == d->y)
		return c->x - d->x;
	return c->y - d->y;
}

static int compareDpcCluster(const void *a, const void *b)
{
	const CALIB_SDC_INFO *c = a;
	const CALIB_SDC_INFO *d = b;

	if (c->bClusterFlag < d->bClusterFlag)
		return -1;
	if (c->bClusterFlag == d->bClusterFlag)
		return 0;
	return 1;
}

static int compareDpcWeightV1(const void *a, const void *b)
{
	const CALIB_SDC_INFO *c = a;
	const CALIB_SDC_INFO *d = b;

	if (c->bClusterFlag != d->bClusterFlag)
		return 0;
	if (c->iWeightStatistics > d->iWeightStatistics)
		return 1;
	if (c->iWeightStatistics < d->iWeightStatistics)
		return -1;
	return 0;
}

static int compareDpcWeightV2(const void *a, const void *b)
{
	const CALIB_SDC_INFO *c = a;
	const CALIB_SDC_INFO *d = b;

	if (c->iWeightStatistics > d->iWeightStatistics)
		return 1;
	if (c->iWeightStatistics < d->iWeightStatistics)
		return -1;
	return 0;
}

/* 0..3: R, GR, GB, B */
u8 GetRawCFAColor(const u8 colorType, const u16 x, const u16 y)
{
	switch (colorType) {
	case BAYER_RG:
		if (y & 1)
			return x & 1 ? 3 : 2;
		return x & 1 ? 1 : 0;
	case BAYER_GR:
		if (y & 1)
			return x & 1 ? 2 : 3;
		return x & 1 ? 0 : 1;
	case BAYER_BG:
		if (y & 1)
			return x & 1 ? 0 : 1;
		return x & 1 ? 2 : 3;
	case BAYER_GB:
	default:
		if (y & 1)
			return x & 1 ? 1 : 0;
		return x & 1 ? 3 : 2;
	}
}

s32 CheckCurWindowCluster(const u16 *inWindowValue, const u8 inWindowSize, const u16 inWindowAverage,
				 bool *bCluster)
{
	u8 medianValue = inWindowSize >> 1;
	u8 counts = 0;
	u8 i;

	if (inWindowValue[medianValue] > inWindowAverage) {
		for (i = 0; i < inWindowSize; i++) {
			if (i == medianValue)
				continue;
			if (inWindowValue[i] > inWindowAverage)
				counts++;
			if (counts >= medianValue) {
				*bCluster = TRUE;
				return 0;
			}
		}
	} else {
		*bCluster = FALSE;
	}
	return 0;
}

s32 FindCurWindowAverageValue(const u16 *inWindowValue, const u8 inWindowSize, u16 *outAverage)
{
	int i;

	*outAverage = 0;
	for (i = 0; i < inWindowSize; i++)
		*outAverage += inWindowValue[i];
	*outAverage = (float)*outAverage / (float)inWindowSize + 0.5f;
	return 0;
}

/* The pixel and its eight neighbours of the same colour, two pixels away. */
s32 FindCurWindow3x3(void *inFrame, const u16 CurV, const u16 CurH, const u16 Width, const u16 Height,
			    u16 *CurWindowValue)
{
	u16 *raw_addr = inFrame;
	u16 MaxWidth = Width - 1;
	u16 MaxHeight = Height - 1;
	u16 Up2V, Dn2V, Lf2H, Rt2H;

	if (CurV == 0 || CurV == Height - 1) {
		Up2V = CurV - 1 <= 0 ? CurV + 2 : CurV - 2;
		Dn2V = CurV + 1 < MaxHeight ? CurV + 2 : CurV - 2;
	} else if (CurV == 1 || CurV == Height - 2) {
		Up2V = CurV - 1 <= 0 ? CurV : CurV - 2;
		Dn2V = CurV + 1 < MaxHeight ? CurV + 2 : CurV;
	} else {
		Up2V = CurV - 2;
		Dn2V = CurV + 2;
	}
	if (CurH == 0 || CurH == Width - 1) {
		Lf2H = CurH - 1 <= 0 ? CurH + 2 : CurH - 2;
		Rt2H = CurH + 1 < MaxWidth ? CurH + 2 : CurH - 2;
	} else if (CurH == 1 || CurH == Width - 2) {
		Lf2H = CurH - 1 <= 0 ? CurH : CurH - 2;
		Rt2H = CurH + 1 < MaxWidth ? CurH + 2 : CurH;
	} else {
		Lf2H = CurH - 2;
		Rt2H = CurH + 2;
	}
	CurWindowValue[0] = raw_addr[Up2V * Width + Lf2H];
	CurWindowValue[1] = raw_addr[Up2V * Width + CurH];
	CurWindowValue[2] = raw_addr[Up2V * Width + Rt2H];
	CurWindowValue[3] = raw_addr[CurV * Width + Lf2H];
	CurWindowValue[4] = raw_addr[CurV * Width + CurH];
	CurWindowValue[5] = raw_addr[CurV * Width + Rt2H];
	CurWindowValue[6] = raw_addr[Dn2V * Width + Lf2H];
	CurWindowValue[7] = raw_addr[Dn2V * Width + CurH];
	CurWindowValue[8] = raw_addr[Dn2V * Width + Rt2H];
	return 0;
}

s32 FindClusterPosition(void *inFrame, void **inData, void *inAdaptiveThrd, const u8 inFrameIndex,
			       const u8 inCaliType, const u8 inBayerId, const u16 inWidth, const u16 inHeight,
			       const u16 inDataMax, const bool bClusterSort)
{
	u16 *raw_addr = inFrame;
	u16 *threshold = inAdaptiveThrd;
	CALIB_SDC_ATTRIBUTE **data = (CALIB_SDC_ATTRIBUTE **)inData;
	CALIB_SDC_ATTRIBUTE *attr;
	CALIB_SDC_INFO *info;
	bool bDefect = FALSE;
	u16 avg = 0;
	u16 pix3x3[9];
	u16 rawvalue;
	u16 x, y;
	u8 color;

	for (y = 0; y < inHeight; y++) {
		for (x = 0; x < inWidth; x++) {
			color = GetRawCFAColor(inBayerId, x, y);
			rawvalue = raw_addr[y * inWidth + x];
			if (inCaliType == eSDC_CALI_WHITE)
				bDefect = rawvalue > threshold[color] ? TRUE : FALSE;
			else if (inCaliType == eSDC_CALI_BLACK)
				bDefect = rawvalue < inDataMax - 1 - threshold[color] ? TRUE : FALSE;
			if (!bDefect)
				continue;
			attr = &data[inFrameIndex][color];
			info = &attr->pSdcData[attr->u4SdcIndex];
			info->bClusterFlag = FALSE;
			info->idx_x = x < inWidth ? x : inWidth - 1;
			info->idx_y = y < inHeight ? y : inHeight - 1;
			info->index = attr->u4SdcIndex;
			info->iWeightStatistics = rawvalue;
			if (bClusterSort) {
				FindCurWindow3x3(inFrame, y, x, inWidth, inHeight, pix3x3);
				FindCurWindowAverageValue(pix3x3, 9, &avg);
				CheckCurWindowCluster(pix3x3, 9, avg, &attr->pSdcData[attr->u4SdcIndex].bClusterFlag);
				if (attr->pSdcData[attr->u4SdcIndex].bClusterFlag)
					attr->u4ClusterSortCounts++;
			}
			attr->u4SdcIndex++;
		}
	}
	return 0;
}

static const char *cfa_name(u8 color)
{
	return color == 0 ? "R" : color == 1 ? "GR" : color == 2 ? "GB" : "B";
}

s32 GetRawHistogramStatistics(void *inFrame, void **outHistogram, const u8 inBayerId, const u16 inWidth,
				     const u16 inHeight, const u16 inDataMax, const bool inDbgDispHistStatistics)
{
	u16 *raw_addr = inFrame;
	u32 **histogram = (u32 **)outHistogram;
	u32 amount;
	u16 x, y, i;
	u8 cfaIndex;

	for (y = 0; y < inHeight; y++)
		for (x = 0; x < inWidth; x++)
			histogram[GetRawCFAColor(inBayerId, x, y)][raw_addr[y * inWidth + x]]++;

	if (!inDbgDispHistStatistics)
		return 0;
	for (cfaIndex = 0; cfaIndex < 4; cfaIndex++) {
		amount = 0;
		for (i = 0; i < inDataMax; i++) {
			if (histogram[cfaIndex][i] == 0)
				continue;
			amount += histogram[cfaIndex][i];
			ISP_VERBOSE("[%s] Raw image statistics : Histogram[%-2s][%04d] = %06d\n", __FUNCTION__,
				    cfa_name(cfaIndex), i, histogram[cfaIndex][i]);
		}
		ISP_VERBOSE("[%s] Raw image statistics : Histogram[%-2s] amount = %06d\n", __FUNCTION__,
			    cfa_name(cfaIndex), amount);
	}
	return 0;
}

s32 GetRawAdaptiveThreshold(void **inHistogram, void *outThreshold, const u16 inDataMax,
				   const u32 inHistStatisticsMax, const u8 inCaliType, const bool inDbgDispMssage)
{
	u32 **histogram = (u32 **)inHistogram;
	u16 *threshold = outThreshold;
	u32 hist_statistics;
	u16 j;
	u8 i;

	for (i = 0; i < 4; i++) {
		hist_statistics = 0;
		if (inCaliType == eSDC_CALI_WHITE) {
			for (j = inDataMax - 1;; j--) {
				hist_statistics += histogram[i][j];
				if (hist_statistics >= inHistStatisticsMax) {
					threshold[i] = j;
					break;
				}
			}
		} else if (inCaliType == eSDC_CALI_BLACK) {
			for (j = 0; j < inDataMax; j++) {
				hist_statistics += histogram[i][j];
				if (hist_statistics >= inHistStatisticsMax) {
					threshold[i] = j;
					break;
				}
			}
		}
		if (inDbgDispMssage)
			ISP_VERBOSE("[%s] Adaptive threshold value [%-2s] = %04d, hist_statistics_count = %04d, "
				    "hist_statistics_count_threshold = %04d\n",
				    __FUNCTION__, cfa_name(i), threshold[i], hist_statistics, inHistStatisticsMax);
		if (inCaliType == eSDC_CALI_BLACK)
			threshold[i] = inDataMax - 1 - threshold[i];
	}
	return 0;
}

s32 GetRawCalibrationAmounts(void *inFrame, void **inData, void *inAdaptiveThrd, const u8 inFrameIndex,
				    const u8 inCaliType, const u8 inBayerId, const u16 inWidth, const u16 inHeight,
				    const u16 inDataMax)
{
	u16 *raw_addr = inFrame;
	u16 *threshold = inAdaptiveThrd;
	CALIB_SDC_ATTRIBUTE **data = (CALIB_SDC_ATTRIBUTE **)inData;
	u16 rawvalue;
	u16 x, y;
	u8 color, i;

	for (y = 0; y < inHeight; y++) {
		for (x = 0; x < inWidth; x++) {
			color = GetRawCFAColor(inBayerId, x, y);
			rawvalue = raw_addr[y * inWidth + x];
			if (rawvalue >= inDataMax)
				rawvalue = inDataMax - 1;
			if (inCaliType == eSDC_CALI_BLACK) {
				if (rawvalue < inDataMax - 1 - threshold[color])
					data[inFrameIndex][color].u4SdcIndexMax++;
			} else {
				if (rawvalue > threshold[color])
					data[inFrameIndex][color].u4SdcIndexMax++;
			}
		}
	}
	for (i = 0; i < 4; i++)
		data[inFrameIndex][i].pSdcData = IspSysCalloc(data[inFrameIndex][i].u4SdcIndexMax,
							      sizeof(CALIB_SDC_INFO));
	return 0;
}

static int pCalib_SetSourceType(calibration_handle_t *handle, u8 source)
{
	handle->source_type = source;
	ISP_VERBOSE("[%s] set calibration source %d\n", __FUNCTION__, source);
	return 0;
}

static int pCalib_SetAmbientLv(calibration_handle_t *handle, u16 lv)
{
	handle->light_lv = lv;
	return 0;
}

static void wait_vend(calibration_handle_t *handle, int num)
{
	while (num--)
		handle->isp->pHal_WaitVEndSR(handle->isp, WAIT_VEND_MS);
}

static void wait_ae(calibration_handle_t *handle, int num)
{
	while (num--)
		handle->isp->pHal_WaitAE(handle->isp, WAIT_AE_MS);
}

static int pCalib_WaitAeStable(calibration_handle_t *handle)
{
	u32 cnt;

	for (cnt = 0; cnt < AE_STABLE_VD_MAX; cnt++) {
		wait_vend(handle, 1);
		if (handle->ae->pAE_isStable(handle->ae)) {
			ISP_VERBOSE("[%s] Wait AE stable %d VD\n", __FUNCTION__, cnt);
			return 0;
		}
	}
	ISP_VERBOSE("[%s] Wait AE time out\n", __FUNCTION__);
	return -1;
}

/* SigmaStar's library reads the state of every block here and changes none. */
static int pCalib_SetIQMode(calibration_handle_t *handle, u8 mode)
{
	u32 i;

	for (i = 0; i < IQ_END; i++)
		handle->isp->pHal_GetIQEnable(handle->isp, i);
	return 0;
}

static void ae_calibration_mode(calibration_handle_t *handle, AE_WIN_WGT type)
{
	handle->ae->pAE_SetOpMode(handle->ae, AE_OP_CALI);
	handle->ae->pAE_SetAEWinWgtType(handle->ae, type);
}

static void ae_restore(calibration_handle_t *handle)
{
	if (handle->source_type == SOURCE_AE) {
		handle->ae->pAE_SetOpMode(handle->ae, AE_OP_NORMAL);
		handle->ae->pAE_SetAEWinWgtType(handle->ae, AE_AVERAGE);
	} else {
		handle->ae->pAE_Resume(handle->ae);
	}
}

void pCalib_SaveSensorRaw(camsensor_handle_t *sensor_handle, bool bFixBits, u32 u4Bits)
{
	isp_hal_handle_t *handle = sensor_handle->isp;
	ISP_CROP_RANGE crop_range;
	SEN_DATATYPE sensor;
	int shift_bit = 0;

	memset(&crop_range, 0, sizeof(crop_range));
	crop_range.x = sensor_handle->raw_crop_start_x;
	crop_range.y = sensor_handle->raw_crop_start_y;
	crop_range.width = calib_singleton->pSupportRes->width;
	crop_range.height = calib_singleton->pSupportRes->height;
	handle->pHal_GetSenDataType(handle, &sensor);
	if (sensor == SEN_DATATYPE_BAYER)
		handle->pHal_RawSavePath(handle, ISP_COLOR_SPACE_BAYER, ISP_DATAPRECISION_16, ISP_DATAPRECISION_16,
					 crop_range, crop_range, g_CalibMemInfo[0].pPhyAddr,
					 sensor_handle->cus_sensor_handle->data_prec);
	else
		handle->pHal_RawSavePath(handle, ISP_COLOR_SPACE_YUV, ISP_DATAPRECISION_8, ISP_DATAPRECISION_8,
					 crop_range, crop_range, g_CalibMemInfo[0].pPhyAddr,
					 sensor_handle->cus_sensor_handle->data_prec);
	handle->pHal_WDMAEnable(handle, FALSE);
	handle->pHal_SenDataPrecision(handle, sensor_handle->cus_sensor_handle->data_prec);
	handle->pHal_WaitVEndSR(handle, 3000);
	if (bFixBits) {
		if (sensor_handle->cus_sensor_handle->data_prec == CUS_DATAPRECISION_10 ||
		    sensor_handle->cus_sensor_handle->data_prec == CUS_DATAPRECISION_12)
			shift_bit = 16 - u4Bits;
	} else {
		if (sensor_handle->cus_sensor_handle->data_prec == CUS_DATAPRECISION_10)
			shift_bit = 6;
		else if (sensor_handle->cus_sensor_handle->data_prec == CUS_DATAPRECISION_12)
			shift_bit = 4;
	}
	RawAlignToLSBorMSB(TRUE, shift_bit, g_CalibMemInfo[0].meminfo.length / 2 * 2,
			   (unsigned short *)g_CalibMemInfo[0].pVirAddr);
	g_CalibFrameCounts++;
}

void pCalib_SaveISPRaw(camsensor_handle_t *camsensor_handle)
{
	isp_hal_handle_t *handle = camsensor_handle->isp;
	int x_start = camsensor_handle->raw_crop_start_x;
	int y_start = camsensor_handle->raw_crop_start_y;
	int width = calib_singleton->pSupportRes->width;
	int height = calib_singleton->pSupportRes->height;
	ISP_INOUT_CONFIG output;
	SEN_DATATYPE sensor;

	memset(&output, 0, sizeof(output));
	handle->pHal_GetSenDataType(handle, &sensor);
	if (sensor == SEN_DATATYPE_BAYER) {
		ISP_DBG("[%s]Bayer Crop %d, %d, %d, %d save to 0x%08x\n", __FUNCTION__, x_start, y_start, width, height,
			g_CalibMemInfo[0].pPhyAddr);
		output.colorspace = ISP_COLOR_SPACE_BAYER;
		output.data_precision = ISP_DATAPRECISION_16;
	} else {
		ISP_DBG("[%s]YUV Crop %d, %d, %d, %d save to 0x%08x\n", __FUNCTION__, x_start, y_start, width, height,
			g_CalibMemInfo[0].pPhyAddr);
		output.colorspace = ISP_COLOR_SPACE_YUV;
		output.data_precision = ISP_DATAPRECISION_8;
	}
	output.crop_range.x = 0;
	output.crop_range.y = 0;
	output.crop_range.width = width - x_start;
	output.crop_range.height = height - y_start;
	output.srcdst = ISP_DATA_DST_WDMA_ISP;
	handle->pHal_Reset(handle);
	handle->pHal_WDMAReset(handle);
	handle->pHal_SetupWMux(handle, output, FALSE, g_CalibMemInfo[0].pPhyAddr);
	ISP_DBG("------------Trigger!!\n");
	if (handle->pHal_WDMASwTrig(handle, TRUE, 3000) == 0)
		ISP_DBG("#########Success!!##########\n");
	else
		ISP_DBG("#########Fail!!##########\n");
	handle->pHal_WDMAEnable(handle, FALSE);
	handle->pHal_SenDataPrecision(handle, camsensor_handle->cus_sensor_handle->data_prec);
}

void pCalib_LoadRaw(void *phandle, char *param)
{
	char filename[128];
	FILE *fd;

	if (param == NULL || *param == '\0') {
		puts("Please specify input filename...");
		return;
	}
	while (*param == ' ' || *param == '\t')
		param++;
	param[strlen(param) - 1] = '\0';
	sprintf(filename, "%s/%s", RAW_FILE_PATH, param);
	printf("Load %s to 0x%08x....\n", filename, g_CalibMemInfo[0].pVirAddr);
	fd = IspSysFOpen(filename, "rb");
	if (fd == NULL) {
		printf("Open %s fail\n", filename);
		return;
	}
	fread((void *)g_CalibMemInfo[0].pVirAddr, 1, 0x2ee000, fd);
	IspSysFClose(fd);
	printf("Load %s success!\n", filename);
}

void pCalib_SaveRaw(void *phandle, char *param, u32 u4Size)
{
	char filename[128];
	FILE *fd;

	sprintf(filename, "%s/%s", RAW_FILE_PATH, param);
	printf("Save g_CalibMemInfo[0] to %s ....\n", filename);
	fd = IspSysFOpen(filename, "wb");
	if (fd == NULL) {
		printf("Open %s fail\n", filename);
		return;
	}
	fwrite((void *)g_CalibMemInfo[0].pVirAddr, 1, u4Size, fd);
	IspSysFClose(fd);
	printf("Save %s success!\n", filename);
}

/* A gain table as a line-continued list, first line 36 values, then 41 each. */
static void save_gain_table(FILE *fd, const char *name, const u16 *table)
{
	int i;

	fprintf(fd, "%s={", name);
	for (i = 0; i < LSC_GRID_NUM; i++) {
		if (i == 36 || (i - 36) % 41 == 0)
			fwrite("\\\r\n", 1, 3, fd);
		fprintf(fd, "%d,", table[i]);
	}
	fwrite("},\\\r\n", 1, 5, fd);
}

static int pCalib_SaveCalibrationData(calibration_handle_t *handle, char *param)
{
	char filename[128];
	FILE *fd;

	sprintf(filename, "%s/%s", RAW_FILE_PATH, param);
	ISP_VERBOSE("Save calibartion data to %s ....\n", filename);
	fd = IspSysFOpen(filename, "wt");
	if (fd == NULL) {
		ISP_VERBOSE("Open %s fail\n", filename);
		return 0;
	}
	save_gain_table(fd, "IQ_ALSC_R_GAIN_TABLE", handle->lsc_data.pRgain);
	save_gain_table(fd, "IQ_ALSC_G_GAIN_TABLE", handle->lsc_data.pGgain);
	save_gain_table(fd, "IQ_ALSC_B_GAIN_TABLE", handle->lsc_data.pBgain);
	ISP_VERBOSE("[%s] save file length %d\n", __FUNCTION__, 0);
	IspSysFClose(fd);
	ISP_VERBOSE("Save %s success!\n", filename);
	return 0;
}

/* Average of the pixels of one colour in a window of the captured raw image. */
static u32 pCalib_GetRawWindowStatistics(calibration_handle_t *handle, u32 startx, u32 starty, u32 width, u32 height)
{
	u16 *raw_addr = (u16 *)g_CalibMemInfo[0].pVirAddr;
	u32 img_w = calib_singleton->pSupportRes->width;
	u64 average = 0;
	u64 pixelnum = 0;
	u32 i, j;

	for (i = 0; i < height; i += 2) {
		for (j = 0; j < width; j += 2) {
			average += raw_addr[(starty + i) * img_w + startx + j];
			pixelnum++;
		}
	}
	return average / pixelnum;
}

static int pCalib_GetRawStatisticRGB(calibration_handle_t *handle, u32 *statisics, CALIB_COLOR color, u16 winx, u16 winy)
{
	/* column and row of a colour in the 2x2 pattern, by Bayer order */
	static const u8 pos_r[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
	static const u8 pos_g[4][2] = {{1, 0}, {0, 0}, {1, 0}, {0, 0}};
	static const u8 pos_b[4][2] = {{1, 1}, {0, 1}, {0, 0}, {1, 0}};
	static const u8 pos_gr[4][2] = {{1, 0}, {0, 0}, {0, 1}, {1, 1}};
	static const u8 pos_gb[4][2] = {{0, 1}, {1, 1}, {1, 0}, {0, 0}};
	const u8 (*pos)[2] = NULL;
	u32 width = calib_singleton->pSupportRes->width / winx & ~1;
	u32 height = calib_singleton->pSupportRes->height / winy & ~1;
	u32 offsetx = 0;
	u32 offsety = 0;
	u32 index = 0;
	u32 x, y;

	switch (color) {
	case CALIB_COLOR_R:
		pos = pos_r;
		break;
	case CALIB_COLOR_G:
		pos = pos_g;
		break;
	case CALIB_COLOR_B:
		pos = pos_b;
		break;
	case CALIB_COLOR_GR:
		pos = pos_gr;
		break;
	case CALIB_COLOR_GB:
		pos = pos_gb;
		break;
	default:
		break;
	}
	if (pos != NULL && handle->sensor->bayer_id <= BAYER_GB) {
		offsetx = pos[handle->sensor->bayer_id][0];
		offsety = pos[handle->sensor->bayer_id][1];
	}
	for (y = 0; y < winy; y++) {
		for (x = 0; x < winx; x++) {
			statisics[index] = pCalib_GetRawWindowStatistics(handle, offsetx + x * width,
									 offsety + y * height, width, height);
			index++;
		}
	}
	return 0;
}

static int pCalib_GetRawStatisticData(calibration_handle_t *handle, u32 *statisics, CALIB_COLOR color, u16 winx,
				      u16 winy)
{
	double *yvalue;
	u32 num = winx * winy;
	u32 i;

	if (color != CALIB_COLOR_Y)
		return pCalib_GetRawStatisticRGB(handle, statisics, color, winx, winy);

	yvalue = IspSysCalloc(num, sizeof(*yvalue));
	if (yvalue == NULL) {
		ISP_VERBOSE("[%s] locate memory fail\n", __FUNCTION__);
		return -1;
	}
	pCalib_GetRawStatisticRGB(handle, statisics, CALIB_COLOR_R, winx, winy);
	for (i = 0; i < num; i++)
		yvalue[i] = statisics[i] * 0.299;
	pCalib_GetRawStatisticRGB(handle, statisics, CALIB_COLOR_G, winx, winy);
	for (i = 0; i < num; i++)
		yvalue[i] += statisics[i] * 0.587;
	pCalib_GetRawStatisticRGB(handle, statisics, CALIB_COLOR_B, winx, winy);
	for (i = 0; i < num; i++) {
		yvalue[i] += statisics[i] * 0.114;
		statisics[i] = yvalue[i];
	}
	IspSysFree(yvalue);
	return 0;
}

static int capture_raw(calibration_handle_t *handle, u32 bits)
{
	ISP_GetISPCrop(handle->isp->isp_drv, &handle->crop_win);
	pCalib_SaveSensorRaw(handle->sensor, TRUE, bits);
	return 0;
}

static int pCalib_SetStatisticSource(calibration_handle_t *handle)
{
	return capture_raw(handle, 10);
}

static int pCalib_SetStatisticSource_OBC(calibration_handle_t *handle)
{
	return capture_raw(handle, 12);
}

static int pCalib_SetStatisticSource_16Bit(calibration_handle_t *handle)
{
	return capture_raw(handle, 16);
}

static int pCalib_GetStatisticTable(calibration_handle_t *handle, CALIB_COLOR color, u32 *statisics)
{
	return pCalib_GetRawStatisticRGB(handle, statisics, color, handle->grid_x, handle->grid_y);
}

static int pCalib_GetStatistic(calibration_handle_t *handle, CALIB_COLOR color)
{
	return pCalib_GetStatisticTable(handle, color, handle->pStatistics);
}

/* Average of the middle of the statistics; true when it is saturated. */
static bool pCalib_GetCenterStatistic(calibration_handle_t *handle, u32 *centerlum)
{
	u16 width = handle->grid_x * handle->center_ratio / 100 & ~1;
	u16 height = handle->grid_y * handle->center_ratio / 100 & ~1;
	u16 startx = (handle->grid_x - width) / 2;
	u16 starty = (handle->grid_y - height) / 2;
	u32 average = 0;
	u32 blocknum = 0;
	u16 x, y;

	for (y = starty; y < starty + height; y++) {
		for (x = startx; x < startx + width; x++) {
			average += handle->pStatistics[y * handle->grid_x + x];
			blocknum++;
		}
	}
	*centerlum = average / blocknum;
	return *centerlum >= handle->raw_limit ? TRUE : FALSE;
}

static int pCalib_RemapStatistic(calibration_handle_t *handle, u32 *remap, u16 remapx, u16 remapy)
{
	u16 interval_x, interval_y;
	u16 weight_x, weight_y;
	u16 x, y;

	if (handle == NULL || remap == NULL)
		return -1;
	interval_x = handle->grid_x / remapx;
	interval_y = handle->grid_y / remapy;
	ISP_VERBOSE("[%s] remap xsize=%d,ysize=%d\n", __FUNCTION__, interval_x, interval_y);
	for (y = 0; y < handle->grid_y; y++) {
		for (x = 0; x < handle->grid_x; x++) {
			weight_x = MIN2(x / interval_x, remapx - 1);
			weight_y = MIN2(y / interval_y, remapy - 1);
			remap[weight_y * remapx + weight_x] += handle->pStatistics[y * handle->grid_x + x];
		}
	}
	for (y = 0; y < remapy; y++) {
		for (x = 0; x < remapx; x++) {
			ISP_VERBOSE("%d, ", remap[y * remapx + x]);
			remap[y * remapx + x] = (remap[y * remapx + x] + (interval_x * interval_y >> 1)) /
						(u32)(interval_x * interval_y);
		}
	}
	ISP_VERBOSE("\n");
	return 0;
}

static int pCalib_GetOBWeightLevel(calibration_handle_t *handle, u32 *ob)
{
	u32 pOb_value[9] = {0};
	u32 average = 0;
	u32 index;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	pCalib_RemapStatistic(handle, pOb_value, 3, 3);
	for (index = 0; index < 9; index++)
		average += pOb_value[index] * handle->param_obc_wei_tbl[index];
	*ob = (average + 4) / 9;
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
	return 0;
}

static int pCalib_GetOBLevel(calibration_handle_t *handle, void *pDbgBuf)
{
	const int img_w = calib_singleton->pSupportRes->width;
	const int img_h = calib_singleton->pSupportRes->height;
	u32 sensor_expotime = 8333;
	u32 sensor_gain;
	u32 ob_r, ob_gr, ob_gb, ob_b;
	u8 cali_done;
	int i;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	cali_done = 0;
	cfg_setcfgbyenum(DBG_CALI_OBC_DONE, &cali_done);
	handle->param_obc_target = 0;
	for (i = 0; i < 9; i++)
		handle->param_obc_wei_tbl[i] = 1;
	if (!handle->use_init_setting) {
		cfg_getcfgbyenum(DBG_CALI_OBC_IN_TARGET, &handle->param_obc_target);
		cfg_getcfgbyenum(DBG_CALI_OBC_IN_WEI, handle->param_obc_wei_tbl);
	}
	handle->source_type = SOURCE_RAW;
	handle->ae->pAE_Pause(handle->ae);
	pCalib_SetIQMode(handle, 0);

	sensor_gain = handle->ob_data.CaliGain;
	for (i = 0; i < 3; i++) {
		handle->sensor->sen_ctl.sen_SetAEUSecs(handle->sensor, sensor_expotime);
		handle->sensor->sen_ctl.sen_SetAEGain(handle->sensor, sensor_gain);
	}
	wait_vend(handle, 12);
	pCalib_SetStatisticSource_OBC(handle);
	pCalib_SaveRaw(handle, "calib_src_ob_12b.raw", img_w * img_h * 2);
	pCalib_GetStatistic(handle, CALIB_COLOR_R);
	pCalib_GetOBWeightLevel(handle, &ob_r);
	pCalib_GetStatistic(handle, CALIB_COLOR_GR);
	pCalib_GetOBWeightLevel(handle, &ob_gr);
	pCalib_GetStatistic(handle, CALIB_COLOR_GB);
	pCalib_GetOBWeightLevel(handle, &ob_gb);
	pCalib_GetStatistic(handle, CALIB_COLOR_B);
	pCalib_GetOBWeightLevel(handle, &ob_b);
	handle->ob_data.r_value = MIN2(ob_r, 255);
	handle->ob_data.gr_value = MIN2(ob_gr, 255);
	handle->ob_data.gb_value = MIN2(ob_gb, 255);
	handle->ob_data.b_value = MIN2(ob_b, 255);
	handle->ob_data.min_value = 0;
	handle->ob_data.ratio = 0;
	pCalib_SetIQMode(handle, 1);
	ae_restore(handle);

	ISP_VERBOSE("[%s] WinWei = ", __FUNCTION__);
	for (i = 0; i < 9; i++)
		ISP_VERBOSE("%d, ", handle->param_obc_wei_tbl[i]);
	ISP_VERBOSE("\n");
	ISP_VERBOSE("[%s] [12bit] OB_R=%d, OB_GR=%d, OB_GB=%d, OB_B=%d, Tar=%d\n", __FUNCTION__, ob_r, ob_gr, ob_gb, ob_b,
		    handle->param_obc_target);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA0, &handle->ob_data.r_value);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA1, &handle->ob_data.gr_value);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA2, &handle->ob_data.gb_value);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA3, &handle->ob_data.b_value);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA4, &handle->ob_data.min_value);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA5, &cali_done);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA6, &cali_done);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA7, &cali_done);
	ISP_VERBOSE("[%s] DATA0 = %d(R)\n", __FUNCTION__, handle->ob_data.r_value);
	ISP_VERBOSE("[%s] DATA1 = %d(GR)\n", __FUNCTION__, handle->ob_data.gr_value);
	ISP_VERBOSE("[%s] DATA2 = %d(GB)\n", __FUNCTION__, handle->ob_data.gb_value);
	ISP_VERBOSE("[%s] DATA3 = %d(B)\n", __FUNCTION__, handle->ob_data.b_value);
	ISP_VERBOSE("[%s] DATA4 = %d(sensor gain)\n", __FUNCTION__, sensor_gain);
	ISP_VERBOSE("[%s] DATA5 = %d\n", __FUNCTION__, cali_done);
	ISP_VERBOSE("[%s] DATA6 = %d\n", __FUNCTION__, cali_done);
	ISP_VERBOSE("[%s] DATA7 = %d\n", __FUNCTION__, cali_done);
	cali_done = 1;
	cfg_setcfgbyenum(DBG_CALI_OBC_DONE, &cali_done);
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
	return 0;
}

/* The smallest sensor gain at which a full pixel reaches the raw limit. */
static int pCalib_GetMinSaturationGain(calibration_handle_t *handle, void *pDbgBuf)
{
	u32 sensor_expotime = 33333;
	u32 sensor_gain = GAIN_1X;
	u32 interval_gain = 1;
	u32 min_gain, max_gain;
	u32 saturation_gain;
	u32 center_lum;
	u32 gain;
	u8 cali_done;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	cali_done = 0;
	cfg_getcfgbyenum(DBG_CALI_MINGAIN_DONE, &cali_done);
	handle->min_gain_cfg.init_shutter = sensor_expotime;
	handle->min_gain_cfg.init_gain = GAIN_1X;
	handle->min_gain_cfg.min_gain = GAIN_1X;
	handle->min_gain_cfg.gain_interval = 1;
	if (!handle->use_init_setting) {
		cfg_getcfgbyenum(DBG_CALI_MINGAIN_IN_INIT_SHUTTER, &handle->min_gain_cfg.init_shutter);
		cfg_getcfgbyenum(DBG_CALI_MINGAIN_IN_GAIN_BASE, &handle->min_gain_cfg.init_gain);
		cfg_getcfgbyenum(DBG_CALI_MINGAIN_IN_GAIN_INTERVAL, &handle->min_gain_cfg.gain_interval);
		sensor_expotime = handle->min_gain_cfg.init_shutter;
		sensor_gain = handle->min_gain_cfg.init_gain;
		interval_gain = handle->min_gain_cfg.gain_interval;
	}
	ISP_VERBOSE("[%s] set shutter = %06d gain = %07d interval = %06d\n", __FUNCTION__, sensor_expotime, sensor_gain,
		    interval_gain);
	handle->source_type = SOURCE_RAW;
	handle->ae->pAE_Pause(handle->ae);
	pCalib_SetIQMode(handle, 0);
	handle->sensor->sen_ctl.sen_GetAEMinMaxGain(handle->sensor, &min_gain, &max_gain);
	ISP_VERBOSE("[%s] Get AE Gain : (Min/Max) = (%07d/%07d)\n", __FUNCTION__, min_gain, max_gain);
	handle->sensor->sen_ctl.sen_SetAEUSecs(handle->sensor, sensor_expotime);
	handle->sensor->sen_ctl.sen_SetAEGain_cal(handle->sensor, sensor_gain);
	wait_vend(handle, 3);

	saturation_gain = sensor_gain;
	for (gain = sensor_gain; gain < 2 * GAIN_1X; gain += interval_gain) {
		handle->sensor->sen_ctl.sen_SetAEGain_cal(handle->sensor, gain);
		ISP_VERBOSE("[%s] set gain=%d\n", __FUNCTION__, gain);
		wait_vend(handle, 3);
		pCalib_SaveSensorRaw(handle->sensor, TRUE, 10);
		pCalib_SetStatisticSource(handle);
		pCalib_GetStatistic(handle, CALIB_COLOR_R);
		pCalib_GetCenterStatistic(handle, &center_lum);
		ISP_VERBOSE("[%s] R luminance=%d\n", __FUNCTION__, center_lum);
		if (center_lum < handle->raw_limit)
			continue;
		pCalib_GetStatistic(handle, CALIB_COLOR_B);
		pCalib_GetCenterStatistic(handle, &center_lum);
		ISP_VERBOSE("[%s] G luminance=%d\n", __FUNCTION__, center_lum);
		if (center_lum < handle->raw_limit)
			continue;
		pCalib_GetStatistic(handle, CALIB_COLOR_G);
		pCalib_GetCenterStatistic(handle, &center_lum);
		ISP_VERBOSE("[%s] B luminance=%d\n", __FUNCTION__, center_lum);
		if (center_lum < handle->raw_limit)
			continue;
		saturation_gain = gain;
		break;
	}
	pCalib_SetIQMode(handle, 1);
	ae_restore(handle);
	ISP_VERBOSE("[%s] min gain = %d\n", __FUNCTION__, saturation_gain);
	handle->min_gain_cfg.min_gain = saturation_gain;
	handle->min_gain_cfg.done = 1;
	cfg_setcfgbyenum(DBG_CALI_MINGAIN_OUT_MIN_GAIN, &handle->min_gain_cfg.min_gain);
	cfg_setcfgbyenum(DBG_CALI_MINGAIN_DONE, &handle->min_gain_cfg.done);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA0, &sensor_expotime);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA1, &sensor_gain);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA2, &interval_gain);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA3, &center_lum);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA4, &handle->raw_limit);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA5, &saturation_gain);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA6, &saturation_gain);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA7, &saturation_gain);
	cali_done = 1;
	cfg_setcfgbyenum(DBG_CALI_MINGAIN_DONE, &cali_done);
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
	return 0;
}

static u32 point_lum(const CALIB_LINEARITY_POINT *point, CALIB_COLOR color)
{
	switch (color) {
	case CALIB_COLOR_R:
		return point->r_value;
	case CALIB_COLOR_G:
		return point->g_value;
	default:
		return point->b_value;
	}
}

/* True when the brightness rises enough for the change of gain, or is saturated. */
static bool pCalib_IsLumRatioOK(calibration_handle_t *handle, CALIB_COLOR color, const CALIB_LINEARITY_POINT *startpoint,
				const CALIB_LINEARITY_POINT *currpoint, const CALIB_LINEARITY_POINT *minstep)
{
	u32 startlum = point_lum(startpoint, color);
	u32 currlum = point_lum(currpoint, color);
	u32 lumstep = point_lum(minstep, color);
	s32 idealdiff;
	s32 lumratio;

	if (startlum >= handle->param_sensor_lin_luma_max)
		return TRUE;
	if (startlum >= currlum)
		return FALSE;
	idealdiff = lumstep * (currpoint->index - startpoint->index) / minstep->index;
	if (idealdiff == 0) {
		ERR("[%s] ideal luminance diff is zero\n", __FUNCTION__);
		idealdiff = 1;
	}
	lumratio = (s32)((currlum - startlum) * 1024) / idealdiff;
	return lumratio > handle->param_sensor_lin_thd ? TRUE : FALSE;
}

static int pCalib_GetGainLinearityTbl(calibration_handle_t *handle, CALIB_LINEARITY_POINT *pGainCurve, u32 curvenum,
				      CUS_GAIN_GAP_ARRAY *pGainRemove, u32 *removenum)
{
	CALIB_LINEARITY_POINT minstep;
	u32 min_gainstep = GAIN_1X;
	u32 gainstep;
	u32 count = 0;
	u32 r_sum = 0;
	u32 g_sum = 0;
	u32 b_sum = 0;
	u32 i, j;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	for (i = 1; i < curvenum; i++) {
		gainstep = pGainCurve[i].index - pGainCurve[i - 1].index;
		if (gainstep <= min_gainstep)
			min_gainstep = gainstep;
	}
	for (i = 1; i < curvenum; i++) {
		if (pGainCurve[i].index - pGainCurve[i - 1].index != min_gainstep)
			continue;
		r_sum += pGainCurve[i].r_value - pGainCurve[i - 1].r_value;
		g_sum += pGainCurve[i].g_value - pGainCurve[i - 1].g_value;
		b_sum += pGainCurve[i].b_value - pGainCurve[i - 1].b_value;
		count++;
	}
	if (count == 0 || b_sum <= 3) {
		ERR("[%s] ambient LV is not correct\n", __FUNCTION__);
		return 1;
	}
	minstep.index = min_gainstep;
	minstep.r_value = (r_sum + (count >> 1)) / count;
	minstep.g_value = (g_sum + (count >> 1)) / count;
	minstep.b_value = (b_sum + (count >> 1)) / count;
	ERR("[%s] minimum gain step [R,G,B]= %d, %d, %d, %d\n", __FUNCTION__, minstep.index, minstep.r_value,
	    minstep.g_value, minstep.b_value);

	memset(pGainRemove, 0, sizeof(*pGainRemove) * GAIN_REMOVE_MAX);
	*removenum = 0;
	i = 1;
	while (i < curvenum - 1) {
		for (j = i + 1; j < curvenum - 1; j++) {
			if (pCalib_IsLumRatioOK(handle, CALIB_COLOR_R, &pGainCurve[i], &pGainCurve[j], &minstep) &&
			    pCalib_IsLumRatioOK(handle, CALIB_COLOR_G, &pGainCurve[i], &pGainCurve[j], &minstep) &&
			    pCalib_IsLumRatioOK(handle, CALIB_COLOR_B, &pGainCurve[i], &pGainCurve[j], &minstep))
				break;
		}
		if (j > i + 1) {
			pGainRemove[*removenum].gain = pGainCurve[i].index;
			pGainRemove[*removenum].offset = pGainCurve[j].index - pGainCurve[i].index;
			(*removenum)++;
			if (*removenum > GAIN_REMOVE_MAX) {
				ERR("[%s] remove gain num is bigger than max\n", __FUNCTION__);
				break;
			}
		}
		i = j;
	}
	ISP_VERBOSE("[%s] remove gain num = %d\n", __FUNCTION__, *removenum);
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
	return 0;
}

#define INTERVAL_GAIN 0
#define INTERVAL_SHUTTER 1

/*
 * tbl: start, step, start, step, ..., end. For gain a step is a gain
 * difference; for shutter the limits are 1/s and a step is the number of steps.
 */
static int pCalib_calcIntervalTbl(u32 *tbl, u32 val, u32 type)
{
	int min, max;
	int i = 0;

	do {
		if (type == INTERVAL_SHUTTER) {
			min = 1000000 / tbl[i];
			max = 1000000 / tbl[i + 2];
			if (val >= (u32)min && val < (u32)max)
				return (max - min) / (int)tbl[i + 1];
		} else if (val >= tbl[i] && val < tbl[i + 2]) {
			return tbl[i + 1];
		}
		i += 2;
	} while (i < INTERVAL_TBL_SIZE - 2 && tbl[i + 1] != 0);
	return 0;
}

static int pCalib_GainLinearity(calibration_handle_t *handle, void *pDbgBuf)
{
	u32 gain_interval_tbl[INTERVAL_TBL_SIZE + 1] = {
		0x400, 0x40, 0x800, 0x80, 0x1000, 0x100, 0x2000, 0x200, 0x4000, 0x400, 0x8000
	};
	CALIB_LINEARITY_POINT pGainCurve[LINEARITY_POINT_MAX];
	u32 sensor_expotime;
	u32 min_gain, max_gain;
	u32 interval;
	u32 real_gain;
	u32 gain;
	u32 calc_cnt = 0;
	u32 i;
	u8 cali_done;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	cali_done = 0;
	cfg_setcfgbyenum(DBG_CALI_SENSORLIN_DONE_GAIN, &cali_done);
	handle->source_type = SOURCE_AE;
	ae_calibration_mode(handle, AE_SPOT);
	pCalib_SetIQMode(handle, 0);
	sensor_expotime = 8333;
	handle->param_sensor_lin_luma_max = 900;
	handle->param_sensor_lin_thd = 420;
	if (!handle->use_init_setting) {
		cfg_getcfgbyenum(DBG_CALI_SENSORLIN_IN_GAIN_STEP, gain_interval_tbl);
		cfg_getcfgbyenum(DBG_CALI_SENSORLIN_IN_INIT_SHUTTER, &sensor_expotime);
		cfg_getcfgbyenum(DBG_CALI_SENSORLIN_IN_MAX_Y, &handle->param_sensor_lin_luma_max);
		cfg_getcfgbyenum(DBG_CALI_SENSORLIN_IN_LINEARITY_THD, &handle->param_sensor_lin_thd);
	}
	min_gain = gain_interval_tbl[0];
	for (i = 0; i < INTERVAL_TBL_SIZE; i += 2)
		if (gain_interval_tbl[i + 1] == 0)
			break;
	max_gain = gain_interval_tbl[i];
	interval = pCalib_calcIntervalTbl(gain_interval_tbl, min_gain, INTERVAL_GAIN);
	gain = min_gain;
	handle->sensor->sen_ctl.sen_SetAEUSecs(handle->sensor, sensor_expotime);
	handle->sensor->sen_ctl.sen_SetAEGain_cal(handle->sensor, gain);
	wait_ae(handle, 3);
	ISP_VERBOSE("[%s] gain min,max,interval = %d,%d,%d\n", __FUNCTION__, min_gain, max_gain, interval);
	do {
		for (i = 0; i < 3; i++) {
			handle->sensor->sen_ctl.sen_SetAEGain_cal(handle->sensor, gain);
			wait_ae(handle, 3);
		}
		handle->sensor->sen_ctl.sen_GetAEGain(handle->sensor, &real_gain);
		ISP_VERBOSE("[%s] ============Gain ** [%d] Real ** [%d]===============\n", __FUNCTION__, gain, real_gain);
		ISP_VERBOSE("[%s] get luminance of gain [%d]\n", __FUNCTION__, real_gain);
		wait_ae(handle, 1);
		pGainCurve[calc_cnt].index = gain;
		if (handle->source_type == SOURCE_AE) {
			pGainCurve[calc_cnt].r_value = handle->ae->pAE_GetLumY(handle->ae) << 2;
			pGainCurve[calc_cnt].g_value = pGainCurve[calc_cnt].r_value;
			pGainCurve[calc_cnt].b_value = pGainCurve[calc_cnt].r_value;
		} else {
			pCalib_SetStatisticSource(handle);
			pCalib_GetStatistic(handle, CALIB_COLOR_R);
			pCalib_GetCenterStatistic(handle, &pGainCurve[calc_cnt].r_value);
			pCalib_GetStatistic(handle, CALIB_COLOR_G);
			pCalib_GetCenterStatistic(handle, &pGainCurve[calc_cnt].g_value);
			pCalib_GetStatistic(handle, CALIB_COLOR_B);
			pCalib_GetCenterStatistic(handle, &pGainCurve[calc_cnt].b_value);
			ISP_VERBOSE("%d, %d, %d ", pGainCurve[calc_cnt].r_value, pGainCurve[calc_cnt].g_value,
				    pGainCurve[calc_cnt].b_value);
		}
		calc_cnt++;
		if (calc_cnt == LINEARITY_POINT_MAX)
			break;
		interval = pCalib_calcIntervalTbl(gain_interval_tbl, gain, INTERVAL_GAIN);
		gain += interval;
		ISP_VERBOSE("Gain: %d, GainInterval: %d\n", gain, interval);
		if (interval == 0 || interval > 0x1000)
			break;
	} while (gain <= max_gain);

	ISP_VERBOSE("Gain, R, G, B\n");
	for (i = 0; i < calc_cnt; i++)
		ISP_VERBOSE("%d, %d, %d, %d\n", pGainCurve[i].index, pGainCurve[i].r_value, pGainCurve[i].g_value,
			    pGainCurve[i].b_value);
	cfg_setcfgbyenum(DBG_CALI_SENSORLIN_OUT_LINEARITY_INFO, pGainCurve);
	pCalib_GetGainLinearityTbl(handle, pGainCurve, calc_cnt, handle->pGainRemove, &handle->remove_num);
	handle->remove_num--;
	ISP_VERBOSE("Gain remove num %d\n", handle->remove_num);
	for (i = 0; i < handle->remove_num; i++)
		ISP_VERBOSE("%d, %d\n", handle->pGainRemove[i].gain, handle->pGainRemove[i].offset);
	pCalib_SetIQMode(handle, 1);
	ae_restore(handle);
	cfg_setcfgbyenum(DBG_CALI_SENSORLIN_OUT_GAIN_SKIP, handle->pGainRemove);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA0, &min_gain);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA1, &max_gain);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA2, &handle->remove_num);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA3, &cali_done);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA4, &cali_done);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA5, &cali_done);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA6, &cali_done);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA7, &cali_done);
	cali_done = 1;
	cfg_setcfgbyenum(DBG_CALI_SENSORLIN_DONE_GAIN, &cali_done);
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
	return 0;
}

static int pCalib_ShutterLinearity(calibration_handle_t *handle, void *pDbgBuf)
{
	u32 shutter_interval_tbl[INTERVAL_TBL_SIZE] = {240, 16, 30};
	CALIB_LINEARITY_POINT pShutterCurve[LINEARITY_POINT_MAX];
	u32 set_shutter[256];
	u32 min_expotime, max_expotime;
	u32 interval;
	u32 expotime;
	u32 real_expotime;
	u32 calc_cnt;
	u32 i;
	u8 cali_done;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	cali_done = 0;
	cfg_setcfgbyenum(DBG_CALI_SENSORLIN_DONE_SHUTTER, &cali_done);
	if (!handle->use_init_setting)
		cfg_getcfgbyenum(DBG_CALI_SENSORLIN_IN_SHUTTER_STEP, shutter_interval_tbl);
	handle->source_type = SOURCE_AE;
	ae_calibration_mode(handle, AE_SPOT);
	pCalib_SetIQMode(handle, 0);
	min_expotime = 1000000 / shutter_interval_tbl[0];
	max_expotime = 1000000 / shutter_interval_tbl[2];
	interval = pCalib_calcIntervalTbl(shutter_interval_tbl, min_expotime, INTERVAL_SHUTTER);
	expotime = min_expotime;
	handle->sensor->sen_ctl.sen_SetAEUSecs(handle->sensor, expotime);
	handle->sensor->sen_ctl.sen_SetAEGain(handle->sensor, GAIN_1X);
	wait_vend(handle, 2);
	ISP_VERBOSE("[%s] expotime min,max,interval = %d,%d,%d\n", __FUNCTION__, min_expotime, max_expotime, interval);
	memset(&pShutterCurve[0], 0, sizeof(pShutterCurve[0]));
	memset(set_shutter, 0, sizeof(set_shutter));
	for (calc_cnt = 0; calc_cnt < SHUTTER_POINT_MAX; calc_cnt++) {
		handle->sensor->sen_ctl.sen_SetAEUSecs(handle->sensor, expotime);
		set_shutter[calc_cnt] = expotime;
		wait_vend(handle, 5);
		handle->sensor->sen_ctl.sen_GetAEUSecs(handle->sensor, &real_expotime);
		pShutterCurve[calc_cnt].index = real_expotime;
		pCalib_SetStatisticSource(handle);
		pCalib_GetStatistic(handle, CALIB_COLOR_R);
		pCalib_GetCenterStatistic(handle, &pShutterCurve[calc_cnt].r_value);
		pCalib_GetStatistic(handle, CALIB_COLOR_G);
		pCalib_GetCenterStatistic(handle, &pShutterCurve[calc_cnt].g_value);
		pShutterCurve[calc_cnt].y_value = pShutterCurve[calc_cnt].g_value;
		pCalib_GetStatistic(handle, CALIB_COLOR_B);
		pCalib_GetCenterStatistic(handle, &pShutterCurve[calc_cnt].b_value);
		interval = pCalib_calcIntervalTbl(shutter_interval_tbl, expotime, INTERVAL_SHUTTER);
		expotime += interval;
		ISP_VERBOSE("expotime: %d, interval: %d\n", expotime, interval);
		if (interval == 0 || interval > 0x1000 || expotime > max_expotime)
			break;
	}
	for (i = calc_cnt + 1; i < LINEARITY_POINT_MAX; i++)
		memset(&pShutterCurve[i], 0, sizeof(pShutterCurve[i]));

	ISP_VERBOSE("expotime, R, G, B\n");
	for (i = 0; i < SHUTTER_POINT_MAX; i++)
		ISP_VERBOSE("%d, %d, %d, %d, %d\n", set_shutter[i], pShutterCurve[i].index, pShutterCurve[i].r_value,
			    pShutterCurve[i].g_value, pShutterCurve[i].b_value);
	pCalib_SetIQMode(handle, 1);
	ae_restore(handle);
	cfg_setcfgbyenum(DBG_CALI_SENSORLIN_OUT_LINEARITY_INFO, pShutterCurve);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA0, &min_expotime);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA1, &max_expotime);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA2, &interval);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA3, &cali_done);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA4, &cali_done);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA5, &cali_done);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA6, &cali_done);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA7, &cali_done);
	cali_done = 1;
	cfg_setcfgbyenum(DBG_CALI_SENSORLIN_DONE_SHUTTER, &cali_done);
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
	return 0;
}

static u16 apply_ob(u16 value, u16 ob_a, u16 ob_b)
{
	int v = CLAMP(value - ob_a, 0, 0x400);

	value = (u32)(v * ob_b + 0x200) >> 10;
	return MIN2(value, 0x400);
}

/*
 * Fills in the two missing colours of every pixel. On a red or blue line
 * "main" is the colour of the line and "other" the one of its neighbours.
 */
static void bayer_to_rgb(int width, int height, int bayer_id, const u16 *src_img, u16 *imgR, u16 *imgG, u16 *imgB)
{
	static const u8 line_order[4][2] = {{0, 3}, {1, 2}, {2, 1}, {3, 0}};
	const u16 *src_l0, *src_l1, *src_l2;
	u16 *main, *other, *g;
	u8 LineID[2] = {0, 0};
	int i, j;

	if (bayer_id >= BAYER_RG && bayer_id <= BAYER_GB)
		memcpy(LineID, line_order[bayer_id], sizeof(LineID));

	for (j = 1; j < height - 1; j++) {
		src_l0 = src_img + (j - 1) * width;
		src_l1 = src_img + j * width;
		src_l2 = src_img + (j + 1) * width;
		g = imgG + j * width;
		if (LineID[j & 1] == 0 || LineID[j & 1] == 1) {
			main = imgR + j * width;
			other = imgB + j * width;
		} else {
			main = imgB + j * width;
			other = imgR + j * width;
		}
		if (!(LineID[j & 1] & 1)) {
			main[0] = src_l1[0];
			g[0] = (src_l0[0] + src_l1[1] + src_l2[0]) / 3;
			other[0] = (src_l0[1] + src_l2[1]) >> 1;
			for (i = 1; i < width - 1; i += 2) {
				main[1] = (src_l1[0] + src_l1[2]) >> 1;
				g[1] = src_l1[1];
				other[1] = (src_l0[1] + src_l2[1]) >> 1;
				main[2] = src_l1[2];
				g[2] = (src_l0[2] + src_l1[1] + src_l1[3] + src_l2[2]) >> 2;
				other[2] = (src_l0[1] + src_l0[3] + src_l2[1] + src_l2[3]) >> 2;
				src_l0 += 2;
				src_l1 += 2;
				src_l2 += 2;
				main += 2;
				other += 2;
				g += 2;
			}
			main[1] = src_l1[0];
			g[1] = src_l1[1];
			other[1] = (src_l0[1] + src_l2[1]) >> 1;
		} else {
			other[0] = (src_l0[0] + src_l2[0]) >> 1;
			g[0] = src_l1[0];
			main[0] = src_l1[1];
			for (i = 1; i < width - 1; i += 2) {
				other[1] = (src_l0[0] + src_l0[2] + src_l2[0] + src_l2[2]) >> 2;
				g[1] = (src_l0[1] + src_l1[0] + src_l1[2] + src_l2[1]) >> 2;
				main[1] = src_l1[1];
				other[2] = (src_l0[2] + src_l2[2]) >> 1;
				g[2] = src_l1[2];
				main[2] = (src_l1[1] + src_l1[3]) >> 1;
				src_l0 += 2;
				src_l1 += 2;
				src_l2 += 2;
				main += 2;
				other += 2;
				g += 2;
			}
			other[1] = (src_l0[0] + src_l2[0]) >> 1;
			g[1] = (src_l0[1] + src_l1[0] + src_l2[1]) / 3;
			main[1] = src_l1[1];
		}
	}

	for (j = 0; j < height; j += height - 1) {
		src_l0 = src_img + j * width;
		src_l1 = j < height - 1 ? src_l0 + width : src_l0 - width;
		g = imgG + j * width;
		if (LineID[j & 1] == 0 || LineID[j & 1] == 1) {
			main = imgR + j * width;
			other = imgB + j * width;
		} else {
			main = imgB + j * width;
			other = imgR + j * width;
		}
		if (!(LineID[j & 1] & 1)) {
			main[0] = src_l0[0];
			g[0] = (src_l0[1] + src_l1[0]) >> 1;
			other[0] = src_l1[1];
			for (i = 1; i < width - 1; i += 2) {
				main[1] = (src_l0[0] + src_l0[2]) >> 1;
				g[1] = src_l0[1];
				other[1] = src_l1[1];
				main[2] = src_l0[2];
				g[2] = (src_l0[1] + src_l0[3] + src_l1[2]) / 3;
				other[2] = (src_l1[1] + src_l1[3]) >> 1;
				src_l0 += 2;
				src_l1 += 2;
				main += 2;
				other += 2;
				g += 2;
			}
		} else {
			main[0] = src_l0[1];
			g[0] = src_l1[1];
			other[0] = src_l1[0];
			for (i = 1; i < width - 1; i += 2) {
				main[1] = src_l0[1];
				g[1] = (src_l0[0] + src_l0[2] + src_l1[1]) / 3;
				other[1] = (src_l1[0] + src_l1[2]) >> 1;
				main[2] = (src_l0[1] + src_l0[3]) >> 1;
				g[2] = src_l0[2];
				other[2] = src_l1[2];
				src_l0 += 2;
				src_l1 += 2;
				main += 2;
				other += 2;
				g += 2;
			}
		}
		main[1] = src_l0[0];
		g[1] = src_l0[1];
		other[1] = src_l1[1];
	}
}

static int pCalib_BayerRawToRGB(int width, int height, int bayer_id, u16 ob_a, u16 ob_b, u16 *src_img_bayer,
				u16 *dst_img_r, u16 *dst_img_g, u16 *dst_img_b)
{
	u16 *src;
	int i, j;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	for (j = 0; j < height; j++) {
		src = src_img_bayer + j * width;
		for (i = 0; i < width; i++)
			src[i] = apply_ob(src[i], ob_a, ob_b);
	}
	bayer_to_rgb(width, height, bayer_id, src_img_bayer, dst_img_r, dst_img_g, dst_img_b);
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
	return 0;
}

static int pCalib_BayerRawToRGB_AutoOB(calibration_handle_t *handle, int width, int height, int bayer_id,
				       u16 *src_img_bayer, u16 *dst_img_r, u16 *dst_img_g, u16 *dst_img_b)
{
	/* index of the black level by Bayer order, row and column: R, Gr, Gb, B */
	static const u8 cfa[4][2][2] = {
		{{0, 1}, {2, 3}},
		{{1, 0}, {3, 2}},
		{{3, 2}, {1, 0}},
		{{2, 3}, {0, 1}},
	};
	const u16 *obc = (const u16 *)handle->iq->iq_sub.IQ_OBC.data;
	u16 ob_a[4], ob_b[4];
	u16 *src;
	int i, j;
	u8 id;

	for (i = 0; i < 4; i++) {
		ob_a[i] = obc[1 + i] >> 2;
		ob_b[i] = obc[5 + i];
	}
	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	printf("OB_A_10bit(R,Gr,Gb,B)=%d, %d, %d, %d\n", ob_a[0], ob_a[1], ob_a[2], ob_a[3]);
	printf("OB_B(R,Gr,Gb,B)=%d, %d, %d, %d\n", ob_b[0], ob_b[1], ob_b[2], ob_b[3]);
	if (bayer_id >= BAYER_RG && bayer_id <= BAYER_GB) {
		for (j = 0; j < height; j++) {
			src = src_img_bayer + j * width;
			for (i = 0; i < width; i++) {
				id = cfa[bayer_id][j & 1][i & 1];
				src[i] = apply_ob(src[i], ob_a[id], ob_b[id]);
			}
		}
	}
	bayer_to_rgb(width, height, bayer_id, src_img_bayer, dst_img_r, dst_img_g, dst_img_b);
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
	return 0;
}

u16 pCalib_GetGridWindowRGB(int img_w, int img_h, int startx, int starty, int win_w, int win_h, int ob_value,
				   int ob_ratio, int ob_raw_max, u16 *src_img)
{
	unsigned int average = 0;
	unsigned int index = 0;
	u16 rawvalue;
	int i, j;

	if (win_h == 0)
		return 0;
	for (j = 0; j < win_h; j++) {
		for (i = 0; i < win_w; i++) {
			rawvalue = (ob_ratio * (src_img[(starty + j) * img_w + startx + i] - ob_value) + ob_raw_max / 2) /
				   ob_raw_max;
			if (rawvalue > ob_raw_max)
				rawvalue = ob_raw_max;
			average += rawvalue;
			index++;
		}
	}
	return average / index;
}

/* Start and end of grid cell i of num; the outer cells are half as large. */
static int grid_cell(int i, int num, int full, int *start)
{
	int size = (full + num - 1) / num;
	int half = size / 2;

	if (i == 0)
		return *start + half;
	if (i == num - 1) {
		if (*start >= full)
			*start = full - half;
		return full;
	}
	return MIN2(*start + size, full);
}

void pCalib_GetGridRGB(int img_w, int img_h, int bayer_id, int grid_x, int grid_y, u16 *src_img_r,
			      u16 *src_img_g, u16 *src_img_b, u16 *dst_img_grid_r, u16 *dst_img_grid_g,
			      u16 *dst_img_grid_b)
{
	int startx, starty, endx, endy;
	int win_x, win_y, win_w, win_h;
	int index = 0;
	int i, j;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	starty = 0;
	for (j = 0; j < grid_y; j++) {
		endy = grid_cell(j, grid_y, LSC_FULL_H, &starty);
		win_y = starty * (img_h - 1) / (LSC_FULL_H - 1);
		win_h = endy * (img_h - 1) / (LSC_FULL_H - 1) - win_y;
		startx = 0;
		for (i = 0; i < grid_x; i++) {
			endx = grid_cell(i, grid_x, LSC_FULL_W, &startx);
			win_x = startx * (img_w - 1) / (LSC_FULL_W - 1);
			win_w = endx * (img_w - 1) / (LSC_FULL_W - 1) - win_x;
			dst_img_grid_r[index] = pCalib_GetGridWindowRGB(img_w, img_h, win_x, win_y, win_w, win_h, 0,
									0x400, 0x400, src_img_r);
			dst_img_grid_g[index] = pCalib_GetGridWindowRGB(img_w, img_h, win_x, win_y, win_w, win_h, 0,
									0x400, 0x400, src_img_g);
			dst_img_grid_b[index] = pCalib_GetGridWindowRGB(img_w, img_h, win_x, win_y, win_w, win_h, 0,
									0x400, 0x400, src_img_b);
			index++;
			startx = endx;
		}
		starty = endy;
	}
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
}

static void lsc_full_gain(u16 *dst, u32 value, u32 max)
{
	if (value >= max)
		*dst = GAIN_1X;
	else if (value != 0)
		*dst = (max << 10) / value;
}

void pCalib_LSC_GetFullLscGain(int img_w, int img_h, int crop_w, int crop_h, int bayer_id, int grid_x, int grid_y,
				      int center_ratio, u16 *src_img_grid_r, u16 *src_img_grid_g, u16 *src_img_grid_b,
				      u16 *dst_gain_tbl_r, u16 *dst_gain_tbl_g, u16 *dst_gain_tbl_b)
{
	u32 r_max = 0;
	u32 g_max = 0;
	u32 b_max = 0;
	int r_x = 0, r_y = 0, g_x = 0, g_y = 0, b_x = 0, b_y = 0;
	int half_w, half_h, startx, starty;
	int index;
	int x, y;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	half_h = crop_h * center_ratio * grid_y / img_h / 200;
	half_w = crop_w * center_ratio * grid_x / img_w / 200;
	starty = crop_h * (grid_y - 2 * half_h) / img_h / 2;
	startx = crop_w * (grid_x - 2 * half_w) / img_w / 2;
	for (y = starty; y < starty + 2 * half_h; y++) {
		for (x = startx; x < startx + 2 * half_w; x++) {
			index = y * grid_x + x;
			if (src_img_grid_r[index] > r_max) {
				r_max = src_img_grid_r[index];
				r_x = x;
				r_y = y;
			}
			if (src_img_grid_g[index] > g_max) {
				g_max = src_img_grid_g[index];
				g_x = x;
				g_y = y;
			}
			if (src_img_grid_b[index] > b_max) {
				b_max = src_img_grid_b[index];
				b_x = x;
				b_y = y;
			}
		}
	}
	ISP_VERBOSE("[%s] [R]x,y,v(%d, %d, %d)\n", __FUNCTION__, r_x, r_y, r_max);
	ISP_VERBOSE("[%s] [G]x,y,v(%d, %d, %d)\n", __FUNCTION__, g_x, g_y, g_max);
	ISP_VERBOSE("[%s] [B]x,y,v(%d, %d, %d)\n", __FUNCTION__, b_x, b_y, b_max);
	for (y = 0; y < grid_y; y++) {
		for (x = 0; x < grid_x; x++) {
			index = y * grid_x + x;
			lsc_full_gain(&dst_gain_tbl_r[index], src_img_grid_r[index], r_max);
			lsc_full_gain(&dst_gain_tbl_g[index], src_img_grid_g[index], g_max);
			lsc_full_gain(&dst_gain_tbl_b[index], src_img_grid_b[index], b_max);
		}
	}
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
}

/* Determinant of rows r0..r2, columns c0..c2 of the 4x4 matrix m. */
static float minor3(float m[4][4], int r0, int r1, int r2, int c0, int c1, int c2)
{
	return m[r0][c0] * m[r1][c1] * m[r2][c2] + m[r0][c1] * m[r1][c2] * m[r2][c0] +
	       m[r0][c2] * m[r1][c0] * m[r2][c1] - m[r0][c2] * m[r1][c1] * m[r2][c0] -
	       m[r0][c1] * m[r1][c0] * m[r2][c2] - m[r0][c0] * m[r1][c2] * m[r2][c1];
}

/* Nine ratios (one every eight steps) to 64, by a cubic through four points. */
void pCalib_LSC_GenRatioTable_float(u8 *ypos, int *yout)
{
	static const int row[4][3] = {{1, 2, 3}, {0, 2, 3}, {0, 1, 3}, {0, 1, 2}};
	int xpos[LSC_RATIO_POINTS] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
	float mA[4][4];
	float inv[4];
	float coef[4];
	float detA;
	float t;
	int ii, k, i, j;
	int x;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	for (i = 0; i < LSC_RATIO_POINTS; i++)
		xpos[i] <<= 3;
	for (ii = 0; ii < LSC_RATIO_STEPS; ii++) {
		for (k = 0; k < 5; k++)
			if (ii < xpos[k + 1])
				break;
		for (i = 0; i < 4; i++) {
			x = xpos[k + i];
			mA[i][0] = x * x * x;
			mA[i][1] = x * x;
			mA[i][2] = x;
			mA[i][3] = 1;
		}
		detA = 0;
		for (j = 0; j < 4; j++)
			detA += (j & 1 ? -mA[0][j] : mA[0][j]) * minor3(mA, 1, 2, 3, row[j][0], row[j][1], row[j][2]);
		for (j = 0; j < 4; j++) {
			for (i = 0; i < 4; i++)
				inv[i] = ((i + j) & 1 ? -1.0f : 1.0f) / detA *
					 minor3(mA, row[i][0], row[i][1], row[i][2], row[j][0], row[j][1], row[j][2]);
			coef[j] = inv[0] * ypos[k] + inv[1] * ypos[k + 1] + inv[2] * ypos[k + 2] +
				  inv[3] * ypos[k + 3];
		}
		t = ii;
		x = coef[0] * t * t * t + coef[1] * t * t + coef[2] * t + coef[3] + 0.5;
		yout[ii] = MIN2(x, 100);
	}
	ISP_VERBOSE("[%s] Ratio: ", __FUNCTION__);
	for (i = 0; i < LSC_RATIO_STEPS; i++)
		ISP_VERBOSE("%d ", yout[i]);
	ISP_VERBOSE("\r\n");
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
}

static int lsc_radius(int dx, int dy)
{
	dx = ABS(dx);
	dy = ABS(dy);
	return sqrt((float)dx * dx * 64 + dy * dy * 64);
}

void pCalib_LSC_GenLscGainTable(u16 *RGain, u16 *GGain, u16 *BGain, int (*y_ratio)[LSC_RATIO_STEPS],
				       int center_x_idx, int center_y_idx)
{
	int max_radius_sqrt;
	int radius;
	int index;
	int idx;
	int x, y;
	u32 r, g, b, min;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	max_radius_sqrt = lsc_radius(center_x_idx, center_y_idx);
	for (y = 0; y < LSC_GRID_Y; y++) {
		for (x = 0; x < LSC_GRID_X; x++) {
			index = y * LSC_GRID_X + x;
			radius = MIN2(lsc_radius(x - center_x_idx, y - center_y_idx), max_radius_sqrt);
			idx = (radius * (LSC_RATIO_STEPS - 1) + max_radius_sqrt / 2 - 1) / MAX2(max_radius_sqrt, 1);
			idx = MIN2(idx, LSC_RATIO_STEPS);
			if (y_ratio[0][idx] && y_ratio[1][idx] && y_ratio[2][idx]) {
				RGain[index] = RGain[index] * y_ratio[0][idx] / 100;
				GGain[index] = GGain[index] * y_ratio[1][idx] / 100;
				BGain[index] = BGain[index] * y_ratio[2][idx] / 100;
			}
			r = RGain[index];
			g = GGain[index];
			b = BGain[index];
			if (r >= GAIN_1X && g >= GAIN_1X && b >= GAIN_1X && y_ratio[0][idx] && y_ratio[1][idx] &&
			    y_ratio[2][idx])
				continue;
			min = MIN2(r, g);
			min = MIN2(min, b);
			if (min == 0)
				min = 1;
			r = (r << 10) / min;
			g = (g << 10) / min;
			b = (b << 10) / min;
			RGain[index] = CLAMP(r, GAIN_1X, 0xfff);
			GGain[index] = CLAMP(g, GAIN_1X, 0xfff);
			BGain[index] = CLAMP(b, GAIN_1X, 0xfff);
		}
	}
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
}

static int limit_gain(u16 *gain)
{
	if (*gain <= 0x1fff)
		return 0;
	*gain = 0x1fff;
	return 1;
}

static int pCalib_LSC_GetLscGain_v1(calibration_handle_t *handle, void *pDbgBuf)
{
	const int img_w = calib_singleton->pSupportRes->width;
	const int img_h = calib_singleton->pSupportRes->height;
	const int grid_w = LSC_GRID_X;
	const int grid_h = LSC_GRID_Y;
	const int bayer_id = handle->sensor->bayer_id;
	u16 *src_img_raw;
	u16 *dst_gain_tbl_r, *dst_gain_tbl_g, *dst_gain_tbl_b;
	INTP_LUT strOrigTarget;
	INTP_LUT strTarget;
	int yout[3][LSC_RATIO_STEPS];
	u8 ypos[3][LSC_RATIO_POINTS];
	char strProp[32];
	u32 cali_target = 141;
	u32 ae_target = 0;
	int crop_w, crop_h;
	int ob_a = 0;
	u32 ob_b;
	int over_cnt = 0;
	int i;
	u8 cali_done;

	for (i = 0; i < LSC_RATIO_POINTS; i++) {
		property_get("iq.debug.r0", strProp, "0");
		ypos[0][i] = atoi(strProp);
		ypos[1][i] = ypos[0][i];
		ypos[2][i] = ypos[0][i];
	}
	src_img_raw = (u16 *)g_CalibMemInfo[0].pVirAddr;
	dst_gain_tbl_r = handle->lsc_data.pRgain;
	dst_gain_tbl_g = handle->lsc_data.pGgain;
	dst_gain_tbl_b = handle->lsc_data.pBgain;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	ISP_GetISPCrop(handle->isp->isp_drv, &handle->crop_win);
	crop_w = handle->crop_win.width + 1;
	crop_h = handle->crop_win.height + 1;
	ISP_VERBOSE("[%s] RawSize: (%d x %d)  CropSize: (%d x %d)  Grid: (%d x %d)\n", __FUNCTION__, img_w, img_h, crop_w,
		    crop_h, grid_w, grid_h);
	cali_done = 0;
	cfg_setcfgbyenum(DBG_CALI_ALSC_DONE, &cali_done);

	handle->ae->pAE_GetTarget(handle->ae, &strOrigTarget);
	memset(&strTarget, 0, sizeof(strTarget));
	strTarget.u2NumOfPoints = 1;
	strTarget.i4Y[0] = cali_target;
	if (!handle->use_init_setting) {
		cfg_getcfgbyenum(DBG_CALI_ALSC_IN_CALI_TARGET, &cali_target);
		strTarget.i4Y[0] = cali_target;
	}
	handle->ae->pAE_SetTarget(handle->ae, &strTarget);
	ISP_VERBOSE("[%s] AE Target: (%d) (%d)\n", __FUNCTION__, ae_target, cali_target);
	wait_vend(handle, 4);
	pCalib_WaitAeStable(handle);

	handle->enable_rawob = TRUE;
	property_get("iq.debug.oba", strProp, "0");
	ob_a = atoi(strProp);
	property_get("iq.debug.obb", strProp, "0");
	ob_b = atoi(strProp);
	if (!handle->use_init_setting) {
		cfg_getcfgbyenum(DBG_CALI_ALSC_IN_OB_A, &ob_a);
		ob_b = 0x400000 / (0x1000 - ob_a);
		cfg_getcfgbyenum(DBG_CALI_ALSC_IN_RATIO, ypos);
	}
	ob_a >>= 2;
	ISP_VERBOSE("[%s] [10bit] OB: %d, %d\n", __FUNCTION__, ob_a, ob_b);
	ISP_VERBOSE("[%s] Ratio: ", __FUNCTION__);
	for (i = 0; i < LSC_RATIO_POINTS; i++)
		ISP_VERBOSE("%d ", ypos[0][i]);
	ISP_VERBOSE("\r\n");
	ISP_VERBOSE("[%s] color id: %d", __FUNCTION__, bayer_id);
	handle->source_type = SOURCE_RAW;
	wait_vend(handle, 1);
	pCalib_SetStatisticSource(handle);
	pCalib_SaveRaw(handle, "calib_src_10b.raw", img_w * img_h * 2);
	if (ob_a < 0x40)
		pCalib_BayerRawToRGB(crop_w, crop_h, bayer_id, ob_a, ob_b, src_img_raw, handle->pRGBData[0],
				     handle->pRGBData[1], handle->pRGBData[2]);
	else
		pCalib_BayerRawToRGB_AutoOB(handle, crop_w, crop_h, bayer_id, src_img_raw, handle->pRGBData[0],
					    handle->pRGBData[1], handle->pRGBData[2]);
	pCalib_GetGridRGB(crop_w, crop_h, bayer_id, grid_w, grid_h, handle->pRGBData[0], handle->pRGBData[1],
			  handle->pRGBData[2], handle->pRGBData_Grid[0], handle->pRGBData_Grid[1],
			  handle->pRGBData_Grid[2]);
	pCalib_LSC_GetFullLscGain(img_w, img_h, crop_w, crop_h, bayer_id, grid_w, grid_h, 80, handle->pRGBData_Grid[0],
				  handle->pRGBData_Grid[1], handle->pRGBData_Grid[2], dst_gain_tbl_r, dst_gain_tbl_g,
				  dst_gain_tbl_b);
	pCalib_LSC_GenRatioTable_float(ypos[0], yout[0]);
	pCalib_LSC_GenRatioTable_float(ypos[1], yout[1]);
	pCalib_LSC_GenRatioTable_float(ypos[2], yout[2]);
	pCalib_LSC_GenLscGainTable(dst_gain_tbl_r, dst_gain_tbl_g, dst_gain_tbl_b, yout, crop_w * (grid_w / 2) / img_w,
				   crop_h * (grid_h / 2) / img_h);
	for (i = 0; i < grid_w * grid_h; i++) {
		over_cnt += limit_gain(&dst_gain_tbl_r[i]);
		over_cnt += limit_gain(&dst_gain_tbl_g[i]);
		over_cnt += limit_gain(&dst_gain_tbl_b[i]);
	}
	if (over_cnt != 0) {
		ISP_VERBOSE("[%s] Warning!!!\n", __FUNCTION__);
		ISP_VERBOSE("[%s] Warning!!!\n", __FUNCTION__);
		ISP_VERBOSE("[%s] Warning!!!\n", __FUNCTION__);
		ISP_VERBOSE("[%s] Warning!!!  Gain Over 8x!!!  Cnt: %d\n", __FUNCTION__, over_cnt);
		ISP_VERBOSE("[%s] Warning!!!\n", __FUNCTION__);
		ISP_VERBOSE("[%s] Warning!!!\n", __FUNCTION__);
		ISP_VERBOSE("[%s] Warning!!!\n", __FUNCTION__);
	}
	handle->pCalib_SaveCalibrationData(handle, "calibration.txt");
	handle->ae->pAE_SetTarget(handle->ae, &strOrigTarget);
	handle->enable_rawob = FALSE;
	cali_done = 1;
	cfg_setcfgbyenum(DBG_CALI_ALSC_DONE, &cali_done);
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
	return 0;
}

static int data_precision_bits(CUS_DATAPRECISION data_prec)
{
	switch (data_prec) {
	case CUS_DATAPRECISION_8:
		return 8;
	case CUS_DATAPRECISION_10:
		return 10;
	case CUS_DATAPRECISION_12:
		return 12;
	case CUS_DATAPRECISION_16:
		return 16;
	default:
		return 0;
	}
}

static int mirror_line(int line, int height)
{
	if (line < 0)
		line = 2;
	if (line >= height)
		line = height - 3;
	return line;
}

/* Column pattern noise: the average of every column of dark pictures. */
static int pCalib_GetFPNTable(calibration_handle_t *handle, FPN_CALI_CTRL *pCtrl, FPN_CALI_DATA *pData)
{
	const int Width = calib_singleton->pSupportRes->width;
	const int Length = calib_singleton->pSupportRes->height;
	u16 *src = (u16 *)g_CalibMemInfo[0].pVirAddr;
	u32 offsetX = strCameraInfo.pCamsensorHandle->raw_crop_start_x;
	u64 col_sum[FPN_COL_MAX];
	u32 col_cnt[FPN_COL_MAX];
	u16 *col_result;
	u32 lineStart = pCtrl->strY;
	u32 lineEnd = lineStart + pCtrl->winHeight;
	u32 pixelStart = pCtrl->strX;
	u32 pixelEnd = pixelStart + pCtrl->winWidth;
	u32 diffThd = pCtrl->diffThd;
	u32 stdThd = pCtrl->stdThd;
	u32 caliNum = pCtrl->caliNum;
	u32 caliGain = pCtrl->caliGain;
	char filename[128];
	char param[128] = "fpn.data";
	u32 inputbit;
	AE_EXP_MODE expoMode;
	u64 total = 0;
	u32 total_cnt;
	u32 avg;
	u32 min = 0xffff;
	u32 minidx = 0;
	int col[3];
	s32 colavg, diff;
	u32 num, line, pixel;
	u16 rawvalue;
	FILE *fd;
	int i;

	ISP_VERBOSE("\n[%s] start\n", __FUNCTION__);
	col_result = pData->pTable;
	inputbit = data_precision_bits(handle->sensor->cus_sensor_handle->data_prec);
	ISP_VERBOSE("[%s] FPN Info: inputbit: %d, stry: %d, height: %d, strx: %d, offset: %d, width: %d, diffThd: %d, "
		    "stdThd: %d, caliNum: %d, CaliGain: %d)\n",
		    __FUNCTION__, inputbit, pCtrl->strY, pCtrl->winHeight, pCtrl->strX, offsetX, pCtrl->winWidth,
		    pCtrl->diffThd, pCtrl->stdThd, pCtrl->caliNum, pCtrl->caliGain);
	handle->source_type = SOURCE_RAW;
	handle->ae->pAE_SetManualExpo(handle->ae, 16, caliGain, 40000);
	handle->ae->pAE_GetExpMode(handle->ae, &expoMode);
	handle->ae->pAE_SetExpMode(handle->ae, AE_MODE_M);
	wait_ae(handle, 4);
	wait_vend(handle, 6);
	memset(col_sum, 0, sizeof(col_sum));
	memset(col_cnt, 0, sizeof(col_cnt));
	memset(col_result, 0, FPN_COL_MAX * sizeof(u16));

	for (num = 0; num < caliNum; num++) {
		ISP_VERBOSE("[%s] Capture Raw[%d]\n", __FUNCTION__, num);
		pCalib_SetStatisticSource_16Bit(handle);
		for (line = MIN2(lineStart, (u32)Length); line < MIN2(lineEnd, (u32)Length); line++) {
			for (pixel = MIN2(pixelStart, (u32)Width); pixel < MIN2(pixelEnd, (u32)Width); pixel++) {
				rawvalue = src[line * Width + pixel];
				col[0] = src[mirror_line((int)line - 1, Length) * Width + pixel];
				col[1] = src[mirror_line(line, Length) * Width + pixel];
				col[2] = src[mirror_line(line + 1, Length) * Width + pixel];
				colavg = (long long)(col[0] + col[1] + col[2]) * 0x5555 >> 16;
				quickSort(col, 3);
				total += rawvalue;
				if (rawvalue >= diffThd)
					continue;
				diff = rawvalue - colavg;
				if ((u32)ABS(diff) > stdThd)
					col_sum[pixel] += col[1];
				else
					col_sum[pixel] += rawvalue;
				col_cnt[pixel]++;
			}
		}
	}
	pCalib_SaveRaw(handle, "calib_src_fpn.raw", Width * Length * 2);

	total_cnt = pCtrl->caliNum * pCtrl->winWidth * pCtrl->winHeight;
	avg = total / (total_cnt ? total_cnt : 1);
	for (pixel = pixelStart; pixel < pixelEnd; pixel++) {
		col_result[pixel + offsetX] = col_sum[pixel] / (col_cnt[pixel] ? col_cnt[pixel] : 1);
		if (col_result[pixel + offsetX] < min) {
			min = col_result[pixel + offsetX];
			minidx = pixel + offsetX;
		}
	}
	for (pixel = pixelStart; pixel < pixelEnd; pixel++)
		col_result[pixel + offsetX] -= min;

	ISP_VERBOSE("[%s] FPN Info: min: %d, mixidx: %d, avg: %d\n", __FUNCTION__, min, minidx, avg);
	sprintf(filename, "%s/%s", RAW_FILE_PATH, param);
	ISP_VERBOSE("[%s] Save FPN data to %s ....\n", __FUNCTION__, filename);
	fd = IspSysFOpen(filename, "wt");
	if (fd == NULL) {
		ISP_VERBOSE("[%s] Open %s fail\n", __FUNCTION__, filename);
	} else {
		fprintf(fd, "width: %d, offset: %d, min: %d, mixidx: %d, avg: %d\n", Width, offsetX, min, minidx, avg);
		fwrite("fpn[] = \n", 1, 9, fd);
		for (i = 0; i < FPN_COL_MAX; i++)
			fprintf(fd, "%d, ", col_result[i]);
		IspSysFClose(fd);
		ISP_VERBOSE("[%s] Save %s success!\n", __FUNCTION__, filename);
	}
	handle->ae->pAE_SetExpMode(handle->ae, expoMode);
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
	return 0;
}

static void iso100_set_expo(calibration_handle_t *handle, const AE_EV_CONV *strExpoConv, u32 *u4Gain, u32 *u4USec)
{
	*u4Gain = handle->ae->pAE_GetSV2Gain(handle->ae, strExpoConv->strApexExpo.i4SSVxBASE);
	*u4USec = handle->ae->pAE_GetTV2USec(handle->ae, strExpoConv->strApexExpo.i4TVxBASE);
	ISP_VERBOSE("[%s] u4Gain:%d,  u4USec:%d\n", "pCalib_GetISO100", *u4Gain, *u4USec);
}

static u32 iso100_get_lum(calibration_handle_t *handle, AE_EV_CONV *strExpoConv, u32 u4Gain, u32 u4USec)
{
	u32 lum;

	handle->ae->pAE_Apex2Plain(handle->ae, strExpoConv);
	handle->sensor->sen_ctl.sen_SetAEUSecs(handle->sensor, u4USec);
	handle->sensor->sen_ctl.sen_SetAEGain(handle->sensor, u4Gain);
	handle->isp->pHal_AE_SetISPDigitalGain(handle->isp, GAIN_1X);
	wait_ae(handle, 4);
	if (handle->source_type == SOURCE_AE)
		return handle->ae->pAE_GetLumY(handle->ae);
	pCalib_SetStatisticSource(handle);
	pCalib_GetRawStatisticData(handle, handle->pStatistics, CALIB_COLOR_Y, handle->grid_x, handle->grid_y);
	pCalib_GetCenterStatistic(handle, &lum);
	return lum >> 2;
}

static int pCalib_GetISO100(calibration_handle_t *handle, void *pDbgBuf)
{
	const u32 isosv = 5;
	AE_EV_CONV strExpoConv;
	double fEvDiff, fISODiff, fISO100Gain;
	u32 u4USec, u4Gain;
	u32 u4FNum = 0;
	u32 u4CurY;
	u32 lvvalue = 0;
	int result = 0;
	u8 iso100_done;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	iso100_done = 0;
	cfg_setcfgbyenum(DBG_CALI_ISO100_DONE, &iso100_done);
	handle->source_type = SOURCE_AE;
	handle->enable_rawob = TRUE;
	ae_calibration_mode(handle, AE_AVERAGE);
	pCalib_SetIQMode(handle, 0);
	handle->ae->pAE_Pause(handle->ae);
	wait_ae(handle, 3);
	ISP_LOG("[%s]====1/4==== AE OP:Cali, Meter: Avg\n", __FUNCTION__);
	cfg_getcfgbyenum(DBG_CALI_ISO100_IN_LV, &lvvalue);
	cfg_getcfgbyenum(DBG_CALI_ISO100_IN_FNUM, &u4FNum);
	ISP_LOG("[%s]====2/4==== IN_LV:%d, IN_FNUM:%d\n", __FUNCTION__, lvvalue, u4FNum);
	if (lvvalue < 80 || lvvalue > 120) {
		result = 4;
		ISP_LOG("[%s]====err==== Invalid LV:%d (valid between 80~120)\n", __FUNCTION__, lvvalue);
		return result;
	}
	if (u4FNum < 10 || u4FNum > 80) {
		ISP_LOG("[%s]====err==== Invalid FNum:%d (valid between 10~80)\n", __FUNCTION__, u4FNum);
		return result;
	}
	strExpoConv.bRefLV = TRUE;
	strExpoConv.eOption = AE_GEN_TV;
	strExpoConv.strPlainExpo.u4FNumx10 = u4FNum;
	strExpoConv.strPlainExpo.u4ExpoUSec = 4166;
	strExpoConv.strPlainExpo.u4StdISO = 100;
	strExpoConv.strPlainExpo.u4LVx10 = lvvalue;
	if (!handle->use_init_setting)
		cfg_getcfgbyenum(DBG_CALI_ISO100_IN_LV, &strExpoConv.strPlainExpo.u4LVx10);
	ISP_VERBOSE("[%s] FNum:%d, USec:%d, ISO:%d, LVx10:%d\n", __FUNCTION__, strExpoConv.strPlainExpo.u4FNumx10,
		    strExpoConv.strPlainExpo.u4ExpoUSec, strExpoConv.strPlainExpo.u4StdISO,
		    strExpoConv.strPlainExpo.u4LVx10);
	if (strExpoConv.strPlainExpo.u4LVx10 < 80 || strExpoConv.strPlainExpo.u4LVx10 > 120) {
		result = 4;
		ISP_LOG("[%s]====err==== Invalid LV:%d (valid between 80~120)\n", __FUNCTION__,
			strExpoConv.strPlainExpo.u4LVx10);
		return result;
	}
	handle->ae->pAE_Plain2Apex(handle->ae, &strExpoConv);
	iso100_set_expo(handle, &strExpoConv, &u4Gain, &u4USec);
	u4CurY = iso100_get_lum(handle, &strExpoConv, u4Gain, u4USec);
	ISP_VERBOSE("[%s] u4CurY:%d, LV:%d, SV:%d\n", __FUNCTION__, u4CurY, lvvalue, isosv);
	if (u4CurY >= 200) {
		result = 3;
		ISP_VERBOSE("[====u4CurY:%d=================================================]\n", u4CurY);
	} else if (u4CurY == 0) {
		result = 2;
		ISP_VERBOSE("[====u4CurY:%d=================================================]\n", u4CurY);
	} else {
		fEvDiff = log2(47.0 / (int)u4CurY) * 16384.0;
		fISODiff = isosv * 16384 - strExpoConv.strApexExpo.i4SSVxBASE;
		fISO100Gain = (double)(47 * u4Gain) / ((int)u4CurY * pow(2.0, fISODiff / 16384.0));
		handle->strCaliData.i4AVOffset = 0;
		handle->strCaliData.i4BVOffset = log2(47.0 / (int)u4CurY) * 16384.0;
		handle->strCaliData.u4ISO100Gain = fISO100Gain;
		handle->strCaliData.u4MinISO = 102400.0 / fISO100Gain + 0.5;
		handle->ae->pAE_SetCalibrationData(handle->ae, handle->strCaliData);
		ISP_VERBOSE("[%s] u4CurY:%d,  u4Gain:%d, fEvDiff:%f, i4SSVxBASE:%d, fISODiff:%f, fISO100Gain:%f, "
			    "u4MinISO:%d\n",
			    __FUNCTION__, u4CurY, u4Gain, fEvDiff, (int)strExpoConv.strApexExpo.i4SSVxBASE, fISODiff,
			    fISO100Gain, handle->strCaliData.u4MinISO);
		iso100_set_expo(handle, &strExpoConv, &u4Gain, &u4USec);
		iso100_get_lum(handle, &strExpoConv, u4Gain, u4USec);
		ISP_VERBOSE("[%s] u4CurY:%d,  u4Gain:%d, u4USec:%d\n", __FUNCTION__, u4CurY, u4Gain, u4USec);
		result = 0;
	}
	ISP_LOG("[%s]====3/4==== BVOffset:%d, ISO100Gain:%d\n", __FUNCTION__, (int)handle->strCaliData.i4BVOffset,
		handle->strCaliData.u4ISO100Gain);
	cfg_setcfgbyenum(DBG_CALI_ISO100_OUT_AVOFFSET, &handle->strCaliData.i4AVOffset);
	cfg_setcfgbyenum(DBG_CALI_ISO100_OUT_BVOFFSET, &handle->strCaliData.i4BVOffset);
	cfg_setcfgbyenum(DBG_CALI_ISO100_OUT_ISO100GAIN, &handle->strCaliData.u4ISO100Gain);
	cfg_setcfgbyenum(DBG_CALI_ISO100_OUT_MINISO, &handle->strCaliData.u4MinISO);
	ISP_VERBOSE("[%s] Calibration ISO100 Result: avoffset:%d, bvoffset:%d, iso100gain:%d, miniso:%d\n", __FUNCTION__,
		    (int)handle->strCaliData.i4AVOffset, (int)handle->strCaliData.i4BVOffset, handle->strCaliData.u4ISO100Gain,
		    handle->strCaliData.u4MinISO);
	pCalib_SetIQMode(handle, 1);
	if (handle->source_type == SOURCE_AE) {
		handle->ae->pAE_SetOpMode(handle->ae, AE_OP_NORMAL);
		handle->ae->pAE_SetAEWinWgtType(handle->ae, AE_AVERAGE);
	}
	handle->ae->pAE_Resume(handle->ae);
	handle->enable_rawob = FALSE;
	ISP_LOG("[%s]====4/4==== Resume AE\n", __FUNCTION__);
	if (result)
		ISP_VERBOSE("[%s] Calibration ISO100 FAIL %d\n", __FUNCTION__, result);
	else
		ISP_VERBOSE("[%s] Calibration ISO100 Success\n", __FUNCTION__);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA0, &result);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA1, &handle->strCaliData.i4AVOffset);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA2, &handle->strCaliData.i4BVOffset);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA3, &handle->strCaliData.u4ISO100Gain);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA4, &handle->strCaliData.u4MinISO);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA5, &iso100_done);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA6, &iso100_done);
	cfg_setcfgbyenum(DBG_CALI_DBG_DATA7, &iso100_done);
	iso100_done = 1;
	cfg_setcfgbyenum(DBG_CALI_ISO100_DONE, &iso100_done);
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
	return result;
}

static int pCalib_GetAwbTemperatureCurve(calibration_handle_t *handle, u32 lightsource)
{
	u32 sumR, sumG, sumB;
	u32 ratioRG, ratioBG;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	if (lightsource >= handle->awb_lightnum) {
		ISP_VERBOSE("[%s] no light index %d\n", __FUNCTION__, lightsource);
		return -1;
	}
	handle->enable_rawob = TRUE;
	pCalib_WaitAeStable(handle);
	handle->ae->pAE_Pause(handle->ae);
	pCalib_SetStatisticSource(handle);
	pCalib_GetStatistic(handle, CALIB_COLOR_R);
	pCalib_GetCenterStatistic(handle, &sumR);
	pCalib_GetStatistic(handle, CALIB_COLOR_G);
	pCalib_GetCenterStatistic(handle, &sumG);
	pCalib_GetStatistic(handle, CALIB_COLOR_B);
	pCalib_GetCenterStatistic(handle, &sumB);
	if (sumG == 0)
		sumG = 1;
	ratioRG = (sumR << 10) / sumG;
	ratioBG = (sumB << 10) / sumG;
	ISP_VERBOSE("[%s] sumR=%d, sumG=%d, sumB=%d, R/G=%d, B/G=%d\n", __FUNCTION__, sumR, sumG, sumB, ratioRG, ratioBG);
	handle->pAwbLightRG[lightsource] = ratioRG;
	handle->pAwbLightBG[lightsource] = ratioBG;
	handle->ae->pAE_Resume(handle->ae);
	handle->enable_rawob = FALSE;
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
	return 0;
}

static int pCalib_GetAwbWhitePointWindow(calibration_handle_t *handle, u32 lightsource)
{
	u32 *prstat, *pgstat, *pbstat;
	u32 index = 0;
	u16 x, y;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	if (lightsource >= handle->awb_lightnum) {
		ISP_VERBOSE("[%s] no light index %d\n", __FUNCTION__, lightsource);
		return -1;
	}
	prstat = IspSysCalloc(handle->grid_x * handle->grid_y, sizeof(u32));
	if (prstat == NULL) {
		ISP_VERBOSE("[%s] mem locate R statistic fail\n", __FUNCTION__);
		return -1;
	}
	pgstat = IspSysCalloc(handle->grid_x * handle->grid_y, sizeof(u32));
	if (pgstat == NULL) {
		ISP_VERBOSE("[%s] mem locate G statistic fail\n", __FUNCTION__);
		return -1;
	}
	pbstat = IspSysCalloc(handle->grid_x * handle->grid_y, sizeof(u32));
	if (pbstat == NULL) {
		ISP_VERBOSE("[%s] mem locate R statistic fail\n", __FUNCTION__);
		return -1;
	}
	handle->enable_rawob = TRUE;
	pCalib_WaitAeStable(handle);
	handle->ae->pAE_Pause(handle->ae);
	pCalib_SetStatisticSource(handle);
	pCalib_GetStatisticTable(handle, CALIB_COLOR_R, prstat);
	pCalib_GetStatisticTable(handle, CALIB_COLOR_G, pgstat);
	pCalib_GetStatisticTable(handle, CALIB_COLOR_B, pbstat);
	ISP_VERBOSE("[Light Source %d]\n", lightsource);
	ISP_VERBOSE("R/G,B/G\n");
	for (y = 0; y < handle->grid_y; y++) {
		for (x = 0; x < handle->grid_x; x++) {
			if (pgstat[index] == 0)
				pgstat[index] = 1;
			prstat[index] = (prstat[index] << 10) / pgstat[index];
			pbstat[index] = (pbstat[index] << 10) / pgstat[index];
			ISP_VERBOSE("%d,%d\n", prstat[index], pbstat[index]);
			index++;
		}
	}
	ISP_VERBOSE("[End]\n");
	handle->ae->pAE_Resume(handle->ae);
	handle->enable_rawob = FALSE;
	IspSysFree(prstat);
	IspSysFree(pgstat);
	IspSysFree(pbstat);
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
	return 0;
}

/* Average difference of a pixel to its neighbours of the same colour. */
static int pCalib_GetPixelDiffValue(calibration_handle_t *handle, u32 *diffvalue, u32 colortype, u32 posx, u32 posy)
{
	static const s32 nbr_rb[8][2] = {{-2, -2}, {0, -2}, {2, -2}, {-2, 0}, {2, 0}, {-2, 2}, {0, 2}, {2, 2}};
	static const s32 nbr_g[8][2] = {{0, -2}, {1, -1}, {2, 0}, {1, 1}, {0, 2}, {-1, 1}, {-2, 0}, {-1, -1}};
	const s32 (*nbr)[2] = colortype ? nbr_rb : nbr_g;
	u16 *raw_addr = (u16 *)g_CalibMemInfo[0].pVirAddr;
	u32 width = calib_singleton->pSupportRes->width;
	u32 height = calib_singleton->pSupportRes->height;
	u32 rawvalue = raw_addr[posy * width + posx];
	u32 neighbornum = 0;
	u32 diffavg = 0;
	u32 index;
	s32 x, y;
	int diff;

	for (index = 0; index < 8; index++) {
		x = posx + nbr[index][0];
		y = posy + nbr[index][1];
		if (x < 0 || y < 0 || (u32)x >= width || (u32)y >= height)
			continue;
		diff = rawvalue - raw_addr[y * width + x];
		diffavg += ABS(diff);
		neighbornum++;
	}
	if (neighbornum == 0) {
		ERR("[%s] (%d,%d) no neighbor\n", __FUNCTION__, posx, posy);
		*diffvalue = 0;
		return -1;
	}
	*diffvalue = diffavg / neighbornum;
	return 0;
}

static int pCalib_GetDpcDarkPixels(calibration_handle_t *handle, CALIB_DPC_CFG *dpc_setting, void *pDbgBuf)
{
	u32 width, height;
	u32 color_start, color_type;
	u32 expotime, gain;
	u32 rawvalue, diffvalue;
	u32 raw_max = 0;
	u32 raw_min;
	u32 diff_max = 0;
	u32 diff_min = 0x2000;
	u32 defectnum = 0;
	INTP_LUT strOrigTarget;
	INTP_LUT strTarget;
	u32 x, y;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	dpc_setting->raw_thd = 10;
	dpc_setting->diff_thd = 5;
	handle->ae->pAE_GetTarget(handle->ae, &strOrigTarget);
	memset(&strTarget, 0, sizeof(strTarget));
	strTarget.u2NumOfPoints = 1;
	strTarget.i4Y[0] = 200;
	handle->ae->pAE_SetTarget(handle->ae, &strTarget);
	wait_vend(handle, 4);
	pCalib_WaitAeStable(handle);
	pCalib_SetIQMode(handle, 0);
	handle->sensor->sen_ctl.sen_GetAEUSecs(handle->sensor, &expotime);
	handle->sensor->sen_ctl.sen_GetAEGain(handle->sensor, &gain);
	wait_vend(handle, 2);
	pCalib_SaveSensorRaw(handle->sensor, TRUE, 10);
	ISP_VERBOSE("[%s] raw_thd=%d, diff_thd=%d, expotime=%d, gain=%d\n", __FUNCTION__, dpc_setting->raw_thd,
		    dpc_setting->diff_thd, expotime, gain);
	raw_min = handle->raw_max;
	color_start = handle->sensor->bayer_id == BAYER_RG || handle->sensor->bayer_id == BAYER_BG;
	width = calib_singleton->pSupportRes->width;
	height = calib_singleton->pSupportRes->height;
	ISP_VERBOSE("[x,y,dark pixel]\n");
	for (y = 0; y < height; y++) {
		color_type = color_start;
		for (x = 0; x < width; x++) {
			rawvalue = ((u16 *)g_CalibMemInfo[0].pVirAddr)[y * width + x];
			pCalib_GetPixelDiffValue(handle, &diffvalue, color_type, x, y);
			color_type ^= 1;
			raw_max = MAX2(raw_max, rawvalue);
			raw_min = MIN2(raw_min, rawvalue);
			diff_max = MAX2(diff_max, diffvalue);
			diff_min = MIN2(diff_min, diffvalue);
			if (defectnum >= DPC_TBL_MAX) {
				ERR("[%s] defect pixels exceed %d, num = %d\n", __FUNCTION__, DPC_TBL_MAX, defectnum);
				break;
			}
			if (rawvalue < dpc_setting->raw_thd || diffvalue > dpc_setting->diff_thd) {
				ISP_VERBOSE("%d,%d,%d\n", x, y, rawvalue);
				handle->static_dpc_dark_tbl[defectnum][0] = x;
				handle->static_dpc_dark_tbl[defectnum][1] = y;
				defectnum++;
			}
		}
		if (defectnum >= DPC_TBL_MAX)
			break;
		color_start ^= 1;
	}
	ISP_VERBOSE("[%s] raw  max, min = %d, %d\n", __FUNCTION__, raw_max, raw_min);
	ISP_VERBOSE("[%s] diff max, min = %d, %d\n", __FUNCTION__, diff_max, diff_min);
	ISP_VERBOSE("[end]\n");
	pCalib_SetIQMode(handle, 1);
	handle->ae->pAE_SetTarget(handle->ae, &strOrigTarget);
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
	return 0;
}

static int pCalib_GetDpcBrightPixels(calibration_handle_t *handle, CALIB_DPC_CFG *dpc_setting, void *pDbgBuf)
{
	u32 width, height;
	u32 color_start, color_type;
	u32 expotime, gain;
	u32 rawvalue, diffvalue;
	u32 raw_max = 0;
	u32 raw_min;
	u32 diff_max = 0;
	u32 diff_min = 0x2000;
	u32 defectnum = 0;
	u32 x, y;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	dpc_setting->raw_thd = 200;
	dpc_setting->diff_thd = 10;
	pCalib_SetIQMode(handle, 0);
	color_start = handle->sensor->bayer_id == BAYER_RG || handle->sensor->bayer_id == BAYER_BG;
	width = calib_singleton->pSupportRes->width;
	height = calib_singleton->pSupportRes->height;
	handle->sensor->sen_ctl.sen_SetAEUSecs(handle->sensor, 33333);
	handle->sensor->sen_ctl.sen_SetAEGain(handle->sensor, GAIN_1X);
	handle->sensor->sen_ctl.sen_GetAEUSecs(handle->sensor, &expotime);
	handle->sensor->sen_ctl.sen_GetAEGain(handle->sensor, &gain);
	wait_vend(handle, 2);
	pCalib_SaveSensorRaw(handle->sensor, TRUE, 10);
	ISP_VERBOSE("[%s] raw_thd=%d, diff_thd=%d, expotime=%d, gain=%d\n", __FUNCTION__, dpc_setting->raw_thd,
		    dpc_setting->diff_thd, expotime, gain);
	raw_min = handle->raw_max;
	ISP_VERBOSE("[x,y,bright pixel]\n");
	for (y = 0; y < height; y++) {
		color_type = color_start;
		for (x = 0; x < width; x++) {
			rawvalue = ((u16 *)g_CalibMemInfo[0].pVirAddr)[y * width + x];
			pCalib_GetPixelDiffValue(handle, &diffvalue, color_type, x, y);
			color_type ^= 1;
			raw_max = MAX2(raw_max, rawvalue);
			raw_min = MIN2(raw_min, rawvalue);
			diff_max = MAX2(diff_max, diffvalue);
			diff_min = MIN2(diff_min, diffvalue);
			if (rawvalue > dpc_setting->raw_thd || diffvalue > dpc_setting->diff_thd) {
				ISP_VERBOSE("%d,%d,%d\n", x, y, rawvalue);
				handle->static_dpc_hot_tbl[defectnum][0] = x;
				handle->static_dpc_hot_tbl[defectnum][1] = y;
				defectnum++;
			}
			if (defectnum >= DPC_TBL_MAX) {
				ERR("[%s] defect pixels exceed %d\n", __FUNCTION__, DPC_TBL_MAX);
				break;
			}
		}
		if (defectnum >= DPC_TBL_MAX)
			break;
		color_start ^= 1;
	}
	ISP_VERBOSE("[%s] raw  max, min = %d, %d\n", __FUNCTION__, raw_max, raw_min);
	ISP_VERBOSE("[%s] diff max, min = %d, %d\n", __FUNCTION__, diff_max, diff_min);
	ISP_VERBOSE("[end]\n");
	pCalib_SetIQMode(handle, 1);
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
	return 0;
}

static int pCalib_GainStable(calibration_handle_t *handle, u32 gain)
{
	const u32 tblnum = 10;
	u32 linearity[100][4];
	u32 real_gain;
	u32 index;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	pCalib_SetIQMode(handle, 0);
	handle->sensor->sen_ctl.sen_SetAEUSecs(handle->sensor, 5000);
	handle->sensor->sen_ctl.sen_SetAEGain(handle->sensor, gain);
	wait_vend(handle, 4);
	for (index = 0; index < tblnum; index++) {
		pCalib_SetStatisticSource(handle);
		pCalib_GetStatistic(handle, CALIB_COLOR_R);
		pCalib_GetCenterStatistic(handle, &linearity[index][1]);
		handle->sensor->sen_ctl.sen_GetAEGain(handle->sensor, &real_gain);
		linearity[index][0] = real_gain;
		pCalib_GetStatistic(handle, CALIB_COLOR_G);
		pCalib_GetCenterStatistic(handle, &linearity[index][2]);
		pCalib_GetStatistic(handle, CALIB_COLOR_B);
		pCalib_GetCenterStatistic(handle, &linearity[index][3]);
	}
	ISP_VERBOSE("Gain, R, G, B\n");
	for (index = 0; index < tblnum; index++)
		ISP_VERBOSE("%d, %d, %d, %d\n", linearity[index][0], linearity[index][1], linearity[index][2],
			    linearity[index][3]);
	pCalib_SetIQMode(handle, 1);
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
	return 0;
}

static int pCalib_GetDebugInfo(calibration_handle_t *handle, void *pDbgBuf)
{
	return 0;
}

static int pCalib_GetDebugInfoByItem(calibration_handle_t *handle, void *pDbgBuf, u32 u4Item)
{
	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	switch (u4Item) {
	case DBG_CALI_MINGAIN_OUT_MIN_GAIN:
		cameraFillDebugBuffer(pDbgBuf, u4Item, &handle->min_gain_cfg.min_gain);
		break;
	case DBG_CALI_DBG_DATA0:
	case DBG_CALI_DBG_DATA1:
	case DBG_CALI_DBG_DATA2:
	case DBG_CALI_DBG_DATA3:
	case DBG_CALI_DBG_DATA4:
	case DBG_CALI_DBG_DATA5:
	case DBG_CALI_DBG_DATA6:
	case DBG_CALI_DBG_DATA7:
		cameraFillDebugBuffer(pDbgBuf, u4Item, &handle->dbgData[u4Item - DBG_CALI_DBG_DATA0]);
		break;
	default:
		break;
	}
	return 0;
}

/* Writes the 256 defect positions to the hardware table and reads them back. */
static int write_sdc_table(calibration_handle_t *handle, const ISP_CALI_INFO *info)
{
	ISP_CALI_INFO readback[SDC_TBL_MAX];
	u16 pTable[SDC_TBL_MAX * 2];
	int ret = eSDC_CALI_OK;
	int i, j, idx;

	ISP_VERBOSE("[%s] Set SDC data from dram to sram - Start\n", "pCalib_SetDebugInfoByItem");
	memset(pTable, 0, sizeof(pTable));
	for (i = 0; i < SDC_TBL_MAX; i++) {
		pTable[i * 2] = info[i].x;
		pTable[i * 2 + 1] = info[i].y;
	}
	handle->isp->pHal_MLoadTableSet(handle->isp, eMLOAD_ID_DP_TBL, pTable);
	handle->isp->pHal_MLoadApply(handle->isp);
	handle->isp->pHal_WaitMloadDone(handle->isp, 5000);
	for (i = 0; i < 4; i++)
		handle->isp->pHal_WaitVStartSR(handle->isp, 1000);
	ISP_VERBOSE("[%s] Set SDC data from dram to sram - Done\n", "pCalib_SetDebugInfoByItem");
	ISP_VERBOSE("[%s] Verify SDC table data from menuload - Start\n", "pCalib_SetDebugInfoByItem");
	memset(readback, 0, sizeof(readback));
	ISP_VERBOSE("[%s] Read menuload calibration SDC table[%d] = %s Start\n", "pCalib_SetDebugInfoByItem",
		    eMLOAD_ID_DP_TBL, "eMLOAD_ID_DP_TBL");
	handle->pCalib_GetSDCData(handle, readback);
	ISP_VERBOSE("[%s] Read menuload calibration SDC table[%d] = %s End\n", "pCalib_SetDebugInfoByItem",
		    eMLOAD_ID_DP_TBL, "eMLOAD_ID_DP_TBL");
	for (i = 0; i < 4; i++) {
		for (j = 0; j < SDC_CHANNEL_MAX; j++) {
			idx = i * SDC_CHANNEL_MAX + j;
			if (readback[idx].x != info[idx].x || readback[idx].y != info[idx].y) {
				ret = eSDC_CALI_SET_SDC_DATA_AND_MENULOAD_NON_EQUAL;
				ISP_VERBOSE("[%s] Check SDC menuload is non-equal. (ERROR)",
					    "pCalib_SetDebugInfoByItem");
				break;
			}
		}
		ISP_VERBOSE("[%s] Check SDC menuload is equal. (SUCCESS)", "pCalib_SetDebugInfoByItem");
	}
	ISP_VERBOSE("[%s] Verify SDC table data from menuload - End\n", "pCalib_SetDebugInfoByItem");
	return ret;
}

/* Fills the mixed table: per colour the first part from the white table, the rest from the black one. */
static void mix_sdc_tables(SDC_CALI_DATAv2 *data)
{
	u8 ratio = MIN2(data->param.uMixerRatio, 100);
	u16 white_num, black_num;
	int i;

	data->param.uMixerRatio = ratio;
	white_num = (u16)(ratio / 100.0f * SDC_CHANNEL_MAX);
	black_num = SDC_CHANNEL_MAX - white_num;
	if (white_num == SDC_CHANNEL_MAX) {
		memcpy(data->sdc_mixer_table, data->sdc_white_table, sizeof(data->sdc_mixer_table));
	} else if (black_num == SDC_CHANNEL_MAX) {
		memcpy(data->sdc_mixer_table, data->sdc_black_table, sizeof(data->sdc_mixer_table));
	} else {
		for (i = 0; i < SDC_TBL_MAX; i += SDC_CHANNEL_MAX) {
			memcpy(&data->sdc_mixer_table[i], &data->sdc_white_table[i],
			       white_num * sizeof(ISP_CALI_INFO));
			memcpy(&data->sdc_mixer_table[i + white_num], &data->sdc_black_table[i],
			       black_num * sizeof(ISP_CALI_INFO));
		}
	}
	qsort(data->sdc_mixer_table, SDC_TBL_MAX, sizeof(ISP_CALI_INFO), compareDpcCoordinate);
}

static void copy_lsc_tables(IQ_ALSC_CFG *alsc, const calibration_handle_t *handle)
{
	memcpy(alsc->data + ALSC_R_OFFSET, handle->lsc_data.pRgain, LSC_TBL_BYTES);
	memcpy(alsc->data + ALSC_G_OFFSET, handle->lsc_data.pGgain, LSC_TBL_BYTES);
	memcpy(alsc->data + ALSC_B_OFFSET, handle->lsc_data.pBgain, LSC_TBL_BYTES);
}

static int pCalib_SetDebugInfoByItem(calibration_handle_t *handle, void *pDbgBuf, u32 u4Item)
{
	SDC_CALI_DATAv2 *sdc = pDbgBuf;
	CALIB_DPC_CFG dpcsetting;
	IQ_ALSC_CFG alsc;
	int ret = 0;
	u8 tid = 0;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	if (InitImageBuffer() != 0) {
		ERR("[%s] Init HW image buffer fail\n", __FUNCTION__);
		return -1;
	}
	InitStatistBuffer(handle);
	switch (u4Item) {
	case DBG_CALI_MINGAIN_F_CALC:
		handle->pCalib_GetMinSaturationGain(handle, pDbgBuf);
		handle->sensor->sen_ctl.sen_setCaliData_mingain(handle->sensor, handle->min_gain_cfg.min_gain);
		cfg_setcfgbyenum(DBG_cali_sensor_mingain, &handle->min_gain_cfg.min_gain);
		break;
	case DBG_CALI_SENSORLIN_F_SHUTTER_CALC:
		handle->pCalib_ShutterLinearity(handle, pDbgBuf);
		break;
	case DBG_CALI_SENSORLIN_F_GAIN_CALC:
		handle->pCalib_GainLinearity(handle, pDbgBuf);
		handle->sensor->sen_ctl.sen_setCaliData_gain_linearity(handle->sensor, handle->pGainRemove,
								       handle->remove_num);
		break;
	case DBG_CALI_ISO100_F_CALC:
		ret = handle->pCalib_GetISO100(handle, pDbgBuf);
		handle->ae->pAE_SetCalibrationData(handle->ae, handle->strCaliData);
		break;
	case DBG_CALI_OBC_F_CALC:
		handle->pCalib_GetOBLevel(handle, pDbgBuf);
		handle->pCalib_API_Cali_OBC_Apply(handle, handle->iq, handle->ob_data.r_value, handle->ob_data.gr_value,
						  handle->ob_data.gb_value, handle->ob_data.b_value);
		break;
	case DBG_CALI_DPC_OUT_VAL:
		ret = write_sdc_table(handle, pDbgBuf);
		break;
	case DBG_CALI_DPC_F_HOT_CALC:
	case DBG_CALI_DPC_F_DARK_CALC:
		handle->pCalib_GetDpcDarkPixels(handle, &dpcsetting, pDbgBuf);
		break;
	case DBG_CALI_SDC_F_CALC:
		if (sdc->param.eItem == eSDC_CALI_MIXER) {
			ret = handle->pCalib_GetSDCPara(handle, &sdc->param);
			mix_sdc_tables(sdc);
		} else {
			handle->pCalib_CalculateSDC(handle);
			if (sdc->param.eItem == eSDC_CALI_WHITE)
				handle->pCalib_GetCalcSDCResult(handle, sdc->sdc_white_table);
			else if (sdc->param.eItem == eSDC_CALI_BLACK)
				handle->pCalib_GetCalcSDCResult(handle, sdc->sdc_black_table);
			ret = handle->pCalib_GetSDCPara(handle, &sdc->param);
		}
		break;
	case DBG_CALI_ALSC_F_CALC:
		InitLSCBuffer(handle);
		handle->pCalib_GetLscGain(handle, NULL);
		copy_lsc_tables(&alsc, handle);
		if (!handle->use_init_setting)
			cfg_getcfgbyenum(DBG_CALI_ALSC_IN_TID, &tid);
		handle->isp->pHal_CaliALSC_Update(handle->isp, &alsc, tid);
		FreeLSCBuffer(handle);
		break;
	default:
		break;
	}
	FreeImageBuffer();
	FreeStatistBuffer(handle);
	return ret;
}

static int pCalib_GetParamFromCfg(calibration_handle_t *handle)
{
	return 0;
}

static int pCalib_SetParamToCfg(calibration_handle_t *handle)
{
	return 0;
}

int pCalib_API_Cali_Set_MinGain(calibration_handle_t *handle, MS_U32 in_init_shutter, MS_U16 in_gain_base,
				MS_U8 in_gain_interval, MS_U16 *out_min_gain)
{
	cfg_setcfgbyenum(DBG_CALI_MINGAIN_IN_INIT_SHUTTER, &in_init_shutter);
	cfg_setcfgbyenum(DBG_CALI_MINGAIN_IN_GAIN_BASE, &in_gain_base);
	cfg_setcfgbyenum(DBG_CALI_MINGAIN_IN_GAIN_INTERVAL, &in_gain_interval);
	handle->pCalib_SetDebugInfoByItem(handle, NULL, DBG_CALI_MINGAIN_F_CALC);
	cfg_getcfgbyenum(DBG_CALI_MINGAIN_OUT_MIN_GAIN, out_min_gain);
	return 0;
}

int pCalib_API_Cali_Get_MinGain(calibration_handle_t *handle, MS_U32 *in_init_shutter, MS_U16 *in_gain_base,
				MS_U8 *in_gain_interval, MS_U16 *out_min_gain)
{
	cfg_getcfgbyenum(DBG_CALI_MINGAIN_IN_INIT_SHUTTER, in_init_shutter);
	cfg_getcfgbyenum(DBG_CALI_MINGAIN_IN_GAIN_BASE, in_gain_base);
	cfg_getcfgbyenum(DBG_CALI_MINGAIN_IN_GAIN_INTERVAL, in_gain_interval);
	cfg_getcfgbyenum(DBG_CALI_MINGAIN_OUT_MIN_GAIN, out_min_gain);
	return 0;
}

int pCalib_API_Cali_MinGain_Apply(calibration_handle_t *handle, MS_U16 *out_min_gain)
{
	handle->pCalib_SetDebugInfoByItem(handle, NULL, DBG_CALI_MINGAIN_OUT_MIN_GAIN);
	cfg_getcfgbyenum(DBG_CALI_MINGAIN_OUT_MIN_GAIN, out_min_gain);
	return 0;
}

int pCalib_API_Cali_Set_ShutterLinearity(calibration_handle_t *handle, MS_U32 *in_shutter_step,
					 MS_U32 *out_linearity_info)
{
	cfg_setcfgbyenum(DBG_CALI_SENSORLIN_IN_SHUTTER_STEP, in_shutter_step);
	handle->pCalib_SetDebugInfoByItem(handle, NULL, DBG_CALI_SENSORLIN_F_SHUTTER_CALC);
	cfg_getcfgbyenum(DBG_CALI_SENSORLIN_OUT_LINEARITY_INFO, out_linearity_info);
	return 0;
}

int pCalib_API_Cali_Get_ShutterLinearity(calibration_handle_t *handle, MS_U32 *in_shutter_step,
					 MS_U32 *out_linearity_info)
{
	cfg_getcfgbyenum(DBG_CALI_SENSORLIN_IN_SHUTTER_STEP, in_shutter_step);
	cfg_getcfgbyenum(DBG_CALI_SENSORLIN_OUT_LINEARITY_INFO, out_linearity_info);
	return 0;
}

int pCalib_API_Cali_ShutterLinearity_Apply(calibration_handle_t *handle, MS_U32 *out_linearity_info)
{
	return 0;
}

int pCalib_API_Cali_Set_GainLinearity(calibration_handle_t *handle, MS_U32 in_init_shutter, MS_U32 *in_gain_step,
				      MS_U16 in_linearity_thd, MS_U16 in_max_y, MS_U32 *out_linearity_info,
				      MS_U16 *out_gain_skip)
{
	cfg_setcfgbyenum(DBG_CALI_SENSORLIN_IN_INIT_SHUTTER, &in_init_shutter);
	cfg_setcfgbyenum(DBG_CALI_SENSORLIN_IN_GAIN_STEP, in_gain_step);
	cfg_setcfgbyenum(DBG_CALI_SENSORLIN_IN_LINEARITY_THD, &in_linearity_thd);
	cfg_setcfgbyenum(DBG_CALI_SENSORLIN_IN_MAX_Y, &in_max_y);
	handle->pCalib_SetDebugInfoByItem(handle, NULL, DBG_CALI_SENSORLIN_F_GAIN_CALC);
	cfg_getcfgbyenum(DBG_CALI_SENSORLIN_OUT_LINEARITY_INFO, out_linearity_info);
	cfg_getcfgbyenum(DBG_CALI_SENSORLIN_OUT_GAIN_SKIP, out_gain_skip);
	return 0;
}

int pCalib_API_Cali_Get_GainLinearity(calibration_handle_t *handle, MS_U32 *in_init_shutter, MS_U32 *in_gain_step,
				      MS_U16 *in_linearity_thd, MS_U16 *in_max_y, MS_U32 *out_linearity_info,
				      MS_U16 *out_gain_skip)
{
	cfg_getcfgbyenum(DBG_CALI_SENSORLIN_IN_INIT_SHUTTER, in_init_shutter);
	cfg_getcfgbyenum(DBG_CALI_SENSORLIN_IN_GAIN_STEP, in_gain_step);
	cfg_getcfgbyenum(DBG_CALI_SENSORLIN_IN_LINEARITY_THD, in_linearity_thd);
	cfg_getcfgbyenum(DBG_CALI_SENSORLIN_IN_MAX_Y, in_max_y);
	cfg_getcfgbyenum(DBG_CALI_SENSORLIN_OUT_LINEARITY_INFO, out_linearity_info);
	cfg_getcfgbyenum(DBG_CALI_SENSORLIN_OUT_GAIN_SKIP, out_gain_skip);
	return 0;
}

int pCalib_API_Cali_GainLinearity_Apply(calibration_handle_t *handle, MS_U32 *out_linearity_info,
					MS_U16 *out_gain_skip)
{
	handle->pCalib_SetDebugInfoByItem(handle, NULL, DBG_CALI_SENSORLIN_OUT_LINEARITY_INFO);
	cfg_getcfgbyenum(DBG_CALI_SENSORLIN_OUT_LINEARITY_INFO, out_linearity_info);
	cfg_getcfgbyenum(DBG_CALI_SENSORLIN_OUT_GAIN_SKIP, out_gain_skip);
	return 0;
}

int pCalib_API_Cali_Set_ISO100(calibration_handle_t *handle, MS_U16 in_shutter, MS_U16 in_iso, MS_U16 in_lv,
			       MS_U16 in_luma, MS_U16 in_luma_thd, MS_S32 *out_avoffset, MS_S32 *out_bvoffset,
			       MS_U32 *out_iso100gain, MS_U32 *out_miniso)
{
	int ret = 0;

	cfg_setcfgbyenum(DBG_CALI_ISO100_IN_SHUTTER, &in_shutter);
	cfg_setcfgbyenum(DBG_CALI_ISO100_IN_ISO, &in_iso);
	cfg_setcfgbyenum(DBG_CALI_ISO100_IN_LV, &in_lv);
	cfg_setcfgbyenum(DBG_CALI_ISO100_IN_LUMA, &in_luma);
	cfg_setcfgbyenum(DBG_CALI_ISO100_IN_LUMA_THD, &in_luma_thd);
	if (handle->pCalib_SetDebugInfoByItem(handle, NULL, DBG_CALI_ISO100_F_CALC) != 0)
		ret = -1;
	cfg_getcfgbyenum(DBG_CALI_ISO100_OUT_AVOFFSET, out_avoffset);
	cfg_getcfgbyenum(DBG_CALI_ISO100_OUT_BVOFFSET, out_bvoffset);
	cfg_getcfgbyenum(DBG_CALI_ISO100_OUT_ISO100GAIN, out_iso100gain);
	cfg_getcfgbyenum(DBG_CALI_ISO100_OUT_MINISO, out_miniso);
	ISP_LOG("[%s] BVOffset:%d, ISO100:%d\n", __FUNCTION__, (int)*out_bvoffset, (int)*out_iso100gain);
	return ret;
}

int pCalib_API_Cali_Get_ISO100(calibration_handle_t *handle, MS_U16 *in_shutter, MS_U16 *in_iso, MS_U16 *in_lv,
			       MS_U16 *in_luma, MS_U16 *in_luma_thd, MS_S32 *out_avoffset, MS_S32 *out_bvoffset,
			       MS_U32 *out_iso100gain, MS_U32 *out_miniso)
{
	cfg_getcfgbyenum(DBG_CALI_ISO100_IN_SHUTTER, in_shutter);
	cfg_getcfgbyenum(DBG_CALI_ISO100_IN_ISO, in_iso);
	cfg_getcfgbyenum(DBG_CALI_ISO100_IN_LV, in_lv);
	cfg_getcfgbyenum(DBG_CALI_ISO100_IN_LUMA, in_luma);
	cfg_getcfgbyenum(DBG_CALI_ISO100_IN_LUMA_THD, in_luma_thd);
	cfg_getcfgbyenum(DBG_CALI_ISO100_OUT_AVOFFSET, out_avoffset);
	cfg_getcfgbyenum(DBG_CALI_ISO100_OUT_BVOFFSET, out_bvoffset);
	cfg_getcfgbyenum(DBG_CALI_ISO100_OUT_ISO100GAIN, out_iso100gain);
	cfg_getcfgbyenum(DBG_CALI_ISO100_OUT_MINISO, out_miniso);
	return 0;
}

int pCalib_API_Cali_Set_BV(calibration_handle_t *handle, MS_U16 in_lvx10, MS_U16 in_fnum, MS_S32 *out_avoffset,
			   MS_S32 *out_bvoffset, MS_U32 *out_iso100gain)
{
	int ret;

	cfg_setcfgbyenum(DBG_CALI_ISO100_IN_LV, &in_lvx10);
	cfg_setcfgbyenum(DBG_CALI_ISO100_IN_FNUM, &in_fnum);
	ret = handle->pCalib_SetDebugInfoByItem(handle, NULL, DBG_CALI_ISO100_F_CALC);
	cfg_getcfgbyenum(DBG_CALI_ISO100_OUT_AVOFFSET, out_avoffset);
	cfg_getcfgbyenum(DBG_CALI_ISO100_OUT_BVOFFSET, out_bvoffset);
	cfg_getcfgbyenum(DBG_CALI_ISO100_OUT_ISO100GAIN, out_iso100gain);
	return ret;
}

int pCalib_API_Cali_Get_BV(calibration_handle_t *handle, MS_S32 *out_avoffset, MS_S32 *out_bvoffset,
			   MS_U32 *out_iso100gain)
{
	cfg_getcfgbyenum(DBG_CALI_ISO100_OUT_AVOFFSET, out_avoffset);
	cfg_getcfgbyenum(DBG_CALI_ISO100_OUT_BVOFFSET, out_bvoffset);
	cfg_getcfgbyenum(DBG_CALI_ISO100_OUT_ISO100GAIN, out_iso100gain);
	return 0;
}

int pCalib_API_Cali_Set_OBC(calibration_handle_t *handle, MS_U16 in_target, MS_U16 *in_wei, MS_U16 *out_a,
			    MS_U16 *out_b, MS_U16 *out_ob_r, MS_U16 *out_ob_gr, MS_U16 *out_ob_gb, MS_U16 *out_ob_b)
{
	cfg_setcfgbyenum(DBG_CALI_OBC_IN_TARGET, &in_target);
	cfg_setcfgbyenum(DBG_CALI_OBC_IN_WEI, in_wei);
	handle->pCalib_SetDebugInfoByItem(handle, NULL, DBG_CALI_OBC_F_CALC);
	if (out_a != NULL)
		cfg_getcfgbyenum(DBG_CALI_OBC_OUT_A, out_a);
	if (out_b != NULL)
		cfg_getcfgbyenum(DBG_CALI_OBC_OUT_B, out_b);
	if (out_ob_r != NULL)
		*out_ob_r = handle->ob_data.r_value;
	if (out_ob_gr != NULL)
		*out_ob_gr = handle->ob_data.gr_value;
	if (out_ob_gb != NULL)
		*out_ob_gb = handle->ob_data.gb_value;
	if (out_ob_b != NULL)
		*out_ob_b = handle->ob_data.b_value;
	return 0;
}

int pCalib_API_Cali_Get_OBC(calibration_handle_t *handle, MS_U16 *in_target, MS_U16 *in_wei, MS_U16 *out_a,
			    MS_U16 *out_b)
{
	cfg_getcfgbyenum(DBG_CALI_OBC_IN_TARGET, in_target);
	cfg_getcfgbyenum(DBG_CALI_OBC_IN_WEI, in_wei);
	cfg_getcfgbyenum(DBG_CALI_OBC_OUT_A, out_a);
	cfg_getcfgbyenum(DBG_CALI_OBC_OUT_B, out_b);
	return 0;
}

/* Gain that restores the full range after a black level was subtracted; 1x = 0x400. */
static u16 ob_gain(u16 ob)
{
	return 0x400000 / (0x1000 - ob);
}

int pCalib_API_Cali_OBC_Apply(calibration_handle_t *handle, iq_handle_t *iq_handle, MS_U16 out_ob_r, MS_U16 out_ob_gr,
			      MS_U16 out_ob_gb, MS_U16 out_ob_b)
{
	u8 *obc = handle->isp->cali_obc.data;
	OBC_PARA *para;
	int i;

	obc[0] = 1;
	obc[2] = out_ob_r;
	obc[4] = out_ob_gr;
	obc[6] = out_ob_gb;
	obc[8] = out_ob_b;
	*(u16 *)(obc + 10) = ob_gain(out_ob_r);
	*(u16 *)(obc + 12) = ob_gain(out_ob_gr);
	*(u16 *)(obc + 14) = ob_gain(out_ob_gb);
	*(u16 *)(obc + 16) = ob_gain(out_ob_b);
	obc[18] = 0;
	obc[19] = 0;
	obc[20] = 0;
	iq_handle->iq_sub.IQ_OBC = handle->isp->cali_obc;
	for (i = 0; i < IQ_ISO_NUM; i++)
		iq_handle->iq.IQ_OBC[i] = iq_handle->iq_sub.IQ_OBC;
	cfg_setcfgbyenum(DBG_IQ_OBC_EN, obc);
	cfg_setcfgbyenum(DBG_IQ_OBC_R_OFST, obc + 2);
	cfg_setcfgbyenum(DBG_IQ_OBC_GR_OFST, obc + 4);
	cfg_setcfgbyenum(DBG_IQ_OBC_GB_OFST, obc + 6);
	cfg_setcfgbyenum(DBG_IQ_OBC_B_OFST, obc + 8);
	cfg_setcfgbyenum(DBG_IQ_OBC_R_GAIN, obc + 10);
	cfg_setcfgbyenum(DBG_IQ_OBC_GR_GAIN, obc + 12);
	cfg_setcfgbyenum(DBG_IQ_OBC_GB_GAIN, obc + 14);
	cfg_setcfgbyenum(DBG_IQ_OBC_B_GAIN, obc + 16);
	cfg_setcfgbyenum(DBG_IQ_OBC_DITHER_EN, obc + 18);
	if (!iq_handle->IQAPI20.OBC.APIen) {
		for (i = 0; i < IQ_ISO_NUM; i++) {
			iq_handle->iq_api20.OBC[i].data[2] = obc[2];
			iq_handle->iq_api20.OBC[i].data[4] = obc[4];
			iq_handle->iq_api20.OBC[i].data[6] = obc[6];
			iq_handle->iq_api20.OBC[i].data[8] = obc[8];
			para = &iq_handle->IQAPI20.OBC.paraAPI_A.paraAPI[i];
			para->u16ValR = iq_handle->isp->cali_obc.data[2];
			para->u16ValGr = iq_handle->isp->cali_obc.data[4];
			para->u16ValGb = iq_handle->isp->cali_obc.data[6];
			para->u16ValB = iq_handle->isp->cali_obc.data[8];
		}
		para = &iq_handle->IQAPI20.OBC.paraAPI_M.paraAPI;
		para->u16ValR = iq_handle->isp->cali_obc.data[2];
		para->u16ValGr = iq_handle->isp->cali_obc.data[4];
		para->u16ValGb = iq_handle->isp->cali_obc.data[6];
		para->u16ValB = iq_handle->isp->cali_obc.data[8];
	}
	ISP_VERBOSE("[%s] [IQ_OBC_EN               = %d\n", __FUNCTION__, obc[0]);
	ISP_VERBOSE("[%s] [IQ_OBC_R_OFST        = %d\n", __FUNCTION__, obc[2]);
	ISP_VERBOSE("[%s] [IQ_OBC_GR_OFST      = %d\n", __FUNCTION__, obc[4]);
	ISP_VERBOSE("[%s] [IQ_OBC_GB_OFST    = %d\n", __FUNCTION__, obc[6]);
	ISP_VERBOSE("[%s] [IQ_OBC_B_OFST      = %d\n", __FUNCTION__, obc[8]);
	ISP_VERBOSE("[%s] [IQ_OBC_R_GAIN      = %d\n", __FUNCTION__, *(u16 *)(obc + 10));
	ISP_VERBOSE("[%s] [IQ_OBC_GR_GAIN      = %d\n", __FUNCTION__, *(u16 *)(obc + 12));
	ISP_VERBOSE("[%s] [IQ_OBC_GB_GAIN      = %d\n", __FUNCTION__, *(u16 *)(obc + 14));
	ISP_VERBOSE("[%s] [IQ_OBC_B_GAIN      = %d\n", __FUNCTION__, *(u16 *)(obc + 16));
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
	return 0;
}

int pCalib_API_Cali_Set_ALSC(calibration_handle_t *handle, u8 tid, u32 target, u16 ob_a, u8 *ratio)
{
	u16 ob_b;

	ob_a = MIN2(ob_a, 0xff);
	ob_b = ob_gain(ob_a);
	cfg_setcfgbyenum(DBG_CALI_OBC_OUT_A, &ob_a);
	cfg_setcfgbyenum(DBG_CALI_OBC_OUT_B, &ob_b);
	cfg_setcfgbyenum(DBG_CALI_ALSC_IN_OB_A, &ob_a);
	cfg_setcfgbyenum(DBG_CALI_ALSC_IN_CALI_TARGET, &target);
	cfg_setcfgbyenum(DBG_CALI_ALSC_IN_TID, &tid);
	cfg_setcfgbyenum(DBG_CALI_ALSC_IN_RATIO, ratio);
	handle->pCalib_SetDebugInfoByItem(handle, NULL, DBG_CALI_ALSC_F_CALC);
	return 0;
}

/* The three tables must be calibrated in rising order of colour temperature. */
static bool alsc_cct_in_order(const ALSC_CALI_DATAv2 *data, u8 tid, u16 cct)
{
	int i;

	for (i = 0; i < ALSC_CCT_NUM; i++) {
		if (!(data->uFlag & (1 << i)))
			continue;
		if (i < tid && cct <= data->u2CCT[i])
			return FALSE;
		if (i > tid && cct >= data->u2CCT[i])
			return FALSE;
	}
	return TRUE;
}

int pCalib_API_Cali_Set_ALSC_v2(calibration_handle_t *handle, ALSC_CALI_CTRL *param, ALSC_CALI_DATAv2 *data)
{
	u16 cct;
	u16 ob_a;
	u16 ob_b;

	if (InitImageBuffer() != 0) {
		ERR("[%s] Init HW image buffer fail\n", __FUNCTION__);
		return -1;
	}
	InitStatistBuffer(handle);
	cct = AlgoMgr_GetColorTemp();
	printf("[ALSC_Cali]========CCT=%d  ========\n", cct);
	if (param->uTid >= ALSC_CCT_NUM) {
		printf("[Error][ALSC_Cali] Error using tid=%d !! Please check the tid setting !!\n", param->uTid);
		return -1;
	}
	if (!alsc_cct_in_order(data, param->uTid, cct)) {
		printf("[Error][ALSC_Cali] Error at tid=%d !! Not follow the CCT order !!\n", param->uTid);
		return -1;
	}
	ob_a = param->u2OB;
	ob_b = ob_gain(ob_a);
	cfg_setcfgbyenum(DBG_CALI_OBC_OUT_A, &ob_a);
	cfg_setcfgbyenum(DBG_CALI_OBC_OUT_B, &ob_b);
	cfg_setcfgbyenum(DBG_CALI_ALSC_IN_OB_A, &ob_a);
	cfg_setcfgbyenum(DBG_CALI_ALSC_IN_CALI_TARGET, &param->u4Target);
	cfg_setcfgbyenum(DBG_CALI_ALSC_IN_TID, &param->uTid);
	cfg_setcfgbyenum(DBG_CALI_ALSC_IN_RATIO, param->uRatioTbl);
	InitLSCBuffer(handle);
	handle->pCalib_GetLscGain(handle, NULL);
	memcpy(data->u2Tbl[param->uTid][0], handle->lsc_data.pRgain, LSC_TBL_BYTES);
	memcpy(data->u2Tbl[param->uTid][1], handle->lsc_data.pGgain, LSC_TBL_BYTES);
	memcpy(data->u2Tbl[param->uTid][2], handle->lsc_data.pBgain, LSC_TBL_BYTES);
	FreeLSCBuffer(handle);
	data->param[param->uTid] = *param;
	data->uFlag |= 1 << param->uTid;
	printf("[ALSC_Cali]========  Flag=%d  ========\n", data->uFlag);
	data->u2CCT[param->uTid] = cct;
	FreeImageBuffer();
	FreeStatistBuffer(handle);
	return 0;
}

int pCalib_API_Cali_Get_ALSC(calibration_handle_t *handle, u8 *tid, u32 *target, u16 *ob_a, u8 *ratio)
{
	cfg_getcfgbyenum(DBG_CALI_ALSC_IN_OB_A, ob_a);
	cfg_getcfgbyenum(DBG_CALI_ALSC_IN_RATIO, ratio);
	cfg_getcfgbyenum(DBG_CALI_ALSC_IN_CALI_TARGET, target);
	cfg_getcfgbyenum(DBG_CALI_ALSC_IN_TID, tid);
	return 0;
}

static void load_alsc(IQ_ALSC_CFG *alsc, const ALSC_CALI_DATAv2 *data, int src)
{
	memcpy(alsc->data + ALSC_R_OFFSET, data->u2Tbl[src][0], LSC_TBL_BYTES);
	memcpy(alsc->data + ALSC_G_OFFSET, data->u2Tbl[src][1], LSC_TBL_BYTES);
	memcpy(alsc->data + ALSC_B_OFFSET, data->u2Tbl[src][2], LSC_TBL_BYTES);
	*(u16 *)(alsc->data + ALSC_CCT_OFFSET) = data->u2CCT[src];
}

static void store_alsc_table(u32 id, u16 (*tbl)[LSC_GRID_NUM], int idx, const u8 *src)
{
	cfg_getcfgbyenum(id, tbl);
	memcpy(tbl[idx], src, LSC_TBL_BYTES);
	cfg_setcfgbyenum(id, tbl);
}

/* Colour temperatures without a table of their own get that of a neighbour. */
int pCalib_API_Cali_ALSC_Apply(iq_handle_t *iq_handle, calibration_handle_t *cali_handle, ALSC_CALI_DATAv2 *data)
{
	IQ_ALSC_CFG *alsc = iq_handle->iq.IQ_ALSC;
	u16 alsc_tbl[ALSC_CCT_NUM][LSC_GRID_NUM];
	u16 alsc_cct[ALSC_CCT_NUM];
	u8 flag[ALSC_CCT_NUM];
	int num = 0;
	int i, j;

	for (i = 0; i < ALSC_CCT_NUM; i++) {
		flag[i] = (data->uFlag >> i) & 1;
		num += flag[i];
	}
	if (num == 0) {
		puts("[Error][ALSC_Appy] No useful calibrated data !!");
		return -1;
	}
	for (i = 0; i < ALSC_CCT_NUM; i++) {
		alsc[i].data[0] = 1;
		alsc[i].data[1] = 0;
	}
	if (num == 1) {
		for (i = 0; i < ALSC_CCT_NUM; i++)
			if (flag[i] == 1)
				for (j = 0; j < ALSC_CCT_NUM; j++)
					load_alsc(&alsc[j], data, i);
	} else if (num == 2) {
		for (i = 0; i < ALSC_CCT_NUM; i++)
			load_alsc(&alsc[i], data, flag[i] ? i : i % 2 + 1);
	} else {
		for (i = 0; i < ALSC_CCT_NUM; i++)
			load_alsc(&alsc[i], data, i);
	}
	for (i = 0; i < ALSC_CCT_NUM; i++) {
		store_alsc_table(DBG_IQ_ALSC_R_GAIN_TABLE, alsc_tbl, i, alsc[i].data + ALSC_R_OFFSET);
		store_alsc_table(DBG_IQ_ALSC_G_GAIN_TABLE, alsc_tbl, i, alsc[i].data + ALSC_G_OFFSET);
		store_alsc_table(DBG_IQ_ALSC_B_GAIN_TABLE, alsc_tbl, i, alsc[i].data + ALSC_B_OFFSET);
		cfg_getcfgbyenum(DBG_IQ_ALSC_CCT_THR, alsc_cct);
		alsc_cct[i] = *(u16 *)(alsc[i].data + ALSC_CCT_OFFSET);
		cfg_setcfgbyenum(DBG_IQ_ALSC_CCT_THR, alsc_cct);
	}
	iq_handle->iq_info3a.iq_api_forceML = 1;
	return 0;
}

static int pCalib_API_Cali_SDC_Apply(calibration_handle_t *handle, void *pData, void *pCtrl)
{
	handle->pCalib_SetSDCPara(handle, pCtrl);
	return handle->pCalib_SetDebugInfoByItem(handle, pData, DBG_CALI_SDC_F_CALC);
}

int pCalib_API_Cali_Set_FPN(calibration_handle_t *handle, FPN_CALI_CTRL *pCtrl, FPN_CALI_DATA *pData)
{
	if (InitImageBuffer() != 0) {
		ERR("[%s] Init HW image buffer fail\n", __FUNCTION__);
		return -1;
	}
	InitStatistBuffer(handle);
	pCalib_GetFPNTable(handle, pCtrl, pData);
	FreeImageBuffer();
	FreeStatistBuffer(handle);
	return 0;
}

static void load_fpn(IQ_FPN_CFG *fpn, const u16 *table, u16 width)
{
	memcpy(fpn->data + FPN_TBL_OFFSET, table, FPN_COL_MAX * sizeof(u16));
	fpn->data[0] = 1;
	fpn->data[1] = 0;
	*(u16 *)(fpn->data + 6) = width;
	fpn->data[8] = 0;
}

static int pCalib_API_Cali_FPN_Apply(calibration_handle_t *handle, iq_handle_t *iq_handle, FPN_CALI_DATA *pData)
{
	u16 width = calib_singleton->pSupportRes->width + strCameraInfo.pCamsensorHandle->raw_crop_start_x;
	u16 tmp0[IQ_ISO_NUM];
	u16 tmp1[IQ_ISO_NUM];
	u8 tmp2[IQ_ISO_NUM];
	int i;

	for (i = 0; i < IQ_ISO_NUM; i++) {
		load_fpn(&iq_handle->iq.IQ_FPN[i], pData->pTable, width);
		load_fpn(&iq_handle->iq_api20.FPN[i], pData->pTable, width);
		tmp0[i] = *(u16 *)iq_handle->iq.IQ_FPN[i].data;
		tmp1[i] = *(u16 *)(iq_handle->iq.IQ_FPN[i].data + 6);
		tmp2[i] = iq_handle->iq.IQ_FPN[i].data[8];
	}
	cfg_setcfgbyenum(DBG_IQ_FPN_EN, tmp0);
	cfg_setcfgbyenum(DBG_IQ_FPN_WIDTH, tmp1);
	cfg_setcfgbyenum(DBG_IQ_FPN_HEIGHT, tmp2);
	cfg_setcfgbyenum(DBG_IQ_FPN_SW_TABLE, pData->pTable);
	iq_handle->iq_info3a.iq_api_forceML = 1;
	return 0;
}

static const char *bool_name(bool on)
{
	return on ? "TRUE" : "FALSE";
}

static void sdc_debug_flag(calibration_handle_t *handle, char *prop, u32 flag)
{
	if ((s8)property_get_int(prop, 0) == 1)
		handle->sdc_cali_data.u4CaliFlag |= flag;
	else
		handle->sdc_cali_data.u4CaliFlag &= ~flag;
}

static int pCalib_SetSDCPara(calibration_handle_t *handle, SDC_CALI_CTRL *para)
{
	SDC_CALI_DATA *sdc = &handle->sdc_cali_data;

	sdc->eItem = MIN2(para->eItem, eSDC_CALI_MIXER);
	sdc->uCaliMixerRatio = MIN2(para->uMixerRatio, 100);
	if (sdc->eItem < eSDC_CALI_MIXER) {
		sdc->uCaliImgNum = MAX2(para->uCaliImgNum[para->eItem], 1);
		sdc->uCaliInvalidRatio = MIN2(para->uInvalidRatio[para->eItem], 100);
		sdc->u4CaliFlag = para->u4CaliFlag[para->eItem];
		sdc->u2CaliValidValue = 0;
		sdc->u4CaliClusterAmount = 0;
		sdc->u4CaliTotalAmount = 0;
	}
	ISP_VERBOSE("[%s] =============== Show SDC Input parameters - S ===============\n", __FUNCTION__);
	ISP_VERBOSE("[%s] set SDC calibration parameters : calibration item number    %02d\n", __FUNCTION__, sdc->eItem);
	ISP_VERBOSE("[%s] set SDC calibration parameters : calibration image numbers  %03d\n", __FUNCTION__,
		    sdc->uCaliImgNum);
	ISP_VERBOSE("[%s] set SDC calibration parameters : calibration white          %-5s\n", __FUNCTION__,
		    bool_name(sdc->eItem == eSDC_CALI_WHITE));
	ISP_VERBOSE("[%s] set SDC calibration parameters : calibration black          %-5s\n", __FUNCTION__,
		    bool_name(sdc->eItem == eSDC_CALI_BLACK));
	ISP_VERBOSE("[%s] set SDC calibration parameters : calibration mixer          %-5s\n", __FUNCTION__,
		    bool_name(sdc->eItem == eSDC_CALI_MIXER));
	ISP_VERBOSE("[%s] set SDC calibration parameters : calibration invalid ratio  %02d\n", __FUNCTION__,
		    sdc->uCaliInvalidRatio);
	ISP_VERBOSE("[%s] set SDC calibration parameters : calibration mixer ratio    %02d\n", __FUNCTION__,
		    sdc->uCaliMixerRatio);
	ISP_VERBOSE("[%s] set SDC calibration parameters : calibration cluster        %-5s\n", __FUNCTION__,
		    bool_name(sdc->u4CaliFlag & SDC_FLAG_CLUSTER));
	ISP_VERBOSE("[%s] =============== Show SDC Input parameters - E ===============\n", __FUNCTION__);

	sdc_debug_flag(handle, "cali.debug.sdc_dump_result", SDC_FLAG_DUMP_RESULT);
	sdc_debug_flag(handle, "cali.debug.sdc_disp_message", SDC_FLAG_MESSAGE);
	sdc_debug_flag(handle, "cali.debug.sdc_disp_hist_statis", SDC_FLAG_HISTOGRAM);
	sdc_debug_flag(handle, "cali.debug.sdc_dump_raw_data", SDC_FLAG_DUMP_RAW);
	if ((s8)property_get_int("cali.debug.sdc_dump_cal_time", 0) == 1) {
		g_CaliFlag = sdc->u4CaliFlag;
		sdc->u4CaliFlag &= ~(SDC_FLAG_DUMP_RESULT | SDC_FLAG_MESSAGE | SDC_FLAG_HISTOGRAM | SDC_FLAG_DUMP_RAW);
		sdc->u4CaliFlag |= SDC_FLAG_TIME;
	} else if (sdc->u4CaliFlag & SDC_FLAG_TIME) {
		sdc->u4CaliFlag = g_CaliFlag;
	}

	ISP_VERBOSE("[%s] =============== Show SDC Debug parameters - S ===============\n", __FUNCTION__);
	ISP_VERBOSE("[%s] set SDC calibration parameters : debug display msg          %-5s\n", __FUNCTION__,
		    bool_name(sdc->u4CaliFlag & SDC_FLAG_MESSAGE));
	ISP_VERBOSE("[%s] set SDC calibration parameters : debug display hist         %-5s\n", __FUNCTION__,
		    bool_name(sdc->u4CaliFlag & SDC_FLAG_HISTOGRAM));
	ISP_VERBOSE("[%s] set SDC calibration parameters : dump calib raw image       %-5s\n", __FUNCTION__,
		    bool_name(sdc->u4CaliFlag & SDC_FLAG_DUMP_RAW));
	ISP_VERBOSE("[%s] set SDC calibration parameters : dump calib result          %-5s\n", __FUNCTION__,
		    bool_name(sdc->u4CaliFlag & SDC_FLAG_DUMP_RESULT));
	ISP_VERBOSE("[%s] set SDC calibration parameters : dump calib cal time        %-5s\n", __FUNCTION__,
		    bool_name(sdc->u4CaliFlag & SDC_FLAG_TIME));
	ISP_VERBOSE("[%s] =============== Show SDC Debug parameters - E ===============\n", __FUNCTION__);
	return 0;
}

static int pCalib_GetSDCPara(calibration_handle_t *handle, SDC_CALI_CTRL *para)
{
	SDC_CALI_DATA *sdc = &handle->sdc_cali_data;

	para->eItem = sdc->eItem;
	para->uMixerRatio = sdc->uCaliMixerRatio;
	if (sdc->eItem < eSDC_CALI_MIXER) {
		para->uCaliImgNum[para->eItem] = sdc->uCaliImgNum;
		para->uInvalidRatio[para->eItem] = sdc->uCaliInvalidRatio;
		para->u4CaliFlag[para->eItem] = sdc->u4CaliFlag;
		para->u2ValidValue[para->eItem] = sdc->u2CaliValidValue;
		para->u4ClusterAmount[para->eItem] = sdc->u4CaliClusterAmount;
		para->u4TotalAmount[para->eItem] = sdc->u4CaliTotalAmount;
	}
	ISP_VERBOSE("[%s] =============== Show SDC Output parameters - S ===============\n", __FUNCTION__);
	ISP_VERBOSE("[%s] get SDC calibration parameters : calibration item number    %02d\n", __FUNCTION__, sdc->eItem);
	ISP_VERBOSE("[%s] get SDC calibration parameters : calibration valid value    %02d\n", __FUNCTION__,
		    sdc->u2CaliValidValue);
	ISP_VERBOSE("[%s] get SDC calibration parameters : calibration cluster amount %02d\n", __FUNCTION__,
		    sdc->u4CaliClusterAmount);
	ISP_VERBOSE("[%s] get SDC calibration parameters : calibration total amount   %02d\n", __FUNCTION__,
		    sdc->u4CaliTotalAmount);
	ISP_VERBOSE("[%s] =============== Show SDC Output parameters - E ===============\n", __FUNCTION__);
	return 0;
}

static int pCalib_SetSDCData(calibration_handle_t *handle, void *pData)
{
	int ret;

	if (pData == NULL)
		return eSDC_CALI_SET_SDC_DATA_EQUAL_NULL;
	ret = handle->pCalib_SetDebugInfoByItem(handle, pData, DBG_CALI_DPC_OUT_VAL);
	if (ret != eSDC_CALI_OK && ret != eSDC_CALI_SET_SDC_DATA_AND_MENULOAD_NON_EQUAL)
		ret = eSDC_CALI_SET_SDC_DATA_FROM_DRAM_TO_SRAM_NG;
	return ret;
}

static int pCalib_GetSDCData(calibration_handle_t *handle, void *pData)
{
	ISP_CALI_INFO *info = pData;
	u16 pTable[SDC_TBL_MAX * 2];
	int i;

	if (pData == NULL)
		return -1;
	memset(pTable, 0, sizeof(pTable));
	handle->isp->pHal_WaitVStartSR(handle->isp, 1000);
	ISP_MloadReadTable(handle->isp->isp_drv, eMLOAD_ID_DP_TBL, pTable,
			   handle->isp->mload_mem_cfg.tblRealSize[eMLOAD_ID_DP_TBL] / 2);
	handle->isp->pHal_WaitVStartSR(handle->isp, 1000);
	handle->isp->pHal_WaitVStartSR(handle->isp, 1000);
	for (i = 0; i < SDC_TBL_MAX; i++) {
		info[i].x = pTable[i * 2];
		info[i].y = pTable[i * 2 + 1];
	}
	return 0;
}

static void sdc_time(calibration_handle_t *handle, PROF_t *prof)
{
	if (handle->sdc_cali_data.u4CaliFlag & SDC_FLAG_TIME)
		pIQ_Profiling(prof, "pCalib_CalculateSDC");
}

static void sdc_step(calibration_handle_t *handle, PROF_t *prof, const char *step, bool start)
{
	if (!(handle->sdc_cali_data.u4CaliFlag & SDC_FLAG_TIME))
		return;
	if (start) {
		ISP_VERBOSE("[%s] %s -- Start\n", "pCalib_CalculateSDC", step);
		sdc_time(handle, prof);
	} else {
		sdc_time(handle, prof);
		ISP_VERBOSE("[%s] %s -- Done\n", "pCalib_CalculateSDC", step);
	}
}

/* filename, filename2: 256 bytes; what is left in them names the text files of the mixer table */
static void sdc_save_image(calibration_handle_t *handle, const char *prefix, const void *image, u32 width, u32 height,
			   char *filename, char *filename2)
{
	char sBayer[4] = {0};
	u32 u4FNx10, u4AGain, u4DGain, u4US;
	u32 u4RGain, u4GGain, u4BGain;
	FILE *fp;

	memset(filename, 0, 256);
	u4DGain = 0;
	AlgoMgr_GetExpoValue(&u4FNx10, &u4AGain, &u4DGain, &u4US);
	AlgoMgr_GetWBGains(&u4RGain, &u4GGain, &u4BGain);
	ISP_GetISPCrop(handle->isp->isp_drv, &handle->crop_win);
	RawGetBayerID(handle->isp->isp_drv->isp0_cfg->reg_isp_sensor_array, sBayer);
	sprintf(filename,
		"%s[IDX=%02d,US=%06d,AGain=%05d,DGain=%04d,RGain=%04d,GGain=%04d,BGain=%04d]SDC_%02d_%04dx%04d_%02d_%-2s.%s",
		 prefix, 0, u4US, u4AGain, u4DGain, u4RGain, u4GGain, u4BGain, g_CalibFrameCounts, width, height, 10,
		 sBayer, "raw");
	memset(filename2, 0, 256);
	sprintf(filename2, "%s/%s", DUMP_PATH, filename);
	printf("Save SDC average image to %s ....\n", filename2);
	fp = IspSysFOpen(filename2, "wb");
	if (fp == NULL) {
		printf("Open %s fail\n", filename2);
		return;
	}
	fwrite(image, 1, width * height * 2, fp);
	IspSysFClose(fp);
	printf("Save %s success!\n", filename2);
}

/* Average of uCaliImgNum raw images; clipped pixels of an image are left out of the sum. */
static void sdc_average_image(calibration_handle_t *handle, u16 *image, u32 width, u32 height, char *filename,
			      char *filename2)
{
	SDC_CALI_DATA *sdc = &handle->sdc_cali_data;
	const u16 *raw;
	u16 invalid;
	u32 i;
	u8 n;

	for (n = 0; n < sdc->uCaliImgNum; n++) {
		pCalib_SetStatisticSource(handle);
		if (sdc->u4CaliFlag & SDC_FLAG_MESSAGE)
			printf("[%s] Get raw data : Frame counts = %05d, Raw data bits = %02d\n", "pCalib_CalculateSDC",
			       g_CalibFrameCounts, 10);
		if (g_CalibFrameCounts < 2) {
			pCalib_SetStatisticSource(handle);
			if (sdc->u4CaliFlag & SDC_FLAG_MESSAGE)
				printf("[%s] Get raw data : Frame counts = %05d, Raw data bits = %02d\n",
				       "pCalib_CalculateSDC", g_CalibFrameCounts, 10);
		}
		if (sdc->u4CaliFlag & SDC_FLAG_DUMP_RAW)
			sdc_save_image(handle, "", (void *)g_CalibMemInfo[0].pVirAddr, width, height, filename,
				       filename2);
		raw = (const u16 *)g_CalibMemInfo[0].pVirAddr;
		if (n == 0) {
			memcpy(image, raw, width * height * 2);
			continue;
		}
		invalid = sdc->eItem == eSDC_CALI_BLACK ? SDC_DATA_MAX - 1 : 0;
		for (i = 0; i < width * height; i++) {
			if (raw[i] != invalid)
				image[i] += raw[i];
			if (n == sdc->uCaliImgNum - 1)
				image[i] = (u32)((float)image[i] / (float)sdc->uCaliImgNum + 0.5);
		}
	}
}

static void sdc_sort(calibration_handle_t *handle, CALIB_SDC_ATTRIBUTE *attr)
{
	SDC_CALI_DATA *sdc = &handle->sdc_cali_data;
	u32 total, cluster;
	int i;

	sdc->u4CaliClusterAmount = 0;
	sdc->u4CaliTotalAmount = 0;
	sdc->u2CaliValidValue = 0;
	for (i = 0; i < 4; i++) {
		total = attr[i].u4SdcIndex;
		cluster = attr[i].u4ClusterSortCounts;
		if (sdc->u4CaliFlag & SDC_FLAG_CLUSTER) {
			qsort(attr[i].pSdcData, total, sizeof(CALIB_SDC_INFO), compareDpcCluster);
			if (sdc->u4CaliFlag & SDC_FLAG_DUMP_RESULT)
				qsort(attr[i].pSdcData + (total - cluster), cluster, sizeof(CALIB_SDC_INFO),
				      compareDpcWeightV1);
		}
		qsort(attr[i].pSdcData, total - cluster, sizeof(CALIB_SDC_INFO), compareDpcWeightV2);
		attr[i].u4WeightSortCounts = SDC_CHANNEL_MAX;
		attr[i].u4TotalSortCounts = SDC_CHANNEL_MAX;
		sdc->u4CaliClusterAmount += cluster;
		sdc->u4CaliTotalAmount += total;
	}
}

static FILE *sdc_open_dump(const char *filename, const char *what)
{
	ISP_VERBOSE("[%s] Save SDC calibartion %s data to %s ....\n", "pCalib_CalculateSDC", what, filename);
	return IspSysFOpen(filename, "wt");
}

static void sdc_close_dump(FILE *fp, const char *filename)
{
	if (fp == NULL) {
		ISP_VERBOSE("[%s] Open %s fail\n", "pCalib_CalculateSDC", filename);
		return;
	}
	IspSysFClose(fp);
	ISP_VERBOSE("[%s] Save %s success!\n", "pCalib_CalculateSDC", filename);
}

static int pCalib_CalculateSDC(calibration_handle_t *handle)
{
	static PROF_t strProf;
	SDC_CALI_DATA *sdc = &handle->sdc_cali_data;
	const char *color_name[4] = {"R ", "GR", "GB", "B "};
	CALIB_SDC_ATTRIBUTE **pSdcAttr;
	CALIB_SDC_ATTRIBUTE *attr;
	CALIB_SDC_INFO *info;
	ISP_CALI_INFO *out;
	void **pHistogram;
	u32 **pIndex, **pCfaHist;
	u16 *pThreshold;
	u16 *pImage;
	char filename[256];
	char filename2[256];
	FILE *fp_weight = NULL;
	FILE *fp_cluster = NULL;
	u32 real_gain[2] = {0, 0};
	u32 min_gain = 0, max_gain = 0;
	u32 width, height;
	u32 invalid_max;
	u16 x, y, value;
	u8 bayer_id;
	u8 color;
	u8 cali_done;
	int i, k;

	if (sdc->u4CaliFlag & SDC_FLAG_MESSAGE)
		ISP_VERBOSE("[%s] -- Input pCalib_CalculateSDC function\n", __FUNCTION__);
	handle->source_type = SOURCE_RAW;
	handle->ae->pAE_Pause(handle->ae);
	handle->sensor->sen_ctl.sen_GetAEMinMaxGain(handle->sensor, &min_gain, &max_gain);
	if (sdc->u4CaliFlag & SDC_FLAG_MESSAGE)
		ISP_VERBOSE("[%s] Get AE Gain (min/max gain): min / max = %05d / %05d\n", __FUNCTION__, min_gain,
			    max_gain);
	handle->sensor->sen_ctl.sen_GetAEGain(handle->sensor, &real_gain[0]);
	handle->sensor->sen_ctl.sen_SetAEUSecs(handle->sensor, 8333);
	handle->sensor->sen_ctl.sen_SetAEGain_cal(handle->sensor, min_gain);
	wait_vend(handle, 6);
	handle->sensor->sen_ctl.sen_GetAEGain(handle->sensor, &real_gain[1]);
	if (sdc->u4CaliFlag & SDC_FLAG_MESSAGE)
		ISP_VERBOSE("[%s] Set AE Gain (Fixed min gain): current / fixed = %05d / %05d\n", __FUNCTION__,
			    real_gain[0], real_gain[1]);

	width = calib_singleton->pSupportRes->width;
	height = calib_singleton->pSupportRes->height;
	bayer_id = handle->sensor->bayer_id;
	invalid_max = (u32)((float)(width * height / 4) * ((100 - sdc->uCaliInvalidRatio) / 100.0f) + 0.5);
	cali_done = 0;
	cfg_getcfgbyenum(DBG_CALI_MINGAIN_DONE, &cali_done);

	if (sdc->u4CaliFlag & SDC_FLAG_TIME) {
		printf("[%s] Init memory -- Start\n", __FUNCTION__);
		sdc_time(handle, &strProf);
	}
	pImage = IspSysCalloc(width * height, sizeof(u16));
	pSdcAttr = IspSysCalloc(1, sizeof(CALIB_SDC_ATTRIBUTE));
	pIndex = IspSysCalloc(1, sizeof(u32 *));
	pCfaHist = IspSysCalloc(1, sizeof(u32 *));
	pSdcAttr[0] = IspSysCalloc(4, sizeof(CALIB_SDC_ATTRIBUTE));
	memset(pSdcAttr[0], 0, 4 * sizeof(CALIB_SDC_ATTRIBUTE));
	pIndex[0] = IspSysCalloc(4, sizeof(u32));
	memset(pIndex[0], 0, 4 * sizeof(u32));
	pCfaHist[0] = IspSysCalloc(4, sizeof(u32));
	memset(pCfaHist[0], 0, 4 * sizeof(u32));
	pThreshold = IspSysCalloc(4, sizeof(u16));
	pHistogram = IspSysCalloc(4, sizeof(void *));
	for (i = 0; i < 4; i++) {
		pHistogram[i] = IspSysCalloc(SDC_DATA_MAX, sizeof(u32));
		memset(pHistogram[i], 0, SDC_DATA_MAX * sizeof(u32));
	}
	sdc_step(handle, &strProf, "Init memory", FALSE);
	memset(pImage, 0, width * height * 2);
	memset(pThreshold, 0, 4 * sizeof(u16));

	if (sdc->u4CaliFlag & SDC_FLAG_MESSAGE)
		printf("[%s] Defect pixel correction : cali_numbers = %02d\n", __FUNCTION__, sdc->uCaliImgNum);
	sdc_step(handle, &strProf, "Average image", TRUE);
	sdc_average_image(handle, pImage, width, height, filename, filename2);
	if (sdc->u4CaliFlag & SDC_FLAG_DUMP_RAW)
		sdc_save_image(handle, "SDC_Average", pImage, width, height, filename, filename2);
	sdc_step(handle, &strProf, "Average image", FALSE);

	if (sdc->u4CaliFlag & SDC_FLAG_MESSAGE)
		ISP_VERBOSE("[%s] Runing defect pixel correction processing -- Start\n", __FUNCTION__);
	sdc_step(handle, &strProf, "GetRawHistogramStatistics", TRUE);
	GetRawHistogramStatistics(pImage, pHistogram, bayer_id, width, height, SDC_DATA_MAX,
				  (sdc->u4CaliFlag & SDC_FLAG_HISTOGRAM) != 0);
	sdc_step(handle, &strProf, "GetRawHistogramStatistics", FALSE);
	sdc_step(handle, &strProf, "GetRawAdaptiveThreshold", TRUE);
	GetRawAdaptiveThreshold(pHistogram, pThreshold, SDC_DATA_MAX, invalid_max, sdc->eItem,
				(sdc->u4CaliFlag & SDC_FLAG_MESSAGE) != 0);
	sdc_step(handle, &strProf, "GetRawAdaptiveThreshold", FALSE);
	sdc_step(handle, &strProf, "GetRawCalibrationAmounts", TRUE);
	GetRawCalibrationAmounts(pImage, (void **)pSdcAttr, pThreshold, 0, sdc->eItem, bayer_id, width, height,
				 SDC_DATA_MAX);
	sdc_step(handle, &strProf, "GetRawCalibrationAmounts", FALSE);
	sdc_step(handle, &strProf, "FindClusterPosition", TRUE);
	FindClusterPosition(pImage, (void **)pSdcAttr, pThreshold, 0, sdc->eItem, bayer_id, width, height, SDC_DATA_MAX,
			    (sdc->u4CaliFlag & SDC_FLAG_CLUSTER) != 0);
	sdc_step(handle, &strProf, "FindClusterPosition", FALSE);
	sdc_step(handle, &strProf, "Data sorting", TRUE);
	sdc_sort(handle, pSdcAttr[0]);
	sdc_step(handle, &strProf, "Data sorting", FALSE);

	if (sdc->u4CaliFlag & SDC_FLAG_DUMP_RESULT) {
		if (sdc->eItem == eSDC_CALI_WHITE) {
			sprintf(filename, "%s/%s_%03d.txt", RAW_FILE_PATH, "SDC_white_weight_dump", g_CalibFrameCounts);
			sprintf(filename2, "%s/%s_%03d.txt", RAW_FILE_PATH, "SDC_white_cluster_dump",
				g_CalibFrameCounts);
		} else if (sdc->eItem == eSDC_CALI_BLACK) {
			sprintf(filename, "%s/%s_%03d.txt", RAW_FILE_PATH, "SDC_black_weight_dump", g_CalibFrameCounts);
			sprintf(filename2, "%s/%s_%03d.txt", RAW_FILE_PATH, "SDC_black_cluster_dump",
				g_CalibFrameCounts);
		}
		fp_weight = sdc_open_dump(filename, "weight");
		if (fp_weight != NULL) {
			fprintf(fp_weight, "======== SDC calibartion data table  [%04d] ========\n", SDC_TBL_MAX);
			fprintf(fp_weight, "======== SDC calibartion image amounts [%02d] ========\n", sdc->uCaliImgNum);
			fprintf(fp_weight, "Channel, Index,    X,    Y, Value,  ClusterFlag\n");
		}
		fp_cluster = sdc_open_dump(filename2, "cluster");
		if (fp_cluster != NULL) {
			fprintf(fp_cluster, "======== SDC cluster / total amounts [%05d/%07d] ========\n",
				sdc->u4CaliClusterAmount, sdc->u4CaliTotalAmount);
			fprintf(fp_cluster, "Channel, Index,    X,    Y, Value,  ClusterFlag\n");
		}
	}

	for (i = 0; i < 4; i++) {
		attr = &pSdcAttr[0][i];
		if (sdc->u4CaliFlag & SDC_FLAG_MESSAGE)
			ISP_VERBOSE("[%s] %-4s Print parameters : (caliImgNum, dpc_amounts, weight_counts, cluster counts, "
				    "sort_count_max) = (%02d, %06d, %04d, %04d, %04d)\n",
				    __FUNCTION__, color_name[i], sdc->uCaliImgNum, attr->u4SdcIndex,
				    attr->u4WeightSortCounts, attr->u4ClusterSortCounts, attr->u4TotalSortCounts);
		for (k = (int)attr->u4SdcIndex - 1; k >= 0; k--) {
			info = &attr->pSdcData[k];
			x = info->idx_x;
			y = info->idx_y;
			value = pImage[width * y + x];
			color = GetRawCFAColor(bayer_id, x, y);
			if (sdc->u4CaliFlag & SDC_FLAG_DUMP_RESULT) {
				if (!info->bClusterFlag && fp_weight != NULL)
					fprintf(fp_weight, "  %-3s  ,  %04d, %04d, %04d, %04d ,     %-5s\n",
						cfa_name(color), pIndex[0][i], x, y, value, "FALSE");
				else if (info->bClusterFlag && fp_cluster != NULL)
					fprintf(fp_cluster, "  %-3s  ,  %04d, %04d, %04d, %04d ,     %-5s\n",
						cfa_name(color), pIndex[0][i], x, y, value, "TRUE");
			}
			if (info->bClusterFlag)
				continue;
			pCfaHist[0][color]++;
			out = &sdc->sdcTable[i * SDC_CHANNEL_MAX + pIndex[0][i]];
			out->x = x;
			out->y = y;
			out->intensity = value;
			if (++pIndex[0][i] != SDC_CHANNEL_MAX)
				continue;
			if (k != 0)
				value = pImage[width * info[-1].idx_y + info[-1].idx_x];
			if (sdc->u2CaliValidValue < value)
				sdc->u2CaliValidValue = value;
			break;
		}
	}
	qsort(sdc->sdcTable, SDC_TBL_MAX, sizeof(ISP_CALI_INFO), compareDpcCoordinate);

	if (sdc->u4CaliFlag & SDC_FLAG_DUMP_RESULT) {
		sdc_close_dump(fp_weight, filename);
		sdc_close_dump(fp_cluster, filename2);
	}
	if (sdc->u4CaliFlag & SDC_FLAG_HISTOGRAM)
		for (i = 0; i < 4; i++)
			ISP_VERBOSE("[%s] CFA Histogram count statistics : pStatisticsCFAHist[%02d][%02d] = %06d\n",
				    __FUNCTION__, 0, i, pCfaHist[0][i]);
	if (sdc->u4CaliFlag & SDC_FLAG_MESSAGE)
		ISP_VERBOSE("[%s] Runing defect pixel correction processing -- End\n", __FUNCTION__);

	for (i = 0; i < 4; i++) {
		if (pSdcAttr[0][i].pSdcData != NULL) {
			IspSysFree(pSdcAttr[0][i].pSdcData);
			pSdcAttr[0][i].pSdcData = NULL;
		}
	}
	IspSysFree(pSdcAttr[0]);
	IspSysFree(pIndex[0]);
	IspSysFree(pCfaHist[0]);
	IspSysFree(pSdcAttr);
	IspSysFree(pIndex);
	IspSysFree(pCfaHist);
	for (i = 0; i < 4; i++)
		IspSysFree(pHistogram[i]);
	IspSysFree(pHistogram);
	if (pImage != NULL)
		IspSysFree(pImage);
	if (pThreshold != NULL)
		IspSysFree(pThreshold);
	ae_restore(handle);
	cali_done = 1;
	cfg_setcfgbyenum(DBG_CALI_MINGAIN_DONE, &cali_done);
	if (sdc->u4CaliFlag & SDC_FLAG_MESSAGE)
		ISP_VERBOSE("[%s] -- Output pCalib_CalculateSDC function\n", __FUNCTION__);
	return 0;
}

static int pCalib_GetCalcSDCResult(calibration_handle_t *handle, void *pData)
{
	memcpy(pData, handle->sdc_cali_data.sdcTable, sizeof(handle->sdc_cali_data.sdcTable));
	return 0;
}

typedef struct {
	u32 u4NumParams;
	u8 u8Params[16][32];
} TESTPIN_t;

static const char *test_color_name(u8 color)
{
	return color == 0 ? " R" : color == 1 ? "GR" : color == 2 ? "GB" : " B";
}

static void test_save_cfg(void)
{
	file_t *cfg = ispcfg_open("/tmp/temp_cali.cfg", 2);

	ISP_LOG("[%s] open file\n", "pCalib_TESTPIN");
	ispcfg_flush(cfg);
	ISP_LOG("[%s] flush file\n", "pCalib_TESTPIN");
	ispcfg_close(cfg);
	ISP_LOG("[%s] Save Done [path:%s]\n", "pCalib_TESTPIN", "/tmp/temp_cali.cfg");
}

static void test_save_iq_cfg(void)
{
	char filename[256];
	file_t *cfg;

	if (filemgr_get_file_path_name(&g_file_mgr, FILE_ID_IQ, filename) <= 0)
		return;
	cfg = ispcfg_open(filename, 2);
	ISP_LOG("[%s] open file: %s\n", "pCalib_TESTPIN", filename);
	ispcfg_flush(cfg);
	ISP_LOG("[%s] flush file\n", "pCalib_TESTPIN");
	ispcfg_close(cfg);
	ISP_LOG("[%s] Save Done [path:%s]\n", "pCalib_TESTPIN", "/tmp/temp_cali.cfg");
}

static void test_lsc(calibration_handle_t *handle)
{
	IQ_ALSC_CFG alsc;
	u8 tid = 0;

	InitLSCBuffer(handle);
	handle->pCalib_GetLscGain(handle, NULL);
	copy_lsc_tables(&alsc, handle);
	if (!handle->use_init_setting)
		cfg_getcfgbyenum(DBG_CALI_ALSC_IN_TID, &tid);
	handle->isp->pHal_CaliALSC_Update(handle->isp, &alsc, 0);
	handle->isp->pHal_CaliALSC_Update(handle->isp, &alsc, 1);
	handle->isp->pHal_CaliALSC_Update(handle->isp, &alsc, 2);
	FreeLSCBuffer(handle);
	test_save_cfg();
}

static void test_wb_unit(calibration_handle_t *handle)
{
	u32 cali[9] = {1, 2, 3, 4, 5, 4, 3, 2, 1};

	ISP_LOG("[%s] Unit Start\n", "pCalib_TESTPIN");
	handle->awb->pAWB_SetCalibrationData(handle->awb, cali, 9);
}

static void test_set_gain(calibration_handle_t *handle)
{
	u32 real_gain[2];

	handle->ae->pAE_Pause(handle->ae);
	handle->sensor->sen_ctl.sen_SetAEUSecs(handle->sensor, 8333);
	handle->sensor->sen_ctl.sen_SetAEGain_cal(handle->sensor, GAIN_1X);
	wait_vend(handle, 3);
	handle->sensor->sen_ctl.sen_GetAEGain(handle->sensor, real_gain);
	ISP_LOG("[%s] ============Gain ** [%d] Real ** [%d]===============\n", "pCalib_TESTPIN", GAIN_1X, real_gain[0]);
	handle->sensor->sen_ctl.sen_SetAEGain_cal(handle->sensor, 2 * GAIN_1X);
	wait_vend(handle, 3);
	handle->sensor->sen_ctl.sen_GetAEGain(handle->sensor, real_gain);
	handle->sensor->sen_ctl.sen_GetAEGain(handle->sensor, real_gain);
	ISP_LOG("[%s] ============Gain ** [%d] Real ** [%d]===============\n", "pCalib_TESTPIN", 2 * GAIN_1X,
		real_gain[0]);
	handle->ae->pAE_Resume(handle->ae);
}

/* A second gain curve that only takes the points where the sensor has the exact gain. */
static int pCalib_GainLinearity11(calibration_handle_t *handle)
{
	u32 gain_interval_tbl[INTERVAL_TBL_SIZE + 1] = {
		0x400, 0x40, 0x800, 0x80, 0x1000, 0x100, 0x2000, 0x200, 0x4000, 0x400, 0x8000
	};
	CALIB_LINEARITY_POINT pGainCurve[LINEARITY_POINT_MAX];
	u32 sensor_expotime;
	u32 min_gain, max_gain;
	u32 interval;
	u32 real_gain;
	u32 gain;
	u32 calc_cnt = 0;
	u32 loop;
	u32 i;
	u8 cali_done;

	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	cali_done = 0;
	cfg_setcfgbyenum(DBG_CALI_SENSORLIN_DONE_GAIN, &cali_done);
	handle->source_type = SOURCE_AE;
	ae_calibration_mode(handle, AE_SPOT);
	pCalib_SetIQMode(handle, 0);
	sensor_expotime = 8333;
	handle->param_sensor_lin_luma_max = 900;
	handle->param_sensor_lin_thd = 512;
	if (!handle->use_init_setting) {
		cfg_getcfgbyenum(DBG_CALI_SENSORLIN_IN_GAIN_STEP, gain_interval_tbl);
		cfg_getcfgbyenum(DBG_CALI_SENSORLIN_IN_INIT_SHUTTER, &sensor_expotime);
		cfg_getcfgbyenum(DBG_CALI_SENSORLIN_IN_MAX_Y, &handle->param_sensor_lin_luma_max);
		cfg_getcfgbyenum(DBG_CALI_SENSORLIN_IN_LINEARITY_THD, &handle->param_sensor_lin_thd);
	}
	min_gain = gain_interval_tbl[0];
	for (i = 0; i < INTERVAL_TBL_SIZE; i += 2)
		if (gain_interval_tbl[i + 1] == 0)
			break;
	max_gain = gain_interval_tbl[i];
	interval = pCalib_calcIntervalTbl(gain_interval_tbl, min_gain, INTERVAL_GAIN);
	gain = min_gain;
	handle->sensor->sen_ctl.sen_SetAEUSecs(handle->sensor, sensor_expotime);
	handle->sensor->sen_ctl.sen_SetAEGain_cal(handle->sensor, gain);
	wait_vend(handle, 2);
	ISP_VERBOSE("[%s] gain min,max,interval = %d,%d,%d\n", __FUNCTION__, min_gain, max_gain, interval);
	for (loop = 0; loop < LINEARITY_POINT_MAX; loop++) {
		wait_vend(handle, 2);
		handle->sensor->sen_ctl.sen_SetAEGain(handle->sensor, gain);
		wait_vend(handle, 3);
		handle->sensor->sen_ctl.sen_SetAEGain(handle->sensor, gain);
		wait_vend(handle, 5);
		handle->sensor->sen_ctl.sen_GetAEGain(handle->sensor, &real_gain);
		ISP_VERBOSE("[%s] ============Gain ** [%d] Real ** [%d]===============\n", __FUNCTION__, gain, real_gain);
		if (gain == real_gain) {
			ISP_VERBOSE("[%s] get luminance of gain [%d]\n", __FUNCTION__, gain);
			wait_vend(handle, 2);
			pGainCurve[calc_cnt].index = real_gain;
			if (handle->source_type == SOURCE_AE) {
				pGainCurve[calc_cnt].r_value = handle->ae->pAE_GetLumY(handle->ae) << 2;
				pGainCurve[calc_cnt].g_value = pGainCurve[calc_cnt].r_value;
				pGainCurve[calc_cnt].b_value = pGainCurve[calc_cnt].r_value;
			} else {
				pCalib_SetStatisticSource(handle);
				pCalib_GetStatistic(handle, CALIB_COLOR_R);
				pCalib_GetCenterStatistic(handle, &pGainCurve[calc_cnt].r_value);
				pCalib_GetStatistic(handle, CALIB_COLOR_G);
				pCalib_GetCenterStatistic(handle, &pGainCurve[calc_cnt].g_value);
				pCalib_GetStatistic(handle, CALIB_COLOR_B);
				pCalib_GetCenterStatistic(handle, &pGainCurve[calc_cnt].b_value);
				ISP_VERBOSE("%d, %d, %d ", pGainCurve[calc_cnt].r_value, pGainCurve[calc_cnt].g_value,
					    pGainCurve[calc_cnt].b_value);
			}
			calc_cnt++;
			if (calc_cnt >= LINEARITY_POINT_MAX)
				break;
		}
		interval = pCalib_calcIntervalTbl(gain_interval_tbl, gain, INTERVAL_GAIN);
		gain += interval;
		ISP_VERBOSE("Gain: %d, GainInterval: %d\n", gain, interval);
		if (interval == 0 || interval > 0x1000 || gain > max_gain)
			break;
	}

	ISP_VERBOSE("Gain, R, G, B\n");
	for (i = 0; i < calc_cnt; i++)
		ISP_VERBOSE("%d, %d, %d, %d\n", pGainCurve[i].index, pGainCurve[i].r_value, pGainCurve[i].g_value,
			    pGainCurve[i].b_value);
	pCalib_GetGainLinearityTbl(handle, pGainCurve, calc_cnt, handle->pGainRemove, &handle->remove_num);
	ISP_VERBOSE("Gain remove num %d\n", handle->remove_num);
	for (i = 0; i < handle->remove_num; i++)
		ISP_VERBOSE("%d, %d\n", handle->pGainRemove[i].gain, handle->pGainRemove[i].offset);
	pCalib_SetIQMode(handle, 1);
	ae_restore(handle);
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
	return 0;
}

static void test_save_raw(calibration_handle_t *handle)
{
	char filename[256];
	char sBayer[4] = {0};
	u32 u4FNx10, u4AGain, u4DGain, u4US;
	u32 u4RGain, u4GGain, u4BGain;
	int width, height;
	int i;

	memset(filename, 0, sizeof(filename));
	u4DGain = 0;
	AlgoMgr_GetExpoValue(&u4FNx10, &u4AGain, &u4DGain, &u4US);
	AlgoMgr_GetWBGains(&u4RGain, &u4GGain, &u4BGain);
	ISP_GetISPCrop(handle->isp->isp_drv, &handle->crop_win);
	width = handle->crop_win.width + 1;
	height = handle->crop_win.height + 1;
	RawGetBayerID(handle->isp->isp_drv->isp0_cfg->reg_isp_sensor_array, sBayer);
	for (i = 0; i < 24; i++) {
		pCalib_SetStatisticSource(handle);
		sprintf(filename, "[IDX=%d,US=%d,AGain=%d,DGain=%d,RGain=%d,GGain=%d,BGain=%d]%d_%dx%d_%d_%s.%s", 0, u4US,
			u4AGain, u4DGain, u4RGain, u4GGain, u4BGain, i, width, height, 10, sBayer, "raw");
		pCalib_SaveRaw(handle, filename, 0x3f4800);
	}
}

static void dump_table(FILE *fp, const char *name, const u16 *table)
{
	int i;

	fprintf(fp, "%s", name);
	for (i = 0; i < LSC_GRID_NUM; i++) {
		if (i % LSC_GRID_X == 0)
			fprintf(fp, "\r\n");
		fprintf(fp, "0x%04x, ", table[i]);
	}
}

static void test_dump_alsc(calibration_handle_t *handle)
{
	isp_hal_handle_t *isp = handle->isp;
	u16 RGain[LSC_GRID_NUM];
	u16 GGain[LSC_GRID_NUM];
	u16 BGain[LSC_GRID_NUM];
	char filename[128];
	FILE *fp;

	sprintf(filename, "%s/%s", RAW_FILE_PATH, "dump.txt");
	ISP_LOG("Save calibartion data to %s ....\n", filename);
	fp = IspSysFOpen(filename, "wt");
	ISP_MloadReadTable(isp->isp_drv, eMLOAD_ID_ALSC_R_TBL, RGain, isp->mload_mem_cfg.tblRealSize[0] / 2);
	ISP_MloadReadTable(isp->isp_drv, eMLOAD_ID_ALSC_G_TBL, GGain, isp->mload_mem_cfg.tblRealSize[0] / 2);
	ISP_MloadReadTable(isp->isp_drv, eMLOAD_ID_ALSC_B_TBL, BGain, isp->mload_mem_cfg.tblRealSize[0] / 2);
	if (fp == NULL) {
		ISP_LOG("Open %s fail\n", filename);
		return;
	}
	dump_table(fp, "unsigned short RGain[] = \r\n", RGain);
	dump_table(fp, "\r\nunsigned short GGain[] = \r\n", GGain);
	dump_table(fp, "\r\nunsigned short BGain[] = \r\n", BGain);
	ISP_LOG("[%s] save file length %d\n", "pCalib_TESTPIN", 0);
	IspSysFClose(fp);
	ISP_LOG("Save %s success!\n", filename);
}

static void test_write_image(const char *filename, int width, int height)
{
	FILE *fp = IspSysFOpen(filename, "wb");

	if (fp == NULL) {
		printf("Open file %s fail!\n", filename);
		return;
	}
	fwrite((void *)g_CalibMemInfo[0].pVirAddr, 1, width * height * 2, fp);
	IspSysFClose(fp);
	printf("Save %s success!\n", filename);
}

static void test_ae_normal(calibration_handle_t *handle)
{
	handle->ae->pAE_SetScene(handle->ae, AE_SCENE_AUTO);
	handle->ae->pAE_SetFastMode(handle->ae, FALSE);
	handle->ae->pAE_SetExpMode(handle->ae, AE_MODE_A);
}

/* One image for each whole gain between the smallest and the largest; isp = image after the ISP. */
static void test_noise_images(calibration_handle_t *handle, bool isp)
{
	char filename[128];
	char sBayer[4] = {0};
	u32 iso100gain;
	u32 min_gain = 0, max_gain = 0;
	u32 u4FNx10, u4AGain, u4DGain, u4US;
	u32 u4RGain, u4GGain, u4BGain;
	int width, height;
	int bits = 8;
	u32 gain;

	memset(filename, 0, sizeof(filename));
	u4DGain = 0;
	cfg_getcfgbyenum(DBG_AE_CALI_ISO100GAIN, &iso100gain);
	handle->sensor->sen_ctl.sen_GetAEMinMaxGain(handle->sensor, &min_gain, &max_gain);
	ISP_GetISPCrop(handle->isp->isp_drv, &handle->crop_win);
	width = handle->crop_win.width + 1;
	height = handle->crop_win.height + 1;
	if (!isp) {
		bits = data_precision_bits(handle->sensor->cus_sensor_handle->data_prec);
		RawGetBayerID(handle->isp->isp_drv->isp0_cfg->reg_isp_sensor_array, sBayer);
	}
	handle->ae->pAE_SetAEWinWgtType(handle->ae, AE_AVERAGE);
	handle->ae->pAE_SetExpMode(handle->ae, AE_MODE_SV);
	if (isp) {
		handle->ae->pAE_SetScene(handle->ae, AE_SCENE_NIGHT);
		handle->ae->pAE_SetFastMode(handle->ae, TRUE);
	} else {
		handle->ae->pAE_SetFastMode(handle->ae, TRUE);
		handle->ae->pAE_SetScene(handle->ae, AE_SCENE_NIGHT);
	}
	AlgoMgr_GetWBGains(&u4RGain, &u4GGain, &u4BGain);
	for (gain = min_gain; gain < max_gain; gain += GAIN_1X) {
		handle->ae->pAE_SetSV(handle->ae, (gain * 100 + iso100gain / 2) / iso100gain);
		wait_ae(handle, 6);
		AlgoMgr_GetExpoValue(&u4FNx10, &u4AGain, &u4DGain, &u4US);
		if (isp) {
			pCalib_SaveISPRaw(handle->sensor);
			sprintf(filename, "%s/%s[US=%d,AGain=%d,DGain=%d,RGain=%d,GGain=%d,BGain=%d]_%dx%d_%d.%s",
				DUMP_PATH, "yuv", u4US, u4AGain, u4DGain, u4RGain, u4GGain, u4BGain, width, height, bits,
				"yuv");
		} else {
			pCalib_SaveSensorRaw(handle->sensor, FALSE, 10);
			sprintf(filename, "%s/%s[US=%d,AGain=%d,DGain=%d,RGain=%d,GGain=%d,BGain=%d]_%dx%d_%d_%s.%s",
				DUMP_PATH, "raw", u4US, u4AGain, u4DGain, u4RGain, u4GGain, u4BGain, width, height, bits,
				sBayer, "raw");
		}
		test_write_image(filename, width, height);
	}
	test_ae_normal(handle);
}

static void test_bracketing(calibration_handle_t *handle)
{
	char filename[256];
	char sBayer[4] = {0};
	u32 u4FNx10, u4AGain, u4DGain, u4US;
	u32 u4RGain, u4GGain, u4BGain;
	int width, height;
	int bits;
	u32 lum;
	int ev;

	memset(filename, 0, sizeof(filename));
	bits = data_precision_bits(handle->sensor->cus_sensor_handle->data_prec);
	RawGetBayerID(handle->isp->isp_drv->isp0_cfg->reg_isp_sensor_array, sBayer);
	ISP_GetISPCrop(handle->isp->isp_drv, &handle->crop_win);
	width = handle->crop_win.width + 1;
	height = handle->crop_win.height + 1;
	handle->ae->pAE_SetAEWinWgtType(handle->ae, AE_AVERAGE);
	handle->ae->pAE_SetFastMode(handle->ae, TRUE);
	handle->ae->pAE_SetEVGrad(handle->ae, 20);
	AlgoMgr_GetWBGains(&u4RGain, &u4GGain, &u4BGain);
	for (ev = -20; ev <= 20; ev++) {
		handle->ae->pAE_SetEVComp(handle->ae, ev);
		wait_ae(handle, 9);
		AlgoMgr_GetExpoValue(&u4FNx10, &u4AGain, &u4DGain, &u4US);
		lum = handle->ae->pAE_GetLumY(handle->ae);
		pCalib_SaveSensorRaw(handle->sensor, FALSE, 10);
		sprintf(filename, "%s/%s[US=%d,AGain=%d,DGain=%d,RGain=%d,GGain=%d,BGain=%d,EVC=%f,Y=%d]_%dx%d_%d_%s.%s",
			DUMP_PATH, "raw", u4US, u4AGain, u4DGain, u4RGain, u4GGain, u4BGain, ev / 20.0f, lum, width,
			height, bits, sBayer, "raw");
		test_write_image(filename, width, height);
		pCalib_SaveISPRaw(handle->sensor);
		sprintf(filename, "%s/%s[US=%d,AGain=%d,DGain=%d,RGain=%d,GGain=%d,BGain=%d,EVC=%f,Y=%d]_%dx%d_%d.%s",
			DUMP_PATH, "yuv", u4US, u4AGain, u4DGain, u4RGain, u4GGain, u4BGain, ev / 20.0f, lum, width,
			height, 8, "yuv");
		test_write_image(filename, width, height);
	}
}

static void test_raw_loop(calibration_handle_t *handle)
{
	char filename[128];
	char sBayer[4] = {0};
	u32 iso100gain;
	u32 min_gain = 0, max_gain = 0;
	u32 u4FNx10, u4AGain, u4DGain, u4US;
	u32 u4RGain, u4GGain, u4BGain;
	int width, height;
	int bits;
	int i;

	memset(filename, 0, sizeof(filename));
	u4DGain = 0;
	cfg_getcfgbyenum(DBG_AE_CALI_ISO100GAIN, &iso100gain);
	handle->sensor->sen_ctl.sen_GetAEMinMaxGain(handle->sensor, &min_gain, &max_gain);
	ISP_GetISPCrop(handle->isp->isp_drv, &handle->crop_win);
	width = handle->crop_win.width + 1;
	height = handle->crop_win.height + 1;
	bits = data_precision_bits(handle->sensor->cus_sensor_handle->data_prec);
	RawGetBayerID(handle->isp->isp_drv->isp0_cfg->reg_isp_sensor_array, sBayer);
	handle->ae->pAE_SetAEWinWgtType(handle->ae, AE_AVERAGE);
	AlgoMgr_GetWBGains(&u4RGain, &u4GGain, &u4BGain);
	for (i = 0; i < 50; i++) {
		wait_ae(handle, 6);
		AlgoMgr_GetExpoValue(&u4FNx10, &u4AGain, &u4DGain, &u4US);
		pCalib_SaveSensorRaw(handle->sensor, FALSE, 10);
		sprintf(filename, "%s/%s[%d,US=%d,AGain=%d,DGain=%d,]_%dx%d_%d_%s.%s", DUMP_PATH, "raw", i, u4US, u4AGain,
			u4DGain, width, height, bits, sBayer, "raw");
		test_write_image(filename, width, height);
	}
	test_ae_normal(handle);
}

static void test_print_sdc(calibration_handle_t *handle, const char *fmt, const ISP_CALI_INFO *table, u16 idx)
{
	u8 color = GetRawCFAColor(handle->sensor->bayer_id, table[idx].x, table[idx].y);

	printf(fmt, "pCalib_TESTPIN", test_color_name(color), idx, table[idx].x, table[idx].y, table[idx].intensity);
}

static void test_sdc(calibration_handle_t *handle)
{
	SDC_CALI_DATAv2 data;
	SDC_CALI_CTRL *ctrl = &data.param;
	SDC_CALI_CTRL_ITEM item;
	u16 white_num;
	u16 channel, i;

	printf("[%s] Calibartion SDC - Start\n", "pCalib_TESTPIN");
	memset(data.sdc_white_table, 0xff, sizeof(data.sdc_white_table));
	memset(data.sdc_black_table, 0, sizeof(data.sdc_black_table));
	memset(data.sdc_mixer_table, 0xff, sizeof(data.sdc_mixer_table));
	ctrl->eItem = eSDC_CALI_WHITE;
	ctrl->uMixerRatio = 5;
	ctrl->uCaliImgNum[0] = 3;
	ctrl->uInvalidRatio[0] = 80;
	ctrl->u4CaliFlag[0] = SDC_FLAG_CLUSTER;
	ctrl->u2ValidValue[0] = 0;
	ctrl->u4TotalAmount[0] = 0;
	ctrl->u4ClusterAmount[0] = 0;
	printf("[%s] Calibartion SDC - pCalib_API_Cali_SDC_Apply : S\n", "pCalib_TESTPIN");
	handle->pCalib_API_Cali_SDC_Apply(handle, &data, ctrl);
	printf("[%s] Calibartion SDC - pCalib_API_Cali_SDC_Apply : E\n", "pCalib_TESTPIN");
	item = ctrl->eItem;
	printf("[%s] Calibartion SDC [%-10s] Result - calibration image numbers = %02d, cluster / total amounts = "
	       "%05d / %05d (%2.2f%%), valid value [%04d] = %04d\n",
	       "pCalib_TESTPIN",
	       item == eSDC_CALI_WHITE ? "CALI_WHITE" : item == eSDC_CALI_BLACK ? "CALI_BLACK" : "CALI_MIXER",
	       ctrl->uCaliImgNum[item], ctrl->u4ClusterAmount[item], ctrl->u4TotalAmount[item],
	       (float)ctrl->u4ClusterAmount[item] / (float)ctrl->u4TotalAmount[item] * 100.0f, SDC_TBL_MAX + 1,
	       ctrl->u2ValidValue[item]);
	ctrl->eItem = eSDC_CALI_MIXER;
	handle->pCalib_API_Cali_SDC_Apply(handle, &data, ctrl);
	printf("[%s] Show SDC calibration table [Each channel : top ten data information] -- Start\n", "pCalib_TESTPIN");
	white_num = (u16)(ctrl->uMixerRatio * SDC_CHANNEL_MAX / 100.0f);
	for (channel = 0; channel < SDC_TBL_MAX; channel += SDC_CHANNEL_MAX) {
		for (i = 0; i < SDC_CHANNEL_MAX; i++) {
			if (i > 9)
				continue;
			if (i < white_num)
				test_print_sdc(handle, "[%s] SDC white table (channel, index, x, y, value) = "
						       "(%-2s, %04d, %05d, %05d, %05d)\n",
					       data.sdc_white_table, channel + i);
			else
				test_print_sdc(handle, "[%s] SDC black table (channel, index, x, y, value) = "
						       "(%-2s, %04d, %05d, %05d, %05d)\n",
					       data.sdc_black_table, channel - white_num + i);
			test_print_sdc(handle, "[%s] SDC mixer table (channel, index, x, y, value) = "
					       "(%-2s, %04d, %05d, %05d, %05d)\n",
				       data.sdc_mixer_table, channel + i);
		}
	}
	printf("[%s] Show SDC calibration table [Each channel : top ten data information] -- End\n", "pCalib_TESTPIN");
	printf("[%s] Calibartion SDC - Done\n", "pCalib_TESTPIN");
}

static void test_print_table(calibration_handle_t *handle, const char *fmt, const ISP_CALI_INFO *table)
{
	u16 channel, i;

	for (channel = 0; channel < SDC_TBL_MAX; channel += SDC_CHANNEL_MAX)
		for (i = 0; i < 10; i++)
			test_print_sdc(handle, fmt, table, channel + i);
}

static void test_read_sdc(calibration_handle_t *handle)
{
	ISP_CALI_INFO table[SDC_TBL_MAX];

	printf("[%s] Verify table data from menuload - Start\n", "pCalib_TESTPIN");
	memset(table, 0, sizeof(table));
	printf("[%s] Read menuload calibration table[%d] = %s Start\n", "pCalib_TESTPIN", eMLOAD_ID_DP_TBL,
	       "eMLOAD_ID_DP_TBL");
	handle->pCalib_GetSDCData(handle, table);
	printf("[%s] Read menuload calibration table[%d] = %s End\n", "pCalib_TESTPIN", eMLOAD_ID_DP_TBL,
	       "eMLOAD_ID_DP_TBL");
	printf("[%s] Show read menuload calibration coordinate [Each channel : top ten data information] -- Start\n",
	       "pCalib_TESTPIN");
	test_print_table(handle, "[%s] CALIB_TEST1 : read menuload coordinate (channel, index, x, y, value) = "
				 "(%-2s, %04d, %04d, %04d, %04d)\n", table);
	printf("[%s] Show read menuload calibration coordinate [Each channel : top ten data information] -- End\n",
	       "pCalib_TESTPIN");
	printf("[%s] Verify table data from menuload - End\n", "pCalib_TESTPIN");
}

static void test_write_sdc(calibration_handle_t *handle)
{
	ISP_CALI_INFO table[SDC_TBL_MAX];

	memset(table, 0, sizeof(table));
	handle->pCalib_GetCalcSDCResult(handle, table);
	printf("[%s] Show SDC calibration table [Each channel : top ten data information] -- Start\n", "pCalib_TESTPIN");
	test_print_table(handle, "[%s] SDC table (channel, index, x, y, value) = (%-2s, %04d, %04d, %04d, %04d)\n",
			 table);
	printf("[%s] Show SDC calibration table [Each channel : top ten data information] -- End\n", "pCalib_TESTPIN");
	printf("[%s] Write SDC data to menuLoad -- Start!\n", "pCalib_TESTPIN");
	handle->pCalib_SetSDCData(handle, table);
	printf("[%s] Write SDC data to menuLoad -- Done!\n", "pCalib_TESTPIN");
}

static void test_histogram(calibration_handle_t *handle)
{
	u32 width, height;
	u32 hist[4096];
	const u16 *raw;
	u32 total = 0;
	u16 x, y;
	int i;

	puts("Show histogram statistics from raw data");
	width = calib_singleton->pSupportRes->width;
	height = calib_singleton->pSupportRes->height;
	pCalib_SetStatisticSource(handle);
	if (g_CalibFrameCounts < 2)
		pCalib_SetStatisticSource(handle);
	raw = (const u16 *)g_CalibMemInfo[0].pVirAddr;
	memset(hist, 0, sizeof(hist));
	for (y = 0; y < height; y++)
		for (x = 0; x < width; x++)
			hist[MIN2(raw[width * y + x], 4095)]++;
	for (i = 0; i < 4096; i++) {
		if (hist[i] == 0)
			continue;
		total += hist[i];
		printf("[%s] Show raw intensity [%04d] = %06d\n", "pCalib_TESTPIN", i, hist[i]);
	}
	printf("[%s] Show raw image total amount (image size) = %07d (%04d x %04d = %07d)\n", "pCalib_TESTPIN", total,
	       width, height, width * height);
}

static void test_ae_gain(calibration_handle_t *handle)
{
	u8 source_type = handle->source_type;
	u32 real_gain[2] = {0, 0};
	u32 min_gain = 0, max_gain = 0;

	handle->source_type = SOURCE_RAW;
	handle->ae->pAE_Pause(handle->ae);
	handle->sensor->sen_ctl.sen_GetAEMinMaxGain(handle->sensor, &min_gain, &max_gain);
	printf("[%s] Test --> Get AE Gain (min/max gain): min / max = %05d / %05d\n", "pCalib_TESTPIN", min_gain,
	       max_gain);
	handle->sensor->sen_ctl.sen_GetAEGain(handle->sensor, &real_gain[0]);
	handle->sensor->sen_ctl.sen_SetAEGain_cal(handle->sensor, min_gain);
	wait_vend(handle, 6);
	handle->sensor->sen_ctl.sen_GetAEGain(handle->sensor, &real_gain[1]);
	printf("[%s] Test --> Set AE Gain (Fixed min gain): current / fixed = %05d / %05d\n", "pCalib_TESTPIN",
	       real_gain[0], real_gain[1]);
	handle->sensor->sen_ctl.sen_SetAEGain_cal(handle->sensor, real_gain[0]);
	ae_restore(handle);
	handle->source_type = source_type;
}

static void pCalib_TESTPIN(calibration_handle_t *handle)
{
	static char buffer[512];
	static char *subopts;
	const char *option_token[32] = {
		"set source: [default,0]bayer [1]statistic [2]awb down sample [3]yuv",
		"calibrate min gain",
		"gain linearity",
		"shutter linearity",
		"obc",
		"lsc",
		"ldc",
		"iso100",
		"wb temperature curve",
		"wb unit gain",
		"wb white point window",
		"dpc dark pixels [cmd raw_thd diff_thd]",
		"EasyTuningTest [cmd ItemTag]",
		"save raw data",
		"save calibration data",
		"save cfg file",
		"save cfg file (overwrite iq)",
		"apply test alsc table",
		"dump test alsc table",
		"test 1",
		"test 2",
		"Bayer DNR raw data",
		"YC DNR raw data",
		"Bracketing raw/YC data (+-1EV)",
		"save raw data loop",
		"Calibration Static Defect Correction(SDC).",
		"Get SDC table from SRAMs.",
		"Set SDC table from DRAMs to SRAMs.",
		"Calculation histogram statistics from raw image.",
		"Get AE min/max gain value.",
		"exit",
		NULL,
	};
	const char delimiters[] = " ,\t";
	TESTPIN_t strTestParams;
	bool exit = FALSE;
	char *token;
	u32 choice;
	int source;
	int i;

	do {
		memset(buffer, 0, sizeof(buffer));
		memset(&strTestParams, 0, sizeof(strTestParams));
		subopts = buffer;
		ISP_LOG("-------Calibration available command-------\n");
		for (i = 0; option_token[i] != NULL; i++)
			ISP_LOG("[%d] %s\n", i, option_token[i]);
		ISP_LOG("Choice> ");
		fgets(buffer, 256, stdin);
		token = strtok(buffer, delimiters);
		choice = strtol(token, NULL, 10);
		if (choice <= 30) {
			while ((token = strtok(NULL, delimiters)) != NULL)
				strcpy((char *)strTestParams.u8Params[strTestParams.u4NumParams++], token);
		}
		InitImageBuffer();
		InitStatistBuffer(handle);
		subopts = (char *)strTestParams.u8Params;
		handle->use_init_setting = 1;
		switch (choice) {
		case 0:
			source = strtol((char *)strTestParams.u8Params, &subopts, 10);
			if (source < 4)
				pCalib_SetSourceType(handle, source);
			else
				ISP_LOG("no source type %d\n", source);
			break;
		case 1:
			handle->pCalib_GetMinSaturationGain(handle, NULL);
			handle->sensor->sen_ctl.sen_setCaliData_mingain(handle->sensor, handle->min_gain_cfg.min_gain);
			cfg_setcfgbyenum(DBG_cali_sensor_mingain, &handle->min_gain_cfg.min_gain);
			break;
		case 2:
			handle->pCalib_GainLinearity(handle, NULL);
			handle->sensor->sen_ctl.sen_setCaliData_gain_linearity(handle->sensor, handle->pGainRemove,
									       handle->remove_num);
			break;
		case 3:
			handle->pCalib_ShutterLinearity(handle, NULL);
			break;
		case 4:
			handle->pCalib_GetOBLevel(handle, NULL);
			handle->pCalib_API_Cali_OBC_Apply(handle, handle->iq, handle->ob_data.r_value,
							  handle->ob_data.gr_value, handle->ob_data.gb_value,
							  handle->ob_data.b_value);
			break;
		case 5:
			test_lsc(handle);
			break;
		case 6:
			pCalib_GainLinearity(handle, NULL);
			break;
		case 7:
			handle->pCalib_GetISO100(handle, NULL);
			handle->ae->pAE_SetCalibrationData(handle->ae, handle->strCaliData);
			for (i = 7; i <= 10; i++)
				handle->ae->pAE_GetDebugInfoByItem(handle->ae, i);
			break;
		case 9:
			test_wb_unit(handle);
			break;
		case 10:
			test_set_gain(handle);
			break;
		case 11:
			pCalib_GainLinearity11(handle);
			break;
		case 13:
			test_save_raw(handle);
			break;
		case 14:
			handle->pCalib_SaveCalibrationData(handle, "calibration.bin");
			break;
		case 15:
			test_save_cfg();
			break;
		case 16:
			test_save_iq_cfg();
			break;
		case 17:
			handle->isp->pHal_MLoadApply(handle->isp);
			handle->isp->pHal_WaitMloadDone(handle->isp, 5000);
			break;
		case 18:
			test_dump_alsc(handle);
			break;
		case 21:
			test_noise_images(handle, FALSE);
			break;
		case 22:
			test_noise_images(handle, TRUE);
			break;
		case 23:
			test_bracketing(handle);
			break;
		case 24:
			test_raw_loop(handle);
			break;
		case 25:
			test_sdc(handle);
			break;
		case 26:
			test_read_sdc(handle);
			break;
		case 27:
			test_write_sdc(handle);
			break;
		case 28:
			test_histogram(handle);
			break;
		case 29:
			test_ae_gain(handle);
			break;
		case 8:
		case 12:
		case 19:
		case 20:
			break;
		default:
			exit = TRUE;
			break;
		}
		FreeImageBuffer();
		FreeStatistBuffer(handle);
		handle->use_init_setting = 0;
	} while (!exit);
}

static void pCalib_InitFuncPtr(calibration_handle_t *handle)
{
	handle->pCalib_SetSourceType = pCalib_SetSourceType;
	handle->pCalib_SetAmbientLv = pCalib_SetAmbientLv;
	handle->pCalib_GetMinSaturationGain = pCalib_GetMinSaturationGain;
	handle->pCalib_GainLinearity = pCalib_GainLinearity;
	handle->pCalib_ShutterLinearity = pCalib_ShutterLinearity;
	handle->pCalib_GetOBLevel = pCalib_GetOBLevel;
	handle->pCalib_GetLscGain = pCalib_LSC_GetLscGain_v1;
	handle->pCalib_GetFPNTable = pCalib_GetFPNTable;
	handle->pCalib_GetISO100 = pCalib_GetISO100;
	handle->pCalib_GetAwbTemperatureCurve = pCalib_GetAwbTemperatureCurve;
	handle->pCalib_GetAwbWhitePointWindow = pCalib_GetAwbWhitePointWindow;
	handle->pCalib_GetDpcDarkPixels = pCalib_GetDpcDarkPixels;
	handle->pCalib_GetDpcBrightPixels = pCalib_GetDpcBrightPixels;
	handle->pCalib_GainStable = pCalib_GainStable;
	handle->pCalib_SaveCalibrationData = pCalib_SaveCalibrationData;
	handle->pCalib_SetSDCPara = pCalib_SetSDCPara;
	handle->pCalib_GetSDCPara = pCalib_GetSDCPara;
	handle->pCalib_SetSDCData = pCalib_SetSDCData;
	handle->pCalib_GetSDCData = pCalib_GetSDCData;
	handle->pCalib_CalculateSDC = pCalib_CalculateSDC;
	handle->pCalib_GetCalcSDCResult = pCalib_GetCalcSDCResult;
	handle->pCalib_TESTPIN = pCalib_TESTPIN;
	handle->pCalib_API_Cali_Set_MinGain = pCalib_API_Cali_Set_MinGain;
	handle->pCalib_API_Cali_Get_MinGain = pCalib_API_Cali_Get_MinGain;
	handle->pCalib_API_Cali_Set_ShutterLinearity = pCalib_API_Cali_Set_ShutterLinearity;
	handle->pCalib_API_Cali_Get_ShutterLinearity = pCalib_API_Cali_Get_ShutterLinearity;
	handle->pCalib_API_Cali_Set_GainLinearity = pCalib_API_Cali_Set_GainLinearity;
	handle->pCalib_API_Cali_Get_GainLinearity = pCalib_API_Cali_Get_GainLinearity;
	handle->pCalib_API_Cali_Set_ISO100 = pCalib_API_Cali_Set_ISO100;
	handle->pCalib_API_Cali_Get_ISO100 = pCalib_API_Cali_Get_ISO100;
	handle->pCalib_API_Cali_Set_OBC = pCalib_API_Cali_Set_OBC;
	handle->pCalib_API_Cali_Get_OBC = pCalib_API_Cali_Get_OBC;
	handle->pCalib_API_Cali_ALSC = pCalib_API_Cali_Set_ALSC;
	handle->pCalib_API_Cali_Set_ALSC = pCalib_API_Cali_Set_ALSC;
	handle->pCalib_API_Cali_Get_ALSC = pCalib_API_Cali_Get_ALSC;
	handle->pCalib_GetDebugInfo = pCalib_GetDebugInfo;
	handle->pCalib_GetDebugInfoByItem = pCalib_GetDebugInfoByItem;
	handle->pCalib_SetDebugInfoByItem = pCalib_SetDebugInfoByItem;
	handle->pCalib_GetParamFromCfg = pCalib_GetParamFromCfg;
	handle->pCalib_SetParamToCfg = pCalib_SetParamToCfg;
	handle->pCalib_API_Cali_Set_BV = pCalib_API_Cali_Set_BV;
	handle->pCalib_API_Cali_Get_BV = pCalib_API_Cali_Get_BV;
	handle->pCalib_API_Cali_MinGain_Apply = pCalib_API_Cali_MinGain_Apply;
	handle->pCalib_API_Cali_GainLinearity_Apply = pCalib_API_Cali_GainLinearity_Apply;
	handle->pCalib_API_Cali_ShutterLinearity_Apply = pCalib_API_Cali_ShutterLinearity_Apply;
	handle->pCalib_API_Cali_Set_ALSC_v2 = pCalib_API_Cali_Set_ALSC_v2;
	handle->pCalib_API_Cali_ALSC_Apply = pCalib_API_Cali_ALSC_Apply;
	handle->pCalib_API_Cali_OBC_Apply = pCalib_API_Cali_OBC_Apply;
	handle->pCalib_API_Cali_SDC_Apply = pCalib_API_Cali_SDC_Apply;
	handle->pCalib_API_Cali_Set_FPN = pCalib_API_Cali_Set_FPN;
	handle->pCalib_API_Cali_FPN_Apply = pCalib_API_Cali_FPN_Apply;
}

static void pCalib_InitParameters(calibration_handle_t *handle)
{
	int i;

	handle->source_type = SOURCE_RAW;
	handle->light_lv = 120;
	handle->enable_rawob = FALSE;
	handle->raw_max = 0x400;
	handle->raw_limit = 0x400 - 4;
	handle->center_ratio = 32;
	handle->grid_x = LSC_GRID_X;
	handle->grid_y = LSC_GRID_Y;
	handle->ob_data.r_value = 0;
	handle->ob_data.g_value = 0;
	handle->ob_data.b_value = 0;
	handle->ob_data.min_value = 0;
	handle->ob_data.ratio = 0x400;
	handle->lsc_data.targetRatioRGB = 80;
	handle->lsc_data.table_length = 32;
	handle->lsc_data.grid_x = LSC_GRID_X;
	handle->lsc_data.grid_y = LSC_GRID_Y;
	handle->pStatistics = NULL;
	for (i = 0; i < 3; i++) {
		handle->pRGBData[i] = NULL;
		handle->pRGBData_Grid[i] = NULL;
		handle->lsc_data.pfLSgain[i] = NULL;
		handle->lsc_data.pLSgain[i] = NULL;
	}
	handle->lsc_data.pRgain = NULL;
	handle->lsc_data.pGgain = NULL;
	handle->lsc_data.pBgain = NULL;
	handle->awb_lightnum = 7;
	handle->pAwbLightRG = IspSysCalloc(handle->awb_lightnum, sizeof(u32));
	handle->pAwbLightBG = IspSysCalloc(handle->awb_lightnum, sizeof(u32));
	handle->pAwbRGainRatio = IspSysCalloc(handle->awb_lightnum, sizeof(u32));
	handle->pAwbBGainRatio = IspSysCalloc(handle->awb_lightnum, sizeof(u32));
	handle->obcfg.weight_x = 3;
	handle->obcfg.weight_y = 3;
	memset(handle->sdc_cali_data.sdcTable, 0xff, sizeof(handle->sdc_cali_data.sdcTable));
	handle->use_init_setting = 0;
}

static void set_cfg32(u32 id, u32 value)
{
	cfg_setcfgbyenum(id, &value);
}

static void set_cfg16(u32 id, u16 value)
{
	cfg_setcfgbyenum(id, &value);
}

static void set_cfg8(u32 id, u8 value)
{
	cfg_setcfgbyenum(id, &value);
}

u32 calib_handle_init(void *handle, isp_hal_handle_t *isp, cam_ae_handle_t *ae, cam_awb_handle_t *awb,
		      struct __camsensor_handle_t *sensor, iq_handle_t *iq)
{
	u32 shutter_interval_tbl[INTERVAL_TBL_SIZE] = {240, 16, 30};
	u32 gain_interval_tbl[INTERVAL_TBL_SIZE] = {
		0x400, 0x40, 0x800, 0x80, 0x1000, 0x100, 0x2000, 0x200, 0x4000, 0x400, 0x8000
	};
	u16 param_obc_wei_tbl[9] = {1, 1, 1, 1, 1, 1, 1, 1, 1};
	u8 ypos[3][LSC_RATIO_POINTS] = {
		{60, 60, 58, 40, 18, 3, 2, 1, 1},
		{60, 60, 58, 40, 18, 3, 2, 1, 1},
		{60, 60, 58, 40, 18, 3, 2, 1, 1},
	};
	calibration_handle_t *phandle;
	u32 i;

	ISP_VERBOSE("Build Info:Nov 29 2017|15:59:39|calibration.c\n");
	phandle = IspSysCalloc(1, sizeof(calibration_handle_t));
	calib_singleton = phandle;
	phandle->isp = isp;
	phandle->ae = ae;
	phandle->sensor = sensor;
	phandle->awb = awb;
	phandle->iq = iq;
	pCalib_InitFuncPtr(phandle);
	pCalib_InitParameters(phandle);
	phandle->sensor->sen_ctl.sen_GetVideoRes(phandle->sensor, &phandle->pSupportRes);
	ISP_VERBOSE("[%s] sensor width:%d, height:%d\n", __FUNCTION__, phandle->pSupportRes->width,
		    phandle->pSupportRes->height);
	*(calibration_handle_t **)handle = phandle;

	cfg_getcfgbyenum(DBG_cali_sensor_mingain, &phandle->min_gain_cfg.min_gain);
	cfg_getcfgbyenum(DBG_cali_sensor_gain_linearity, phandle->pGainRemove);
	for (i = 0; i < GAIN_REMOVE_MAX; i++) {
		if (phandle->pGainRemove[i].gain == 0) {
			phandle->remove_num = i;
			break;
		}
	}
	phandle->sensor->sen_ctl.sen_setCaliData_mingain(phandle->sensor, phandle->min_gain_cfg.min_gain);
	phandle->sensor->sen_ctl.sen_setCaliData_gain_linearity(phandle->sensor, phandle->pGainRemove,
								phandle->remove_num);

	set_cfg32(DBG_CALI_MINGAIN_IN_INIT_SHUTTER, 33333);
	set_cfg16(DBG_CALI_MINGAIN_IN_GAIN_BASE, GAIN_1X);
	set_cfg8(DBG_CALI_MINGAIN_IN_GAIN_INTERVAL, 1);
	cfg_setcfgbyenum(DBG_CALI_SENSORLIN_IN_SHUTTER_STEP, shutter_interval_tbl);
	cfg_setcfgbyenum(DBG_CALI_SENSORLIN_IN_GAIN_STEP, gain_interval_tbl);
	set_cfg32(DBG_CALI_SENSORLIN_IN_INIT_SHUTTER, 8333);
	set_cfg16(DBG_CALI_SENSORLIN_IN_MAX_Y, 900);
	set_cfg32(DBG_CALI_SENSORLIN_IN_LINEARITY_THD, 420);
	set_cfg32(DBG_CALI_ISO100_IN_SHUTTER, 4166);
	set_cfg16(DBG_CALI_ISO100_IN_ISO, 100);
	set_cfg16(DBG_CALI_ISO100_IN_LV, 100);
	set_cfg16(DBG_CALI_ISO100_IN_LUMA, 47);
	set_cfg16(DBG_CALI_ISO100_IN_LUMA_THD, 5);
	set_cfg16(DBG_CALI_OBC_IN_TARGET, 0);
	cfg_setcfgbyenum(DBG_CALI_OBC_IN_WEI, param_obc_wei_tbl);
	set_cfg16(DBG_CALI_ALSC_IN_OB_A, 0);
	cfg_setcfgbyenum(DBG_CALI_ALSC_IN_RATIO, ypos);
	set_cfg32(DBG_CALI_ALSC_IN_CALI_TARGET, 120);
	set_cfg8(DBG_CALI_ALSC_IN_TID, 0);
	return 0;
}

u32 calib_handle_release(void *phandle)
{
	ISP_VERBOSE("[%s] start\n", __FUNCTION__);
	FreeCalibrationBuffer(phandle);
	if (calib_singleton != NULL) {
		IspSysFree(calib_singleton);
		calib_singleton = NULL;
	}
	ISP_VERBOSE("[%s] end\n", __FUNCTION__);
	return 0;
}
