#include <fcntl.h>
#include <pthread.h>
#include <stddef.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include "camera_priv.h"
#include "drv_ms_clkpad.h"
#include "hal_ms_isp_i2c.h"
#include "hal_ms_isp_i2c_external.h"
#include "iniparser.h"
#include "isp_cmd_list.h"
#include "isp_ioctl.h"
#include "mdrv_hvsp_io_i3_st.h"
#include "mdrv_isp_io_st.h"
#include "msiomap.h"
#include "version_info.h"

extern ISP_I2C cus_i2c_probe(void);
extern bool xml_iqfile_VersionCheck(int iq_file_ver);

#define ISP_FW_VERSION "4.5"

#define IOCTL_ISP_GET_INFO 0x4905
#define IOCTL_ISP_SET_AE_IMG_INFO 0x490a
#define IOCTL_ISP_INIT 0x490d
#define IOCTL_HVSP_SET_IN_CONFIG 0x3100
#define HVSP_IOCTL_VERSION 0x4d530100

ISP_VERSION_INFO

ISP_I2C i2c_bus;
ISP_DBG_PROPERTY dbg_prop;
CameraInfo_t strCameraInfo;
CameraInfo_t NewCameraInfo;
IQ_PARA_MSG g_checkIQParaStatus;
pthread_mutex_t gOpenCloseBarrier = PTHREAD_MUTEX_INITIALIZER;
power_mgr_handle *power_mgr_hnd;
CAM_IQ_XML_VERSION g_IqVersionInfo;
CAM_IQ_XML_VERSION g_IspFWVersionInfo;
MS_CAM_BOOL _gCusAE;

PCameraInfo_t libcamera_GetCameraInfo(unsigned long *max_size)
{
	if (strCameraInfo.pDbgBuf == NULL) {
		strCameraInfo.u4DbgBufSize = cameraInitDebugBufferInfo(&strCameraInfo.pDbgItems, max_size);
		strCameraInfo.pDbgBuf = IspSysCalloc(1, strCameraInfo.u4DbgBufSize);
		ISP_DBG("malloc buf:%x %x\r\n", (unsigned int)strCameraInfo.pDbgBuf,
			(unsigned int)strCameraInfo.u4DbgBufSize);
	} else if (max_size != NULL) {
		cameraInitDebugBufferInfo(&strCameraInfo.pDbgItems, max_size);
	}
	return (PCameraInfo_t)&strCameraInfo;
}

/*
 * The 3A thread writes to this buffer (cfg_setcfgbyenum). It runs when cameraOpenEX()
 * calls this, and cameraClose() does not wait for its end. So there is no safe moment to
 * free the buffer: it is cleared, and the next cameraOpenEX() uses it again.
 */
void libcamera_ReleaseDBGBuffer(void)
{
	if (strCameraInfo.pDbgBuf == NULL)
		return;
	memset(strCameraInfo.pDbgBuf, 0, strCameraInfo.u4DbgBufSize);
}

MS_CAM_S32 cameraConfigICP(u32 u4Width, u32 u4Height)
{
	return 0;
}

int filename_get_ext(const char *filename, char *ext)
{
	int n = strlen(filename);

	while (n > 0) {
		n--;
		if (filename[n] == '.')
			break;
	}
	strcpy(ext, &filename[n + 1]);
	return n;
}

int filename_remove_ext(const char *filename, char *out)
{
	int n = strlen(filename);

	while (n > 0) {
		n--;
		if (filename[n] == '.')
			break;
	}
	memcpy(out, filename, n);
	out[n] = 0;
	return n;
}

int cameraLoadIQFile(camsensor_handle_t *pCamsensorHandle)
{
	char IQ_filename[128];
	char IQ_filename_no_ext[128];
	char ext[128];
	int outbuf_size;
	void *outbuf;
	int ret = -1;
	int need;

	if (filemgr_get_file_path_name(&g_file_mgr, FILE_ID_IQ, IQ_filename) < 0)
		return -1;
	filename_get_ext(IQ_filename, ext);
	ISP_LOG("IQ file name = %s\n", IQ_filename);

	if (strcmp(ext, "mz") != 0) {
		ISP_LOG("ERR: IQ file must be mz format.\n");
		return -1;
	}
	filename_remove_ext(IQ_filename, IQ_filename_no_ext);
	outbuf_size = unmzGetSize(IQ_filename);
	if (outbuf_size > 0) {
		/* The block of settings is copied whole: a shorter one is followed by zeroes. */
		need = sizeof(CfgBinHeader) + libcamera_GetCameraInfo(0)->u4DbgBufSize;
		outbuf = IspSysCalloc(1, outbuf_size > need ? outbuf_size : need);
		if (outbuf == NULL)
			return -1;
		if (unmzToMem(IQ_filename, outbuf) == 0) {
			strcpy(IQ_filename, IQ_filename_no_ext);
			cfg_InitBinInfo(outbuf);
			ret = 0;
		}
		IspSysFree(outbuf);
	}
	return ret;
}

int Set_AE_WinInfo(isp_handle_t *handle, u32 img_w, u32 img_h, u32 blk_w, u32 blk_h, u32 rot)
{
	isp_isr_ae_img_info info;

	if (handle->isp_dev == 0)
		return -1;
	info.img_w = img_w;
	info.img_h = img_h;
	info.blk_w = blk_w;
	info.blk_h = blk_h;
	switch (rot) {
	case 0:
	case 180:
		info.rot = 0;
		break;
	case 90:
	case 270:
		info.rot = 1;
		break;
	default:
		return -1;
	}
	ioctl(handle->isp_dev, IOCTL_ISP_SET_AE_IMG_INFO, &info);
	return 0;
}

#define PROC_SET(cls, type, member, val) \
	ispSetProcfsAttr(&handle[cls], (void *)(uintptr_t)(val), offsetof(struct type, member), MS_PROC_ATTR_UINT)

int IspProcfs_UpdatePerFrame(ISP_PROCFS_HANDLE *handle)
{
	ISP_IOCTL_INFO isp_info;
	AWB_ISP_GAIN awb_gain;
	AE_BANDING hz;
	u16 _val;
	u32 val = 0;
	int fd = IspSysOpen("/dev/isp", O_RDWR);

	if (fd < 0)
		return -1;
	ioctl(fd, IOCTL_ISP_GET_INFO, &isp_info);
	IspSysClose(fd);
	PROC_SET(ISP_DEVINFO, devinfo_mmap, IntCount, isp_info.int_cnt);
	PROC_SET(ISP_DEVINFO, devinfo_mmap, FrameInterval, isp_info.frame_interval);
	val = strCameraInfo.pIspHalHandle->FrameState->u4FrameCnt;
	PROC_SET(ISP_DEVINFO, devinfo_mmap, FrameNumber, val);
	PROC_SET(ISP_DEVINFO, devinfo_mmap, Rotation, strCameraInfo.strCurResolution.degree);

	strCameraInfo.pCamsensorHandle->sen_ctl.sen_GetAEGain(strCameraInfo.pCamsensorHandle, &val);
	PROC_SET(ISP_SENSORINFO, sensorinfo_mmap, Gain, val);
	strCameraInfo.pCamsensorHandle->sen_ctl.sen_GetAEUSecs(strCameraInfo.pCamsensorHandle, &val);
	PROC_SET(ISP_SENSORINFO, sensorinfo_mmap, Shutter, val);
	val = strCameraInfo.pCamsensorHandle->sen_ctl.sen_GetFPS(strCameraInfo.pCamsensorHandle, 0);
	PROC_SET(ISP_SENSORINFO, sensorinfo_mmap, Fps, val);

	if (!dbg_prop.algo_enable || strCameraInfo.pIspHalHandle->sensor_type)
		return 0;

	strCameraInfo.pAeHandle->pAE_GetFlicker(strCameraInfo.pAeHandle, &hz);
	if (hz == BANDING_50HZ)
		val = 50;
	else if (hz == BANDING_60HZ)
		val = 60;
	PROC_SET(ISP_AE, ae_mmap, AntiFlicker, val);
	PROC_SET(ISP_AE, ae_mmap, IspGain, strCameraInfo.pIspHalHandle->u4ISPDigitalGain);
	strCameraInfo.pAeHandle->pAE_GetISO(strCameraInfo.pAeHandle, &val);
	PROC_SET(ISP_AE, ae_mmap, ISO, val);

	strCameraInfo.pAwbHandle->pAWB_GetWBIspGain(strCameraInfo.pAwbHandle, &awb_gain);
	PROC_SET(ISP_AWB, awb_mmap, GainR, awb_gain.Rgain);
	PROC_SET(ISP_AWB, awb_mmap, GainGr, awb_gain.Grgain);
	PROC_SET(ISP_AWB, awb_mmap, GainGb, awb_gain.Gbgain);
	PROC_SET(ISP_AWB, awb_mmap, GainB, awb_gain.Bgain);
	_val = 0;
	strCameraInfo.pAwbHandle->pAWB_GetColorTemp(strCameraInfo.pAwbHandle, &_val);
	PROC_SET(ISP_AWB, awb_mmap, ColorTmp, _val);

	PROC_SET(ISP_IQ, iq_mmap, IQIndex, strCameraInfo.pIqHandle->iq_info3a.iq_ind_now);
	return 0;
}

int IspProcfs_UpdateCameraOpen(ISP_PROCFS_HANDLE *handle)
{
	ISP_DATAPRECISION fmt;
	CUS_SHUTTER_INFO shutter_info;
	u32 max_gain;
	u32 min_gain;
	u32 val;

	PROC_SET(ISP_DEVINFO, devinfo_mmap, RawCropX, strCameraInfo.strCurResolution.x);
	PROC_SET(ISP_DEVINFO, devinfo_mmap, RawCropY, strCameraInfo.strCurResolution.y);
	PROC_SET(ISP_DEVINFO, devinfo_mmap, RawCropWidth, strCameraInfo.strCurResolution.width);
	PROC_SET(ISP_DEVINFO, devinfo_mmap, RawCropHeight, strCameraInfo.strCurResolution.height);
	strCameraInfo.pIspHalHandle->pHal_GetSenDataPrecision(strCameraInfo.pIspHalHandle, &fmt);
	switch (fmt) {
	case ISP_DATAPRECISION_8:
		val = 8;
		break;
	case ISP_DATAPRECISION_10:
		val = 10;
		break;
	case ISP_DATAPRECISION_12:
		val = 12;
		break;
	case ISP_DATAPRECISION_16:
		val = 16;
		break;
	default:
		val = 0;
		break;
	}
	PROC_SET(ISP_DEVINFO, devinfo_mmap, RawPixelWidth, val);

	ispSetProcfsAttr(&handle[ISP_SENSORINFO], strCameraInfo.pCamsensorHandle->cus_sensor_handle->model_id,
			 offsetof(struct sensorinfo_mmap, ModuleName), MS_PROC_ATTR_STRING);
	strCameraInfo.pCamsensorHandle->sen_ctl.sen_GetShutterInfo(strCameraInfo.pCamsensorHandle, &shutter_info);
	PROC_SET(ISP_SENSORINFO, sensorinfo_mmap, MaxExpTime, shutter_info.max);
	PROC_SET(ISP_SENSORINFO, sensorinfo_mmap, MinExpTime, shutter_info.min);
	strCameraInfo.pCamsensorHandle->sen_ctl.sen_GetAEMinMaxGain(strCameraInfo.pCamsensorHandle, &min_gain,
								    &max_gain);
	PROC_SET(ISP_SENSORINFO, sensorinfo_mmap, MinGain, min_gain);
	PROC_SET(ISP_SENSORINFO, sensorinfo_mmap, MaxGain, max_gain);
	return 0;
}

void IspPollInit(void)
{
	struct epoll_event event;

	strCameraInfo.PollHandle.dev_fd = IspSysOpen("/dev/isp", O_RDWR);
	strCameraInfo.PollHandle.poll_fd = epoll_create1(0);
	event = strCameraInfo.PollHandle.event;
	event.data.fd = strCameraInfo.PollHandle.dev_fd;
	event.events = EPOLLOUT;
	strCameraInfo.PollHandle.event = event;
	epoll_ctl(strCameraInfo.PollHandle.poll_fd, EPOLL_CTL_ADD, strCameraInfo.PollHandle.dev_fd, &event);
	strCameraInfo.PollHandle.events = IspSysCalloc(64, sizeof(struct epoll_event));
}

void IspPollDeinit(void)
{
	IspSysClose(strCameraInfo.PollHandle.dev_fd);
	IspSysClose(strCameraInfo.PollHandle.poll_fd);
	IspSysFree(strCameraInfo.PollHandle.events);
}

void camera_set_cfg_files(void)
{
	char cfg_path[64];

	get_isp_cfg_path(cfg_path);
	filemgr_init(&g_file_mgr);
	filemgr_set_file_dir(&g_file_mgr, cfg_path);
	filemgr_set_file(&g_file_mgr, FILE_ID_MODULE, "sensor_db.cfg");
	filemgr_set_file(&g_file_mgr, FILE_ID_LDC_DMA, "DumpDataLDC_DistMapMIUPack_0000.bin");
	filemgr_set_file(&g_file_mgr, FILE_ID_LDC_HORZ, "DumpDataLDC_Coeff_HorMIUPack_0000.bin");
	filemgr_set_file(&g_file_mgr, FILE_ID_LDC_VERT, "DumpDataLDC_Coeff_VerMIUPack_0000.bin");
}

static inline int i2c_is_internal(void)
{
	return i2c_bus == ISP_I2C_0 || i2c_bus == ISP_I2C_1;
}

void camera_i2c_release(void)
{
	if (i2c_is_internal()) {
		ISP_DBG("## isp_i2c_release\n");
		isp_i2c_release(strCameraInfo.pI2cHandle);
	} else {
		ISP_DBG("## isp_external_i2c_release\n");
		isp_external_i2c_release(strCameraInfo.pI2cHandle);
	}
}

/* The index for a clock given in MHz. */
int isp_clk_index(int mhz)
{
	switch (mhz) {
	case 54:
		return ISP_CLK_54M;
	case 72:
		return ISP_CLK_72M;
	case 123:
		return ISP_CLK_123P4M;
	case 144:
		return ISP_CLK_144M;
	case 86:
	default:
		return ISP_CLK_86P4M;
	}
}

void i2c_follow_isp_clk(int clk)
{
	u32 hz;

	switch (clk) {
	case ISP_CLK_86P4M:
		hz = 86400000;
		break;
	case ISP_CLK_72M:
		hz = 72000000;
		break;
	case ISP_CLK_54M:
		hz = 54000000;
		break;
	case ISP_CLK_144M:
		hz = 144000000;
		break;
	default:
		hz = 123400000;
		break;
	}
	isp_i2c_setISPClk(strCameraInfo.pI2cHandle, hz);
}

static void check_iq_version(void)
{
	char fw_version[] = ISP_FW_VERSION;
	char *major, *minor;

	cfg_getcfgbyenum(DBG_VERSION_VENDOR, &g_IqVersionInfo.format);
	cfg_getcfgbyenum(DBG_VERSION_MAJOR, &g_IqVersionInfo.major);
	cfg_getcfgbyenum(DBG_VERSION_MINOR, &g_IqVersionInfo.minor);
	ISP_LOG("========= IQ file Version [Hexadecimal] : %02X.%02X.%02X =========\n",
		g_IqVersionInfo.major, g_IqVersionInfo.minor, g_IqVersionInfo.format);
	major = strtok(fw_version, ".");
	minor = strtok(NULL, ".");
	g_IspFWVersionInfo.major = atoi(major);
	g_IspFWVersionInfo.minor = atoi(minor);
	ISP_LOG("=========  ISP FW Version [Hexadecimal] : %02X.%02X    =========\n",
		g_IspFWVersionInfo.major, g_IspFWVersionInfo.minor);

	if (xml_iqfile_VersionCheck(g_IqVersionInfo.major)) {
		g_checkIQParaStatus = IQ_PARA_VER_PASS;
		printf("[%s][Success] Version match!!     IQ file version = %02X.%02X  XML version = %02X.%02X\n",
		       "cameraOpenEX", g_IqVersionInfo.major, g_IqVersionInfo.minor,
		       g_IspFWVersionInfo.major, g_IspFWVersionInfo.minor);
	} else {
		g_checkIQParaStatus = g_IqVersionInfo.major ? IQ_PARA_VER_ERROR : IQ_PARA_CFG_MISS;
		printf("[%s][ Error ] Version not match!! IQ file version = %02X.%02X  XML version = %02X.%02X\n",
		       "cameraOpenEX", g_IqVersionInfo.major, g_IqVersionInfo.minor,
		       g_IspFWVersionInfo.major, g_IspFWVersionInfo.minor);
	}
}

#define RELEASE(handle, func) do { \
	if (strCameraInfo.handle != NULL) { \
		func(strCameraInfo.handle); \
		strCameraInfo.handle = NULL; \
	} \
} while (0)

/* What cameraOpenEX and cameraClose do last. */
static void release_common(void)
{
	filemgr_release(&g_file_mgr);
	if (power_mgr_hnd != NULL)
		power_mgr_release(power_mgr_hnd);
	uninit_isp_log();
	uninit_global_info();
	if (dbg_prop.iq_enable && dbg_prop.algo_enable)
		ispProcfsUninit();
}

static void show_dbg_info(void)
{
	show_malloc_dbg_info();
	show_fopen_dbg_info();
	show_open_dbg_info();
	show_dlopen_dbg_info();
}

static void open_failed(void)
{
	strCameraInfo.pIspHalHandle->exit = 1;
	cus_3a_algo_stop();
	Set_ISP_Pwr(FALSE);
	Set_SR_PCLK(0);
	Set_ISP_Clk(ISP_CLK_OFF);
	RELEASE(pCalibrationHandle, calib_handle_release);
	RELEASE(pAfHandle, af_handle_release);
	RELEASE(pAwbHandle, awb_handle_release);
	RELEASE(pAeHandle, ae_handle_release);
	RELEASE(pIqHandle, iq_handle_release);
	RELEASE(pCamsensorHandle, camsensor_release);
	if (strCameraInfo.pI2cHandle != NULL) {
		camera_i2c_release();
		strCameraInfo.pI2cHandle = NULL;
	}
	RELEASE(pIspHalHandle, isp_hal_release);
	cmd_list_free_all();
	MsIoMapExit();
	IspPollDeinit();
	release_common();
	cfg_ReleaseDBGInfo();
	show_dbg_info();
}

MS_CAM_S32 cameraOpenEX(MS_CAM_U32 width, MS_CAM_U32 height, MS_CAM_U32 fps, camera_param *param)
{
	CAM_IQ_XML_VERSION no_version = { 0 };
	int cus_ae, cus_awb, cus_af;
	int isp_clk, prop_isp_clk;
	isp_ioctl_isp_init isp_init_param;
	ISP_CROP_RANGE crop;
	dictionary *cfg_file;
	char tmp_str[128];
	u32 sensor_id = 0;
	u32 lineCnt = 0;
	int ret = 0;
	u32 n;

	g_IqVersionInfo = no_version;
	g_IspFWVersionInfo = no_version;
	IspPollInit();
	dbg_prop.ae_enable = property_get_int("isp.dbg.ae.en", 1);
	dbg_prop.awb_enable = property_get_int("isp.dbg.awb.en", 1);
	dbg_prop.iq_enable = property_get_int("isp.dbg.iq.en", 1);
	dbg_prop.algo_enable = property_get_int("isp.dbg.algo.en", 1);
	dbg_prop.shutter_val = property_get_int("isp.dbg.shutter", 0);
	dbg_prop.fps = property_get_int("isp.dbg.fps", 0);
	init_isp_log();
	print_kmsg("ISP open.");
	camera_set_cfg_files();

	pthread_mutex_lock(&gOpenCloseBarrier);
	if (isp_hal_probe(&strCameraInfo.pIspHalHandle, NULL)) {
		pthread_mutex_unlock(&gOpenCloseBarrier);
		IspPollDeinit();
		release_common();
		cfg_ReleaseDBGInfo();
		show_dbg_info();
		return 4;
	}
	Set_SR_PCLK(0);
	Set_ISP_Pwr(FALSE);
	Set_ISP_Clk(ISP_CLK_86P4M);
	i2c_bus = cus_i2c_probe();
	Select_SR_I2CPad(i2c_bus);
	init_global_info(strCameraInfo.pIspHalHandle);
	strCameraInfo.pIspHandle = strCameraInfo.pIspHalHandle->isp_drv;
	ISP_DPRstEveryVsync(strCameraInfo.pIspHandle, TRUE);
	ISP_ICPASync(strCameraInfo.pIspHandle, FALSE);
	if (i2c_is_internal()) {
		ISP_DBG("## isp_i2c_init\n");
		isp_i2c_init(&strCameraInfo.pI2cHandle, strCameraInfo.pIspHandle->i2c_cfg);
	} else {
		ISP_DBG("## isp_external_i2c_init\n");
		isp_external_i2c_init(&strCameraInfo.pI2cHandle, strCameraInfo.pIspHandle->i2c_cfg);
	}
	strCameraInfo.pIspHalHandle->pHal_InputEnable(strCameraInfo.pIspHalHandle, FALSE);

	if (camsensor_probe(&strCameraInfo.pCamsensorHandle, strCameraInfo.pI2cHandle, strCameraInfo.pIspHalHandle)) {
		ret = 4;
		goto fail;
	}
	if (strCameraInfo.pCamsensorHandle == NULL) {
		ret = 4;
		goto fail;
	}
	isp_clk = isp_clk_index(strCameraInfo.pCamsensorHandle->isp_clk);
	Set_ISP_Clk(isp_clk);
	strCameraInfo.pCamsensorHandle->sen_ctl.sen_GetSensorID(strCameraInfo.pCamsensorHandle, &sensor_id);
	ISP_LOG("========= SENSOR ID = 0x%X =========== \r\n", sensor_id);

	if (block_enabled(dbg_prop.iq_enable)) {
		u32 sensor_pattarn_mode = 0;

		if (strCameraInfo.pCamsensorHandle->isp_type == CAMSENSOR_ISP_EXT)
			cameraLoadIQFile(strCameraInfo.pCamsensorHandle);
		check_iq_version();
		cfg_getcfgbyenum(DBG_SENSOR_PATTERN, &sensor_pattarn_mode);
		strCameraInfo.pCamsensorHandle->sen_ctl.sen_SetPattern(strCameraInfo.pCamsensorHandle,
								       sensor_pattarn_mode);
	}

	strCameraInfo.pCamsensorHandle->sen_ctl.sen_GetVideoResCap(strCameraInfo.pCamsensorHandle,
								   &strCameraInfo.uNumRes);
	strCameraInfo.pCamsensorHandle->sen_ctl.sen_GetVideoRes(strCameraInfo.pCamsensorHandle,
								&strCameraInfo.pSupportRes);
	strCameraInfo.pCamsensorHandle->sen_ctl.sen_SetVideoRes(strCameraInfo.pCamsensorHandle, 0);

	prop_isp_clk = property_get_int("isp.dbg.isp.clk", 0);
	if (prop_isp_clk > 0) {
		prop_isp_clk = isp_clk_index(prop_isp_clk);
		i2c_follow_isp_clk(prop_isp_clk);
		ISP_LOG("ISP clock %d MHz\n", isp_clk);
		Set_ISP_Clk(prop_isp_clk);
	} else {
		i2c_follow_isp_clk(isp_clk);
	}
	strCameraInfo.pIspHalHandle->pHal_Reset(strCameraInfo.pIspHalHandle);

	isp_init_param.nSize = sizeof(isp_init_param);
	isp_init_param.nRawX = strCameraInfo.pCamsensorHandle->raw_crop_start_x;
	isp_init_param.nRawY = strCameraInfo.pCamsensorHandle->raw_crop_start_y;
	isp_init_param.nRawW = strCameraInfo.pSupportRes->width;
	isp_init_param.nRawH = strCameraInfo.pSupportRes->height;
	isp_init_param.nDnrFlag = strCameraInfo.pIspHalHandle->isp_flag;
	if (IspIoctl(IOCTL_ISP_INIT, &isp_init_param) < 0) {
		puts("Failed to allocate ISP DNR buffer.");
		printf("Raw image size %dx%d\n", isp_init_param.nRawW, isp_init_param.nRawH);
		ret = 4;
		goto fail;
	}

	memset(&crop, 0, sizeof(crop));
	crop.x = strCameraInfo.pCamsensorHandle->raw_crop_start_x;
	crop.y = strCameraInfo.pCamsensorHandle->raw_crop_start_y;
	crop.width = strCameraInfo.pSupportRes->width;
	crop.height = strCameraInfo.pSupportRes->height;
	crop.degree = strCameraInfo.strCurResolution.degree;
	strCameraInfo.strCurResolution = crop;
	strCameraInfo.pIspHalHandle->pHal_PreviewLineMode(strCameraInfo.pIspHalHandle, ISP_COLOR_SPACE_BAYER,
		(ISP_DATAPRECISION)strCameraInfo.pCamsensorHandle->cus_sensor_handle->data_prec, crop, crop);
	Set_AE_WinInfo(strCameraInfo.pIspHandle, strCameraInfo.pSupportRes->width, strCameraInfo.pSupportRes->height,
		       strCameraInfo.pSupportRes->width / 128, strCameraInfo.pSupportRes->height / 80,
		       strCameraInfo.strCurResolution.degree);
	for (n = 0; n < strCameraInfo.uNumRes; n++)
		if (strCameraInfo.pSupportRes[n].height > lineCnt)
			lineCnt = strCameraInfo.pSupportRes[n].height;
	ISP_SetIspOutputLineCountInt(strCameraInfo.pIspHandle, lineCnt);

	filemgr_get_file_path_name(&g_file_mgr, FILE_ID_MODULE, tmp_str);
	cfg_file = iniparser_load(tmp_str);
	cus_ae = iniparser_getint(cfg_file, "GLOBAL:CUSTOMER_AE", 0);
	cus_awb = iniparser_getint(cfg_file, "GLOBAL:CUSTOMER_AWB", 0);
	cus_af = iniparser_getint(cfg_file, "GLOBAL:CUSTOMER_AF", 0);
	iniparser_freedict(cfg_file);

	_gCusAE = (MS_CAM_BOOL)cus_ae;
	if (block_enabled(dbg_prop.ae_enable)) {
		if (cus_ae)
			cus_ae_handle_init(&strCameraInfo.pAeHandle, strCameraInfo.pIspHalHandle,
					   strCameraInfo.pCamsensorHandle);
		else
			ae_handle_init(&strCameraInfo.pAeHandle, strCameraInfo.pIspHalHandle,
				       strCameraInfo.pCamsensorHandle);
		cameraSetFPS(fps);
	}
	if (block_enabled(dbg_prop.awb_enable)) {
		if (cus_awb) {
			cus_awb_handle_init(&strCameraInfo.pAwbHandle, strCameraInfo.pIspHalHandle,
					    strCameraInfo.pAeHandle, strCameraInfo.pCamsensorHandle);
		} else {
			awb_handle_init(&strCameraInfo.pAwbHandle, strCameraInfo.pIspHalHandle,
					strCameraInfo.pAeHandle, strCameraInfo.pCamsensorHandle);
			if (strCameraInfo.pAwbHandle != NULL) {
				ISP_AEAWB_WIN strAWBWin;

				strAWBWin.u2BlkSize_x = 0;
				strAWBWin.u2BlkSize_y = 0;
				strAWBWin.u2BlkNum_x = strCameraInfo.pSupportRes->width;
				strAWBWin.u2BlkNum_y = strCameraInfo.pSupportRes->height;
				strCameraInfo.pAwbHandle->pAWB_SetAWBWin(strCameraInfo.pAwbHandle, strAWBWin);
			}
		}
	}
	if (block_enabled(dbg_prop.iq_enable))
		iq_handle_init(&strCameraInfo.pIqHandle, strCameraInfo.pIspHalHandle, strCameraInfo.pCamsensorHandle);
	if (cus_af)
		cus_af_handle_init(&strCameraInfo.pAfHandle, strCameraInfo.pIspHalHandle,
				   strCameraInfo.pCamsensorHandle);
	if (block_enabled(dbg_prop.iq_enable))
		calib_handle_init(&strCameraInfo.pCalibrationHandle, strCameraInfo.pIspHalHandle,
				  strCameraInfo.pAeHandle, strCameraInfo.pAwbHandle, strCameraInfo.pCamsensorHandle,
				  strCameraInfo.pIqHandle);
	cus_3a_algo_start();
	if (block_enabled(dbg_prop.iq_enable || dbg_prop.awb_enable)) {
		strCameraInfo.pIspHalHandle->pHal_AEAWB_StatsMode(strCameraInfo.pIspHalHandle, AEAWB_MODE_CONT);
		strCameraInfo.pIspHalHandle->pHal_AEAWB_StatsEnable(strCameraInfo.pIspHalHandle, TRUE);
	}
	strCameraInfo.frame_count = 0;
	ISP_EnableDblBuf(strCameraInfo.pIspHalHandle->isp_drv, FALSE);
	pthread_mutex_unlock(&gOpenCloseBarrier);

	if (dbg_prop.iq_enable && dbg_prop.algo_enable) {
		ispProcfsInit();
		IspProcfs_UpdateCameraOpen(isp_procfs);
	}
	strCameraInfo.pIspHalHandle->pHal_RegCallback(strCameraInfo.pIspHalHandle, ISP_CB_VE, ISP_CB_FUNC,
						      CameraFrameEndProc, &strCameraInfo);
	strCameraInfo.pIspHalHandle->pHal_RegCallback(strCameraInfo.pIspHalHandle, ISP_CB_AF, ISP_CB_FUNC,
						      CameraAFDoneProc, &strCameraInfo);
	if (strCameraInfo.pIspHandle->isp8_cfg->reg_hist_ir_en)
		strCameraInfo.pIspHalHandle->pHal_AE_SetRGBIRWin(strCameraInfo.pIspHalHandle,
								 strCameraInfo.pAeHandle->strAEStat.strWinCfg[0]);
	cfg_ReleaseDBGInfo();
	return 0;

fail:
	pthread_mutex_unlock(&gOpenCloseBarrier);
	open_failed();
	return ret;
}

MS_CAM_S32 cameraOpen(void)
{
	return cameraOpenEX(0, 0, 30000, NULL);
}

/* The scaler is given an idle input, so that it does not wait for the sensor. */
static void scl_disconnect(void)
{
	ST_IOCTL_HVSP_INPUT_CONFIG stInCfg;
	int fd = IspSysOpen("/dev/mhvsp1", O_RDWR);

	stInCfg.stCaptureWin.u16X = 0;
	stInCfg.stCaptureWin.u16Y = 0;
	stInCfg.stCaptureWin.u16Width = strCameraInfo.pIspHandle->ImgRect.width;
	stInCfg.stCaptureWin.u16Height = strCameraInfo.pIspHandle->ImgRect.height;
	stInCfg.enSrcType = E_IOCTL_HVSP_SRC_BT656;
	stInCfg.enColor = E_IOCTL_HVSP_COLOR_YUV420;
	stInCfg.VerChk_Size = sizeof(stInCfg);
	stInCfg.VerChk_Version = HVSP_IOCTL_VERSION;
	ioctl(fd, IOCTL_HVSP_SET_IN_CONFIG, &stInCfg);
	IspSysClose(fd);
}

MS_CAM_S32 cameraPreview(MS_CAM_U32 enable)
{
	static int cur_status;

	if (!HANDLE_OK(strCameraInfo.pIspHalHandle, "ISP HAL") || !HANDLE_OK(strCameraInfo.pIqHandle, "IQ"))
		return 6;

	if (cur_status == 0 && enable != 0) {
		pthread_mutex_lock(&gOpenCloseBarrier);
		if (strCameraInfo.strCurResolution.degree == 90 || strCameraInfo.strCurResolution.degree == 270) {
			ISP_LOG("Rescale ALSC with rotation.\n");
			strCameraInfo.pIspHandle->isp3_cfg->reg_asymlsc_scale_x =
				(60 << 15) / strCameraInfo.pSupportRes->height;
			strCameraInfo.pIspHandle->isp3_cfg->reg_asymlsc_scale_y =
				(540 << 11) / strCameraInfo.pSupportRes->width;
		} else {
			ISP_LOG("Rescale ALSC.\n");
			strCameraInfo.pIspHandle->isp3_cfg->reg_asymlsc_scale_x =
				(60 << 15) / strCameraInfo.pSupportRes->width;
			strCameraInfo.pIspHandle->isp3_cfg->reg_asymlsc_scale_y =
				(540 << 11) / strCameraInfo.pSupportRes->height;
		}
		strCameraInfo.pIspHalHandle->pHal_InputEnable(strCameraInfo.pIspHalHandle, TRUE);
		strCameraInfo.pCamsensorHandle->sen_ctl.sen_init(strCameraInfo.pCamsensorHandle);
		if (dbg_prop.shutter_val) {
			usleep(30000);
			strCameraInfo.pCamsensorHandle->sen_ctl.sen_SetAEUSecs(strCameraInfo.pCamsensorHandle,
									       dbg_prop.shutter_val);
			strCameraInfo.pCamsensorHandle->sen_ctl.sen_AEStatusNotify(strCameraInfo.pCamsensorHandle, 1);
		}
		if (dbg_prop.fps) {
			strCameraInfo.pCamsensorHandle->sen_ctl.sen_SetFPS(strCameraInfo.pCamsensorHandle, 0,
									   dbg_prop.fps);
			strCameraInfo.pCamsensorHandle->sen_ctl.sen_AEStatusNotify(strCameraInfo.pCamsensorHandle, 1);
		}
		cur_status = 1;
		pthread_mutex_unlock(&gOpenCloseBarrier);
		return 0;
	}
	if (cur_status != 0 && enable == 0) {
		strCameraInfo.pCamsensorHandle->sen_ctl.sen_SetFPS(strCameraInfo.pCamsensorHandle, 0, 15);
		strCameraInfo.pCamsensorHandle->sen_ctl.sen_AEStatusNotify(strCameraInfo.pCamsensorHandle, 1);
		ISP_SelDbgOut(strCameraInfo.pIspHandle, 15);
		strCameraInfo.pIspHalHandle->pHal_InputEnable(strCameraInfo.pIspHalHandle, FALSE);
		usleep(250000);
		scl_disconnect();
		cur_status = 0;
		return 0;
	}
	return 5;
}

MS_CAM_S32 cameraSyncMode(u32 enable)
{
	if (strCameraInfo.pIspHalHandle != NULL)
		ISP_ICPASync(strCameraInfo.pIspHandle, enable ? FALSE : TRUE);
	return 6;
}

MS_CAM_S32 cameraClose(void)
{
	cameraPreview(0);
	strCameraInfo.pIspHalHandle->exit = 1;
	usleep(300000);
	print_kmsg("ISP preview OFF.\n");
	strCameraInfo.pIspHalHandle->pHal_InputEnable(strCameraInfo.pIspHalHandle, FALSE);
	print_kmsg("ISP preview OFF.\n");
	cus_3a_algo_stop();
	Set_ISP_Pwr(FALSE);
	Set_SR_PCLK(0);
	Set_ISP_Clk(ISP_CLK_OFF);
	camera_release_handles();
	cmd_list_free_all();
	MsIoMapExit();
	IspPollDeinit();
	release_common();
	show_dbg_info();
	print_kmsg("ISP close.");
	if (getenv("ISP_DEBUG") != NULL)
		system("ls -l /proc/self/fd/");
	return 0;
}

void camera_release_handles(void)
{
	if (strCameraInfo.pCalibrationHandle != NULL)
		calib_handle_release(strCameraInfo.pCalibrationHandle);
	if (strCameraInfo.pAfHandle != NULL)
		af_handle_release(strCameraInfo.pAfHandle);
	if (strCameraInfo.pAwbHandle != NULL)
		awb_handle_release(strCameraInfo.pAwbHandle);
	if (strCameraInfo.pAeHandle != NULL)
		ae_handle_release(strCameraInfo.pAeHandle);
	if (strCameraInfo.pIqHandle != NULL)
		iq_handle_release(strCameraInfo.pIqHandle);
	camsensor_release(strCameraInfo.pCamsensorHandle);
	camera_i2c_release();
	isp_hal_release(strCameraInfo.pIspHalHandle);
	strCameraInfo.pIspHalHandle = NULL;
	strCameraInfo.pIspHandle = NULL;
	strCameraInfo.pI2cHandle = NULL;
	strCameraInfo.pAeHandle = NULL;
	strCameraInfo.pAfHandle = NULL;
	strCameraInfo.pAwbHandle = NULL;
	strCameraInfo.pIqHandle = NULL;
	strCameraInfo.pCalibrationHandle = NULL;
}

MS_CAM_S32 cameraGetResolution(MS_CAM_U32 *u4Width, MS_CAM_U32 *u4Height, MS_CAM_U16 *u2FPS, MS_CAM_U8 uIdx)
{
	MS_CAM_ROTATIONTYPE RotateType;

	if (uIdx >= strCameraInfo.uNumRes)
		return 5;
	if (u4Width == NULL || u4Height == NULL || u2FPS == NULL)
		return 6;
	MS_CAM_GetRotate(&RotateType);
	if (RotateType.nRotation == 90 || RotateType.nRotation == 270) {
		*u4Width = strCameraInfo.pSupportRes[uIdx].height;
		*u4Height = strCameraInfo.pSupportRes[uIdx].width;
	} else {
		*u4Width = strCameraInfo.pSupportRes[uIdx].width;
		*u4Height = strCameraInfo.pSupportRes[uIdx].height;
	}
	*u2FPS = strCameraInfo.pSupportRes[uIdx].max_fps;
	return 0;
}

MS_CAM_S32 cameraSetResolution(MS_CAM_U32 u4Width, MS_CAM_U32 u4Height)
{
	ISP_CROP_RANGE strCropWin;
	ISP_AEAWB_WIN strAWBWin;

	memset(&strCropWin, 0, sizeof(strCropWin));
	strCropWin.width = u4Width;
	strCropWin.height = u4Height;
	strCameraInfo.strCurResolution = strCropWin;
	if (strCameraInfo.pAeHandle != NULL)
		strCameraInfo.pAeHandle->pAE_SetAEWin(strCameraInfo.pAeHandle, 0, 0, u4Width, (int)(u4Height * 0.9));
	if (strCameraInfo.pAwbHandle != NULL) {
		strAWBWin.u2BlkSize_x = 0;
		strAWBWin.u2BlkSize_y = 0;
		strAWBWin.u2BlkNum_x = u4Width;
		strAWBWin.u2BlkNum_y = u4Height;
		strCameraInfo.pAwbHandle->pAWB_SetAWBWin(strCameraInfo.pAwbHandle, strAWBWin);
	}
	if (strCameraInfo.pIspHalHandle != NULL)
		strCameraInfo.pIspHalHandle->pHal_PreviewLineMode(strCameraInfo.pIspHalHandle, ISP_COLOR_SPACE_BAYER,
			(ISP_DATAPRECISION)strCameraInfo.pCamsensorHandle->cus_sensor_handle->data_prec, strCropWin,
			strCropWin);
	return 0;
}

MS_CAM_S32 cameraSetFPS(MS_CAM_U32 fps)
{
	MS_CAM_SENSORMODETYPE SensorMode;
	int ret;

	if (fps < 1000)
		fps *= 1000;
	if (strCameraInfo.pAeHandle != NULL) {
		SensorMode.nFrameRate = fps;
		SensorMode.bOneShot = MS_FALSE;
		SensorMode.sFrameSize.nWidth = 0;
		SensorMode.sFrameSize.nHeight = 0;
		ret = MS_CAM_SetSensorMode(&SensorMode);
	} else if (strCameraInfo.pCamsensorHandle != NULL &&
		   strCameraInfo.pCamsensorHandle->sen_ctl.sen_SetFPS != NULL) {
		ret = strCameraInfo.pCamsensorHandle->sen_ctl.sen_SetFPS(strCameraInfo.pCamsensorHandle, 1, fps);
	} else {
		return 4;
	}
	return ret < 0 ? 5 : 0;
}

/* A test hook: "isp.raw.grab.count" frames are written to /tmp. */
static int DbgRawCapture(CameraInfo_t *handle)
{
	unsigned int size = 1920 * 1080 * 2;
	int count = property_get_int("isp.raw.grab.count", 0);
	char file_path_name[64];
	DMA_MEM_INFO dma_info;
	unsigned int used = 0;
	FILE *fd;

	if (count == 0)
		return 0;
	sprintf(file_path_name, "/tmp/yuv_dump_%d.raw", count);
	dma_info.meminfo.length = size;
	memcpy(dma_info.meminfo.name, "ISP_YUV", sizeof("ISP_YUV"));
	MsInitPhyVirBuffer(&dma_info);
	cameraSaveEX(CAMERA_OUTPUT_RAW, (void *)dma_info.pPhyAddr, (void *)dma_info.pVirAddr, file_path_name, size,
		     &used);
	fd = IspSysFOpen(file_path_name, "w+b");
	if (fd != NULL) {
		fwrite((void *)dma_info.pVirAddr, size, 1, fd);
		IspSysFClose(fd);
		ISP_LOG("Dump a RAW image.\n");
	}
	MsFreePhyVirBuffer(&dma_info);
	count--;
	property_set_int("isp.raw.grab.count", count < 0 ? 0 : count);
	return 0;
}

int CameraFrameEndProc(void *handle)
{
	CameraInfo_t *info = handle;

	info->pCamsensorHandle->sen_ctl.sen_AEStatusNotify(info->pCamsensorHandle, 0);
	DbgRawCapture(info);
	if (dbg_prop.iq_enable && dbg_prop.algo_enable)
		IspProcfs_UpdatePerFrame(isp_procfs);
	return 0;
}

int CameraAFDoneProc(isp_hal_handle_t *isp, void *handle)
{
	return 0;
}
