#ifndef _CAMERA_PRIV_H_
#define _CAMERA_PRIV_H_

#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include "camera_info.h"
#include "camlog.h"
#include "isp_log.h"
#include "libcamera.h"
#include "algo_mgr.h"
#include "power_mgr.h"
#include "cus_3a_mid_layer.h"
#include "isp_procfs.h"
#include "isp_file_mgr.h"
#include "isp_sys_api.h"
#include "drv_ms_rwcfg.h"

#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

/* False, with a message, when the module "name" of the camera is not there. */
#define HANDLE_OK(ptr, name) \
	((ptr) != NULL || (printf("[%s] - [Warning] " name " handle is equal empty pointer.\n", __FUNCTION__), 0))

typedef struct {
	int ae_enable;
	int awb_enable;
	int iq_enable;
	int algo_enable;
	int shutter_val;
	int fps;
} ISP_DBG_PROPERTY;

extern ISP_DBG_PROPERTY dbg_prop;
extern CameraInfo_t strCameraInfo;
extern pthread_mutex_t gOpenCloseBarrier;
extern MS_CAM_BOOL _gCusAE;
extern ISP_I2C i2c_bus;

/* The 3A and picture-quality blocks run only for a raw (not YC) sensor. */
static inline int block_enabled(int enable)
{
	return enable && dbg_prop.algo_enable && !strCameraInfo.pIspHalHandle->sensor_type;
}

void camera_set_cfg_files(void);
void camera_i2c_release(void);
int isp_clk_index(int mhz);
void i2c_follow_isp_clk(int clk);
int cameraLoadIQFile(camsensor_handle_t *pCamsensorHandle);
void camera_release_handles(void);
int IspProcfs_UpdatePerFrame(ISP_PROCFS_HANDLE *handle);
int Set_AE_WinInfo(isp_handle_t *handle, u32 img_w, u32 img_h, u32 blk_w, u32 blk_h, u32 rot);
int CameraFrameEndProc(void *handle);
int CameraAFDoneProc(isp_hal_handle_t *isp, void *handle);

#endif
