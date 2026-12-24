/*
 * libmi_divp.so for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
 * library, with the same exports.
 */
#include "libmi_divp.h"
#include "mi_ioctl.h"

HIDDEN int midev_fd = -1;
HIDDEN char g_11050[168] = "Sigmastar Module version: project_commit.7b7bb9706 sdk_commit.7b7bb9706/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531 build_time.20200730094013";
HIDDEN void *g_11118;

HIDDEN extern char g_11050[168];
HIDDEN extern void *g_11118;

int _MI_WRAPPER_DEVICE_Open(void)
{
	g_11118 = g_11050;
	if (midev_fd == -1)
		midev_fd = open("/dev/mi_divp", O_RDWR);
	if (midev_fd < 0)
		printf("[%s] failed to open %s!(%s)\n", "divp", "/dev/mi/divp",
		       strerror(errno));
	return midev_fd;
}

MI_S32 MI_DIVP_CreateChn(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr)
{
	MI_S32 s32Ret = 0x1f;
	MI_DIVP_ChnAttrParams_t stCreateChn;

	memset(&stCreateChn, 0, sizeof(stCreateChn));
	stCreateChn.DivpChn = DivpChn;
	memcpy(&stCreateChn.stChnAttr, pstAttr, sizeof(stCreateChn.stChnAttr));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40246900, sizeof(stCreateChn),
			  &stCreateChn, "divp");
	return s32Ret;
}

MI_S32 MI_DIVP_DestroyChn(MI_DIVP_CHN DivpChn)
{
	MI_S32 s32Ret = 0x1f;

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046901, sizeof(DivpChn),
			  &DivpChn, "divp");
	return s32Ret;
}

MI_S32 MI_DIVP_SetChnAttr(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr)
{
	MI_S32 s32Ret = 0x1f;
	MI_DIVP_ChnAttrParams_t stSetChnAttr;

	memset(&stSetChnAttr, 0, sizeof(stSetChnAttr));
	stSetChnAttr.DivpChn = DivpChn;
	memcpy(&stSetChnAttr.stChnAttr, pstAttr, sizeof(stSetChnAttr.stChnAttr));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40246902, sizeof(stSetChnAttr),
			  &stSetChnAttr, "divp");
	return s32Ret;
}

MI_S32 MI_DIVP_GetChnAttr(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr)
{
	MI_S32 s32Ret = 0x1f;
	MI_DIVP_ChnAttrParams_t stGetChnStat;

	memset(&stGetChnStat, 0, sizeof(stGetChnStat));
	stGetChnStat.DivpChn = DivpChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0246903, sizeof(stGetChnStat),
			  &stGetChnStat, "divp");
	if (s32Ret == 0)
		memcpy(pstAttr, &stGetChnStat.stChnAttr, sizeof(stGetChnStat.stChnAttr));
	return s32Ret;
}

MI_S32 MI_DIVP_StartChn(MI_DIVP_CHN DivpChn)
{
	MI_S32 s32Ret = 0x1f;

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046904, sizeof(DivpChn),
			  &DivpChn, "divp");
	return s32Ret;
}

MI_S32 MI_DIVP_StopChn(MI_DIVP_CHN DivpChn)
{
	MI_S32 s32Ret = 0x1f;

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046905, sizeof(DivpChn),
			  &DivpChn, "divp");
	return s32Ret;
}

MI_S32 MI_DIVP_SetOutputPortAttr(MI_DIVP_CHN DivpChn, MI_DIVP_OutputPortAttr_t *pstOutputPortAttr)
{
	MI_S32 s32Ret = 0x1f;
	MI_DIVP_OutputPortAttrParams_t stSetOutputPortAttr;

	memset(&stSetOutputPortAttr, 0, sizeof(stSetOutputPortAttr));
	stSetOutputPortAttr.DivpChn = DivpChn;
	memcpy(&stSetOutputPortAttr.stOutputPortAttr, pstOutputPortAttr,
	       sizeof(stSetOutputPortAttr.stOutputPortAttr));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40146906, sizeof(stSetOutputPortAttr),
			  &stSetOutputPortAttr, "divp");
	return s32Ret;
}

MI_S32 MI_DIVP_GetOutputPortAttr(MI_DIVP_CHN DivpChn, MI_DIVP_OutputPortAttr_t *pstOutputPortAttr)
{
	MI_S32 s32Ret = 0x1f;
	MI_DIVP_OutputPortAttrParams_t stGetOutputPortAttr;

	memset(&stGetOutputPortAttr, 0, sizeof(stGetOutputPortAttr));
	stGetOutputPortAttr.DivpChn = DivpChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0146907, sizeof(stGetOutputPortAttr),
			  &stGetOutputPortAttr, "divp");
	if (s32Ret == 0)
		memcpy(pstOutputPortAttr, &stGetOutputPortAttr.stOutputPortAttr,
		       sizeof(stGetOutputPortAttr.stOutputPortAttr));
	return s32Ret;
}

MI_S32 MI_DIVP_RefreshChn(MI_DIVP_CHN DivpChn)
{
	MI_S32 s32Ret = 0x1f;

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046908, sizeof(DivpChn),
			  &DivpChn, "divp");
	return s32Ret;
}
