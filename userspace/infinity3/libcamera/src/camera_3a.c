#include "camera_priv.h"

extern int ISP_AwbLibRegInterface(ISP_AWB_INTERFACE *awb);
extern int ISP_AeLibRegInterface(ISP_AE_INTERFACE *ae);
extern int ISP_AfLibRegInterface(ISP_AF_INTERFACE *af);

#define STAT_RING 4

pthread_mutex_t gCamApiDataLock = PTHREAD_MUTEX_INITIALIZER;
static MS_CAM_MOTION_STAT mot_stat_ring_buf[STAT_RING];
static MS_CAM_AF_STAT af_stat_ring_buf[STAT_RING];

MS_CAM_S32 MS_CAM_SetMotionStat(const AlgoMV *data, unsigned int n_data, unsigned int frame_id)
{
	static int w_pos;

	pthread_mutex_lock(&gCamApiDataLock);
	memcpy(mot_stat_ring_buf[w_pos % STAT_RING].mv, data, n_data * sizeof(*data));
	mot_stat_ring_buf[w_pos % STAT_RING].frame_id = frame_id;
	w_pos++;
	pthread_mutex_unlock(&gCamApiDataLock);
	return 0;
}

MS_CAM_S32 MS_CAM_SetAfStat(const u32 af_value, unsigned int frame_id)
{
	static int w_pos;

	pthread_mutex_lock(&gCamApiDataLock);
	af_stat_ring_buf[w_pos % STAT_RING].data = af_value;
	af_stat_ring_buf[w_pos % STAT_RING].frame_id = frame_id;
	w_pos++;
	pthread_mutex_unlock(&gCamApiDataLock);
	return 0;
}

MS_CAM_S32 MS_CAM_GetMotionStat(MS_CAM_MOTION_STAT *data, unsigned char frame_id)
{
	int ret = -1;
	int n;

	pthread_mutex_lock(&gCamApiDataLock);
	for (n = 0; n < STAT_RING; n++) {
		if (mot_stat_ring_buf[n].frame_id == frame_id) {
			memcpy(data, &mot_stat_ring_buf[n], sizeof(*data));
			ret = 0;
		}
	}
	pthread_mutex_unlock(&gCamApiDataLock);
	return ret;
}

MS_CAM_S32 MS_CAM_GetAfStat(MS_CAM_AF_STAT *data, unsigned char frame_id)
{
	int ret = -1;
	int n;

	pthread_mutex_lock(&gCamApiDataLock);
	for (n = 0; n < STAT_RING; n++) {
		if (af_stat_ring_buf[n].frame_id == frame_id) {
			memcpy(data, &af_stat_ring_buf[n], sizeof(*data));
			ret = 0;
		}
	}
	pthread_mutex_unlock(&gCamApiDataLock);
	return ret;
}

int MS_ISP_AwbLibRegInterface(ISP_AWB_INTERFACE *awb)
{
	return ISP_AwbLibRegInterface(awb);
}

int MS_ISP_AeLibRegInterface(ISP_AE_INTERFACE *ae)
{
	return ISP_AeLibRegInterface(ae);
}

int MS_ISP_AfLibRegInterface(ISP_AF_INTERFACE *af)
{
	return ISP_AfLibRegInterface(af);
}

static void set_wb_state(MS_CAM_ISP_WB_ATTR_S *sWBAttr, MS_CAM_ISP_SM_STATE eState)
{
	sWBAttr->eState = eState;
	MS_CAM_ISP_SetWBAttr(sWBAttr);
}

/* Changes between SigmaStar's exposure control and the customer's, white balance halted meanwhile. */
MS_CAM_S32 MS_ISP_AeLibSwitch(MS_CAM_BOOL enableCus)
{
	MS_CAM_ISP_WB_ATTR_S sWBAttr;

	if (!HANDLE_OK(strCameraInfo.pAeHandle, "AE"))
		return -1;
	pthread_mutex_lock(&gOpenCloseBarrier);
	if (block_enabled(dbg_prop.ae_enable) && !_gCusAE != !enableCus) {
		MS_CAM_ISP_GetWBAttr(&sWBAttr);
		set_wb_state(&sWBAttr, MS_ISP_STATE_PAUSE);
		cus_3a_algo_stop();
		if (enableCus) {
			ae_handle_release(strCameraInfo.pAeHandle);
			strCameraInfo.pAeHandle = NULL;
			cus_ae_handle_init(&strCameraInfo.pAeHandle, strCameraInfo.pIspHalHandle,
					   strCameraInfo.pCamsensorHandle);
		} else {
			cus_ae_handle_release(strCameraInfo.pAeHandle);
			strCameraInfo.pAeHandle = NULL;
			ae_handle_init(&strCameraInfo.pAeHandle, strCameraInfo.pIspHalHandle,
				       strCameraInfo.pCamsensorHandle);
		}
		set_wb_state(&sWBAttr, MS_ISP_STATE_NORMAL);
		cus_3a_algo_start();
		_gCusAE = enableCus ? MS_TRUE : MS_FALSE;
	}
	pthread_mutex_unlock(&gOpenCloseBarrier);
	return 0;
}
