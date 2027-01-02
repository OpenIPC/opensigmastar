#include <fcntl.h>
#include <sys/mman.h>
#include "camera_priv.h"
#include "RawUtils.h"

#define DEV_MEM_FLAGS (O_RDWR | O_SYNC)
/* Where the processor sees the DRAM. */
#define DRAM_BASE 0x20000000
#define OUTPUT_TIMEOUT_MS 3000

typedef struct {
	CAMERA_OUTPUT_TYPE_t eOutputType;
	void *pPhyBuffer;
	void *pVirBuffer;
	unsigned int BufSize;
	unsigned int sizeUsed;
	cameraSaveCB fpCB;
	void *pCBData;
} CameraSaveThreadData;

static int raw_shift_bit(CameraInfo_t *pCameraInfo)
{
	switch (pCameraInfo->pCamsensorHandle->cus_sensor_handle->data_prec) {
	case CUS_DATAPRECISION_10:
		return 6;
	case CUS_DATAPRECISION_12:
		return 4;
	default:
		return 0;
	}
}

static inline ISP_DATAPRECISION sensor_prec(CameraInfo_t *pCameraInfo)
{
	return (ISP_DATAPRECISION)pCameraInfo->pCamsensorHandle->cus_sensor_handle->data_prec;
}

MS_S32 cameraSaveIspOutput(CameraInfo_t *pCameraInfo, void *pPhyBuffer, u32 *pOutputSize)
{
	isp_hal_handle_t *handle = pCameraInfo->pIspHalHandle;
	int width = pCameraInfo->strCurResolution.width;
	int height = pCameraInfo->strCurResolution.height;
	ISP_INOUT_CONFIG output;
	int rc;

	*pOutputSize = width * height * 2;
	handle->pHal_WDMAReset(handle);
	memset(&output, 0, sizeof(output));
	output.crop_range.width = width;
	output.crop_range.height = height;
	output.srcdst = ISP_DATA_DST_WDMA_ISP;
	output.data_precision = ISP_DATAPRECISION_16;
	output.colorspace = ISP_COLOR_SPACE_BAYER;
	handle->pHal_SetupWMux(handle, output, FALSE, (u32)pPhyBuffer);
	rc = handle->pHal_WDMASwTrig(handle, TRUE, OUTPUT_TIMEOUT_MS);
	handle->pHal_WDMAEnable(handle, FALSE);
	return rc == 0 ? 0 : 8;
}

MS_S32 cameraSaveSensorRaw(CameraInfo_t *pCameraInfo, void *pPhyBuffer, unsigned long *pOutputSize,
			   ISP_DATA_SRCDST RawType)
{
	isp_hal_handle_t *handle = pCameraInfo->pIspHalHandle;
	int width = pCameraInfo->strCurResolution.width;
	int height = pCameraInfo->strCurResolution.height;
	ISP_CROP_RANGE crop_range;
	SEN_DATATYPE sensor;
	void *raw_addr_base;
	int length;
	int msys_fd;

	crop_range.x = pCameraInfo->strCurResolution.x;
	crop_range.y = pCameraInfo->strCurResolution.y;
	crop_range.width = width;
	crop_range.height = height;
	crop_range.degree = 0;
	crop_range.mirror_flip = 0;
	handle->pHal_GetSenDataType(handle, &sensor);
	if (sensor == SEN_DATATYPE_BAYER) {
		if (RawType == ISP_DATA_DST_WDMA_SIF)
			handle->pHal_RawSavePath(handle, ISP_COLOR_SPACE_BAYER, ISP_DATAPRECISION_16,
						 ISP_DATAPRECISION_16, crop_range, crop_range, (u32)pPhyBuffer,
						 sensor_prec(pCameraInfo));
		else if (RawType == ISP_DATA_DST_WDMA_ISPDS)
			handle->pHal_STSSavePath(handle, ISP_COLOR_SPACE_BAYER, ISP_DATAPRECISION_16,
						 ISP_DATAPRECISION_16, crop_range, crop_range, (u32)pPhyBuffer,
						 sensor_prec(pCameraInfo));
		else
			return 5;
	}
	length = width * height * 2;
	*pOutputSize = length;
	handle->pHal_WDMAEnable(handle, FALSE);
	if (RawType == ISP_DATA_DST_WDMA_SIF) {
		int shift_bit = raw_shift_bit(pCameraInfo);

		msys_fd = IspSysOpen("/dev/mem", DEV_MEM_FLAGS);
		if (msys_fd > 0) {
			raw_addr_base = IspSysMmap(NULL, length, PROT_READ | PROT_WRITE, MAP_SHARED, msys_fd,
						   (u32)pPhyBuffer | DRAM_BASE);
			RawAlignToLSBorMSB(TRUE, shift_bit, *pOutputSize & ~1, raw_addr_base);
			IspSysMunmap(raw_addr_base, *pOutputSize);
			IspSysClose(msys_fd);
		}
	}
	return 0;
}

MS_S32 cameraSaveISPYC(CameraInfo_t *pCameraInfo, void *pPhyBuffer, unsigned long *pOutputSize)
{
	isp_hal_handle_t *handle = pCameraInfo->pIspHalHandle;
	int x_start = pCameraInfo->strCurResolution.x;
	int y_start = pCameraInfo->strCurResolution.y;
	int width = pCameraInfo->strCurResolution.width;
	int height = pCameraInfo->strCurResolution.height;
	ISP_INOUT_CONFIG input, output;
	SEN_DATATYPE sensor;
	int rc;

	memset(&input, 0, sizeof(input));
	memset(&output, 0, sizeof(output));
	handle->pHal_GetSenDataType(handle, &sensor);
	output.crop_range.width = width - x_start;
	output.crop_range.height = height - y_start;
	output.srcdst = ISP_DATA_DST_WDMA_ISP;
	input.srcdst = ISP_DATA_SRC_SENSOR;
	if (sensor == SEN_DATATYPE_BAYER) {
		input.colorspace = ISP_COLOR_SPACE_BAYER;
		input.data_precision = sensor_prec(pCameraInfo);
		output.colorspace = ISP_COLOR_SPACE_BAYER;
		output.data_precision = ISP_DATAPRECISION_16;
		*pOutputSize = output.crop_range.width * output.crop_range.height * 2;
	} else {
		input.colorspace = ISP_COLOR_SPACE_YUV;
		input.data_precision = ISP_DATAPRECISION_8;
		output.colorspace = ISP_COLOR_SPACE_YUV;
		output.data_precision = ISP_DATAPRECISION_8;
		*pOutputSize = output.crop_range.width * output.crop_range.height;
	}
	input.crop_range.x = x_start;
	input.crop_range.y = y_start;
	input.crop_range.width = width;
	input.crop_range.height = height;
	if (handle->pHal_WaitVEndSR(handle, OUTPUT_TIMEOUT_MS))
		return 9;
	handle->pHal_Reset(handle);
	handle->pHal_WDMAReset(handle);
	handle->pHal_SetupRMux(handle, input, FALSE, (u32)pPhyBuffer, sensor_prec(pCameraInfo));
	handle->pHal_SetupWMux(handle, output, FALSE, (u32)pPhyBuffer);
	rc = handle->pHal_WDMASwTrig(handle, TRUE, OUTPUT_TIMEOUT_MS);
	handle->pHal_WDMAEnable(handle, FALSE);
	return rc == 0 ? 0 : 8;
}

MS_S32 cameraSaveISPRaw(CameraInfo_t *pCameraInfo, void *pPhyBuffer, u32 *pOutputSize, ISP_DATA_SRCDST RawType)
{
	isp_hal_handle_t *handle = pCameraInfo->pIspHalHandle;
	int width = pCameraInfo->strCurResolution.width;
	int height = pCameraInfo->strCurResolution.height;
	int length = width * height * 2;
	ISP_CROP_RANGE crop_range;
	SEN_DATATYPE sensor;
	ISP_COLOR_SPACE colorspace;
	ISP_DATAPRECISION prec;
	Hal_RawSavePath save;
	void *raw_addr_base;
	int msys_fd;
	int rc;

	crop_range.x = pCameraInfo->strCurResolution.x;
	crop_range.y = pCameraInfo->strCurResolution.y;
	crop_range.width = width;
	crop_range.height = height;
	crop_range.degree = 0;
	crop_range.mirror_flip = 0;
	msys_fd = IspSysOpen("/dev/mem", DEV_MEM_FLAGS);
	raw_addr_base = IspSysMmap(NULL, length, PROT_READ | PROT_WRITE, MAP_SHARED, msys_fd,
				   (u32)pPhyBuffer | DRAM_BASE);
	handle->pHal_GetSenDataType(handle, &sensor);
	if (sensor == SEN_DATATYPE_BAYER) {
		colorspace = ISP_COLOR_SPACE_BAYER;
		prec = ISP_DATAPRECISION_16;
	} else {
		colorspace = ISP_COLOR_SPACE_YUV;
		prec = ISP_DATAPRECISION_8;
	}
	if (RawType == ISP_DATA_DST_WDMA_SIF) {
		save = handle->pHal_RawSavePath;
	} else if (RawType == ISP_DATA_DST_WDMA_ISPDS) {
		save = handle->pHal_STSSavePath;
	} else {
		if (msys_fd)
			IspSysClose(msys_fd);
		return 5;
	}
	rc = save(handle, colorspace, prec, prec, crop_range, crop_range, (u32)pPhyBuffer, sensor_prec(pCameraInfo));
	*pOutputSize = length;
	if (rc) {
		ISP_ERR("#########Fail!!##########\n");
		if (msys_fd)
			IspSysClose(msys_fd);
		return 8;
	}
	handle->pHal_WDMAEnable(handle, FALSE);
	if (RawType == ISP_DATA_DST_WDMA_SIF) {
		RawAlignToLSBorMSB(TRUE, raw_shift_bit(pCameraInfo), *pOutputSize & ~1, raw_addr_base);
		IspSysMunmap(raw_addr_base, *pOutputSize);
	}
	if (msys_fd)
		IspSysClose(msys_fd);
	return 0;
}

unsigned int cameraGetRawSize(CAMERA_OUTPUT_TYPE_t eOutputType, MS_CAM_U32 *rawSize)
{
	switch (eOutputType) {
	case CAMERA_OUTPUT_RAW:
	case CAMERA_OUTPUT_YC:
	case CAMERA_OUTPUT_STS:
		*rawSize = strCameraInfo.pSupportRes->width * strCameraInfo.pSupportRes->height * 2;
		return 0;
	default:
		return 5;
	}
}

/* Saving changes the sensor's data width in the ISP; it is put back here. */
static inline void restore_sensor_prec(CameraInfo_t *pCameraInfo)
{
	pCameraInfo->pIspHalHandle->pHal_SenDataPrecision(pCameraInfo->pIspHalHandle, sensor_prec(pCameraInfo));
}

MS_CAM_S32 cameraSave(CAMERA_OUTPUT_TYPE_t eOutputType, void *pPhyBuffer, void *pVirBuffer, char *filename)
{
	u32 u4OutputSize = 0;

	if (!HANDLE_OK(strCameraInfo.pIspHalHandle, "ISP HAL"))
		return -1;
	switch (eOutputType) {
	case CAMERA_OUTPUT_RAW:
		cameraSaveISPRaw(&strCameraInfo, pPhyBuffer, &u4OutputSize, ISP_DATA_DST_WDMA_SIF);
		break;
	case CAMERA_OUTPUT_YC:
		cameraSaveIspOutput(&strCameraInfo, pPhyBuffer, &u4OutputSize);
		break;
	case CAMERA_OUTPUT_STS:
		cameraSaveISPRaw(&strCameraInfo, pPhyBuffer, &u4OutputSize, ISP_DATA_DST_WDMA_ISPDS);
		break;
	case CAMERA_OUTPUT_VDOS:
		break;
	default:
		return 5;
	}
	restore_sensor_prec(&strCameraInfo);
	return 0;
}

long cameraSaveEX(CAMERA_OUTPUT_TYPE_t eOutputType, void *pPhyBuffer, void *pVirBuffer, const char *filename,
		  unsigned int BufSize, unsigned int *sizeUsed)
{
	static pthread_mutex_t api_lock = PTHREAD_MUTEX_INITIALIZER;
	unsigned int RawSize = -1;
	u32 u4OutputSize = 0;

	pthread_mutex_lock(&api_lock);
	if (!HANDLE_OK(strCameraInfo.pIspHalHandle, "ISP HAL"))
		return -1;
	if (eOutputType == CAMERA_OUTPUT_RAW || eOutputType == CAMERA_OUTPUT_YC)
		RawSize = strCameraInfo.pSupportRes->width * strCameraInfo.pSupportRes->height * 2;
	if (BufSize < RawSize) {
		pthread_mutex_unlock(&api_lock);
		return 11;
	}
	switch (eOutputType) {
	case CAMERA_OUTPUT_RAW:
		cameraSaveISPRaw(&strCameraInfo, pPhyBuffer, &u4OutputSize, ISP_DATA_DST_WDMA_SIF);
		break;
	case CAMERA_OUTPUT_YC:
		cameraSaveIspOutput(&strCameraInfo, pPhyBuffer, &u4OutputSize);
		break;
	default:
		pthread_mutex_unlock(&api_lock);
		return 5;
	}
	restore_sensor_prec(&strCameraInfo);
	if (sizeUsed != NULL)
		*sizeUsed = u4OutputSize;
	pthread_mutex_unlock(&api_lock);
	return 0;
}

void *CameraSaveRoutine(void *data)
{
	CameraSaveThreadData *_data = data;

	cameraSaveEX(_data->eOutputType, _data->pPhyBuffer, _data->pVirBuffer, NULL, _data->BufSize, &_data->sizeUsed);
	_data->fpCB(_data->pCBData, _data->sizeUsed);
	IspSysFree(_data);
	pthread_detach(pthread_self());
	return NULL;
}

long cameraSaveAsync(CAMERA_OUTPUT_TYPE_t eOutputType, void *pPhyBuffer, void *pVirBuffer, unsigned int BufSize,
		     cameraSaveCB fpCB, void *pCBData)
{
	CameraSaveThreadData *data;
	pthread_attr_t attr;
	pthread_t thread;
	int r;

	if (!HANDLE_OK(strCameraInfo.pIspHalHandle, "ISP HAL"))
		return -1;
	data = IspSysMalloc(sizeof(*data));
	data->eOutputType = eOutputType;
	data->pPhyBuffer = pPhyBuffer;
	data->pVirBuffer = pVirBuffer;
	data->BufSize = BufSize;
	data->sizeUsed = 0;
	data->fpCB = fpCB;
	data->pCBData = pCBData;
	pthread_attr_init(&attr);
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
	r = pthread_create(&thread, NULL, CameraSaveRoutine, data);
	pthread_attr_destroy(&attr);
	return r;
}

MS_S32 cameraProcessRaw(CameraInfo_t *pCameraInfo, void *pInPhyBuffer, void *pOutPhyBuffer, ISP_DATAPRECISION sen_prec)
{
	isp_hal_handle_t *handle = pCameraInfo->pIspHalHandle;
	int x_start = pCameraInfo->strCurResolution.x;
	int y_start = pCameraInfo->strCurResolution.y;
	int width = pCameraInfo->strCurResolution.width;
	int height = pCameraInfo->strCurResolution.height;
	ISP_INOUT_CONFIG input, output;
	SEN_DATATYPE sensor;

	memset(&input, 0, sizeof(input));
	memset(&output, 0, sizeof(output));
	handle->pHal_GetSenDataType(handle, &sensor);
	input.srcdst = ISP_DATA_SRC_RDMA;
	output.srcdst = ISP_DATA_DST_WDMA_ISP;
	if (sensor == SEN_DATATYPE_BAYER) {
		input.colorspace = ISP_COLOR_SPACE_BAYER;
		input.data_precision = ISP_DATAPRECISION_16;
		output.colorspace = ISP_COLOR_SPACE_BAYER;
		output.data_precision = ISP_DATAPRECISION_16;
	} else {
		input.colorspace = ISP_COLOR_SPACE_YUV;
		input.data_precision = ISP_DATAPRECISION_8;
		output.colorspace = ISP_COLOR_SPACE_YUV;
		output.data_precision = ISP_DATAPRECISION_8;
	}
	input.crop_range.x = x_start;
	input.crop_range.y = y_start;
	input.crop_range.width = width;
	input.crop_range.height = height;
	output.crop_range.width = width - x_start;
	output.crop_range.height = height - y_start;
	handle->pHal_Reset(handle);
	handle->pHal_WDMAReset(handle);
	handle->pHal_SetupRMux(handle, input, FALSE, (u32)pInPhyBuffer, sen_prec);
	handle->pHal_SetupWMux(handle, output, FALSE, (u32)pOutPhyBuffer);
	handle->pHal_WDMASwTrig(handle, FALSE, 0);
	handle->pHal_RDMASwTrig(handle, FALSE, 0);
	handle->pHal_WaitWDMADone(handle, 1000);
	handle->pHal_RDMAEnable(handle, FALSE);
	handle->pHal_WDMAEnable(handle, FALSE);
	restore_sensor_prec(pCameraInfo);
	return 0;
}

MS_S32 cameraGetDebugInfo(void *pDebugBuffer)
{
	if (strCameraInfo.pDbgBuf == NULL) {
		strCameraInfo.u4DbgBufSize = cameraInitDebugBufferInfo(&strCameraInfo.pDbgItems, NULL);
		strCameraInfo.pDbgBuf = IspSysCalloc(1, strCameraInfo.u4DbgBufSize);
	}
	return 0;
}

unsigned int cameraGetIQDbgInfoSize(MS_CAM_UL32 *iq_size)
{
	*iq_size = libcamera_GetCameraInfo(NULL)->u4DbgBufSize;
	return 0;
}

long cameraGetIQDbgInfo(void *data, unsigned int BufSize, unsigned int *sizeUsed)
{
	PCameraInfo_t camerainfo = libcamera_GetCameraInfo(NULL);

	memcpy(data, camerainfo->pDbgBuf, camerainfo->u4DbgBufSize);
	*sizeUsed = camerainfo->u4DbgBufSize;
	return 0;
}
