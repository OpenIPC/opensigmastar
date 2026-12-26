/*
 * libmi_vif.so for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
 * library, with the same exports.
 */
#include "libmi_vif.h"
#include "mi_ioctl.h"

HIDDEN int midev_fd = -1;
HIDDEN MI_U8 g_12050[168] = "Sigmastar Module version: project_commit.7b7bb9706 sdk_commit.7b7bb9706/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531 build_time.20200730094010";
HIDDEN MI_U8 *g_12118;

HIDDEN extern MI_U8 g_12050[168];
HIDDEN extern MI_U8 *g_12118;

int _MI_WRAPPER_DEVICE_Open(void)
{
	g_12118 = g_12050;
	if (midev_fd == -1)
		midev_fd = open("/dev/mi_vif", O_RDWR);
	if (midev_fd < 0)
		printf("[%s] failed to open %s!(%s)\n", "vif", "/dev/mi/vif", strerror(errno));
	return midev_fd;
}

MI_S32 MI_VIF_SetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr)
{
	MI_S32 s32Ret = 0xa0062012;
	MI_VIF_SetDevAttr_t stSetDevAttr;

	memset(&stSetDevAttr, 0, sizeof(stSetDevAttr));
	stSetDevAttr.u32VifDev = u32VifDev;
	stSetDevAttr.stDevAttr = *pstDevAttr;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40346900, sizeof(stSetDevAttr),
			  &stSetDevAttr, "vif");
	return s32Ret;
}

MI_S32 MI_VIF_GetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr)
{
	MI_S32 s32Ret = 0xa0062012;
	MI_VIF_GetDevAttr_t stGetDevAttr;

	memset(&stGetDevAttr, 0, sizeof(stGetDevAttr));
	stGetDevAttr.u32VifDev = u32VifDev;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0346901, sizeof(stGetDevAttr),
			  &stGetDevAttr, "vif");
	if (s32Ret == 0)
		memcpy(pstDevAttr, &stGetDevAttr.stDevAttr, sizeof(MI_VIF_DevAttr_t));
	return s32Ret;
}

MI_S32 MI_VIF_EnableDev(MI_VIF_DEV u32VifDev)
{
	MI_S32 s32Ret = 0xa0062012;
	MI_VIF_EnableDev_t stEnableDev;

	stEnableDev.u32VifDev = u32VifDev;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046902, sizeof(stEnableDev),
			  &stEnableDev, "vif");
	return s32Ret;
}

MI_S32 MI_VIF_DisableDev(MI_VIF_DEV u32VifDev)
{
	MI_S32 s32Ret = 0xa0062012;
	MI_VIF_DisableDev_t stDisableDev;

	stDisableDev.u32VifDev = u32VifDev;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046903, sizeof(stDisableDev),
			  &stDisableDev, "vif");
	return s32Ret;
}

MI_S32 MI_VIF_SetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort,
			     MI_VIF_ChnPortAttr_t *pstAttr)
{
	MI_S32 s32Ret = 0xa0062012;
	MI_VIF_SetChnPortAttr_t stSetChnPortAttr;

	memset(&stSetChnPortAttr, 0, sizeof(stSetChnPortAttr));
	stSetChnPortAttr.u32VifChn = u32VifChn;
	stSetChnPortAttr.u32ChnPort = u32ChnPort;
	stSetChnPortAttr.stAttr = *pstAttr;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40286904, sizeof(stSetChnPortAttr),
			  &stSetChnPortAttr, "vif");
	return s32Ret;
}

MI_S32 MI_VIF_GetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort,
			     MI_VIF_ChnPortAttr_t *pstAttr)
{
	MI_S32 s32Ret = 0xa0062012;
	MI_VIF_GetChnPortAttr_t stGetChnPortAttr;

	memset(&stGetChnPortAttr, 0, sizeof(stGetChnPortAttr));
	stGetChnPortAttr.u32ChnPort = u32ChnPort;
	stGetChnPortAttr.u32VifChn = u32VifChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0286905, sizeof(stGetChnPortAttr),
			  &stGetChnPortAttr, "vif");
	if (s32Ret == 0)
		memcpy(pstAttr, &stGetChnPortAttr.stAttr, sizeof(MI_VIF_ChnPortAttr_t));
	return s32Ret;
}

MI_S32 MI_VIF_EnableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort)
{
	MI_S32 s32Ret = 0xa0062012;
	MI_VIF_EnableChnPort_t stEnableChnPort;

	memset(&stEnableChnPort, 0, sizeof(stEnableChnPort));
	stEnableChnPort.u32VifChn = u32VifChn;
	stEnableChnPort.u32ChnPort = u32ChnPort;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086906, sizeof(stEnableChnPort),
			  &stEnableChnPort, "vif");
	return s32Ret;
}

MI_S32 MI_VIF_DisableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort)
{
	MI_S32 s32Ret = 0xa0062012;
	MI_VIF_DisableChnPort_t stDisableChnPort;

	memset(&stDisableChnPort, 0, sizeof(stDisableChnPort));
	stDisableChnPort.u32VifChn = u32VifChn;
	stDisableChnPort.u32ChnPort = u32ChnPort;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086907, sizeof(stDisableChnPort),
			  &stDisableChnPort, "vif");
	return s32Ret;
}

MI_S32 MI_VIF_Query(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortStat_t *pstStat)
{
	MI_S32 s32Ret = 0xa0062012;
	MI_VIF_Query_t stQuery;

	memset(&stQuery, 0, sizeof(stQuery));
	stQuery.u32VifChn = u32VifChn;
	stQuery.u32ChnPort = u32ChnPort;
	

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0246908, sizeof(stQuery),
			  &stQuery, "vif");
	if (s32Ret == 0)
		memcpy(pstStat, &stQuery.stStat, sizeof(MI_VIF_ChnPortStat_t));
	return s32Ret;
}

MI_S32 MI_VIF_SetDev2SnrPadMux(MI_VIF_Dev2SnrPadMuxCfg_t *pstVifDevMap, MI_U8 u8Length)
{
	MI_S32 s32Ret = 0xa0062012;
	MI_VIF_Dev2SnrPadMux_t stDev2SnrPad;

	memset(&stDev2SnrPad, 0, sizeof(stDev2SnrPad));
	stDev2SnrPad.pstVifDevMap = pstVifDevMap;
	stDev2SnrPad.u8Length = u8Length;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086909, sizeof(stDev2SnrPad),
			  &stDev2SnrPad, "vif");
	return s32Ret;
}
