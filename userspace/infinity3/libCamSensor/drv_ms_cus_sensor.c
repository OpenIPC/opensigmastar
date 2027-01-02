#include <dlfcn.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include "camlog.h"
#include "drv_ms_camera_sensor.h"
#include "iniparser.h"
#include "isp_file_mgr.h"
#include "isp_log.h"
#include "isp_sys_api.h"
#include "mdrv_isp_io_st.h"

#define IOCTL_ISP_SKIP_FRAME _IO('I', 0xc)

#define MAX_SENSOR_CFG 64

#define NOT_IMPLEMENTED() do { \
	ISP_ERR("[%s] Not implemented\n", __FUNCTION__); \
	return -1; \
} while (0)

/* Calls one function of the sensor driver with the sensor locked. */
#define SENSOR_CALL(func, ...) do { \
	pthread_mutex_lock(handle->private_data); \
	ret = handle->cus_sensor_handle->func(handle->cus_sensor_handle, ##__VA_ARGS__); \
	pthread_mutex_unlock(handle->private_data); \
} while (0)

typedef struct
{
	int (*init_handle)(ms_cus_sensor *);
	int (*release_handle)(ms_cus_sensor *);
} sensor_driver_entry;

int config_file_Fnumber = 22;
bool config_file_mirror;
bool config_file_flip;

int cus_sensor_init_handle(camsensor_handle_t *handle, ms_cus_sensor *cus_drv, void *fif, int camera_id);
int cus_sensor_release_handle(camsensor_handle_t *handle, int id);

static int cus_sensor_sen_GetAEUSecs(camsensor_handle_t *handle, u32 *us)
{
	int ret;

	if (!handle->cus_sensor_handle->pCus_sensor_GetAEUSecs)
		NOT_IMPLEMENTED();
	SENSOR_CALL(pCus_sensor_GetAEUSecs, us);
	return ret;
}

static int cus_sensor_sen_SetAEUSecs(camsensor_handle_t *handle, u32 us)
{
	int ret;

	if (!handle->cus_sensor_handle->pCus_sensor_SetAEUSecs)
		NOT_IMPLEMENTED();
	print_kmsg("sn_shutter");
	SENSOR_CALL(pCus_sensor_SetAEUSecs, us);
	return ret;
}

static int cus_sensor_sen_GetAEGain(camsensor_handle_t *handle, u32 *gain)
{
	int ret;

	if (!handle->cus_sensor_handle->pCus_sensor_GetAEGain)
		NOT_IMPLEMENTED();
	SENSOR_CALL(pCus_sensor_GetAEGain, gain);
	return ret;
}

static int cus_sensor_sen_SetAEGain_cal(camsensor_handle_t *handle, u32 gain)
{
	int ret;

	if (!handle->cus_sensor_handle->pCus_sensor_SetAEGain_cal)
		NOT_IMPLEMENTED();
	print_kmsg("sn_gain");
	SENSOR_CALL(pCus_sensor_SetAEGain_cal, gain);
	return ret;
}

static int cus_sensor_sen_SetAEGain(camsensor_handle_t *handle, u32 gain)
{
	int ret;

	if (!handle->cus_sensor_handle->pCus_sensor_SetAEGain)
		NOT_IMPLEMENTED();
	print_kmsg("sn_gain");
	SENSOR_CALL(pCus_sensor_SetAEGain, gain);
	return ret;
}

static int cus_sensor_sen_GetAEMinMaxUSecs(camsensor_handle_t *handle, u32 *min, u32 *max)
{
	int ret;

	*min = 1000000 / 4096;
	*max = 1000000 / 15;
	if (!handle->cus_sensor_handle->pCus_sensor_GetAEMinMaxUSecs)
		NOT_IMPLEMENTED();
	SENSOR_CALL(pCus_sensor_GetAEMinMaxUSecs, min, max);
	return ret;
}

static int cus_sensor_sen_GetAEMinMaxGain(camsensor_handle_t *handle, u32 *min, u32 *max)
{
	int ret;

	*min = 1024;
	*max = 1024 * 16;
	if (!handle->cus_sensor_handle->pCus_sensor_GetAEMinMaxGain)
		NOT_IMPLEMENTED();
	SENSOR_CALL(pCus_sensor_GetAEMinMaxGain, min, max);
	return ret;
}

static int cus_sensor_sen_GetShutterInfo(camsensor_handle_t *handle, CUS_SHUTTER_INFO *info)
{
	int ret;

	if (!handle->cus_sensor_handle->pCus_sensor_GetShutterInfo)
		NOT_IMPLEMENTED();
	SENSOR_CALL(pCus_sensor_GetShutterInfo, info);
	return ret;
}

static u32 cus_sensor_sen_GetFPS(camsensor_handle_t *handle, int path)
{
	int ret;

	if (!handle->cus_sensor_handle->pCus_sensor_GetFPS)
		NOT_IMPLEMENTED();
	SENSOR_CALL(pCus_sensor_GetFPS);
	return ret;
}

static int cus_sensor_sen_SetFPS(camsensor_handle_t *handle, int path, u32 fps)
{
	int ret;

	if (!handle->cus_sensor_handle->pCus_sensor_SetFPS)
		NOT_IMPLEMENTED();
	SENSOR_CALL(pCus_sensor_SetFPS, fps);
	return ret;
}

static int cus_sensor_sen_init(camsensor_handle_t *handle)
{
	int ret;

	if (!handle->cus_sensor_handle->pCus_sensor_init)
		NOT_IMPLEMENTED();
	SENSOR_CALL(pCus_sensor_init);
	return ret;
}

static int cus_sensor_sen_poweron(camsensor_handle_t *handle)
{
	int ret;

	if (!handle->cus_sensor_handle->pCus_sensor_poweron)
		NOT_IMPLEMENTED();
	SENSOR_CALL(pCus_sensor_poweron);
	return ret;
}

static int cus_sensor_sen_poweroff(camsensor_handle_t *handle)
{
	int ret;

	ISP_VERBOSE("[%s] 1\n", __FUNCTION__);
	if (!handle->cus_sensor_handle->pCus_sensor_poweroff)
		NOT_IMPLEMENTED();
	ISP_VERBOSE("[%s] 2\n", __FUNCTION__);
	SENSOR_CALL(pCus_sensor_poweroff);
	return ret;
}

static int cus_sensor_sen_suspend(camsensor_handle_t *handle)
{
	return 0;
}

static int cus_sensor_sen_resume(camsensor_handle_t *handle)
{
	return 0;
}

static int cus_sensor_sen_cleanup(camsensor_handle_t *handle)
{
	if (handle && handle->private_data) {
		IspSysFree(handle->private_data);
		handle->private_data = NULL;
	}
	return 0;
}

static int cus_sensor_sen_GetSensorID(camsensor_handle_t *handle, u32 *id)
{
	int ret;

	if (!handle->cus_sensor_handle->pCus_sensor_GetSensorID)
		NOT_IMPLEMENTED();
	SENSOR_CALL(pCus_sensor_GetSensorID, id);
	return ret;
}

static int cus_sensor_sen_SetPattern(camsensor_handle_t *handle, u32 mode)
{
	int ret;

	if (!handle->cus_sensor_handle->pCus_sensor_SetPatternMode)
		NOT_IMPLEMENTED();
	SENSOR_CALL(pCus_sensor_SetPatternMode, mode);
	return ret;
}

static int cus_sensor_sen_RegIQHandle(camsensor_handle_t *handle, iq_handle_t *iq_handle)
{
	if (!iq_handle) {
		ISP_ERR("[%s] iq_handle is NULL!\n", __FUNCTION__);
		return -1;
	}
	pthread_mutex_lock(handle->private_data);
	handle->iqhandle = iq_handle;
	pthread_mutex_unlock(handle->private_data);
	return 0;
}

static int cus_sensor_sen_UnRegIQHandle(camsensor_handle_t *handle)
{
	if (!handle->iqhandle) {
		ISP_ERR("[%s] handle->iqhandle is NULL!\n", __FUNCTION__);
		return -1;
	}
	pthread_mutex_lock(handle->private_data);
	handle->iqhandle = NULL;
	pthread_mutex_unlock(handle->private_data);
	return 0;
}

static int cus_sensor_sen_GetVideoResCap(camsensor_handle_t *handle, u32 *cap)
{
	*cap = handle->cus_sensor_handle->video_res_supported.num_res;
	return 0;
}

static int cus_sensor_sen_GetVideoRes(camsensor_handle_t *handle, const camsensor_res **res)
{
	*res = (camsensor_res *)handle->cus_sensor_handle->video_res_supported.res;
	return 0;
}

static int cus_sensor_sen_SetVideoRes(camsensor_handle_t *handle, u32 res)
{
	int ret;

	if (!handle->cus_sensor_handle->pCus_sensor_SetVideoRes)
		NOT_IMPLEMENTED();
	pthread_mutex_lock(handle->private_data);
	if (handle->iqhandle)
		handle->iqhandle->pIQ_ApplyLSC(handle->iqhandle, res);
	else
		ISP_ERR("[%s] handle->iqhandle removed\n", __FUNCTION__);
	ret = handle->cus_sensor_handle->pCus_sensor_SetVideoRes(handle->cus_sensor_handle, res);
	pthread_mutex_unlock(handle->private_data);
	return ret;
}

static int cus_sensor_sen_GetOrien(camsensor_handle_t *handle, u32 *orit)
{
	int ret;

	if (!handle->cus_sensor_handle->pCus_sensor_GetOrien)
		NOT_IMPLEMENTED();
	SENSOR_CALL(pCus_sensor_GetOrien, (CUS_CAMSENSOR_ORIT *)orit);
	return ret;
}

static int cus_sensor_sen_SetOrien(camsensor_handle_t *handle, u32 orit)
{
	u8 mirror, flip;
	int ret;

	if (!handle->cus_sensor_handle->pCus_sensor_SetOrien)
		NOT_IMPLEMENTED();
	mirror = orit & 1;
	flip = (orit & 2) >> 1;
	if (handle->mirror_start_status == 1)
		mirror ^= 1;
	if (handle->flip_start_status == 1)
		flip ^= 1;
	SENSOR_CALL(pCus_sensor_SetOrien, mirror | flip << 1);
	return ret;
}

static int cus_sensor_sen_AEStatusNotify(camsensor_handle_t *handle, u32 status)
{
	int ret;

	if (!handle->cus_sensor_handle->pCus_sensor_AEStatusNotify)
		NOT_IMPLEMENTED();
	if (status == CUS_FRAME_INACTIVE)
		print_kmsg("sn_notify_N+");
	else
		print_kmsg("sn_notify_A+");
	SENSOR_CALL(pCus_sensor_AEStatusNotify, status);
	if (status == CUS_FRAME_INACTIVE)
		print_kmsg("sn_notify_N-");
	else
		print_kmsg("sn_notify_A-");
	return ret;
}

static int cus_sensor_GetSensorCap(camsensor_handle_t *handle, CAMSENSOR_CAP *cap)
{
	CUS_CAMSENSOR_CAP cus_cap;

	if (!handle->cus_sensor_handle->pCus_sensor_GetSensorCap)
		NOT_IMPLEMENTED();
	pthread_mutex_lock(handle->private_data);
	handle->cus_sensor_handle->pCus_sensor_GetSensorCap(handle->cus_sensor_handle, &cus_cap);
	pthread_mutex_unlock(handle->private_data);
	if (cus_cap.version != 1) {
		ISP_ERR("[%s] size or version are different %d,%d, %d, %d\n", __FUNCTION__, 1, cus_cap.version,
			(int)sizeof(*cap), (int)sizeof(cus_cap));
		return -1;
	}
	/* length and version land in version and aaa_cap: kept from SigmaStar's library */
	memcpy((void *)cap, &cus_cap, sizeof(cus_cap));
	return 0;
}

static int cus_sensor_sen_setCaliData_mingain(camsensor_handle_t *handle, u32 gain)
{
	handle->cus_sensor_handle->sat_mingain = gain;
	return 0;
}

static int cus_sensor_sen_setCaliData_gain_linearity(camsensor_handle_t *handle, CUS_GAIN_GAP_ARRAY *pArray, u32 num)
{
	int ret;

	if (!handle->cus_sensor_handle->pCus_sensor_setCaliData_gain_linearity)
		NOT_IMPLEMENTED();
	SENSOR_CALL(pCus_sensor_setCaliData_gain_linearity, pArray, num);
	return ret;
}

static int cus_sensor_CustDefineFunction(camsensor_handle_t *handle, u32 cmd_id, void *param)
{
	int ret;

	if (!handle->cus_sensor_handle->pCus_sensor_CustDefineFunction)
		NOT_IMPLEMENTED();
	SENSOR_CALL(pCus_sensor_CustDefineFunction, cmd_id, param);
	return ret;
}

static void *load_sensor_driver(const char *lib_name, sensor_driver_entry *entry)
{
	void *dl_handle = IspSysDlOpen(lib_name, RTLD_NOW);

	if (!dl_handle)
		return NULL;
	entry->init_handle = dlsym(dl_handle, "cus_camsensor_init_handle");
	if (entry->init_handle) {
		entry->release_handle = dlsym(dl_handle, "cus_camsensor_release_handle");
		if (entry->release_handle)
			return dl_handle;
	}
	IspSysDlClose(dl_handle);
	return NULL;
}

static int unload_sensor_driver(void *handle)
{
	IspSysDlClose(handle);
	return 0;
}

static int sensor_probe(camsensor_handle_t *handle, i2c_handle_t *bus, isp_hal_handle_t *isp, const char *dl_name)
{
	ms_cus_sensor *drv = &handle->sensor_drv_instance;
	sensor_driver_entry dl_entry;
	void *dl_handle;
	u32 sensor_id = 0;

	dl_handle = load_sensor_driver(dl_name, &dl_entry);
	if (!dl_handle) {
		ISP_LOG("Failed to load %s\n", dl_name);
		return -1;
	}
	handle->dl_handle = dl_handle;
	memset(drv, 0, sizeof(*drv));
	if (dl_entry.init_handle(drv) != 0) {
		ISP_ERR("[%s] Init cus handle fail\n", __FUNCTION__);
		unload_sensor_driver(handle->dl_handle);
		handle->dl_handle = NULL;
		return -1;
	}
	ISP_VERBOSE("[%s] get customer sensor handle %x\n", __FUNCTION__, (int)drv);
	handle->isp = isp;
	handle->bus = bus;
	cus_sensor_init_handle(handle, drv, NULL, 0);
	ISP_VERBOSE("[%s] Power up sensor\n", __FUNCTION__);
	Set_SR_MCLK(1, handle->mclk);
	Select_SR_IOPad(handle->sensor_io_pad);
	handle->sen_ctl.sen_poweron(handle);
	if (!handle->sen_ctl.sen_GetSensorID) {
		ISP_ERR("[%s] No sensor id implemented\n", __FUNCTION__);
	} else if (handle->sen_ctl.sen_GetSensorID(handle, &sensor_id) != 0) {
		ISP_ERR("[%s] failed to read sensor ID.\n", __FUNCTION__);
	} else {
		ISP_VERBOSE("[%s] detect sensor id: 0x%x rc:%d\n", __FUNCTION__, sensor_id, 0);
		return 0;
	}
	ISP_ERR("[%s] cus_sensor_init_handle fail\n", __FUNCTION__);
	if (drv->pCus_sensor_poweroff)
		drv->pCus_sensor_poweroff(drv);
	if (drv->pCus_sensor_release)
		drv->pCus_sensor_release(drv);
	cus_sensor_release_handle(handle, 0);
	return -1;
}

int parsing_mclk(const char *mclk_str, u32 *mclk)
{
	ISP_LOG("mclk %s\n", mclk_str);
	if (strstr(mclk_str, "SCL_27M"))
		*mclk = CUS_CMU_SCL_CLK_27M;
	else if (strstr(mclk_str, "SCL_33M"))
		*mclk = CUS_CMU_SCL_CLK_33M;
	else if (strstr(mclk_str, "SCL_34M"))
		*mclk = CUS_CMU_SCL_CLK_34M;
	else if (strstr(mclk_str, "SCL_36M"))
		*mclk = CUS_CMU_SCL_CLK_36M;
	else if (strstr(mclk_str, "SCL_36P125M"))
		*mclk = CUS_CMU_SCL_CLK_36P125M;
	else if (strstr(mclk_str, "SCL_37P125M"))
		*mclk = CUS_CMU_SCL_CLK_37P125M;
	else if (strstr(mclk_str, "SCL_21P6M"))
		*mclk = CUS_CMU_SCL_CLK_21P6M;
	else if (strstr(mclk_str, "ISP_5P4M"))
		*mclk = CUS_CMU_CLK_5P4M;
	else if (strstr(mclk_str, "ISP_12M"))
		*mclk = CUS_CMU_CLK_12M;
	else if (strstr(mclk_str, "ISP_21P6M"))
		*mclk = CUS_CMU_CLK_21P6M;
	else if (strstr(mclk_str, "ISP_27M"))
		*mclk = CUS_CMU_CLK_27M;
	else if (strstr(mclk_str, "ISP_36M"))
		*mclk = CUS_CMU_CLK_36M;
	else if (strstr(mclk_str, "ISP_43P2M"))
		*mclk = CUS_CMU_CLK_43P2M;
	else if (strstr(mclk_str, "ISP_54M"))
		*mclk = CUS_CMU_CLK_54M;
	else if (strstr(mclk_str, "ISP_61P7M"))
		*mclk = CUS_CMU_CLK_61P7M;
	else
		return -1;
	return 0;
}

ISP_I2C cus_i2c_probe(void)
{
	char sensor_db[128] = "";
	char str_key[128];
	dictionary *cfg_file;
	const char *i2c_bus;
	int ret = ISP_I2C_1;

	filemgr_get_file_path_name(&g_file_mgr, FILE_ID_MODULE, sensor_db);
	cfg_file = iniparser_load(sensor_db);
	if (!cfg_file) {
		ISP_DBG("%s open fail\n", sensor_db);
		return -1;
	}
	ISP_DBG("\n=================== I2C BUS SETTING  ========================\n");
	sprintf(str_key, "%s:%s", "I2C", "BUS_TYPE");
	i2c_bus = iniparser_getstring(cfg_file, str_key, "");
	if (*i2c_bus == '\0')
		ISP_DBG("key %s does not exist.\n", str_key);
	else
		ISP_DBG("I2C BUS = %s\n", i2c_bus);
	if (strcmp(i2c_bus, "ISP_I2C_EXTERNAL_0") == 0)
		ret = ISP_I2C_EXTERNAL_0;
	if (strcmp(i2c_bus, "ISP_I2C_EXTERNAL_1") == 0)
		ret = ISP_I2C_EXTERNAL_1;
	if (strcmp(i2c_bus, "ISP_I2C_0") == 0)
		ret = ISP_I2C_0;
	iniparser_freedict(cfg_file);
	return ret;
}

int cus_camsensor_probe(camsensor_handle_t *handle, i2c_handle_t *bus, isp_hal_handle_t *isp, int camera_id)
{
	char sensor_db[128] = "";
	char str_section[32];
	char str_key[128];
	dictionary *cfg_file;
	const char *result;
	char pattern_mode;
	u16 csi_data_clk_skip;
	u8 sensor_shft;
	int f_number;
	int ret = -1;
	int section;

	filemgr_get_file_path_name(&g_file_mgr, FILE_ID_MODULE, sensor_db);
	cfg_file = iniparser_load(sensor_db);
	if (!cfg_file)
		ISP_DBG("%s open fail\n", sensor_db);
	ISP_DBG("\n==================== PROBE SENSOR ========================\n");

	for (section = 1; section <= MAX_SENSOR_CFG; section++) {
		sprintf(str_section, "SENSOR%d", section);

		sprintf(str_key, "%s:%s", str_section, "LIB");
		result = iniparser_getstring(cfg_file, str_key, "");
		if (*result == '\0') {
			ISP_DBG("key %s does not exist.\n", str_key);
			break;
		}
		ISP_DBG("lib name = %s\n", result);
		filemgr_set_file(&g_file_mgr, FILE_ID_SENSOR_DRV, result);

		sprintf(str_key, "%s:%s", str_section, "IQ_FILE_NAME");
		result = iniparser_getstring(cfg_file, str_key, "");
		if (*result == '\0') {
			ISP_DBG("iqfile %s does not exist.\n", str_key);
			break;
		}
		filemgr_set_file(&g_file_mgr, FILE_ID_IQ, result);
		ISP_DBG("iq cfg file name = %s\n", result);
		strcpy(str_key, result);
		strcpy(strchr(str_key, '.'), ".bin");
		filemgr_set_file(&g_file_mgr, FILE_ID_IQ_BIN, str_key);
		ISP_DBG("iq bin file name = %s\n", str_key);

		sprintf(str_key, "%s:%s", str_section, "F_NUMBER");
		f_number = iniparser_getint(cfg_file, str_key, 22);
		ISP_DBG("F NUMBER = %d\n", f_number);

		sprintf(str_key, "%s:%s", str_section, "MIRROR");
		config_file_mirror = iniparser_getint(cfg_file, str_key, 0);
		ISP_DBG("MIRROR = %d\n", config_file_mirror);

		sprintf(str_key, "%s:%s", str_section, "FLIP");
		config_file_flip = iniparser_getint(cfg_file, str_key, 0);
		ISP_DBG("FLIP = %d\n", config_file_flip);

		sprintf(str_key, "%s:%s", str_section, "PATTERN");
		pattern_mode = iniparser_getint(cfg_file, str_key, 0);
		ISP_DBG("PATTERN = %d\n", pattern_mode);

		sprintf(str_key, "%s:%s", str_section, "LDC_TABLE_DMAPPATH");
		result = iniparser_getstring(cfg_file, str_key, "");
		if (*result == '\0') {
			filemgr_set_file(&g_file_mgr, FILE_ID_LDC_DMA, result);
			ISP_DBG("ldc table path = %s\n", result);
		}

		sprintf(str_key, "%s:%s", str_section, "LDC_TABLE_HORPATH");
		result = iniparser_getstring(cfg_file, str_key, "");
		if (*result == '\0') {
			filemgr_set_file(&g_file_mgr, FILE_ID_LDC_HORZ, result);
			ISP_DBG("ldc table path = %s\n", result);
		}

		sprintf(str_key, "%s:%s", str_section, "CROP_START_X");
		handle->raw_crop_start_x = iniparser_getint(cfg_file, str_key, 0);
		sprintf(str_key, "%s:%s", str_section, "CROP_START_Y");
		handle->raw_crop_start_y = iniparser_getint(cfg_file, str_key, 0);
		sprintf(str_key, "%s:%s", str_section, "ISP_CLK");
		handle->isp_clk = iniparser_getint(cfg_file, str_key, 0);
		sprintf(str_key, "%s:%s", str_section, "SENSOR_IO_PAD");
		handle->sensor_io_pad = iniparser_getint(cfg_file, str_key, 0);
		sprintf(str_key, "%s:%s", str_section, "MCLK");
		result = iniparser_getstring(cfg_file, str_key, "ISP_12M");
		parsing_mclk(result, &handle->mclk);
		sprintf(str_key, "%s:%s", str_section, "SENSOR_SHFT");
		sensor_shft = iniparser_getint(cfg_file, str_key, 0) / 2;
		sprintf(str_key, "%s:%s", str_section, "SENSOR_TYPE");
		isp->sensor_type = iniparser_getint(cfg_file, str_key, 0);
		sprintf(str_key, "%s:%s", str_section, "CSI_PARAM_0");
		csi_data_clk_skip = iniparser_getint(cfg_file, str_key, 0);

		if (sensor_probe(handle, bus, isp, filemgr_get_file_name_ref(&g_file_mgr, FILE_ID_SENSOR_DRV)) == 0) {
			handle->f_number = f_number;
			handle->mirror_start_status = 0;
			handle->flip_start_status = 0;
			handle->sen_ctl.sen_SetOrien(handle, config_file_mirror | config_file_flip << 1);
			handle->mirror_start_status = config_file_mirror;
			handle->flip_start_status = config_file_flip;
			isp->pHal_SenLeftShift(isp, sensor_shft);
			if (pattern_mode)
				handle->sen_ctl.sen_SetPattern(handle, pattern_mode);
			if (csi_data_clk_skip)
				Set_csi_sot_clk_data_skip(csi_data_clk_skip & 0xff, csi_data_clk_skip >> 8);
			ret = 0;
			break;
		}
		Set_SR_MCLK(0, 0);
	}
	iniparser_freedict(cfg_file);
	return ret;
}

int cus_sensor_release_handle(camsensor_handle_t *handle, int id)
{
	if (!handle)
		return 0;
	if (handle->cus_sensor_handle) {
		if (handle->cus_sensor_handle->pCus_sensor_release) {
			handle->cus_sensor_handle->pCus_sensor_release(handle->cus_sensor_handle);
			handle->cus_sensor_handle = NULL;
		}
		ISP_VERBOSE("[%s] free handle->cus_sensor_handle done\n", __FUNCTION__);
	}
	pthread_mutex_destroy(handle->private_data);
	if (handle->sen_ctl.sen_cleanup)
		handle->sen_ctl.sen_cleanup(handle);
	if (handle->sensor_drv_instance.sensor_if_api2) {
		IspSysFree(handle->sensor_drv_instance.sensor_if_api2);
		handle->sensor_drv_instance.sensor_if_api2 = NULL;
	}
	if (handle->dl_handle)
		unload_sensor_driver(handle->dl_handle);
	memset(handle, 0, sizeof(*handle));
	return 0;
}

#define SENSOR_ISP(handle) (((camsensor_handle_t *)(handle)->sen_handle)->isp)

static int CusHW_SensorPowerOff(ms_cus_sensor *handle, int idx, CUS_CLK_POL POL)
{
	isp_hal_handle_t *isp = SENSOR_ISP(handle);

	return isp->pHal_3DSensorPowerOff(isp, idx, POL == CUS_CLK_POL_POS);
}

static int CusHW_SensorReset(ms_cus_sensor *handle, int idx, CUS_CLK_POL POL)
{
	isp_hal_handle_t *isp = SENSOR_ISP(handle);

	return isp->pHal_3DSensorReset(isp, idx, POL == CUS_CLK_POL_POS);
}

static int CusHW_SensorMCLK(ms_cus_sensor *handle, u8 bONOFF, CUS_MCLK_FREQ mclk_speed)
{
	return 0;
}

static int CusHW_SensorPCLK(ms_cus_sensor *handle, CUS_PCLK_SOURCE pclk_source)
{
	Set_SR_PCLK(pclk_source);
	return 0;
}

static int CusHW_SensorHsyncPol(ms_cus_sensor *handle, CUS_CLK_POL pol)
{
	isp_hal_handle_t *isp = SENSOR_ISP(handle);

	return isp->pHal_SenHsyncPol(isp, pol);
}

static int CusHW_SensorVsyncPol(ms_cus_sensor *handle, CUS_CLK_POL pol)
{
	isp_hal_handle_t *isp = SENSOR_ISP(handle);

	return isp->pHal_SenVsyncPol(isp, pol);
}

static int CusHW_SensorClkPol(ms_cus_sensor *handle, CUS_CLK_POL pol)
{
	isp_hal_handle_t *isp = SENSOR_ISP(handle);

	return isp->pHal_SenClkPol(isp, pol);
}

static int CusHW_SensorBayerFmt(ms_cus_sensor *handle, CUS_SEN_BAYER bayer_id)
{
	isp_hal_handle_t *isp = SENSOR_ISP(handle);

	return isp->pHal_SenBayerFmt(isp, bayer_id);
}

static int CusHW_SensorRGBIRFmt(ms_cus_sensor *handle, CUS_SEN_RGBIR RGBIR_id)
{
	isp_hal_handle_t *isp = SENSOR_ISP(handle);

	return isp->pHal_SenRGBIRFmt(isp, RGBIR_id);
}

static int CusHW_SensorFmtConv(ms_cus_sensor *handle, CUS_SEN_FMT_CONV_MODE mode)
{
	isp_hal_handle_t *isp = SENSOR_ISP(handle);

	return isp->pHal_SenFmtConv(isp, mode);
}

static int CusHW_SensorBus(ms_cus_sensor *handle, CUS_SENIF_BUS bus)
{
	isp_hal_handle_t *isp = SENSOR_ISP(handle);

	return isp->pHal_SensorBus(isp, bus == CUS_SENIF_BUS_MIPI);
}

static int CusHW_SensorDataPrecision(ms_cus_sensor *handle, CUS_DATAPRECISION prec)
{
	isp_hal_handle_t *isp;

	ISP_VERBOSE("[%s] %d\n", __FUNCTION__, prec);
	isp = SENSOR_ISP(handle);
	return isp->pHal_SenDataPrecision(isp, prec);
}

static int CusHW_SensorWaitVStart(ms_cus_sensor *handle, int ms)
{
	isp_hal_handle_t *isp = SENSOR_ISP(handle);

	return isp->pHal_WaitVStartSR(isp, ms);
}

static int CusHW_SensorWaitVEnd(ms_cus_sensor *handle, int ms)
{
	isp_hal_handle_t *isp = SENSOR_ISP(handle);

	return isp->pHal_WaitVEndSR(isp, ms);
}

static int CusHW_3ATaskOrder(ms_cus_sensor *handle, CUS_INT_TASK_ORDER tasks)
{
	isp_hal_handle_t *isp = SENSOR_ISP(handle);
	INT_TASK_ORDER task_order;
	int i;

	for (i = 0; i < tasks.RunLength; i++)
		task_order.Orders[i] = tasks.Orders[i];
	task_order.RunLength = tasks.RunLength;
	if (!isp)
		return -1;
	isp->pHal_SetTaskOrder(isp, task_order);
	return 0;
}

static int CusHW_SetCSI_Clk(ms_cus_sensor *handle, CUS_CSI_CLK clk)
{
	switch (clk) {
	case CUS_CSI_CLK_DISABLE:
		Set_csi_if(FALSE, 0);
		break;
	case CUS_CSI_CLK_108M:
	case CUS_CSI_CLK_86M:
	case CUS_CSI_CLK_144M:
	case CUS_CSI_CLK_172M:
	case CUS_CSI_CLK_216M:
	case CUS_CSI_CLK_288M:
		Set_csi_if(TRUE, clk - CUS_CSI_CLK_108M);
		break;
	default:
		return -1;
	}
	return 0;
}

static int CusHW_SetCSI_clk_data_skip(struct __ms_cus_sensor *handle, u8 rx_clk_skip_ns, u8 rx_data_skip_ns)
{
	Set_csi_clk_data_skip(rx_clk_skip_ns, rx_data_skip_ns);
	return 0;
}

static int CusHW_SetSkipFrame(struct __ms_cus_sensor *handle, int cnt)
{
	isp_ioctl_trigger_skip_attr attr;
	int fd;

	attr.skip_cnt = cnt;
	fd = IspSysOpen("/dev/isp", O_RDWR);
	if (fd < 0)
		return -1;
	ioctl(fd, IOCTL_ISP_SKIP_FRAME, &attr);
	IspSysClose(fd);
	return 0;
}

static int CusHW_SetCSI_Lane(struct __ms_cus_sensor *handle, int num_lan)
{
	Set_csi_lane(num_lan);
	return 0;
}

static int CusHW_SetCSI_LongPacketType(struct __ms_cus_sensor *handle, u64 ctl_flag)
{
	Set_csi_long_packet(ctl_flag);
	return 0;
}

static int CusHW_SetCSI_VC0HSmode(struct __ms_cus_sensor *handle, CUS_CSI_VC_HS_MODE mode)
{
	Set_csi_vc0_hs_mode(mode);
	return 0;
}

static int CusHW_Set_IOPad(ms_cus_sensor *handle, CUS_SR_PAD_CFG cfg)
{
	return 0;
}

#define SET_SENSOR_IF_API(api) do { \
	(api)->pdata = NULL; \
	(api)->PowerOff = CusHW_SensorPowerOff; \
	(api)->Reset = CusHW_SensorReset; \
	(api)->MCLK = CusHW_SensorMCLK; \
	(api)->PCLK = CusHW_SensorPCLK; \
	(api)->HsyncPol = CusHW_SensorHsyncPol; \
	(api)->VsyncPol = CusHW_SensorVsyncPol; \
	(api)->ClkPol = CusHW_SensorClkPol; \
	(api)->BayerFmt = CusHW_SensorBayerFmt; \
	(api)->RGBIRFmt = CusHW_SensorRGBIRFmt; \
	(api)->FmtConv = CusHW_SensorFmtConv; \
	(api)->DataBus = CusHW_SensorBus; \
	(api)->DataPrecision = CusHW_SensorDataPrecision; \
	(api)->WaitVStart = CusHW_SensorWaitVStart; \
	(api)->WaitVEnd = CusHW_SensorWaitVEnd; \
	(api)->Set3ATaskOrder = CusHW_3ATaskOrder; \
	(api)->SetCSI_Clk = CusHW_SetCSI_Clk; \
	(api)->SetIOPad = CusHW_Set_IOPad; \
	(api)->SetCSI_Lane = CusHW_SetCSI_Lane; \
	(api)->SetCSI_LongPacketType = CusHW_SetCSI_LongPacketType; \
	(api)->SetCSI_VC0HSmode = CusHW_SetCSI_VC0HSmode; \
	(api)->SetCSI_clk_data_skip = CusHW_SetCSI_clk_data_skip; \
} while (0)

int cus_sensor_init_handle(camsensor_handle_t *handle, ms_cus_sensor *cus_drv, void *fif, int camera_id)
{
	ISensorIfAPI2 *sensor_if_api;

	handle->private_data = IspSysCalloc(1, sizeof(pthread_mutex_t));
	if (!handle->private_data) {
		ISP_ERR("[%s] Cannot allocate private_data\n", __FUNCTION__);
		return -1;
	}
	handle->cus_sensor_handle = cus_drv;
	cus_drv->sen_handle = handle;
	cus_drv->i2c_bus = handle->bus;

	handle->isp_type = (CAMSENSOR_ISPTYPE)cus_drv->isp_type;
	handle->bayer_id = (SEN_BAYER)cus_drv->bayer_id;
	handle->isp_cfg.data_prec = (ISP_DATAPRECISION)cus_drv->data_prec;
	handle->isp_cfg.sif_bus = (SENIF_BUS)cus_drv->sif_bus;
	handle->isp_cfg.orientation = (CAMSENSOR_ORIT)cus_drv->orient;
	handle->sen_cfg.i2c_cfg.mode = cus_drv->i2c_cfg.mode;
	handle->sen_cfg.i2c_cfg.fmt = cus_drv->i2c_cfg.fmt;
	handle->sen_cfg.i2c_cfg.address = cus_drv->i2c_cfg.address;
	handle->sen_cfg.i2c_cfg.speed = cus_drv->i2c_cfg.speed;
	handle->sen_cfg.reset_POLARITY = cus_drv->reset_POLARITY;
	handle->sen_cfg.pwdn_POLARITY = cus_drv->pwdn_POLARITY;
	handle->sen_cfg.Srif_VSYNC_POLARITY = cus_drv->VSYNC_POLARITY;
	handle->sen_cfg.Srif_HSYNC_POLARITY = cus_drv->HSYNC_POLARITY;
	handle->sen_cfg.Srif_PCLK_POLARITY = cus_drv->PCLK_POLARITY;
	handle->sen_cfg.ae_gain_delay = cus_drv->ae_gain_delay;
	handle->sen_cfg.ae_shutter_delay = cus_drv->ae_shutter_delay;

	handle->sen_ctl.sen_init = cus_sensor_sen_init;
	handle->sen_ctl.sen_GetOrien = cus_sensor_sen_GetOrien;
	handle->sen_ctl.sen_GetSensorID = cus_sensor_sen_GetSensorID;
	handle->sen_ctl.sen_GetSensorCap = cus_sensor_GetSensorCap;
	handle->sen_ctl.sen_poweron = cus_sensor_sen_poweron;
	handle->sen_ctl.sen_poweroff = cus_sensor_sen_poweroff;
	handle->sen_ctl.sen_suspend = cus_sensor_sen_suspend;
	handle->sen_ctl.sen_resume = cus_sensor_sen_resume;
	handle->sen_ctl.sen_cleanup = cus_sensor_sen_cleanup;
	handle->sen_ctl.sen_GetVideoResCap = cus_sensor_sen_GetVideoResCap;
	handle->sen_ctl.sen_GetVideoRes = cus_sensor_sen_GetVideoRes;
	handle->sen_ctl.sen_SetVideoRes = cus_sensor_sen_SetVideoRes;
	handle->sen_ctl.sen_SetOrien = cus_sensor_sen_SetOrien;
	handle->sen_ctl.sen_SetPattern = cus_sensor_sen_SetPattern;
	handle->sen_ctl.sen_AEStatusNotify = cus_sensor_sen_AEStatusNotify;
	handle->sen_ctl.sen_GetAEUSecs = cus_sensor_sen_GetAEUSecs;
	handle->sen_ctl.sen_SetAEUSecs = cus_sensor_sen_SetAEUSecs;
	handle->sen_ctl.sen_GetAEGain = cus_sensor_sen_GetAEGain;
	handle->sen_ctl.sen_GetIQGain = cus_sensor_sen_GetAEGain;
	handle->sen_ctl.sen_SetAEGain_cal = cus_sensor_sen_SetAEGain_cal;
	handle->sen_ctl.sen_SetAEGain = cus_sensor_sen_SetAEGain;
	handle->sen_ctl.sen_GetAEMinMaxGain = cus_sensor_sen_GetAEMinMaxGain;
	handle->sen_ctl.sen_GetAEMinMaxUSecs = cus_sensor_sen_GetAEMinMaxUSecs;
	handle->sen_ctl.sen_GetFPS = cus_sensor_sen_GetFPS;
	handle->sen_ctl.sen_SetFPS = cus_sensor_sen_SetFPS;
	handle->sen_ctl.sen_RegIQHandle = cus_sensor_sen_RegIQHandle;
	handle->sen_ctl.sen_UnRegIQHandle = cus_sensor_sen_UnRegIQHandle;
	handle->sen_ctl.sen_setCaliData_mingain = cus_sensor_sen_setCaliData_mingain;
	handle->sen_ctl.sen_setCaliData_gain_linearity = cus_sensor_sen_setCaliData_gain_linearity;
	handle->sen_ctl.sen_GetShutterInfo = cus_sensor_sen_GetShutterInfo;
	handle->sen_ctl.sen_CustDefineFunction = cus_sensor_CustDefineFunction;

	SET_SENSOR_IF_API(&cus_drv->sensor_if_api);
	sensor_if_api = IspSysCalloc(1, sizeof(*sensor_if_api));
	cus_drv->sensor_if_api2 = sensor_if_api;
	SET_SENSOR_IF_API(sensor_if_api);
	sensor_if_api->SetSkipFrame = CusHW_SetSkipFrame;

	pthread_mutex_init(handle->private_data, NULL);
	return 0;
}
