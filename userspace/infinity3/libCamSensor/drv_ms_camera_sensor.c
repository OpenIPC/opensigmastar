#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include "drv_ms_camera_sensor.h"
#include "isp_log.h"
#include "isp_sys_api.h"

#define MAX_SENSORS 1

int cus_camsensor_probe(camsensor_handle_t *handle, i2c_handle_t *bus, isp_hal_handle_t *isp, int camera_id);
int cus_sensor_release_handle(camsensor_handle_t *handle, int id);

static camsensor_handle_t *sensors[MAX_SENSORS];
static pthread_mutex_t gOpenCloseBarrier = PTHREAD_MUTEX_INITIALIZER;

int camsensor_ispmready(isp_hal_handle_t *isp)
{
	return 0;
}

int camsensor_probe(camsensor_handle_t **handle, i2c_handle_t *bus, isp_hal_handle_t *isp)
{
	unsigned int sensor_id = 0;
	int cam_id = 0;
	int rc = -1;

	ISP_VERBOSE("Build Info:Nov 29 2017|15:59:31|src/drv_ms_camera_sensor.c");
	pthread_mutex_lock(&gOpenCloseBarrier);
	if (!sensors[cam_id]) {
		sensors[cam_id] = IspSysCalloc(1, sizeof(camsensor_handle_t));
		if (!sensors[cam_id]) {
			perror("Run out of memory!\n");
			return -1;
		}
		if (cus_camsensor_probe(sensors[cam_id], bus, isp, cam_id) == -1) {
			IspSysFree(sensors[cam_id]);
			sensors[cam_id] = NULL;
			*handle = NULL;
			goto out;
		}
		sensors[cam_id]->sen_ctl.sen_GetSensorID(sensors[cam_id], &sensor_id);
		ISP_VERBOSE("[%s,%d] customer init_handle success! sensor id: 0x%08x\n", __FUNCTION__, 150, sensor_id);
	}
	*handle = sensors[cam_id];
	if (*handle)
		rc = 0;
out:
	pthread_mutex_unlock(&gOpenCloseBarrier);
	return rc;
}

int camsensor_release(camsensor_handle_t *handle)
{
	int i;

	pthread_mutex_lock(&gOpenCloseBarrier);
	for (i = 0; i < MAX_SENSORS; i++) {
		if (!handle || sensors[i] != handle)
			continue;
		if (sensors[i]->sen_ctl.sen_poweroff) {
			ISP_VERBOSE("[%s] customer sensor power off\n", __FUNCTION__);
			sensors[i]->sen_ctl.sen_poweroff(sensors[i]);
			Set_SR_MCLK(0, sensors[i]->mclk);
		}
		ISP_VERBOSE("[%s] customer sensor driver clean up\n", __FUNCTION__);
		cus_sensor_release_handle(sensors[i], i);
		if (sensors[i]->sen_ctl.sen_cleanup) {
			ISP_VERBOSE("[%s] customer sensor sen_cleanup\n", __FUNCTION__);
			sensors[i]->sen_ctl.sen_cleanup(sensors[i]);
		}
		IspSysFree(sensors[i]);
		sensors[i] = NULL;
		ISP_VERBOSE("[%s] sensor [%d] freed\n", __FUNCTION__, i);
	}
	pthread_mutex_unlock(&gOpenCloseBarrier);
	return 0;
}

static char *skip_blanks(char *str)
{
	while ((*str == ' ' || *str == '\t') && *str != '\0')
		str++;
	return str;
}

int camsensor_testfunc(camsensor_handle_t *handle)
{
	static const char *token[] = { "ev", "flickermode", "flicker", "exit", NULL };
	static char buffer[512];
	static char *subopts;
	int opt = 0;
	int exit = 0;
	int i;

	while (!exit) {
		memset(buffer, 0, sizeof(buffer));
		subopts = buffer;
		ISP_DBG("-------Sensor available command-------\n");
		for (i = 0; token[i]; i++)
			ISP_DBG("%s\n", token[i]);
		fgets(buffer, 128, stdin);
		for (i = 0; token[i]; i++) {
			subopts = skip_blanks(subopts);
			if (strncmp(token[i], subopts, strlen(token[i])) == 0) {
				subopts = skip_blanks(subopts + strlen(token[i]));
				opt = i;
				break;
			}
		}
		switch (opt) {
		case 3:
			exit = 1;
			break;
		default:
			ISP_LOG("No implement.\n");
			break;
		}
	}
	return 0;
}
