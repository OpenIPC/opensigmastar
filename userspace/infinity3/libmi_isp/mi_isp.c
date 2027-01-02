#include <string.h>

#include "mi_common.h"
#include "mi_common_debug.h"
#include "mi_isp.h"
#include "omx_reference_resource_manager.h"
#include "omx_videosrc_component.h"
#include "isp_binfile.h"
#include "isp_wraper.h"

typedef struct {
	OMX_HANDLETYPE hISPHandle;
} ISP_DATA_t;

/* the numbers are the lines that SigmaStar's library prints */
#define CHECK_POINTER(p, line) do { \
	if ((p) == NULL) { \
		printf("[%s %d] err Invalid handle!\n", __FUNCTION__, line); \
		return MI_RET_BAD_PARAMETER; \
	} \
} while (0)

#define CHECK_STATUS(channel) do { \
	if (g_uDbgISPStatus == TRUE && _MI_ISP_StatusCheck(channel) != MI_RET_SUCCESS) \
		return MI_RET_FAIL; \
} while (0)

static const char *ISP_version = "MVX2##I3gbdeb8c0M_ISP#######[BR:I3_sz1109]#XVM";
static ISP_DATA_t g_ISPCtxt;
static ISP_DATA_t *g_pISPCtxt;

/* SigmaStar's headers define these by accident; nobody uses them */
int OsdRectWidget_t[14];
int OMX_Port_Type_e;
OMX_U32 buffer_out_size[4];
OMX_BUFFERHEADERTYPE *pOutBuffer[3][4];
int globalIndex;
NameIndexType *listOfcomponentRegistered;
ComponentListType **globalComponentList;
ComponentListType **globalWaitingComponentList;

void *_MI_Private_GetViComponent(void);

void get_version_info(void *data, int data_len)
{
	int n;
	const char *src = ISP_version;
	char *dest = data;
	int len = strlen(ISP_version) + 1;

	if (data == NULL || data_len <= 0)
		return;
	if (len > data_len)
		len = data_len;
	for (n = 0; n < len; n++)
		dest[n] = src[n];
	dest[len - 1] = '\0';
}

/* CRC-32 of zlib */
static const unsigned int crctab[256] = {
	0x00000000, 0x77073096, 0xee0e612c, 0x990951ba, 0x076dc419, 0x706af48f, 0xe963a535, 0x9e6495a3,
	0x0edb8832, 0x79dcb8a4, 0xe0d5e91e, 0x97d2d988, 0x09b64c2b, 0x7eb17cbd, 0xe7b82d07, 0x90bf1d91,
	0x1db71064, 0x6ab020f2, 0xf3b97148, 0x84be41de, 0x1adad47d, 0x6ddde4eb, 0xf4d4b551, 0x83d385c7,
	0x136c9856, 0x646ba8c0, 0xfd62f97a, 0x8a65c9ec, 0x14015c4f, 0x63066cd9, 0xfa0f3d63, 0x8d080df5,
	0x3b6e20c8, 0x4c69105e, 0xd56041e4, 0xa2677172, 0x3c03e4d1, 0x4b04d447, 0xd20d85fd, 0xa50ab56b,
	0x35b5a8fa, 0x42b2986c, 0xdbbbc9d6, 0xacbcf940, 0x32d86ce3, 0x45df5c75, 0xdcd60dcf, 0xabd13d59,
	0x26d930ac, 0x51de003a, 0xc8d75180, 0xbfd06116, 0x21b4f4b5, 0x56b3c423, 0xcfba9599, 0xb8bda50f,
	0x2802b89e, 0x5f058808, 0xc60cd9b2, 0xb10be924, 0x2f6f7c87, 0x58684c11, 0xc1611dab, 0xb6662d3d,
	0x76dc4190, 0x01db7106, 0x98d220bc, 0xefd5102a, 0x71b18589, 0x06b6b51f, 0x9fbfe4a5, 0xe8b8d433,
	0x7807c9a2, 0x0f00f934, 0x9609a88e, 0xe10e9818, 0x7f6a0dbb, 0x086d3d2d, 0x91646c97, 0xe6635c01,
	0x6b6b51f4, 0x1c6c6162, 0x856530d8, 0xf262004e, 0x6c0695ed, 0x1b01a57b, 0x8208f4c1, 0xf50fc457,
	0x65b0d9c6, 0x12b7e950, 0x8bbeb8ea, 0xfcb9887c, 0x62dd1ddf, 0x15da2d49, 0x8cd37cf3, 0xfbd44c65,
	0x4db26158, 0x3ab551ce, 0xa3bc0074, 0xd4bb30e2, 0x4adfa541, 0x3dd895d7, 0xa4d1c46d, 0xd3d6f4fb,
	0x4369e96a, 0x346ed9fc, 0xad678846, 0xda60b8d0, 0x44042d73, 0x33031de5, 0xaa0a4c5f, 0xdd0d7cc9,
	0x5005713c, 0x270241aa, 0xbe0b1010, 0xc90c2086, 0x5768b525, 0x206f85b3, 0xb966d409, 0xce61e49f,
	0x5edef90e, 0x29d9c998, 0xb0d09822, 0xc7d7a8b4, 0x59b33d17, 0x2eb40d81, 0xb7bd5c3b, 0xc0ba6cad,
	0xedb88320, 0x9abfb3b6, 0x03b6e20c, 0x74b1d29a, 0xead54739, 0x9dd277af, 0x04db2615, 0x73dc1683,
	0xe3630b12, 0x94643b84, 0x0d6d6a3e, 0x7a6a5aa8, 0xe40ecf0b, 0x9309ff9d, 0x0a00ae27, 0x7d079eb1,
	0xf00f9344, 0x8708a3d2, 0x1e01f268, 0x6906c2fe, 0xf762575d, 0x806567cb, 0x196c3671, 0x6e6b06e7,
	0xfed41b76, 0x89d32be0, 0x10da7a5a, 0x67dd4acc, 0xf9b9df6f, 0x8ebeeff9, 0x17b7be43, 0x60b08ed5,
	0xd6d6a3e8, 0xa1d1937e, 0x38d8c2c4, 0x4fdff252, 0xd1bb67f1, 0xa6bc5767, 0x3fb506dd, 0x48b2364b,
	0xd80d2bda, 0xaf0a1b4c, 0x36034af6, 0x41047a60, 0xdf60efc3, 0xa867df55, 0x316e8eef, 0x4669be79,
	0xcb61b38c, 0xbc66831a, 0x256fd2a0, 0x5268e236, 0xcc0c7795, 0xbb0b4703, 0x220216b9, 0x5505262f,
	0xc5ba3bbe, 0xb2bd0b28, 0x2bb45a92, 0x5cb36a04, 0xc2d7ffa7, 0xb5d0cf31, 0x2cd99e8b, 0x5bdeae1d,
	0x9b64c2b0, 0xec63f226, 0x756aa39c, 0x026d930a, 0x9c0906a9, 0xeb0e363f, 0x72076785, 0x05005713,
	0x95bf4a82, 0xe2b87a14, 0x7bb12bae, 0x0cb61b38, 0x92d28e9b, 0xe5d5be0d, 0x7cdcefb7, 0x0bdbdf21,
	0x86d3d2d4, 0xf1d4e242, 0x68ddb3f8, 0x1fda836e, 0x81be16cd, 0xf6b9265b, 0x6fb077e1, 0x18b74777,
	0x88085ae6, 0xff0f6a70, 0x66063bca, 0x11010b5c, 0x8f659eff, 0xf862ae69, 0x616bffd3, 0x166ccf45,
	0xa00ae278, 0xd70dd2ee, 0x4e048354, 0x3903b3c2, 0xa7672661, 0xd06016f7, 0x4969474d, 0x3e6e77db,
	0xaed16a4a, 0xd9d65adc, 0x40df0b66, 0x37d83bf0, 0xa9bcae53, 0xdebb9ec5, 0x47b2cf7f, 0x30b5ffe9,
	0xbdbdf21c, 0xcabac28a, 0x53b39330, 0x24b4a3a6, 0xbad03605, 0xcdd70693, 0x54de5729, 0x23d967bf,
	0xb3667a2e, 0xc4614ab8, 0x5d681b02, 0x2a6f2b94, 0xb40bbe37, 0xc30c8ea1, 0x5a05df1b, 0x2d02ef8d,
};

unsigned int mi_crc32(unsigned char *data, unsigned int len)
{
	int i;
	unsigned int crc = 0xffffffff;

	for (i = 0; i < len; i++)
		crc = crctab[(crc ^ data[i]) & 0xff] ^ (crc >> 8);

	return ~crc;
}

static void _setHeader(OMX_PTR header, OMX_U32 size)
{
	OMX_VERSIONTYPE *ver = (OMX_VERSIONTYPE *)((OMX_U8 *)header + sizeof(OMX_U32));

	*(OMX_U32 *)header = size;
	ver->s.nVersionMajor = 1;
	ver->s.nVersionMinor = 1;
	ver->s.nRevision = 0;
	ver->s.nStep = 0;
}

MI_RET MI_ISP_Init(void)
{
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_Init.\n");
	g_pISPCtxt = &g_ISPCtxt;
	g_pISPCtxt->hISPHandle = _MI_Private_GetViComponent();
	if (g_pISPCtxt->hISPHandle == NULL) {
		LOG_ERROR(DBG_MODULE_ISP, "MI_ISP_Init Cannot get hISPHandle.\n");
		return MI_RET_NOT_READY;
	}

	return MI_RET_SUCCESS;
}

static MI_RET _MI_ISP_StatusCheck(U32 nChannel)
{
	OMX_STATETYPE nISPState = OMX_StateInvalid;

	if (nChannel >= 0xffff) {
		LOG_ERROR(DBG_MODULE_ISP, "_MI_ISP_StatusCheck nChannel not available.\n");
		return MI_RET_FAIL;
	}
	if (g_pISPCtxt == NULL || g_pISPCtxt->hISPHandle == NULL) {
		LOG_ERROR(DBG_MODULE_ISP, "_MI_ISP_StatusCheck hISPHandle invalid. \n");
		return MI_RET_NOT_READY;
	}
	OMX_GetState(g_pISPCtxt->hISPHandle, &nISPState);
	if (nISPState == OMX_StateInvalid || nISPState == OMX_StateWaitForResources) {
		LOG_ERROR(DBG_MODULE_ISP, "_MI_ISP_StatusCheck nISPState invalid. \n");
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetRotate(U32 nChannel, S32 nRotation)
{
	MS_CAM_ROTATIONTYPE RotateType = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_SetRotate.\n");
	memcpy(&RotateType, &nRotation, sizeof(RotateType));

	return ISP_Wraper_MS_CAM_SetRotate(&RotateType);
}

MI_RET MI_ISP_GetRotate(U32 nChannel, S32 *pRotation)
{
	MS_CAM_ROTATIONTYPE RotateType = {0};
	MI_RET nRet;

	CHECK_POINTER(pRotation, 219);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_GetRotate.\n");
	nRet = ISP_Wraper_MS_CAM_GetRotate(&RotateType);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s error: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	*pRotation = RotateType.nRotation;

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetMirror(U32 nChannel, MirrorType_e Mirror)
{
	MS_CAM_MIRRORTYPE MirrorType = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_SetMirror.\n");
	memcpy(&MirrorType, &Mirror, sizeof(MirrorType));

	return ISP_Wraper_MS_CAM_SetMirror(&MirrorType);
}

MI_RET MI_ISP_GetMirror(U32 nChannel, MirrorType_e *pMirror)
{
	MS_CAM_MIRRORTYPE MirrorType = {0};
	MI_RET nRet;

	CHECK_POINTER(pMirror, 266);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_GetMirror.\n");
	nRet = ISP_Wraper_MS_CAM_GetMirror(&MirrorType);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s error: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	*pMirror = MirrorType.eMirror;

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetWhiteBalance(U32 nChannel, WhiteBalControlType_e WBCType)
{
	MS_CAM_WHITEBALCONTROLTYPE tWBCType = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_SetWhiteBalance eWBCType:%d.\n", WBCType);
	memcpy(&tWBCType, &WBCType, sizeof(tWBCType));

	return ISP_Wraper_MS_CAM_SetWhiteBalance(&tWBCType);
}

MI_RET MI_ISP_GetWhiteBalance(U32 nChannel, WhiteBalControlType_e *pWBCType)
{
	MS_CAM_WHITEBALCONTROLTYPE WBType;
	MI_RET nRet;

	CHECK_POINTER(pWBCType, 311);
	CHECK_STATUS(nChannel);
	nRet = ISP_Wraper_MS_CAM_GetWhiteBalance(&WBType);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s error: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	*pWBCType = WBType.eWhiteBalControl;

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetWhiteBalanceAttr(U32 nChannel, WBAttr_t WBAttr)
{
	MS_CAM_ISP_WB_ATTR_S tWBAttr = {0};

	CHECK_STATUS(nChannel);
	memcpy(&tWBAttr, &WBAttr, sizeof(tWBAttr));

	return ISP_Wraper_MS_CAM_ISP_SetWBAttr(&tWBAttr);
}

MI_RET MI_ISP_GetWhiteBalanceAttr(U32 nChannel, WBAttr_t *pWBAttr)
{
	MS_CAM_ISP_WB_ATTR_S tWBAttr = {0};
	MI_RET nRet;

	CHECK_POINTER(pWBAttr, 356);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_GetWhiteBalanceAttr .\n");
	nRet = ISP_Wraper_MS_CAM_ISP_GetWBAttr(&tWBAttr);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s error: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pWBAttr, &tWBAttr, sizeof(tWBAttr));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetWhiteBalanceAttrEX(U32 nChannel, WBAttrEX_t WBAttr_ex)
{
	MS_CAM_ISP_AWB_ATTR_EX_S tWBAttr_ex = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_SetWhiteBalanceAttrEX.\n");
	tWBAttr_ex.uAreaScale = WBAttr_ex.uAreaScale;
	tWBAttr_ex.bExtraLightEn = WBAttr_ex.bExtraLightEn;
	memcpy(tWBAttr_ex.sLightInfo, WBAttr_ex.sLightInfo, sizeof(WBAttr_ex.sLightInfo));

	return ISP_Wraper_MS_CAM_ISP_SetWBAttrEx(&tWBAttr_ex);
}

MI_RET MI_ISP_GetWhiteBalanceAttrEX(U32 nChannel, WBAttrEX_t *pWBAttr_ex)
{
	MS_CAM_ISP_AWB_ATTR_EX_S tWBAttr_ex = {0};
	MI_RET nRet;

	CHECK_POINTER(pWBAttr_ex, 406);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_GetWhiteBalanceAttrEX .\n");
	nRet = ISP_Wraper_MS_CAM_ISP_GetWBAttrEx(&tWBAttr_ex);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s error: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	pWBAttr_ex->uAreaScale = tWBAttr_ex.uAreaScale;
	pWBAttr_ex->bExtraLightEn = tWBAttr_ex.bExtraLightEn;
	memcpy(pWBAttr_ex->sLightInfo, tWBAttr_ex.sLightInfo, sizeof(tWBAttr_ex.sLightInfo));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetAwbSampling(U32 nChannel, U32 SizeX, U32 SizeY)
{
	MI_RET nRet;

	CHECK_STATUS(nChannel);
	nRet = ISP_Wraper_MS_CAM_SetAwbSampling(SizeX, SizeY);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetExposure(U32 nChannel, ExposureControlType_e ExpControlType)
{
	MS_CAM_EXPOSURECONTROLTYPE tExposure = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_SetExposure.\n");
	memcpy(&tExposure, &ExpControlType, sizeof(tExposure));

	return ISP_Wraper_MS_CAM_SetExposure(&tExposure);
}

MI_RET MI_ISP_GetExposure(U32 nChannel, ExposureControlType_e *pExpControlType)
{
	MS_CAM_EXPOSURECONTROLTYPE tExposure = {0};
	MI_RET nRet;

	CHECK_POINTER(pExpControlType, 479);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_GetExposure.\n");
	nRet = ISP_Wraper_MS_CAM_GetExposure(&tExposure);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	*pExpControlType = tExposure.eExposureControl;

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetExposureAttr(U32 nChannel, ExpoAttr_t ExpAttr)
{
	MS_CAM_ISP_EXPOSURE_ATTR_S tExposureAttr = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_SetExposureAttr.\n");
	memcpy(&tExposureAttr, &ExpAttr, sizeof(tExposureAttr));

	return ISP_Wraper_MS_CAM_ISP_SetExposureAttr(&tExposureAttr);
}

MI_RET MI_ISP_GetExposureAttr(U32 nChannel, ExpoAttr_t *pExpAttr)
{
	MS_CAM_ISP_EXPOSURE_ATTR_S tExposureAttr = {0};
	MI_RET nRet;

	CHECK_POINTER(pExpAttr, 526);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_GetExposureAttr.\n");
	nRet = ISP_Wraper_MS_CAM_ISP_GetExposureAttr(&tExposureAttr);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pExpAttr, &tExposureAttr, sizeof(tExposureAttr));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetExposureStgyProp(U32 nChannel, U32 Strength, U32 Sensitivity)
{
	MI_RET nRet;

	CHECK_STATUS(nChannel);
	nRet = ISP_Wraper_MS_CAM_ISP_SetExposureStgyProp(Strength, Sensitivity);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_GetExposureStgyProp(U32 nChannel, U32 *pStrength, U32 *pSensitivity)
{
	MI_RET nRet;

	CHECK_POINTER(pStrength, 575);
	CHECK_POINTER(pSensitivity, 575);
	CHECK_STATUS(nChannel);
	nRet = ISP_Wraper_MS_CAM_ISP_GetExposureStgyProp(pStrength, pSensitivity);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetRGBIRExposureAttr(U32 nChannel, RGBIRExpoAttr_t RGBIRExpAttr)
{
	MS_CAM_ISP_RGBIR_EXPOSURE_ATTR_S tRGBIRExposureAttr = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_SetRGBIRExposureAttr.\n");
	memcpy(&tRGBIRExposureAttr, &RGBIRExpAttr, sizeof(tRGBIRExposureAttr));

	return ISP_Wraper_MS_CAM_ISP_SetRGBIRExposureAttr(&tRGBIRExposureAttr);
}

MI_RET MI_ISP_GetRGBIRExposureAttr(U32 nChannel, RGBIRExpoAttr_t *pRGBIRExpAttr)
{
	MS_CAM_ISP_RGBIR_EXPOSURE_ATTR_S tRGBIRExposureAttr = {0};
	MI_RET nRet;

	CHECK_POINTER(pRGBIRExpAttr, 621);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_GetExposureAttr.\n");
	nRet = ISP_Wraper_MS_CAM_ISP_GetRGBIRExposureAttr(&tRGBIRExposureAttr);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pRGBIRExpAttr, &tRGBIRExposureAttr, sizeof(tRGBIRExposureAttr));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetAEWindowBlockNumber(U32 nChannel, AeWinBlockNum_e eBlkNum)
{
	MI_RET nRet;
	MS_CAM_AE_WIN_BLOCK_NUM eBlockNum;

	CHECK_STATUS(nChannel);
	eBlockNum = (MS_CAM_AE_WIN_BLOCK_NUM)eBlkNum;
	nRet = ISP_Wraper_MS_CAM_SetAEWindowBlockNumber(eBlockNum);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetHistogramWindow(U32 nChannel, HistWin_t *HistWin, int WinIdx)
{
	MI_RET nRet;
	MS_CAM_HIST_WIN tHistWin;

	CHECK_POINTER(HistWin, 673);
	tHistWin.u2Stawin_x_offset = HistWin->u2Stawin_x_offset;
	tHistWin.u2Stawin_x_size = HistWin->u2Stawin_x_size;
	tHistWin.u2Stawin_y_offset = HistWin->u2Stawin_y_offset;
	tHistWin.u2Stawin_y_size = HistWin->u2Stawin_y_size;
	CHECK_STATUS(nChannel);
	nRet = ISP_Wraper_MS_CAM_SetHistogramWindow(&tHistWin, WinIdx);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetFlicker(U32 nChannel, Flicker_t Flicker)
{
	MI_RET nRet;
	MS_CAM_ISP_EXPOSURE_ATTR_S tExposureAttr = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_SetFlicker.\n");
	nRet = ISP_Wraper_MS_CAM_ISP_GetExposureAttr(&tExposureAttr);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	tExposureAttr.eMode = MS_ISP_AUTO_MODE;
	tExposureAttr.sAuto.eFlicker = Flicker.eFlickertype;

	return ISP_Wraper_MS_CAM_ISP_SetExposureAttr(&tExposureAttr);
}

MI_RET MI_ISP_GetFlicker(U32 nChannel, Flicker_t *pFlicker)
{
	MS_CAM_ISP_EXPOSURE_ATTR_S tExposureAttr = {0};
	MI_RET nRet;

	CHECK_POINTER(pFlicker, 734);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_GetFlicker.\n");
	nRet = ISP_Wraper_MS_CAM_ISP_GetExposureAttr(&tExposureAttr);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	pFlicker->eFlickertype = tExposureAttr.sAuto.eFlicker;

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_AeLibSwitch(U32 nChannel, BOOL enableCus)
{
	MI_RET nRet;

	if (_MI_ISP_StatusCheck(nChannel) != MI_RET_SUCCESS)
		return MI_RET_FAIL;
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_AeLibSwitch.\n");
	nRet = ISP_Wrapper_MS_ISP_AeLibSwitch(enableCus);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetLSC(U32 nChannel, LscAttr_t LscAttr)
{
	MS_CAM_LSC_TYPE stLsc = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_SetLSC.\n");
	memcpy(&stLsc, &LscAttr, sizeof(stLsc));

	return ISP_Wraper_MS_CAM_SetLSC(&stLsc);
}

MI_RET MI_ISP_GetLSC(U32 nChannel, LscAttr_t *pLscAttr)
{
	MS_CAM_LSC_TYPE stLsc = {0};
	MI_RET nRet;

	CHECK_POINTER(pLscAttr, 804);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_GetLSC.\n");
	nRet = ISP_Wraper_MS_CAM_GetLSC(&stLsc);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pLscAttr, &stLsc, sizeof(stLsc));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetCameraTuningCommand(U32 nChannel, CameraTuningCmdType_t *pCameraTuningCmd)
{
	OMX_ERRORTYPE eError;
	CameraTuningCmd_t tOMXCmd = {0};

	CHECK_POINTER(pCameraTuningCmd, 832);
	if (_MI_ISP_StatusCheck(nChannel) != MI_RET_SUCCESS)
		return MI_RET_FAIL;
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_SetCameraTuningCommand.\n");

	_setHeader(&tOMXCmd, sizeof(tOMXCmd));
	tOMXCmd.nCommand = pCameraTuningCmd->nCommand;
	tOMXCmd.pvCmdBuffer = pCameraTuningCmd->pCmdBuffer;
	tOMXCmd.pu32Length = pCameraTuningCmd->pCmdLength;
	tOMXCmd.nCmdError = 0;
	eError = OMX_SetConfig(g_pISPCtxt->hISPHandle, OMX_IndexConfigCameraTuningCommand, &tOMXCmd);
	if (eError != OMX_ErrorNone) {
		LOG_ERROR(DBG_MODULE_ISP, "MI_ISP_SetCameraTuningCommand error:%d \n", eError);
		return MI_RET_FAIL;
	}
	pCameraTuningCmd->nCmdError = tOMXCmd.nCmdError;

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_GetCameraTuningCommand(U32 nChannel, CameraTuningCmdType_t *pCameraTuningCmd)
{
	OMX_ERRORTYPE eError;
	CameraTuningCmd_t tOMXCmd = {0};

	CHECK_POINTER(pCameraTuningCmd, 863);
	if (_MI_ISP_StatusCheck(nChannel) != MI_RET_SUCCESS)
		return MI_RET_FAIL;
	LOG_DEBUG(DBG_MODULE_ISP, " MI_ISP_GetCameraTuningCommand.\n");

	_setHeader(&tOMXCmd, sizeof(tOMXCmd));
	tOMXCmd.nCommand = pCameraTuningCmd->nCommand;
	tOMXCmd.pvCmdBuffer = pCameraTuningCmd->pCmdBuffer;
	tOMXCmd.pu32Length = pCameraTuningCmd->pCmdLength;
	eError = OMX_GetConfig(g_pISPCtxt->hISPHandle, OMX_IndexConfigCameraTuningCommand, &tOMXCmd);
	if (eError != OMX_ErrorNone) {
		LOG_ERROR(DBG_MODULE_ISP, " MI_ISP_GetCameraTuningCommand error:%d \n", eError);
		return MI_RET_FAIL;
	}
	pCameraTuningCmd->nCmdError = tOMXCmd.nCmdError;

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_QueryWBInfo(U32 nChannel, AwbInfo_t *pWBInfo)
{
	MS_CAM_ISP_AWB_INFO_S ISP_WB_Info_s = {0};
	MI_RET nRet;

	CHECK_POINTER(pWBInfo, 894);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_QueryWBInfo.\n");
	nRet = ISP_Wraper_MS_CAM_ISP_QueryWBInfo(&ISP_WB_Info_s);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pWBInfo, &ISP_WB_Info_s, sizeof(ISP_WB_Info_s));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_QueryExposureInfo(U32 nChannel, ExpoInfo_t *pExpInfo)
{
	MS_ISP_EXP_INFO_S ISP_Exp_Info_s = {0};
	MI_RET nRet;

	CHECK_POINTER(pExpInfo, 922);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_QueryExposureInfo.\n");
	nRet = ISP_Wraper_MS_CAM_ISP_QueryExposureInfo(&ISP_Exp_Info_s);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pExpInfo, &ISP_Exp_Info_s, sizeof(ISP_Exp_Info_s));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_Sensor_Reset(U32 nChannel)
{
	MI_RET nRet;

	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_Sensor_Reset.\n");
	ISP_Wraper_init();
	nRet = ISP_Wrapper_MS_CAM_Sensor_Reset();
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_GetSensorID(U32 nChannel, SensorId_t *pSensorID)
{
	MI_RET nRet;
	MS_CAM_SENSOR_IDTYPE stSensorID = {0};

	CHECK_POINTER(pSensorID, 967);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_GetSensorID.\n");
	ISP_Wraper_init();
	nRet = ISP_Wraper_MS_CAM_GetSensorID(&stSensorID);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	pSensorID->nSensor_id = stSensorID.sensor_id;
	memcpy(pSensorID->strSensor_id, stSensorID.strSensor_id, sizeof(pSensorID->strSensor_id));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_QuerySensorInfo(U32 nChannel, SensorInfo_t *pSensorinfo)
{
	MS_CAM_SENSORINFO SensorInfo = {0};
	MI_RET nRet;

	CHECK_POINTER(pSensorinfo, 990);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s\n", __func__);
	nRet = ISP_Wrapper_MS_CAM_ISP_QuerySensorInfo(&SensorInfo);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pSensorinfo, &SensorInfo, sizeof(SensorInfo));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_GetAEHWStats(U32 nChannel, AEHWStats_t *pAEHWstats)
{
	CHECK_POINTER(pAEHWstats, 1015);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_GetAEHWStats.\n");

	return ISP_Wraper_MS_CAM_ISP_GetAEHWStats(pAEHWstats, sizeof(AEHWStats_t));
}

MI_RET MI_ISP_GetAWBHWStats(U32 nChannel, AWBHWStats_t *pAWBHWStats)
{
	CHECK_POINTER(pAWBHWStats, 1031);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_GetAWBHWStats.\n");

	return ISP_Wraper_MS_CAM_ISP_GetAWBHWStats(pAWBHWStats, sizeof(AWBHWStats_t));
}

MI_RET MI_ISP_AWBRegInterface(U32 nChannel, ISPAWBInterface_t *pAwb)
{
	ISP_AWB_INTERFACE stAWBinterface = {0};

	CHECK_POINTER(pAwb, 1049);
	memcpy(&stAWBinterface, pAwb, sizeof(stAWBinterface));

	return ISP_Wraper_MS_ISP_AwbLibRegInterface(&stAWBinterface);
}

MI_RET MI_ISP_AERegInterface(U32 nChannel, ISPAEInterface_t *pAe)
{
	ISP_AE_INTERFACE stAEinterface = {0};

	CHECK_POINTER(pAe, 1065);
	memcpy(&stAEinterface, pAe, sizeof(stAEinterface));

	return ISP_Wraper_MS_CAM_ISP_AeLibRegInterface(&stAEinterface);
}

MI_RET MI_ISP_AFRegInterface(U32 nChannel, ISPAFInterface_t *pAf)
{
	ISP_AF_INTERFACE stAFinterface = {0};

	CHECK_POINTER(pAf, 1081);
	memcpy(&stAFinterface, pAf, sizeof(stAFinterface));

	return ISP_Wraper_MS_ISP_AfLibRegInterface(&stAFinterface);
}

MI_RET MI_ISP_SetIQMode(U32 nChannel, IQMode_e ParaModInd)
{
	MI_RET nRet;
	MS_CAM_IQ_PARA_MODE stIQmode;

	CHECK_STATUS(nChannel);
	stIQmode = (MS_CAM_IQ_PARA_MODE)ParaModInd;
	nRet = ISP_Wraper_MS_CAM_SetIQMode(stIQmode);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_GetIQMode(U32 nChannel, IQMode_e *pParaModInd)
{
	MS_CAM_IQ_PARA_MODE stIQmode = {0};
	MI_RET nRet;

	CHECK_POINTER(pParaModInd, 1124);
	CHECK_STATUS(nChannel);
	nRet = ISP_Wraper_MS_CAM_GetIQMode(&stIQmode);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	*pParaModInd = stIQmode;

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_GetIQInd(U32 nChannel, U8 *pIQInd)
{
	MI_RET nRet;

	CHECK_POINTER(pIQInd, 1149);
	CHECK_STATUS(nChannel);
	nRet = ISP_Wrapper_MS_CAM_GetIQind(pIQInd);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetAFWindow(U32 nChannel, AFWin_t Window)
{
	MS_CAM_AF_WIN AFWin;
	int win_id;

	memset(&AFWin, 0, sizeof(AFWin));
	CHECK_STATUS(nChannel);
	win_id = Window.win_id;
	memcpy(&AFWin, &Window.win, sizeof(AFWin));

	return ISP_Wraper_MS_CAM_SetAFWindow(AFWin, win_id);
}

MI_RET MI_ISP_GetAFWindow(U32 nChannel, AFWin_t *pWindow)
{
	MI_RET nRet;
	MS_CAM_AF_WIN AFWin = {0};
	int win_id;

	CHECK_POINTER(pWindow, 1195);
	CHECK_STATUS(nChannel);
	win_id = pWindow->win_id;
	nRet = ISP_Wraper_MS_CAM_GetAFWindow(&AFWin, win_id);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(&pWindow->win, &AFWin, sizeof(AFWin));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_QueryAFInfo(U32 nChannel, AFInfo_t *pAFInfo)
{
	MS_CAM_AF_INFO AFInfo = {0};
	MI_RET nRet;

	CHECK_POINTER(pAFInfo, 1223);
	CHECK_STATUS(nChannel);
	nRet = ISP_Wraper_MS_CAM_QueryAFInfo(&AFInfo);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pAFInfo, &AFInfo, sizeof(AFInfo));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_WriteI2C(U32 SlaveAddr, U32 AddrWidth, U32 DataWidth, U32 I2CSpeed, U32 Addr, U32 Data)
{
	MI_RET nRet;

	nRet = ISP_Wrapper_MS_CAM_WriteI2C(SlaveAddr, AddrWidth, DataWidth, I2CSpeed, Addr, Data);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_ReadI2C(U32 SlaveAddr, U32 AddrWidth, U32 DataWidth, U32 I2CSpeed, U32 Addr, U32 *Data)
{
	MI_RET nRet;

	CHECK_POINTER(Data, 1262);
	nRet = ISP_Wrapper_MS_CAM_ReadI2C(SlaveAddr, AddrWidth, DataWidth, I2CSpeed, Addr, Data);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

S32 MI_ISP_GetOBCCALIB(U32 nChannel, OBC4Ch_t *sOBC)
{
	MS_CAM_OBC4Ch_TYPE stOBC = {0};
	MI_RET nRet;

	CHECK_POINTER(sOBC, 1279);
	CHECK_STATUS(nChannel);
	nRet = ISP_Wraper_MS_GetOBCCALIB(&stOBC);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(sOBC, &stOBC, sizeof(stOBC));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetWBCT(U32 nChannel, AWBCTCaliAttr_t CT)
{
	MS_CAM_AWB_CT_CALI_ATTR CtAttr = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&CtAttr, &CT, sizeof(CtAttr));

	return ISP_Wraper_MS_CAM_ISP_SetWBCTCaliAttr(&CtAttr);
}

MI_RET MI_ISP_GetWBCT(U32 nChannel, AWBCTCaliAttr_t *pCT)
{
	MS_CAM_AWB_CT_CALI_ATTR CtAttr = {0};
	MI_RET nRet;

	CHECK_POINTER(pCT, 1325);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wraper_MS_CAM_ISP_GetWBCTCaliAttr(&CtAttr);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pCT, &CtAttr, sizeof(CtAttr));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_GetAWBCTStats(U32 nChannel, AWBCTStats_t *pAWBCTStats)
{
	MS_CAM_AWB_CT_STATISTICS CtStats = {0};
	MI_RET nRet;

	CHECK_POINTER(pAWBCTStats, 1354);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wraper_MS_CAM_ISP_GetAWBCTStats(&CtStats);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pAWBCTStats, &CtStats, sizeof(CtStats));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetContrast(U32 nChannel, ContrastAttr_t Contrast)
{
	MS_CAM20_CONTRASTTYPE ContrastType = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&ContrastType, &Contrast, sizeof(ContrastType));

	return ISP_Wrapper_MS_CAM20_SetContrast(&ContrastType);
}

MI_RET MI_ISP_GetContrast(U32 nChannel, ContrastAttr_t *pContrast)
{
	MS_CAM20_CONTRASTTYPE ContrastType = {0};
	MI_RET nRet;

	CHECK_POINTER(pContrast, 1402);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetContrast(&ContrastType);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pContrast, &ContrastType, sizeof(ContrastType));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetBrightness(U32 nChannel, BrightnessAttr_t Brightness)
{
	MS_CAM20_BRIGHTNESSTYPE BrightnessType = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&BrightnessType, &Brightness, sizeof(BrightnessType));

	return ISP_Wrapper_MS_CAM20_SetBrightness(&BrightnessType);
}

MI_RET MI_ISP_GetBrightness(U32 nChannel, BrightnessAttr_t *pBrightness)
{
	MS_CAM20_BRIGHTNESSTYPE BrightnessType = {0};
	MI_RET nRet;

	CHECK_POINTER(pBrightness, 1447);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetBrightness(&BrightnessType);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pBrightness, &BrightnessType, sizeof(BrightnessType));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetGamma(U32 nChannel, GammaAttr_t Gamma)
{
	MS_CAM20_GAMMA_LUT_TYPE GamaLutType = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&GamaLutType, &Gamma, sizeof(GamaLutType));

	return ISP_Wrapper_MS_CAM20_SetGammaLUT(&GamaLutType);
}

MI_RET MI_ISP_GetGamma(U32 nChannel, GammaAttr_t *pGamma)
{
	MS_CAM20_GAMMA_LUT_TYPE GamaLutType = {0};
	MI_RET nRet;

	CHECK_POINTER(pGamma, 1492);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetGammaLUT(&GamaLutType);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pGamma, &GamaLutType, sizeof(GamaLutType));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetColorToGray(U32 nChannel, ColorToGrayAttr_t Colortogray)
{
	MS_CAM20_COLORTOGRAY stColorToGray = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stColorToGray, &Colortogray, sizeof(stColorToGray));

	return ISP_Wrapper_MS_CAM20_SetColorToGray(&stColorToGray);
}

MI_RET MI_ISP_GetColorToGray(U32 nChannel, ColorToGrayAttr_t *pColortogray)
{
	MS_CAM20_COLORTOGRAY stColorToGray = {0};
	MI_RET nRet;

	CHECK_POINTER(pColortogray, 1537);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetColorToGray(&stColorToGray);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pColortogray, &stColorToGray, sizeof(stColorToGray));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetSaturation(U32 nChannel, SaturationAttr_t Saturation)
{
	MS_CAM20_SATURATIONTYPE SaturationType = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&SaturationType, &Saturation, sizeof(SaturationType));

	return ISP_Wrapper_MS_CAM20_SetSaturation(&SaturationType);
}

MI_RET MI_ISP_GetSaturation(U32 nChannel, SaturationAttr_t *pSaturation)
{
	MS_CAM20_SATURATIONTYPE SaturationType = {0};
	MI_RET nRet;

	CHECK_POINTER(pSaturation, 1582);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetSaturation(&SaturationType);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pSaturation, &SaturationType, sizeof(SaturationType));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetLightness(U32 nChannel, LightnessAttr_t Lightness)
{
	MS_CAM20_LIGHTNESSTYPE LightnessType = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&LightnessType, &Lightness, sizeof(LightnessType));

	return ISP_Wrapper_MS_CAM20_SetLightness(&LightnessType);
}

MI_RET MI_ISP_GetLightness(U32 nChannel, LightnessAttr_t *pLightness)
{
	MS_CAM20_LIGHTNESSTYPE LightnessType = {0};
	MI_RET nRet;

	CHECK_POINTER(pLightness, 1627);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetLightness(&LightnessType);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pLightness, &LightnessType, sizeof(LightnessType));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetSharpness(U32 nChannel, SharpnessAttr_t Sharpness)
{
	MS_CAM20_SHARPNESS_TYPE sSharpness = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&sSharpness, &Sharpness, sizeof(sSharpness));

	return ISP_Wrapper_MS_CAM20_SetSharpness(&sSharpness);
}

MI_RET MI_ISP_GetSharpness(U32 nChannel, SharpnessAttr_t *pSharpness)
{
	MS_CAM20_SHARPNESS_TYPE sSharpness = {0};
	MI_RET nRet;

	CHECK_POINTER(pSharpness, 1672);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetSharpness(&sSharpness);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pSharpness, &sSharpness, sizeof(sSharpness));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetSharpness_EX(U32 nChannel, SharpnessAttrEX_t Sharpness)
{
	MS_CAM20_SHARPNESS2_TYPE sSharpness = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&sSharpness, &Sharpness, sizeof(sSharpness));

	return ISP_Wrapper_MS_CAM20_SetSharpness2(&sSharpness);
}

MI_RET MI_ISP_GetSharpness_EX(U32 nChannel, SharpnessAttrEX_t *pSharpness)
{
	MS_CAM20_SHARPNESS2_TYPE sSharpness = {0};
	MI_RET nRet;

	CHECK_POINTER(pSharpness, 1718);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetSharpness2(&sSharpness);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pSharpness, &sSharpness, sizeof(sSharpness));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetDefog(U32 nChannel, DefogAttr_t Defog)
{
	MS_CAM20_DEFOGTYPE stDefog = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stDefog, &Defog, sizeof(stDefog));

	return ISP_Wrapper_MS_CAM20_SetDefog(&stDefog);
}

MI_RET MI_ISP_GetDefog(U32 nChannel, DefogAttr_t *pDefog)
{
	MS_CAM20_DEFOGTYPE stDefog = {0};
	MI_RET nRet;

	CHECK_POINTER(pDefog, 1764);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetDefog(&stDefog);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pDefog, &stDefog, sizeof(stDefog));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetDRC(U32 nChannel, DRCAttr_t DRC)
{
	MS_CAM20_DRCTYPE stDrc = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stDrc, &DRC, sizeof(stDrc));

	return ISP_Wrapper_MS_CAM20_SetDRC(&stDrc);
}

MI_RET MI_ISP_GetDRC(U32 nChannel, DRCAttr_t *pDRC)
{
	MS_CAM20_DRCTYPE stDrc = {0};
	MI_RET nRet;

	CHECK_POINTER(pDRC, 1809);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetDRC(&stDrc);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pDRC, &stDrc, sizeof(stDrc));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetCCM(U32 nChannel, RGBMatrixAttr_t RGBMatrix)
{
	MS_CAM20_RGBMARIX_TYPE stRGBMatrix = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stRGBMatrix, &RGBMatrix, sizeof(stRGBMatrix));

	return ISP_Wrapper_MS_CAM20_SetRGBmatrix(&stRGBMatrix);
}

MI_RET MI_ISP_GetCCM(U32 nChannel, RGBMatrixAttr_t *pRGBMatrix)
{
	MS_CAM20_RGBMARIX_TYPE stRGBMatrix = {0};
	MI_RET nRet;

	CHECK_POINTER(pRGBMatrix, 1854);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetRGBmatrix(&stRGBMatrix);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pRGBMatrix, &stRGBMatrix, sizeof(stRGBMatrix));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetCCM_EX(U32 nChannel, RGBMatrixAttrEX_t RGBMatrix)
{
	MS_CAM20_RGBMARIX2_TYPE stRGBMatrix = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stRGBMatrix, &RGBMatrix, sizeof(stRGBMatrix));

	return ISP_Wrapper_MS_CAM20_SetRGBmatrix2(&stRGBMatrix);
}

MI_RET MI_ISP_GetCCM_EX(U32 nChannel, RGBMatrixAttrEX_t *pRGBMatrix)
{
	MS_CAM20_RGBMARIX2_TYPE stRGBMatrix = {0};
	MI_RET nRet;

	CHECK_POINTER(pRGBMatrix, 1899);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetRGBmatrix2(&stRGBMatrix);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pRGBMatrix, &stRGBMatrix, sizeof(stRGBMatrix));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetAntiFalseColor(U32 nChannel, FalseColorAttr_t FalseColor)
{
	MS_CAM20_FALSECOLOR_TYPE stFalseColor = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stFalseColor, &FalseColor, sizeof(stFalseColor));

	return ISP_Wrapper_MS_CAM20_SetFalseColor(&stFalseColor);
}

MI_RET MI_ISP_GetAntiFalseColor(U32 nChannel, FalseColorAttr_t *pFalseColor)
{
	MS_CAM20_FALSECOLOR_TYPE stFalseColor = {0};
	MI_RET nRet;

	CHECK_POINTER(pFalseColor, 1944);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetFalseColor(&stFalseColor);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pFalseColor, &stFalseColor, sizeof(stFalseColor));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetAntiFalseColor_EX(U32 nChannel, FalseColorAttrEX_t FalseColor)
{
	MS_CAM20_FALSECOLOR2_TYPE stFalseColor = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stFalseColor, &FalseColor, sizeof(stFalseColor));

	return ISP_Wrapper_MS_CAM20_SetFalseColor2(&stFalseColor);
}

MI_RET MI_ISP_GetAntiFalseColor_EX(U32 nChannel, FalseColorAttrEX_t *pFalseColor)
{
	MS_CAM20_FALSECOLOR2_TYPE stFalseColor = {0};
	MI_RET nRet;

	CHECK_POINTER(pFalseColor, 1990);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetFalseColor2(&stFalseColor);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pFalseColor, &stFalseColor, sizeof(stFalseColor));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetNR3D(U32 nChannel, NR3DAttr_t NR3D)
{
	MS_CAM20_NR3D_TYPE sNR3D = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&sNR3D, &NR3D, sizeof(sNR3D));

	return ISP_Wrapper_MS_CAM20_SetNR3D(&sNR3D);
}

MI_RET MI_ISP_GetNR3D(U32 nChannel, NR3DAttr_t *pNR3D)
{
	MS_CAM20_NR3D_TYPE sNR3D = {0};
	MI_RET nRet;

	CHECK_POINTER(pNR3D, 2036);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetNR3D(&sNR3D);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pNR3D, &sNR3D, sizeof(sNR3D));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetNR2DBayer(U32 nChannel, NRBayerAttr_t NR2D)
{
	MS_CAM20_NRBayer_TYPE sNR2D = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&sNR2D, &NR2D, sizeof(sNR2D));

	return ISP_Wrapper_MS_CAM20_SetNRBayer(&sNR2D);
}

MI_RET MI_ISP_GetNR2DBayer(U32 nChannel, NRBayerAttr_t *pNR2D)
{
	MS_CAM20_NRBayer_TYPE sNR2D = {0};
	MI_RET nRet;

	CHECK_POINTER(pNR2D, 2081);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetNRBayer(&sNR2D);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pNR2D, &sNR2D, sizeof(sNR2D));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetNR3DBayer(U32 nChannel, BDNRAttr_t NR3D)
{
	MS_CAM20_BDNR_TYPE sNR3D = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&sNR3D, &NR3D, sizeof(sNR3D));

	return ISP_Wrapper_MS_CAM20_SetBDNR(&sNR3D);
}

MI_RET MI_ISP_GetNR3DBayer(U32 nChannel, BDNRAttr_t *pNR3D)
{
	MS_CAM20_BDNR_TYPE sNR3D = {0};
	MI_RET nRet;

	CHECK_POINTER(pNR3D, 0);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetBDNR(&sNR3D);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pNR3D, &sNR3D, sizeof(sNR3D));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetNRDeSpike(U32 nChannel, NRDeSpikeAttr_t NR2D)
{
	MS_CAM20_NRDeSpike_TYPE sNR2D = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&sNR2D, &NR2D, sizeof(sNR2D));

	return ISP_Wrapper_MS_CAM20_SetNRDeSpike(&sNR2D);
}

MI_RET MI_ISP_GetNRDeSpike(U32 nChannel, NRDeSpikeAttr_t *pNR2D)
{
	MS_CAM20_NRDeSpike_TYPE sNR2D = {0};
	MI_RET nRet;

	CHECK_POINTER(pNR2D, 2173);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetNRDeSpike(&sNR2D);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pNR2D, &sNR2D, sizeof(sNR2D));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetNRLuma(U32 nChannel, NRLumaAttr_t NR2D)
{
	MS_CAM20_NRLuma_TYPE sNR2D = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&sNR2D, &NR2D, sizeof(sNR2D));

	return ISP_Wrapper_MS_CAM20_SetNRLuma(&sNR2D);
}

MI_RET MI_ISP_GetNRLuma(U32 nChannel, NRLumaAttr_t *pNR2D)
{
	MS_CAM20_NRLuma_TYPE sNR2D = {0};
	MI_RET nRet;

	CHECK_POINTER(pNR2D, 2218);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetNRLuma(&sNR2D);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pNR2D, &sNR2D, sizeof(sNR2D));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetCrosstalk(U32 nChannel, CrosstalkAttr_t Crosstalk)
{
	MS_CAM20_CROSSTALK_TYPE stCrossTalk = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stCrossTalk, &Crosstalk, sizeof(stCrossTalk));

	return ISP_Wrapper_MS_CAM20_SetCrossTalk(&stCrossTalk);
}

MI_RET MI_ISP_GetCrosstalk(U32 nChannel, CrosstalkAttr_t *pCrosstalk)
{
	MS_CAM20_CROSSTALK_TYPE stCrossTalk = {0};
	MI_RET nRet;

	CHECK_POINTER(pCrosstalk, 2263);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetCrossTalk(&stCrossTalk);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pCrosstalk, &stCrossTalk, sizeof(stCrossTalk));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetBlackLevel(U32 nChannel, OBCAttr_t BlackLevel)
{
	MS_CAM20_OBC_TYPE stOBC = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stOBC, &BlackLevel, sizeof(stOBC));

	return ISP_Wrapper_MS_CAM20_SetOBC(&stOBC);
}

MI_RET MI_ISP_GetBlackLevel(U32 nChannel, OBCAttr_t *pBlackLevel)
{
	MS_CAM20_OBC_TYPE stOBC = {0};
	MI_RET nRet;

	CHECK_POINTER(pBlackLevel, 2308);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetOBC(&stOBC);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pBlackLevel, &stOBC, sizeof(stOBC));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetACM(U32 nChannel, ACMAttr_t ACM)
{
	MS_CAM20_CSA_TYPE stCSA = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stCSA, &ACM, sizeof(stCSA));

	return ISP_Wrapper_MS_CAM20_SetCSA(&stCSA);
}

MI_RET MI_ISP_GetACM(U32 nChannel, ACMAttr_t *pACM)
{
	MS_CAM20_CSA_TYPE stCSA = {0};
	MI_RET nRet;

	CHECK_POINTER(pACM, 2353);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetCSA(&stCSA);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pACM, &stCSA, sizeof(stCSA));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetYUVGammaLut(U32 nChannel, YUVGammaLutAttr_t Gamma)
{
	MS_CAM20_YUVGAMMA_LUT_TYPE stGamma = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stGamma, &Gamma, sizeof(stGamma));

	return ISP_Wrapper_MS_CAM20_SetYUVGammaLut(&stGamma);
}

MI_RET MI_ISP_GetYUVGammaLut(U32 nChannel, YUVGammaLutAttr_t *pGamma)
{
	MS_CAM20_YUVGAMMA_LUT_TYPE stGamma = {0};
	MI_RET nRet;

	CHECK_POINTER(pGamma, 2400);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetYUVGammaLut(&stGamma);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pGamma, &stGamma, sizeof(stGamma));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetWDR(U32 nChannel, WdrAttr_t Wdr)
{
	MS_CAM20_WDR_TYPE stWDR = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stWDR, &Wdr, sizeof(stWDR));

	return ISP_Wrapper_MS_CAM20_SetWDR(&stWDR);
}

MI_RET MI_ISP_GetWDR(U32 nChannel, WdrAttr_t *pWdr)
{
	MS_CAM20_WDR_TYPE stWDR = {0};
	MI_RET nRet;

	CHECK_POINTER(pWdr, 2446);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetWDR(&stWDR);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pWdr, &stWDR, sizeof(stWDR));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetDP(U32 nChannel, DynamicDPAttr_t DefectPixel)
{
	MS_CAM20_DYNAMIC_DP_TYPE stDefectPixel = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stDefectPixel, &DefectPixel, sizeof(stDefectPixel));

	return ISP_Wrapper_MS_CAM20_SetDynamicDP(&stDefectPixel);
}

MI_RET MI_ISP_GetDP(U32 nChannel, DynamicDPAttr_t *pDefectPixel)
{
	MS_CAM20_DYNAMIC_DP_TYPE stDefectPixel = {0};
	MI_RET nRet;

	CHECK_POINTER(pDefectPixel, 2492);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetDynamicDP(&stDefectPixel);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pDefectPixel, &stDefectPixel, sizeof(stDefectPixel));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetHSV(U32 nChannel, HSVAttr_t HSV)
{
	MS_CAM20_HSV_TYPE stHSV = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stHSV, &HSV, sizeof(stHSV));

	return ISP_Wrapper_MS_CAM20_SetHSV(&stHSV);
}

MI_RET MI_ISP_GetHSV(U32 nChannel, HSVAttr_t *pHSV)
{
	MS_CAM20_HSV_TYPE stHSV = {0};
	MI_RET nRet;

	CHECK_POINTER(pHSV, 2538);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetHSV(&stHSV);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pHSV, &stHSV, sizeof(stHSV));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetHSV_EX(U32 nChannel, HSVAttrEX_t HSV)
{
	MS_CAM20_HSV2_TYPE stHSV = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stHSV, &HSV, sizeof(stHSV));

	return ISP_Wrapper_MS_CAM20_SetHSV2(&stHSV);
}

MI_RET MI_ISP_GetHSV_EX(U32 nChannel, HSVAttrEX_t *pHSV)
{
	MS_CAM20_HSV2_TYPE stHSV = {0};
	MI_RET nRet;

	CHECK_POINTER(pHSV, 2584);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetHSV2(&stHSV);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pHSV, &stHSV, sizeof(stHSV));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetRGBIR(U32 nChannel, RGBIRAttr_t RGBIR)
{
	MS_CAM20_RGBIR_TYPE stRGBIR = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stRGBIR, &RGBIR, sizeof(stRGBIR));

	return ISP_Wrapper_MS_CAM20_SetRGBIR(&stRGBIR);
}

MI_RET MI_ISP_GetRGBIR(U32 nChannel, RGBIRAttr_t *pRGBIR)
{
	MS_CAM20_RGBIR_TYPE stRGBIR = {0};
	MI_RET nRet;

	CHECK_POINTER(pRGBIR, 2630);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetRGBIR(&stRGBIR);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pRGBIR, &stRGBIR, sizeof(stRGBIR));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetFPN(U32 nChannel, FpnAttr_t FPN)
{
	MS_CAM20_FPN_TYPE stFPN = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stFPN, &FPN, sizeof(stFPN));

	return ISP_Wrapper_MS_CAM20_SetFPN(&stFPN);
}

MI_RET MI_ISP_GetFPN(U32 nChannel, FpnAttr_t *pFPN)
{
	MS_CAM20_FPN_TYPE stFPN = {0};
	MI_RET nRet;

	CHECK_POINTER(pFPN, 2677);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetFPN(&stFPN);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pFPN, &stFPN, sizeof(stFPN));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetAFFilter(U32 nChannel, AFFilterAttr_t AFFilter)
{
	MS_CAM_AF_FILTER_ATTR stAFFilter;

	memset(&stAFFilter, 0, sizeof(stAFFilter));
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stAFFilter, &AFFilter, sizeof(stAFFilter));

	return ISP_Wrapper_MS_CAM20_SetAFFilter(stAFFilter);
}

MI_RET MI_ISP_GetAFFilter(U32 nChannel, AFFilterAttr_t *pAFFilter)
{
	MS_CAM_AF_FILTER_ATTR stAFFilter = {0};
	MI_RET nRet;

	CHECK_POINTER(pAFFilter, 2724);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetAFFilter(&stAFFilter);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pAFFilter, &stAFFilter, sizeof(stAFFilter));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliBVAVDataSize(U32 nChannel, S32 *pDataSize)
{
	CHECK_POINTER(pDataSize, 2751);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	*pDataSize = ISP_Wrapper_MS_CALIv20_BVAV_CaliDataSize();
	if (*pDataSize == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", *pDataSize);
		return MI_RET_FAIL;
	}
	*pDataSize += sizeof(U32);

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliBVAV(U32 nChannel, AeCaliCtrl_t *pCtrl, void *pData)
{
	MI_RET nRet;
	unsigned char *pCaliData;
	U32 checksum;
	S32 size;

	CHECK_POINTER(pCtrl, 2781);
	CHECK_POINTER(pData, 2782);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	size = ISP_Wrapper_MS_CALIv20_BVAV_CaliDataSize();
	if (size == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", size);
		return MI_RET_FAIL;
	}
	pCaliData = (unsigned char *)pData + sizeof(checksum);
	nRet = ISP_Wrapper_MS_CALIv20_BVAV_Cali(pCtrl, pCaliData);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	checksum = mi_crc32(pCaliData, size);
	memcpy(pData, &checksum, sizeof(checksum));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliBVAVApply(U32 nChannel, void *pData)
{
	MI_RET nRet;
	unsigned char *pCaliData;
	U32 checksum;
	U32 pdata_checksum;
	S32 size;

	CHECK_POINTER(pData, 2821);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	size = ISP_Wrapper_MS_CALIv20_BVAV_CaliDataSize();
	if (size == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", size);
		return MI_RET_FAIL;
	}
	pCaliData = (unsigned char *)pData + sizeof(checksum);
	checksum = mi_crc32(pCaliData, size);
	memcpy(&pdata_checksum, pData, sizeof(pdata_checksum));
	if (checksum != pdata_checksum) {
		LOG_ERROR(DBG_MODULE_ISP, "checksum failed.\n");
		return MI_RET_FAIL;
	}
	nRet = ISP_Wrapper_MS_CALIv20_BVAV_CaliApply(pCaliData);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliAWBDataSize(U32 nChannel, S32 *pDataSize)
{
	CHECK_POINTER(pDataSize, 2865);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	*pDataSize = ISP_Wrapper_MS_CALIv20_AWB_CaliDataSize();
	if (*pDataSize == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", *pDataSize);
		return MI_RET_FAIL;
	}
	*pDataSize += sizeof(U32);

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliAWB(U32 nChannel, AwbCaliCtrl_t *pCtrl, void *pData)
{
	MI_RET nRet;
	unsigned char *pCaliData;
	U32 checksum;
	S32 size;

	CHECK_POINTER(pCtrl, 2895);
	CHECK_POINTER(pData, 2896);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	size = ISP_Wrapper_MS_CALIv20_AWB_CaliDataSize();
	if (size == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", size);
		return MI_RET_FAIL;
	}
	pCaliData = (unsigned char *)pData + sizeof(checksum);
	nRet = ISP_Wrapper_MS_CALIv20_AWB_Cali(pCtrl, pCaliData);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	checksum = mi_crc32(pCaliData, size);
	memcpy(pData, &checksum, sizeof(checksum));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliAWBApply(U32 nChannel, void *pData)
{
	MI_RET nRet;
	unsigned char *pCaliData;
	U32 checksum;
	U32 pdata_checksum;
	S32 size;

	CHECK_POINTER(pData, 2935);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	size = ISP_Wrapper_MS_CALIv20_AWB_CaliDataSize();
	if (size == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", size);
		return MI_RET_FAIL;
	}
	pCaliData = (unsigned char *)pData + sizeof(checksum);
	checksum = mi_crc32(pCaliData, size);
	memcpy(&pdata_checksum, pData, sizeof(pdata_checksum));
	if (checksum != pdata_checksum) {
		LOG_ERROR(DBG_MODULE_ISP, "checksum failed.\n");
		return MI_RET_FAIL;
	}
	nRet = ISP_Wrapper_MS_CALIv20_AWB_CaliApply(pCaliData);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliMinGainDataSize(U32 nChannel, S32 *pDataSize)
{
	CHECK_POINTER(pDataSize, 2979);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	*pDataSize = ISP_Wrapper_MS_CALIv20_MinGain_CaliDataSize();
	if (*pDataSize == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", *pDataSize);
		return MI_RET_FAIL;
	}
	*pDataSize += sizeof(U32);

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliMinGain(U32 nChannel, MinGainCaliCtrl_t *pCtrl, void *pData)
{
	MI_RET nRet;
	unsigned char *pCaliData;
	U32 checksum;
	S32 size;

	CHECK_POINTER(pCtrl, 3009);
	CHECK_POINTER(pData, 3010);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	size = ISP_Wrapper_MS_CALIv20_MinGain_CaliDataSize();
	if (size == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", size);
		return MI_RET_FAIL;
	}
	pCaliData = (unsigned char *)pData + sizeof(checksum);
	nRet = ISP_Wrapper_MS_CALIv20_MinGain_Cali(pCtrl, pCaliData);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	checksum = mi_crc32(pCaliData, size);
	memcpy(pData, &checksum, sizeof(checksum));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliMinGainApply(U32 nChannel, void *pData)
{
	MI_RET nRet;
	unsigned char *pCaliData;
	U32 checksum;
	U32 pdata_checksum;
	S32 size;

	CHECK_POINTER(pData, 3049);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	size = ISP_Wrapper_MS_CALIv20_MinGain_CaliDataSize();
	if (size == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", size);
		return MI_RET_FAIL;
	}
	pCaliData = (unsigned char *)pData + sizeof(checksum);
	checksum = mi_crc32(pCaliData, size);
	memcpy(&pdata_checksum, pData, sizeof(pdata_checksum));
	if (checksum != pdata_checksum) {
		LOG_ERROR(DBG_MODULE_ISP, "checksum failed.\n");
		return MI_RET_FAIL;
	}
	nRet = ISP_Wrapper_MS_CALIv20_MinGain_CaliApply(pCaliData);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliShutterLinearityDataSize(U32 nChannel, S32 *pDataSize)
{
	CHECK_POINTER(pDataSize, 3093);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	*pDataSize = ISP_Wrapper_MS_CALIv20_Shutter_Linearity_CaliDataSize();
	if (*pDataSize == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", *pDataSize);
		return MI_RET_FAIL;
	}
	*pDataSize += sizeof(U32);

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliShutterLinearity(U32 nChannel, ShutterLinearityCaliCtrl_t *pCtrl, void *pData)
{
	MI_RET nRet;
	unsigned char *pCaliData;
	U32 checksum;
	S32 size;

	CHECK_POINTER(pCtrl, 3124);
	CHECK_POINTER(pData, 3125);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	size = ISP_Wrapper_MS_CALIv20_Shutter_Linearity_CaliDataSize();
	if (size == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", size);
		return MI_RET_FAIL;
	}
	pCaliData = (unsigned char *)pData + sizeof(checksum);
	nRet = ISP_Wrapper_MS_CALIv20_Shutter_Linearity_Cali(pCtrl, pCaliData);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	checksum = mi_crc32(pCaliData, size);
	memcpy(pData, &checksum, sizeof(checksum));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliShutterLinearityApply(U32 nChannel, void *pData)
{
	MI_RET nRet;
	unsigned char *pCaliData;
	U32 checksum;
	U32 pdata_checksum;
	S32 size;

	CHECK_POINTER(pData, 3164);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	size = ISP_Wrapper_MS_CALIv20_Shutter_Linearity_CaliDataSize();
	if (size == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", size);
		return MI_RET_FAIL;
	}
	pCaliData = (unsigned char *)pData + sizeof(checksum);
	checksum = mi_crc32(pCaliData, size);
	memcpy(&pdata_checksum, pData, sizeof(pdata_checksum));
	if (checksum != pdata_checksum) {
		LOG_ERROR(DBG_MODULE_ISP, "checksum failed.\n");
		return MI_RET_FAIL;
	}
	nRet = ISP_Wrapper_MS_CALIv20_Shutter_Linearity_CaliApply(pCaliData);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliGainLinearityDataSize(U32 nChannel, S32 *pDataSize)
{
	CHECK_POINTER(pDataSize, 3209);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	*pDataSize = ISP_Wrapper_MS_CALIv20_Gain_Linearity_CaliDataSize();
	if (*pDataSize == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", *pDataSize);
		return MI_RET_FAIL;
	}
	*pDataSize += sizeof(U32);

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliGainLinearity(U32 nChannel, GainLinearityCaliCtrl_t *pCtrl, void *pData)
{
	MI_RET nRet;
	unsigned char *pCaliData;
	U32 checksum;
	S32 size;

	CHECK_POINTER(pCtrl, 3239);
	CHECK_POINTER(pData, 3240);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	size = ISP_Wrapper_MS_CALIv20_Gain_Linearity_CaliDataSize();
	if (size == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", size);
		return MI_RET_FAIL;
	}
	pCaliData = (unsigned char *)pData + sizeof(checksum);
	nRet = ISP_Wrapper_MS_CALIv20_Gain_Linearity_Cali(pCtrl, pCaliData);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	checksum = mi_crc32(pCaliData, size);
	memcpy(pData, &checksum, sizeof(checksum));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliGainLinearityApply(U32 nChannel, void *pData)
{
	MI_RET nRet;
	unsigned char *pCaliData;
	U32 checksum;
	U32 pdata_checksum;
	S32 size;

	CHECK_POINTER(pData, 3279);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	size = ISP_Wrapper_MS_CALIv20_Gain_Linearity_CaliDataSize();
	if (size == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", size);
		return MI_RET_FAIL;
	}
	pCaliData = (unsigned char *)pData + sizeof(checksum);
	checksum = mi_crc32(pCaliData, size);
	memcpy(&pdata_checksum, pData, sizeof(pdata_checksum));
	if (checksum != pdata_checksum) {
		LOG_ERROR(DBG_MODULE_ISP, "checksum failed.\n");
		return MI_RET_FAIL;
	}
	nRet = ISP_Wrapper_MS_CALIv20_Gain_Linearity_CaliApply(pCaliData);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliALSCDataSize(U32 nChannel, S32 *pDataSize)
{
	CHECK_POINTER(pDataSize, 3324);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	*pDataSize = ISP_Wrapper_MS_CALIv20_ALSC_CaliDataSize();
	if (*pDataSize == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", *pDataSize);
		return MI_RET_FAIL;
	}
	*pDataSize += sizeof(U32);

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliALSC(U32 nChannel, AlscCaliCtrl_t *pCtrl, void *pData)
{
	MI_RET nRet;
	unsigned char *pCaliData;
	U32 checksum;
	S32 size;

	CHECK_POINTER(pCtrl, 3354);
	CHECK_POINTER(pData, 3355);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	size = ISP_Wrapper_MS_CALIv20_ALSC_CaliDataSize();
	if (size == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", size);
		return MI_RET_FAIL;
	}
	pCaliData = (unsigned char *)pData + sizeof(checksum);
	nRet = ISP_Wrapper_MS_CALIv20_ALSC_Cali(pCtrl, pCaliData);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	checksum = mi_crc32(pCaliData, size);
	memcpy(pData, &checksum, sizeof(checksum));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliALSCApply(U32 nChannel, void *pData)
{
	MI_RET nRet;
	unsigned char *pCaliData;
	U32 checksum;
	U32 pdata_checksum;
	S32 size;

	CHECK_POINTER(pData, 3394);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	size = ISP_Wrapper_MS_CALIv20_ALSC_CaliDataSize();
	if (size == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", size);
		return MI_RET_FAIL;
	}
	pCaliData = (unsigned char *)pData + sizeof(checksum);
	checksum = mi_crc32(pCaliData, size);
	memcpy(&pdata_checksum, pData, sizeof(pdata_checksum));
	if (checksum != pdata_checksum) {
		LOG_ERROR(DBG_MODULE_ISP, "checksum failed.\n");
		return MI_RET_FAIL;
	}
	nRet = ISP_Wrapper_MS_CALIv20_ALSC_CaliApply(pCaliData);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliOBDataSize(U32 nChannel, S32 *pDataSize)
{
	CHECK_POINTER(pDataSize, 3438);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	*pDataSize = ISP_Wrapper_MS_CALIv20_OB_CaliDataSize();
	if (*pDataSize == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", *pDataSize);
		return MI_RET_FAIL;
	}
	*pDataSize += sizeof(U32);

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliOB(U32 nChannel, ObCaliCtrl_t *pCtrl, void *pData)
{
	MI_RET nRet;
	unsigned char *pCaliData;
	U32 checksum;
	S32 size;

	CHECK_POINTER(pCtrl, 3468);
	CHECK_POINTER(pData, 3469);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	size = ISP_Wrapper_MS_CALIv20_OB_CaliDataSize();
	if (size == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", size);
		return MI_RET_FAIL;
	}
	pCaliData = (unsigned char *)pData + sizeof(checksum);
	nRet = ISP_Wrapper_MS_CALIv20_OB_Cali(pCtrl, pCaliData);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	checksum = mi_crc32(pCaliData, size);
	memcpy(pData, &checksum, sizeof(checksum));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliOBApply(U32 nChannel, void *pData)
{
	MI_RET nRet;
	unsigned char *pCaliData;
	U32 checksum;
	U32 pdata_checksum;
	S32 size;

	CHECK_POINTER(pData, 3508);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	size = ISP_Wrapper_MS_CALIv20_OB_CaliDataSize();
	if (size == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", size);
		return MI_RET_FAIL;
	}
	pCaliData = (unsigned char *)pData + sizeof(checksum);
	checksum = mi_crc32(pCaliData, size);
	memcpy(&pdata_checksum, pData, sizeof(pdata_checksum));
	if (checksum != pdata_checksum) {
		LOG_ERROR(DBG_MODULE_ISP, "checksum failed.\n");
		return MI_RET_FAIL;
	}
	nRet = ISP_Wrapper_MS_CALIv20_OB_CaliApply(pCaliData);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliSDCDataSize(U32 nChannel, S32 *pDataSize)
{
	CHECK_POINTER(pDataSize, 3552);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	*pDataSize = ISP_Wrapper_MS_CALIv20_SDC_CaliDataSize();
	if (*pDataSize == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", *pDataSize);
		return MI_RET_FAIL;
	}
	*pDataSize += sizeof(U32);

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliSDC(U32 nChannel, DpcCaliCtrl_t *pCtrl, void *pData)
{
	MI_RET nRet;
	unsigned char *pCaliData;
	U32 checksum;
	S32 size;

	CHECK_POINTER(pCtrl, 3582);
	CHECK_POINTER(pData, 3583);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	size = ISP_Wrapper_MS_CALIv20_SDC_CaliDataSize();
	if (size == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", size);
		return MI_RET_FAIL;
	}
	pCaliData = (unsigned char *)pData + sizeof(checksum);
	nRet = ISP_Wrapper_MS_CALIv20_SDC_Cali(pCtrl, pCaliData);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	checksum = mi_crc32(pCaliData, size);
	memcpy(pData, &checksum, sizeof(checksum));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliSDCApply(U32 nChannel, void *pData)
{
	MI_RET nRet;
	unsigned char *pCaliData;
	U32 checksum;
	U32 pdata_checksum;
	S32 size;

	CHECK_POINTER(pData, 3622);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	size = ISP_Wrapper_MS_CALIv20_SDC_CaliDataSize();
	if (size == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", size);
		return MI_RET_FAIL;
	}
	pCaliData = (unsigned char *)pData + sizeof(checksum);
	checksum = mi_crc32(pCaliData, size);
	memcpy(&pdata_checksum, pData, sizeof(pdata_checksum));
	if (checksum != pdata_checksum) {
		LOG_ERROR(DBG_MODULE_ISP, "checksum failed.\n");
		return MI_RET_FAIL;
	}
	nRet = ISP_Wrapper_MS_CALIv20_SDC_CaliApply(pCaliData);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliFPNDataSize(U32 nChannel, S32 *pDataSize)
{
	CHECK_POINTER(pDataSize, 3667);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	*pDataSize = ISP_Wrapper_MS_CALIv20_FPN_CaliDataSize();
	if (*pDataSize == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", *pDataSize);
		return MI_RET_FAIL;
	}
	*pDataSize += sizeof(U32);

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliFPN(U32 nChannel, FpnCaliCtrl_t *pCtrl, void *pData)
{
	MI_RET nRet;
	unsigned char *pCaliData;
	U32 checksum;
	S32 size;

	CHECK_POINTER(pCtrl, 3697);
	CHECK_POINTER(pData, 3698);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	size = ISP_Wrapper_MS_CALIv20_FPN_CaliDataSize();
	if (size == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", size);
		return MI_RET_FAIL;
	}
	pCaliData = (unsigned char *)pData + sizeof(checksum);
	nRet = ISP_Wrapper_MS_CALIv20_FPN_Cali(pCtrl, pCaliData);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	checksum = mi_crc32(pCaliData, size);
	memcpy(pData, &checksum, sizeof(checksum));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_CaliFPNApply(U32 nChannel, void *pData)
{
	MI_RET nRet;
	unsigned char *pCaliData;
	U32 checksum;
	U32 pdata_checksum;
	S32 size;

	CHECK_POINTER(pData, 3737);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	size = ISP_Wrapper_MS_CALIv20_FPN_CaliDataSize();
	if (size == 0) {
		LOG_ERROR(DBG_MODULE_ISP, "datasize = %d\n", size);
		return MI_RET_FAIL;
	}
	pCaliData = (unsigned char *)pData + sizeof(checksum);
	checksum = mi_crc32(pCaliData, size);
	memcpy(&pdata_checksum, pData, sizeof(pdata_checksum));
	if (checksum != pdata_checksum) {
		LOG_ERROR(DBG_MODULE_ISP, "checksum failed.\n");
		return MI_RET_FAIL;
	}
	nRet = ISP_Wrapper_MS_CALIv20_FPN_CaliApply(pCaliData);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

/* set one function of the picture quality to all zero, that is off */
static MI_RET _mi_callapi(U32 ID)
{
	MI_RET nRet = MI_RET_SUCCESS;

	switch (ID) {
	case 0: {
		ContrastAttr_t Contrast = {0};

		nRet = MI_ISP_SetContrast(0, Contrast);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3789);
		break;
	}
	case 1: {
		BrightnessAttr_t Brightness = {0};

		nRet = MI_ISP_SetBrightness(0, Brightness);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3797);
		break;
	}
	case 2: {
		GammaAttr_t Gamma = {0};

		nRet = MI_ISP_SetGamma(0, Gamma);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3805);
		break;
	}
	case 3: {
		YUVGammaLutAttr_t Gamma = {0};

		nRet = MI_ISP_SetYUVGammaLut(0, Gamma);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3813);
		break;
	}
	case 4: {
		ColorToGrayAttr_t Colortogray = {0};

		nRet = MI_ISP_SetColorToGray(0, Colortogray);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3821);
		break;
	}
	case 5: {
		SaturationAttr_t Saturation = {0};

		nRet = MI_ISP_SetSaturation(0, Saturation);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3829);
		break;
	}
	case 6: {
		LightnessAttr_t Lightness = {0};

		nRet = MI_ISP_SetLightness(0, Lightness);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3837);
		break;
	}
	case 7: {
		SharpnessAttr_t Sharpness = {0};

		nRet = MI_ISP_SetSharpness(0, Sharpness);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3845);
		break;
	}
	case 8: {
		SharpnessAttrEX_t Sharpness = {0};

		MI_ISP_SetSharpness_EX(0, Sharpness);
		break;
	}
	case 9: {
		DefogAttr_t Defog = {0};

		nRet = MI_ISP_SetDefog(0, Defog);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3861);
		break;
	}
	case 10: {
		DRCAttr_t DRC = {0};

		nRet = MI_ISP_SetDRC(0, DRC);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3869);
		break;
	}
	case 11: {
		RGBMatrixAttr_t RGBMatrix = {0};

		nRet = MI_ISP_SetCCM(0, RGBMatrix);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3877);
		break;
	}
	case 12: {
		FalseColorAttr_t FalseColor = {0};

		nRet = MI_ISP_SetAntiFalseColor(0, FalseColor);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3885);
		break;
	}
	case 13: {
		FalseColorAttrEX_t FalseColor = {0};

		nRet = MI_ISP_SetAntiFalseColor_EX(0, FalseColor);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3893);
		break;
	}
	case 14: {
		NR3DAttr_t NR3D = {0};

		nRet = MI_ISP_SetNR3D(0, NR3D);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3901);
		break;
	}
	case 15: {
		NRBayerAttr_t NR2D = {0};

		nRet = MI_ISP_SetNR2DBayer(0, NR2D);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3909);
		break;
	}
	case 16: {
		NRDeSpikeAttr_t NR2D = {0};

		nRet = MI_ISP_SetNRDeSpike(0, NR2D);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3917);
		break;
	}
	case 17: {
		NRLumaAttr_t NR2D = {0};

		nRet = MI_ISP_SetNRLuma(0, NR2D);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3925);
		break;
	}
	case 18: {
		CrosstalkAttr_t Crosstalk = {0};

		nRet = MI_ISP_SetCrosstalk(0, Crosstalk);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3933);
		break;
	}
	case 19: {
		OBCAttr_t BlackLevel = {0};

		nRet = MI_ISP_SetBlackLevel(0, BlackLevel);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3941);
		break;
	}
	case 20: {
		ACMAttr_t ACM = {0};

		nRet = MI_ISP_SetACM(0, ACM);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3949);
		break;
	}
	case 21: {
		LscAttr_t LscAttr = {0};

		nRet = MI_ISP_SetLSC(0, LscAttr);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3957);
		break;
	}
	case 22: {
		WdrAttr_t Wdr = {0};

		nRet = MI_ISP_SetWDR(0, Wdr);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3965);
		break;
	}
	case 23: {
		HSVAttr_t HSV = {0};

		nRet = MI_ISP_SetHSV(0, HSV);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3973);
		break;
	}
	case 24: {
		RGBIRAttr_t RGBIR = {0};

		nRet = MI_ISP_SetRGBIR(0, RGBIR);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3981);
		break;
	}
	case 25: {
		DynamicDPAttr_t DefectPixel = {0};

		nRet = MI_ISP_SetDP(0, DefectPixel);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3989);
		break;
	}
	case 26: {
		FpnAttr_t FPN = {0};

		nRet = MI_ISP_SetFPN(0, FPN);
		if (nRet != MI_RET_SUCCESS)
			LOG_ERROR(DBG_MODULE_ISP, "%s:%d\n", __func__, 3997);
		break;
	}
	default:
		LOG_ERROR(DBG_MODULE_ISP, "API ID Err.\n");
		nRet = MI_RET_FAIL;
		break;
	}

	return nRet;
}

static MI_RET _mi_disableallapi(void)
{
	int ID;
	MI_RET nRet = MI_RET_SUCCESS;

	for (ID = 0; ID < 27; ID++) {
		nRet = _mi_callapi(ID);
		if (nRet != MI_RET_SUCCESS)
			return nRet;
	}

	return nRet;
}

MI_RET MI_ISP_Load_ISPCmdBinFile(U32 nChannel, char *filepath, unsigned int key)
{
	MI_RET nRet;

	CHECK_POINTER(filepath, 4032);
	CHECK_STATUS(nChannel);
	nRet = _mi_disableallapi();
	if (nRet != MI_RET_SUCCESS) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = isp_load_bin_file(filepath, key);
	if (nRet != MI_RET_SUCCESS) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetByPassMode(U32 nChannel, APIID_e ApiID, BypassMode_e Mode)
{
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);

	/* the library behind it writes to a table at this place */
	if ((U32)ApiID >= MAX)
		return MI_RET_BAD_PARAMETER;
	return ISP_Wrapper_MS_CAM_SetAPIBypassMode(ApiID, Mode);
}

MI_RET MI_ISP_GetByPassMode(U32 nChannel, APIID_e ApiID, BypassMode_e *Mode)
{
	MI_RET nRet;
	MS_CAM_BypassMode mode;

	CHECK_POINTER(Mode, 4080);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	if ((U32)ApiID >= MAX)
		return MI_RET_BAD_PARAMETER;
	nRet = ISP_Wrapper_MS_CAM_GetAPIBypassMode(ApiID, &mode);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	*Mode = mode;

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_GetIQVersionInfo(U32 nChannel, U16 *Major, U16 *Minor)
{
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);

	return ISP_Wrapper_MS_CAM20_GetIQVersionInfo(Major, Minor);
}

MI_RET MI_ISP_RegApertureCallBack(U32 nChannel, MI_APERTURE_CB fun, void *data)
{
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);

	return ISP_Wrapper_Regist_ApertureCallBack(fun, data);
}

MI_RET MI_ISP_GetVDTimeout(U32 nChannel, U32 timeout)
{
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);

	return ISP_Wrapper_MS_CAM_ISP_WaitFrameSync(timeout);
}

MI_RET MI_ISP_SetHDR16to12(U32 nChannel, Hdr16to12Attr_t HDR16to12)
{
	MS_CAM20_HDR16to12_TYPE stHDR16to12 = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stHDR16to12, &HDR16to12, sizeof(stHDR16to12));

	return ISP_Wrapper_MS_CAM20_SetHDR16to12(&stHDR16to12);
}

MI_RET MI_ISP_GetHDR16to12(U32 nChannel, Hdr16to12Attr_t *pHDR16to12)
{
	MS_CAM20_HDR16to12_TYPE stHDR16to12 = {0};
	MI_RET nRet;

	CHECK_POINTER(pHDR16to12, 4168);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetHDR16to12(&stHDR16to12);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pHDR16to12, &stHDR16to12, sizeof(stHDR16to12));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetColorTrans(U32 nChannel, ColortransAttr_t Colortrans)
{
	MS_CAM20_COLORTRANS_TYPE stColortrans = {0};

	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	memcpy(&stColortrans, &Colortrans, sizeof(stColortrans));

	return ISP_Wrapper_MS_CAM20_SetCOLORTRANS(&stColortrans);
}

MI_RET MI_ISP_GetColorTrans(U32 nChannel, ColortransAttr_t *pColortrans)
{
	MS_CAM20_COLORTRANS_TYPE stColortrans = {0};
	MI_RET nRet;

	CHECK_POINTER(pColortrans, 4214);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetCOLORTRANS(&stColortrans);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return MI_RET_FAIL;
	}
	memcpy(pColortrans, &stColortrans, sizeof(stColortrans));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SensorCusDefFunction(U32 nChannel, U32 cmd_id, void *param)
{
	MI_RET nRet;

	CHECK_POINTER(param, 4240);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM_SensorCusDefFunction(cmd_id, param);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return nRet;
	}

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_GetIQParaInitStatus(U32 nChannel, U8 *pFlag)
{
	MS_CAM_U8 Flag = {0};
	MI_RET nRet;

	CHECK_POINTER(pFlag, 4266);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "%s.\n", __func__);
	nRet = ISP_Wrapper_MS_CAM20_GetIQParaInitStatus(&Flag);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return nRet;
	}
	memcpy(pFlag, &Flag, sizeof(Flag));

	return MI_RET_SUCCESS;
}

MI_RET MI_ISP_GetIQYUVHisto(U32 nChannel, YUVHistoAttr_t *pYUVHisto)
{
	MS_CAM20_YUVHISTOTYPE stYUVHisto = {0};
	MI_RET nRet;

	CHECK_POINTER(pYUVHisto, 4294);
	CHECK_STATUS(nChannel);
	LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_GetAEHWStats.\n");
	nRet = ISP_Wraper_MS_CAM_ISP_GetIQYUVHisto(&stYUVHisto);
	if (nRet != 0) {
		LOG_ERROR(DBG_MODULE_ISP, "%s errro: %d\n", __func__, nRet);
		return nRet;
	}
	memcpy(pYUVHisto, &stYUVHisto, sizeof(stYUVHisto));

	return MI_RET_SUCCESS;
}
