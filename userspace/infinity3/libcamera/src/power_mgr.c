#include <fcntl.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "camera_priv.h"
#include "drv_ms_clkpad.h"
#include "hal_ms_isp_i2c.h"
#include "msiomap.h"

/* Interface of the kernel's suspend helper /dev/xpm. */
#define XPM_REGISTER 0x5381
#define XPM_CLIENT "ISP_POWER_MGR"

#define XPM_STATE_SUSPENDING 0x01
#define XPM_STATE_SUSPEND_ABORT 0x04
#define XPM_STATE_WAKEUPED 0x08
#define XPM_STATE_CLIENT_READY 0x20
#define XPM_STATE_ERROR 0xff

void PowerMgrSuspendProc(void)
{
	cameraPreview(0);
	strCameraInfo.pIspHalHandle->exit = 1;
	usleep(100000);
	strCameraInfo.pIspHalHandle->pHal_InputEnable(strCameraInfo.pIspHalHandle, FALSE);
	calib_handle_release(strCameraInfo.pCalibrationHandle);
	af_handle_release(strCameraInfo.pAfHandle);
	awb_handle_release(strCameraInfo.pAwbHandle);
	ae_handle_release(strCameraInfo.pAeHandle);
	iq_handle_release(strCameraInfo.pIqHandle);
	camsensor_release(strCameraInfo.pCamsensorHandle);
	isp_i2c_release(strCameraInfo.pI2cHandle);
	isp_hal_release(strCameraInfo.pIspHalHandle);
	MsIoMapExit();
}

/* gOpenCloseBarrier is released here but was never taken: SigmaStar's mistake. */
void PowerMgrWakeupProc(void)
{
	u32 sensor_pattarn_mode = 0;
	ISP_AEAWB_WIN strAWBWin;
	u32 sensor_id = 0;
	int isp_clk;
	int clk;

	if (isp_hal_probe(&strCameraInfo.pIspHalHandle, NULL))
		goto out;
	Set_ISP_Pwr(FALSE);
	Set_ISP_Clk(ISP_CLK_86P4M);
	Select_SR_I2CPad(ISP_I2C_0);
	strCameraInfo.pIspHandle = strCameraInfo.pIspHalHandle->isp_drv;
	ISP_DPRstEveryVsync(strCameraInfo.pIspHandle, TRUE);
	ISP_ICPASync(strCameraInfo.pIspHandle, FALSE);
	isp_i2c_init(&strCameraInfo.pI2cHandle, strCameraInfo.pIspHandle->i2c_cfg);
	strCameraInfo.pIspHalHandle->pHal_InputEnable(strCameraInfo.pIspHalHandle, FALSE);
	camsensor_probe(&strCameraInfo.pCamsensorHandle, strCameraInfo.pI2cHandle, strCameraInfo.pIspHalHandle);
	if (strCameraInfo.pCamsensorHandle == NULL)
		goto out;

	strCameraInfo.pCamsensorHandle->sen_ctl.sen_GetSensorID(strCameraInfo.pCamsensorHandle, &sensor_id);
	ISP_LOG("========= SENSOR ID = 0x%X =========== \r\n", sensor_id);
	cameraLoadIQFile(strCameraInfo.pCamsensorHandle);
	strCameraInfo.pCamsensorHandle->sen_ctl.sen_GetVideoResCap(strCameraInfo.pCamsensorHandle,
								   &strCameraInfo.uNumRes);
	strCameraInfo.pCamsensorHandle->sen_ctl.sen_GetVideoRes(strCameraInfo.pCamsensorHandle,
								&strCameraInfo.pSupportRes);
	strCameraInfo.pCamsensorHandle->sen_ctl.sen_SetVideoRes(strCameraInfo.pCamsensorHandle, 0);
	cfg_getcfgbyenum(DBG_SENSOR_PATTERN, &sensor_pattarn_mode);
	strCameraInfo.pCamsensorHandle->sen_ctl.sen_SetPattern(strCameraInfo.pCamsensorHandle, sensor_pattarn_mode);

	isp_clk = property_get_int("isp.dbg.isp.clk", 0);
	if (isp_clk > 0) {
		clk = isp_clk_index(isp_clk);
		i2c_follow_isp_clk(clk);
		ISP_LOG("ISP clock %d MHz\n", isp_clk);
		Set_ISP_Clk(clk);
	} else {
		i2c_follow_isp_clk(ISP_CLK_86P4M);
	}
	strCameraInfo.pIspHalHandle->pHal_Reset(strCameraInfo.pIspHalHandle);
	iq_handle_init(&strCameraInfo.pIqHandle, strCameraInfo.pIspHalHandle, strCameraInfo.pCamsensorHandle);
	ae_handle_init(&strCameraInfo.pAeHandle, strCameraInfo.pIspHalHandle, strCameraInfo.pCamsensorHandle);
	awb_handle_init(&strCameraInfo.pAwbHandle, strCameraInfo.pIspHalHandle, strCameraInfo.pAeHandle,
			strCameraInfo.pCamsensorHandle);
	if (strCameraInfo.pAwbHandle != NULL) {
		strAWBWin.u2BlkSize_x = 0;
		strAWBWin.u2BlkSize_y = 0;
		strAWBWin.u2BlkNum_x = strCameraInfo.pSupportRes->width;
		strAWBWin.u2BlkNum_y = strCameraInfo.pSupportRes->height;
		strCameraInfo.pAwbHandle->pAWB_SetAWBWin(strCameraInfo.pAwbHandle, strAWBWin);
	}
	af_handle_init(&strCameraInfo.pAfHandle, strCameraInfo.pIspHalHandle, strCameraInfo.pAeHandle, NULL,
		       strCameraInfo.pCamsensorHandle);
	calib_handle_init(&strCameraInfo.pCalibrationHandle, strCameraInfo.pIspHalHandle, strCameraInfo.pAeHandle,
			  strCameraInfo.pAwbHandle, strCameraInfo.pCamsensorHandle, strCameraInfo.pIqHandle);
	strCameraInfo.frame_count = 0;
	strCameraInfo.pIqHandle->pIQ_ParamInit(strCameraInfo.pIqHandle);
out:
	pthread_mutex_unlock(&gOpenCloseBarrier);
	cameraPreview(1);
}

int get_xpm_state(int fd)
{
	int state;

	if (read(fd, &state, sizeof(state)) != sizeof(state))
		return XPM_STATE_ERROR;
	return state;
}

void PowerMgrTaskCleanup(void *data)
{
	puts("Exit cameraSuspendTask cleanup");
}

void PowerMgrTask(void *thread_data, void *private_data)
{
	static const int standby_status = XPM_STATE_CLIENT_READY;
	PThreadData th = thread_data;
	struct pollfd fds[1];
	int xpm_state;
	int xpm_fd;

	xpm_fd = IspSysOpen("/dev/xpm", O_RDWR | O_SYNC);
	if (xpm_fd == -1) {
		puts("can't open /dev/xpm");
		return;
	}
	fds[0].fd = xpm_fd;
	fds[0].events = POLLIN | POLLNVAL;
	ioctl(xpm_fd, XPM_REGISTER, XPM_CLIENT);
	pthread_cleanup_push(PowerMgrTaskCleanup, (void *)xpm_fd);
	while (!th->Shutdown) {
		poll(fds, 1, -1);
		if (fds[0].revents & POLLNVAL) {
			puts("POLLNVAL, exiting()");
			break;
		}
		xpm_state = get_xpm_state(xpm_fd);
		if (xpm_state & XPM_STATE_SUSPENDING) {
			printf("[%s] XPM_STATE_SUSPENDING\n", XPM_CLIENT);
			printf("[%s]DO STANDBY!!\n", XPM_CLIENT);
			PowerMgrSuspendProc();
			write(xpm_fd, &standby_status, sizeof(standby_status));
		} else if (xpm_state & XPM_STATE_WAKEUPED) {
			printf("[%s] WARN_1 !! XPM_STATE_WAKEUPED!!! 0x%02X\n", XPM_CLIENT, (u8)xpm_state);
			PowerMgrWakeupProc();
		} else if (xpm_state & XPM_STATE_SUSPEND_ABORT) {
			printf("[%s] XPM_STATE_SUSPEND_ABORT\n", XPM_CLIENT);
			printf("[%s] DO WAKEUP with SUSPEND_ABORT!!\n", XPM_CLIENT);
		} else {
			printf("[%s] ERROR_1!! unkonwn XPM state!!!! 0x%02X\n", XPM_CLIENT, (u8)xpm_state);
			break;
		}
	}
	pthread_cleanup_pop(1);
	if (xpm_fd)
		IspSysClose(xpm_fd);
	puts("Exit cameraSuspendTask ");
}

power_mgr_handle *power_mgr_init(CameraInfo_t *camera)
{
	power_mgr_handle *handle = IspSysMalloc(sizeof(*handle));

	handle->thread = ThreadCreate(PowerMgrTask, camera, TRUE);
	handle->camera = camera;
	return handle;
}

void power_mgr_release(power_mgr_handle *handle)
{
	if (handle == NULL)
		return;
	ThreadDestroy(handle->thread);
	IspSysFree(handle);
}
