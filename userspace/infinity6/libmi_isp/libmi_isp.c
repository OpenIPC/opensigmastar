/*
 * libmi_isp.so for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
 * library, with the same exports.
 */
#include "libmi_isp.h"

HIDDEN MI_ISP_EXCUTE_CMD_ARRAY_t isp_cmd_tbl[49] = {
	{0x5, 0x1403, call_MI_ISP_AE_SetEVComp},
	{0x5, 0x1404, call_MI_ISP_AE_SetExpoMode},
	{0x5, 0x1405, call_MI_ISP_AE_SetManualExpo},
	{0x5, 0x1412, call_MI_ISP_AE_SetManualShortExpo},
	{0x5, 0x1406, call_MI_ISP_AE_SetState},
	{0x5, 0x1407, call_MI_ISP_AE_SetTarget},
	{0x5, 0x1408, call_MI_ISP_AE_SetConverge},
	{0x5, 0x1409, call_MI_ISP_AE_SetExposureLimit},
	{0x5, 0x140a, call_MI_ISP_AE_SetPlainLongExpoTable},
	{0x5, 0x140b, call_MI_ISP_AE_SetPlainShortExpoTable},
	{0x5, 0x140d, call_MI_ISP_AE_SetWinWgt},
	{0x5, 0x140e, call_MI_ISP_AE_SetFlicker},
	{0x5, 0x140f, call_MI_ISP_AE_SetStrategy},
	{0x5, 0x1410, call_MI_ISP_AE_SetRGBIRAE},
	{0x5, 0x1411, call_MI_ISP_AE_SetAEHDR},
	{0x5, 0x1802, call_MI_ISP_AWB_SetAttr},
	{0x5, 0x1803, call_MI_ISP_AWB_SetAttrEx},
	{0x5, 0x1804, call_MI_ISP_AWB_SetMultiLSAttr},
	{0x5, 0x2c03, call_MI_ISP_AWB_SetCTCaliAttr},
	{0x5, 0x101a, call_MI_ISP_IQ_SetFPN},
	{0x5, 0x1017, call_MI_ISP_IQ_SetDynamicDP},
	{0x5, 0x1013, call_MI_ISP_IQ_SetCrossTalk},
	{0x5, 0x100d, call_MI_ISP_IQ_SetFalseColor},
	{0x5, 0x1014, call_MI_ISP_IQ_SetOBC},
	{0x5, 0x1015, call_MI_ISP_IQ_SetOBC_P1},
	{0x5, 0x100f, call_MI_ISP_IQ_SetNRDeSpike},
	{0x5, 0x1010, call_MI_ISP_IQ_SetNRLuma},
	{0x5, 0x1011, call_MI_ISP_IQ_SetNRChroma},
	{0x5, 0x100e, call_MI_ISP_IQ_SetNR3D},
	{0x5, 0x1025, call_MI_ISP_IQ_SetNR3D_P1},
	{0x5, 0x100c, call_MI_ISP_IQ_SetRGBMatrix},
	{0x5, 0x1018, call_MI_ISP_IQ_SetHSV},
	{0x5, 0x1008, call_MI_ISP_IQ_SetRGBGamma},
	{0x5, 0x1006, call_MI_ISP_IQ_SetBrightness},
	{0x5, 0x1007, call_MI_ISP_IQ_SetLightness},
	{0x5, 0x1005, call_MI_ISP_IQ_SetContrast},
	{0x5, 0x1004, call_MI_ISP_IQ_SetColorToGray},
	{0x5, 0x1012, call_MI_ISP_IQ_SetSharpness},
	{0x5, 0x100a, call_MI_ISP_IQ_SetSaturation},
	{0x5, 0x101b, call_MI_ISP_IQ_SetPFC},
	{0x5, 0x1009, call_MI_ISP_IQ_SetYUVGamma},
	{0x5, 0x1016, call_MI_ISP_IQ_SetWDR},
	{0x5, 0x101e, call_MI_ISP_IQ_SetHDR},
	{0x5, 0x101d, call_MI_ISP_IQ_SetCOLORTRANS},
	{0x5, 0x1019, call_MI_ISP_IQ_SetRGBIR},
	{0x5, 0x1021, call_MI_ISP_IQ_SetLSC},
	{0x5, 0x100b, call_MI_ISP_IQ_SetDefog},
	{0x5, 0x101c, call_MI_ISP_IQ_SetDeMosaic},
	{0xffffffff, 0xffff, 0},
};

static const MI_U32 crc32_table[256] = {
	0x00000000, 0x77073096, 0xee0e612c, 0x990951ba, 0x076dc419, 0x706af48f,
	0xe963a535, 0x9e6495a3, 0x0edb8832, 0x79dcb8a4, 0xe0d5e91e, 0x97d2d988,
	0x09b64c2b, 0x7eb17cbd, 0xe7b82d07, 0x90bf1d91, 0x1db71064, 0x6ab020f2,
	0xf3b97148, 0x84be41de, 0x1adad47d, 0x6ddde4eb, 0xf4d4b551, 0x83d385c7,
	0x136c9856, 0x646ba8c0, 0xfd62f97a, 0x8a65c9ec, 0x14015c4f, 0x63066cd9,
	0xfa0f3d63, 0x8d080df5, 0x3b6e20c8, 0x4c69105e, 0xd56041e4, 0xa2677172,
	0x3c03e4d1, 0x4b04d447, 0xd20d85fd, 0xa50ab56b, 0x35b5a8fa, 0x42b2986c,
	0xdbbbc9d6, 0xacbcf940, 0x32d86ce3, 0x45df5c75, 0xdcd60dcf, 0xabd13d59,
	0x26d930ac, 0x51de003a, 0xc8d75180, 0xbfd06116, 0x21b4f4b5, 0x56b3c423,
	0xcfba9599, 0xb8bda50f, 0x2802b89e, 0x5f058808, 0xc60cd9b2, 0xb10be924,
	0x2f6f7c87, 0x58684c11, 0xc1611dab, 0xb6662d3d, 0x76dc4190, 0x01db7106,
	0x98d220bc, 0xefd5102a, 0x71b18589, 0x06b6b51f, 0x9fbfe4a5, 0xe8b8d433,
	0x7807c9a2, 0x0f00f934, 0x9609a88e, 0xe10e9818, 0x7f6a0dbb, 0x086d3d2d,
	0x91646c97, 0xe6635c01, 0x6b6b51f4, 0x1c6c6162, 0x856530d8, 0xf262004e,
	0x6c0695ed, 0x1b01a57b, 0x8208f4c1, 0xf50fc457, 0x65b0d9c6, 0x12b7e950,
	0x8bbeb8ea, 0xfcb9887c, 0x62dd1ddf, 0x15da2d49, 0x8cd37cf3, 0xfbd44c65,
	0x4db26158, 0x3ab551ce, 0xa3bc0074, 0xd4bb30e2, 0x4adfa541, 0x3dd895d7,
	0xa4d1c46d, 0xd3d6f4fb, 0x4369e96a, 0x346ed9fc, 0xad678846, 0xda60b8d0,
	0x44042d73, 0x33031de5, 0xaa0a4c5f, 0xdd0d7cc9, 0x5005713c, 0x270241aa,
	0xbe0b1010, 0xc90c2086, 0x5768b525, 0x206f85b3, 0xb966d409, 0xce61e49f,
	0x5edef90e, 0x29d9c998, 0xb0d09822, 0xc7d7a8b4, 0x59b33d17, 0x2eb40d81,
	0xb7bd5c3b, 0xc0ba6cad, 0xedb88320, 0x9abfb3b6, 0x03b6e20c, 0x74b1d29a,
	0xead54739, 0x9dd277af, 0x04db2615, 0x73dc1683, 0xe3630b12, 0x94643b84,
	0x0d6d6a3e, 0x7a6a5aa8, 0xe40ecf0b, 0x9309ff9d, 0x0a00ae27, 0x7d079eb1,
	0xf00f9344, 0x8708a3d2, 0x1e01f268, 0x6906c2fe, 0xf762575d, 0x806567cb,
	0x196c3671, 0x6e6b06e7, 0xfed41b76, 0x89d32be0, 0x10da7a5a, 0x67dd4acc,
	0xf9b9df6f, 0x8ebeeff9, 0x17b7be43, 0x60b08ed5, 0xd6d6a3e8, 0xa1d1937e,
	0x38d8c2c4, 0x4fdff252, 0xd1bb67f1, 0xa6bc5767, 0x3fb506dd, 0x48b2364b,
	0xd80d2bda, 0xaf0a1b4c, 0x36034af6, 0x41047a60, 0xdf60efc3, 0xa867df55,
	0x316e8eef, 0x4669be79, 0xcb61b38c, 0xbc66831a, 0x256fd2a0, 0x5268e236,
	0xcc0c7795, 0xbb0b4703, 0x220216b9, 0x5505262f, 0xc5ba3bbe, 0xb2bd0b28,
	0x2bb45a92, 0x5cb36a04, 0xc2d7ffa7, 0xb5d0cf31, 0x2cd99e8b, 0x5bdeae1d,
	0x9b64c2b0, 0xec63f226, 0x756aa39c, 0x026d930a, 0x9c0906a9, 0xeb0e363f,
	0x72076785, 0x05005713, 0x95bf4a82, 0xe2b87a14, 0x7bb12bae, 0x0cb61b38,
	0x92d28e9b, 0xe5d5be0d, 0x7cdcefb7, 0x0bdbdf21, 0x86d3d2d4, 0xf1d4e242,
	0x68ddb3f8, 0x1fda836e, 0x81be16cd, 0xf6b9265b, 0x6fb077e1, 0x18b74777,
	0x88085ae6, 0xff0f6a70, 0x66063bca, 0x11010b5c, 0x8f659eff, 0xf862ae69,
	0x616bffd3, 0x166ccf45, 0xa00ae278, 0xd70dd2ee, 0x4e048354, 0x3903b3c2,
	0xa7672661, 0xd06016f7, 0x4969474d, 0x3e6e77db, 0xaed16a4a, 0xd9d65adc,
	0x40df0b66, 0x37d83bf0, 0xa9bcae53, 0xdebb9ec5, 0x47b2cf7f, 0x30b5ffe9,
	0xbdbdf21c, 0xcabac28a, 0x53b39330, 0x24b4a3a6, 0xbad03605, 0xcdd70693,
	0x54de5729, 0x23d967bf, 0xb3667a2e, 0xc4614ab8, 0x5d681b02, 0x2a6f2b94,
	0xb40bbe37, 0xc30c8ea1, 0x5a05df1b, 0x2d02ef8d,
};

MI_U32 MI_ISP_API_CRC32(MI_U8 *data, MI_U32 len)
{
	MI_U32 i = 0;
	MI_U32 crc = 0xffffffff;

	for (i = 0; i < len; i++)
		crc = (crc >> 8) ^ crc32_table[(crc ^ data[i]) & 0xff];
	return ~crc;
}

void MI_ISP_API_DUMP_PARAM(MI_ISP_API_PARAM_t param)
{
}

MI_S32 MI_ISP_API_EXCUTE_CMD(MI_U32 Channel, MI_U32 cmd_type, MI_U8 *param_buf)
{
	MI_S32 ret = 0;
	MI_ISP_EXCUTE_CMD_ARRAY_t *sCmd;
	MI_U16 u16ApiId = *(MI_U16 *)param_buf;
	MI_U16 u16ParamNum = *(MI_U16 *)(param_buf + 2);
	MI_U32 *pParamOffset = (MI_U32 *)(param_buf + 4);
	MI_U8 *pParamArray[6] = {0};
	MI_U16 i = 0;

	

	if (u16ParamNum > sizeof(pParamArray) / sizeof(pParamArray[0])) {
		printf("\nFailed !! API ID = %d param num = %d\n", u16ApiId, u16ParamNum);
		return -1;
	}
	for (i = 0; i < u16ParamNum; i++)
		pParamArray[i] = u16ParamNum * 4 + pParamOffset[i] + 4 + param_buf;

	sCmd = isp_cmd_tbl;
	while (sCmd->callback) {
		if (sCmd->u32CmdType == cmd_type && u16ApiId == sCmd->u16APIID) {
			

			ret = pParamArray[0] != NULL ? sCmd->callback(Channel, pParamArray, u16ParamNum) : -1;
			if (ret == -1)
				printf("\nFailed !! API ID = %d ret = %d\n", sCmd->u16APIID, ret);
		}
		sCmd++;
	}
	return ret;
}

extern MI_S32 call_MI_ISP_API_DisableAllApi(MI_U32 Channel);
extern MI_S32 call_MI_ISP_API_CmdLoadBinFile(MI_U32 Channel, MI_U8 *data, MI_U32 user_key);

MI_S32 MI_ISP_API_CmdLoadBinFile(MI_U32 Channel, char *filepath, MI_U32 user_key)
{
	MI_S32 s32Ret = 0;
	MI_U32 BIN_BUF_MAX_LEN = 1024;
	char *bindata_buf = NULL;
	FILE *iqfp;

	iqfp = fopen(filepath, "rb");
	if (iqfp != NULL) {
		fseek(iqfp, 0, SEEK_END);
		BIN_BUF_MAX_LEN = ftell(iqfp);
		

		if ((MI_S32)BIN_BUF_MAX_LEN >= 32)
			bindata_buf = calloc(BIN_BUF_MAX_LEN + 0x6608, 1);
		if (bindata_buf == NULL) {
			printf("[%s][%s] cannot load %s\n", "macaron/isp_api.c", __FUNCTION__, filepath);
			fclose(iqfp);
			return -1;
		}
		fseek(iqfp, 0, SEEK_SET);
		memset(bindata_buf, 0, BIN_BUF_MAX_LEN);
		fread(bindata_buf, 1, BIN_BUF_MAX_LEN, iqfp);
		s32Ret = call_MI_ISP_API_DisableAllApi(Channel);
		

		if (*(MI_U32 *)(bindata_buf + 8) <= BIN_BUF_MAX_LEN - 32)
			s32Ret = call_MI_ISP_API_CmdLoadBinFile(Channel, (MI_U8 *)bindata_buf, user_key);
		else
			s32Ret = -1;
		if (s32Ret != 0)
			printf("******************** ERROR CODE (0x%x) ********************\n", s32Ret);
		else
			printf("******************** Load IQfile - %s Success ********************\n", filepath);
		if (bindata_buf) {
			free(bindata_buf);
			bindata_buf = NULL;
		}
	} else {
		s32Ret = -1;
		printf("[%s][%s] File path does not exist. %s not found!\n", "macaron/isp_api.c", __FUNCTION__, filepath);
	}
	if (iqfp) {
		fclose(iqfp);
		iqfp = NULL;
	}
	return s32Ret;
}

extern MI_S32 call_MI_ISP_API_Reset(MI_U32 Channel, MI_U16 u16ApiId);

MI_S32 call_MI_ISP_API_DisableAllApi(MI_U32 Channel)
{
	MI_S32 s32Ret = 0;
	MI_U16 u16ApiId = 0;

	

	for (u16ApiId = 0; u16ApiId <= 0x20; u16ApiId++) {
		if (s32Ret != 0)
			s32Ret = call_MI_ISP_API_Reset(Channel, u16ApiId);
	}
	return s32Ret;
}

MI_S32 call_MI_ISP_API_Reset(MI_U32 Channel, MI_U16 u16ApiId)
{
	MI_S32 s32Ret = 0;

	
	switch (u16ApiId) {
	case 1: {
		MI_ISP_IQ_FPN_TYPE_t *data = calloc(1, 0x15c);

		memset(data, 0, 0x15c);
		s32Ret = MI_ISP_IQ_SetFPN(Channel, data);
		free(data);
		break;
	}
	case 2: {
		MI_ISP_IQ_RGBMATRIX_TYPE_t *data = calloc(1, 0x180);

		memset(data, 0, 0x180);
		s32Ret = MI_ISP_IQ_SetRGBMatrix(Channel, data);
		free(data);
		break;
	}
	case 3: {
		MI_ISP_IQ_SATURATION_TYPE_t *data = calloc(1, sizeof(MI_ISP_IQ_SATURATION_TYPE_t));

		memset(data, 0, sizeof(MI_ISP_IQ_SATURATION_TYPE_t));
		s32Ret = MI_ISP_IQ_SetSaturation(Channel, data);
		free(data);
		break;
	}
	case 4: {
		MI_ISP_IQ_OBC_TYPE_t *data = calloc(1, sizeof(MI_ISP_IQ_OBC_TYPE_t));

		memset(data, 0, sizeof(MI_ISP_IQ_OBC_TYPE_t));
		s32Ret = MI_ISP_IQ_SetOBC(Channel, data);
		free(data);
		break;
	}
	case 5: {
		MI_ISP_IQ_OBC_TYPE_t *data = calloc(1, sizeof(MI_ISP_IQ_OBC_TYPE_t));

		memset(data, 0, sizeof(MI_ISP_IQ_OBC_TYPE_t));
		s32Ret = MI_ISP_IQ_SetOBC_P1(Channel, data);
		free(data);
		break;
	}
	case 6: {
		MI_ISP_IQ_FALSECOLOR_TYPE_t *data = calloc(1, sizeof(MI_ISP_IQ_FALSECOLOR_TYPE_t));

		memset(data, 0, sizeof(MI_ISP_IQ_FALSECOLOR_TYPE_t));
		s32Ret = MI_ISP_IQ_SetFalseColor(Channel, data);
		free(data);
		break;
	}
	case 7: {
		MI_ISP_IQ_CROSSTALK_TYPE_t *data = calloc(1, 0x70);

		memset(data, 0, 0x70);
		s32Ret = MI_ISP_IQ_SetCrossTalk(Channel, data);
		free(data);
		break;
	}
	case 8: {
		MI_ISP_IQ_NRDESPIKE_TYPE_t *data = calloc(1, 0xb4);

		memset(data, 0, 0xb4);
		s32Ret = MI_ISP_IQ_SetNRDeSpike(Channel, data);
		free(data);
		break;
	}
	case 9: {
		MI_ISP_IQ_SHARPNESS_TYPE_t *data = calloc(1, 0x3c0);

		memset(data, 0, 0x3c0);
		s32Ret = MI_ISP_IQ_SetSharpness(Channel, data);
		free(data);
		break;
	}
	case 10: {
		MI_ISP_IQ_NR3D_TYPE_t *data = calloc(1, 0x5e0);

		memset(data, 0, 0x5e0);
		s32Ret = MI_ISP_IQ_SetNR3D(Channel, data);
		free(data);
		break;
	}
	case 31: {
		MI_ISP_IQ_NR3D_P1_TYPE_t *data = calloc(1, 0x4b0);

		memset(data, 0, 0x4b0);
		s32Ret = MI_ISP_IQ_SetNR3D_P1(Channel, data);
		free(data);
		break;
	}
	case 11: {
		MI_ISP_IQ_BRIGHTNESS_TYPE_t *data = calloc(1, sizeof(MI_ISP_IQ_BRIGHTNESS_TYPE_t));

		memset(data, 0, sizeof(MI_ISP_IQ_BRIGHTNESS_TYPE_t));
		s32Ret = MI_ISP_IQ_SetBrightness(Channel, data);
		free(data);
		break;
	}
	case 12: {
		MI_ISP_IQ_LIGHTNESS_TYPE_t *data = calloc(1, sizeof(MI_ISP_IQ_LIGHTNESS_TYPE_t));

		memset(data, 0, sizeof(MI_ISP_IQ_LIGHTNESS_TYPE_t));
		s32Ret = MI_ISP_IQ_SetLightness(Channel, data);
		free(data);
		break;
	}
	case 13: {
		MI_ISP_IQ_CONTRAST_TYPE_t *data = calloc(1, sizeof(MI_ISP_IQ_CONTRAST_TYPE_t));

		memset(data, 0, sizeof(MI_ISP_IQ_CONTRAST_TYPE_t));
		s32Ret = MI_ISP_IQ_SetContrast(Channel, data);
		free(data);
		break;
	}
	case 14: {
		MI_ISP_IQ_RGBGAMMA_TYPE_t *data = calloc(1, sizeof(MI_ISP_IQ_RGBGAMMA_TYPE_t));

		memset(data, 0, sizeof(MI_ISP_IQ_RGBGAMMA_TYPE_t));
		s32Ret = MI_ISP_IQ_SetRGBGamma(Channel, data);
		free(data);
		break;
	}
	case 15: {
		MI_ISP_IQ_COLORTOGRAY_TYPE_t *data = calloc(1, sizeof(MI_ISP_IQ_COLORTOGRAY_TYPE_t));

		memset(data, 0, sizeof(MI_ISP_IQ_COLORTOGRAY_TYPE_t));
		s32Ret = MI_ISP_IQ_SetColorToGray(Channel, data);
		free(data);
		break;
	}
	case 16: {
		MI_ISP_IQ_NRLUMA_TYPE_t *data = calloc(1, 0x3c0);

		memset(data, 0, 0x3c0);
		s32Ret = MI_ISP_IQ_SetNRLuma(Channel, data);
		free(data);
		break;
	}
	case 17: {
		MI_ISP_IQ_DEFOG_TYPE_t *data = calloc(1, 0x2c);

		memset(data, 0, 0x2c);
		s32Ret = MI_ISP_IQ_SetDefog(Channel, data);
		free(data);
		break;
	}
	case 19: {
		MI_ISP_IQ_DYNAMIC_DP_TYPE_t *data = calloc(1, sizeof(MI_ISP_IQ_DYNAMIC_DP_TYPE_t));

		memset(data, 0, sizeof(MI_ISP_IQ_DYNAMIC_DP_TYPE_t));
		s32Ret = MI_ISP_IQ_SetDynamicDP(Channel, data);
		free(data);
		break;
	}
	case 20: {
		MI_ISP_IQ_HSV_TYPE_t *data = calloc(1, sizeof(MI_ISP_IQ_HSV_TYPE_t));

		memset(data, 0, sizeof(MI_ISP_IQ_HSV_TYPE_t));
		s32Ret = MI_ISP_IQ_SetHSV(Channel, data);
		free(data);
		break;
	}
	case 21: {
		MI_ISP_IQ_WDR_TYPE_t *data = calloc(1, 0x338);

		memset(data, 0, 0x338);
		s32Ret = MI_ISP_IQ_SetWDR(Channel, data);
		free(data);
		break;
	}
	case 32: {
		MI_ISP_IQ_WDRCurveAdv_TYPE_t *data = calloc(1, sizeof(MI_ISP_IQ_WDRCurveAdv_TYPE_t));

		memset(data, 0, sizeof(MI_ISP_IQ_WDRCurveAdv_TYPE_t));
		s32Ret = MI_ISP_IQ_SetWDRCurveAdv(Channel, data);
		free(data);
		break;
	}
	case 22: {
		MI_ISP_IQ_RGBIR_TYPE_t *data = calloc(1, sizeof(MI_ISP_IQ_RGBIR_TYPE_t));

		memset(data, 0, sizeof(MI_ISP_IQ_RGBIR_TYPE_t));
		s32Ret = MI_ISP_IQ_SetRGBIR(Channel, data);
		free(data);
		break;
	}
	case 23: {
		MI_ISP_IQ_YUVGAMMA_TYPE_t *data = calloc(1, sizeof(MI_ISP_IQ_YUVGAMMA_TYPE_t));

		memset(data, 0, sizeof(MI_ISP_IQ_YUVGAMMA_TYPE_t));
		s32Ret = MI_ISP_IQ_SetYUVGamma(Channel, data);
		free(data);
		break;
	}
	case 25: {
		MI_ISP_IQ_COLORTRANS_TYPE_t *data = calloc(1, sizeof(MI_ISP_IQ_COLORTRANS_TYPE_t));

		memset(data, 0, sizeof(MI_ISP_IQ_COLORTRANS_TYPE_t));
		s32Ret = MI_ISP_IQ_SetCOLORTRANS(Channel, data);
		free(data);
		break;
	}
	case 26: {
		MI_ISP_IQ_HDR_TYPE_t *data = calloc(1, 0x15c);

		memset(data, 0, 0x15c);
		s32Ret = MI_ISP_IQ_SetHDR(Channel, data);
		free(data);
		break;
	}
	case 27: {
		MI_ISP_IQ_EFFECT_TYPE_t *data = calloc(1, 0x40);

		memset(data, 0, 0x40);
		s32Ret = MI_ISP_IQ_SetEffect(Channel, data);
		free(data);
		break;
	}
	case 28: {
		MI_ISP_IQ_PFC_TYPE_t *data = calloc(1, 0x1c4);

		memset(data, 0, 0x1c4);
		s32Ret = MI_ISP_IQ_SetPFC(Channel, data);
		free(data);
		break;
	}
	case 29: {
		MI_ISP_IQ_NRChroma_TYPE_t *data = calloc(1, sizeof(MI_ISP_IQ_NRChroma_TYPE_t));

		memset(data, 0, sizeof(MI_ISP_IQ_NRChroma_TYPE_t));
		s32Ret = MI_ISP_IQ_SetNRChroma(Channel, data);
		free(data);
		break;
	}
	case 30: {
		MI_ISP_IQ_DEMOSAIC_TYPE_t *data = calloc(1, sizeof(MI_ISP_IQ_DEMOSAIC_TYPE_t));

		memset(data, 0, sizeof(MI_ISP_IQ_DEMOSAIC_TYPE_t));
		s32Ret = MI_ISP_IQ_SetDEMOSAIC(Channel, data);
		free(data);
		break;
	}
	default:
		s32Ret = -1;
		printf("[%s] [Error] API ID = %3d is not support!\n", __func__,
		       u16ApiId);
		break;
	}
	return s32Ret;
}

MI_S32 call_MI_ISP_API_CmdLoadBinFile(MI_U32 Channel, MI_U8 *data, MI_U32 user_key)
{
	MI_S32 s32Ret = 0;
	MI_U8 *pData = NULL;
	MI_U32 u32DataLen;
	MI_U32 u32Version;
	MI_U32 u32MagicKey;
	struct {
		MI_U32 u32Reserved0;
		MI_U32 u32Version;
		MI_U32 u32DataLen;
		MI_U32 u32CheckSum;
		MI_U32 u32MagicKey;
		MI_U32 u32Reserved1[3];
	} stBinHeader;
	MI_ISP_IQ_VERSION_INFO_TYPE_t stBinVersion;
	MI_ISP_IQ_VERSION_INFO_TYPE_t stSdkVersion;
	MI_ISP_API_PARAM_t stApiParam;

	memset(&stApiParam, 0, sizeof(stApiParam));
	memset(&stBinHeader, 0, sizeof(stBinHeader));
	memcpy(&stBinHeader, data, sizeof(stBinHeader));
	u32Version = stBinHeader.u32Version;
	stBinVersion.stParaAPI.u32Major = u32Version >> 16;
	stBinVersion.stParaAPI.u32Minor = u32Version & 0xffff;
	u32MagicKey = stBinHeader.u32MagicKey;
	u32DataLen = stBinHeader.u32DataLen;
	pData = data + sizeof(stBinHeader);

	if (stBinHeader.u32CheckSum != MI_ISP_API_CRC32(pData, stBinHeader.u32DataLen)) {
		printf("Failed to Compare Checksum : 0x%x\n", stBinHeader.u32CheckSum);
		s32Ret = -1;
	} else {
		s32Ret = MI_ISP_IQ_GetVersionInfo(Channel, &stSdkVersion);
		printf("[MAJOR]: ispversion(%d) in sdk, ispversion(%d) in binfile.\n",
		       stSdkVersion.stParaAPI.u32Major, stBinVersion.stParaAPI.u32Major);
		printf("[MINOR]: ispversion(%d) in sdk, ispversion(%d) in binfile.\n",
		       stSdkVersion.stParaAPI.u32Minor, stBinVersion.stParaAPI.u32Minor);
		if (stSdkVersion.stParaAPI.u32Major != stBinVersion.stParaAPI.u32Major) {
			printf("ooooops,SDK & iqbinfile major version is not match.\n");
			s32Ret = -1;
		}
		if (stSdkVersion.stParaAPI.u32Minor != stBinVersion.stParaAPI.u32Minor)
			printf("warning warning!!!SDK & iqbinfile minor version is not match.\n");
		if (user_key != 0 && user_key != u32MagicKey) {
			printf("Key check failed!\n");
			printf("Magic_key = 0x%x, User_key = 0x%x\n", u32MagicKey, user_key);
			s32Ret = -1;
		}
		if (s32Ret == 0) {
			while (u32DataLen != 0) {
				

				if (u32DataLen < sizeof(stApiParam)) {
					printf("Bad record in the iq file\n");
					s32Ret = -1;
					break;
				}
				memcpy(&stApiParam, pData, sizeof(stApiParam));
				MI_ISP_API_DUMP_PARAM(stApiParam);
				if (stApiParam.u32MagicKey == u32MagicKey) {
					MI_U32 u32HeadLen = 4 + stApiParam.u16ParamNum * 4;

					if (stApiParam.sCmdheader.CmdLen > u32DataLen - 0xc ||
					    stApiParam.sCmdheader.CmdLen < u32HeadLen ||
					    (stApiParam.u16ParamNum != 0 &&
					     *(MI_U32 *)(pData + 0x10) > stApiParam.sCmdheader.CmdLen - u32HeadLen)) {
						printf("Bad record in the iq file\n");
						s32Ret = -1;
						break;
					}
					s32Ret = MI_ISP_API_EXCUTE_CMD(Channel, stApiParam.sCmdheader.CmdType,
								       pData + 0xc);
					u32DataLen = u32DataLen - stApiParam.sCmdheader.CmdLen - 0xc;
					if (u32DataLen != 0)
						pData += stApiParam.sCmdheader.CmdLen + 0xc;
				} else {
					

					printf("Failed to Compare magic key : 0x%x\n", u32MagicKey);
					s32Ret = -1;
					break;
				}
			}
		}
	}
	return s32Ret;
}

MI_S32 call_MI_ISP_AE_SetEVComp(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_AE_EV_COMP_TYPE_t *stParam = (MI_ISP_AE_EV_COMP_TYPE_t *)calloc(1, 0x8);

	memcpy(stParam, param_ary[0], 0x8);
	s32Ret = MI_ISP_AE_SetEVComp(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_AE_SetExpoMode(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_AE_MODE_TYPE_e *stParam = (MI_ISP_AE_MODE_TYPE_e *)calloc(1, 0x4);

	memcpy(stParam, param_ary[0], 0x4);
	s32Ret = MI_ISP_AE_SetExpoMode(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_AE_SetManualExpo(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_AE_EXPO_VALUE_TYPE_t *stParam = (MI_ISP_AE_EXPO_VALUE_TYPE_t *)calloc(1, 0x10);

	memcpy(stParam, param_ary[0], 0x10);
	s32Ret = MI_ISP_AE_SetManualExpo(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_AE_SetManualShortExpo(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_AE_EXPO_VALUE_TYPE_t *stParam = (MI_ISP_AE_EXPO_VALUE_TYPE_t *)calloc(1, 0x10);

	memcpy(stParam, param_ary[0], 0x10);
	s32Ret = MI_ISP_AE_SetManualShortExpo(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_AE_SetState(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_SM_STATE_TYPE_e *stParam = (MI_ISP_SM_STATE_TYPE_e *)calloc(1, 0x4);

	memcpy(stParam, param_ary[0], 0x4);
	s32Ret = MI_ISP_AE_SetState(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_AE_SetTarget(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_AE_INTP_LUT_TYPE_t *stParam = (MI_ISP_AE_INTP_LUT_TYPE_t *)calloc(1, 0x84);

	memcpy(stParam, param_ary[0], 0x84);
	s32Ret = MI_ISP_AE_SetTarget(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_AE_SetConverge(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_AE_CONV_CONDITON_TYPE_t *stParam = (MI_ISP_AE_CONV_CONDITON_TYPE_t *)calloc(1, 0x28);

	memcpy(stParam, param_ary[0], 0x28);
	s32Ret = MI_ISP_AE_SetConverge(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_AE_SetExposureLimit(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_AE_EXPO_LIMIT_TYPE_t *stParam = (MI_ISP_AE_EXPO_LIMIT_TYPE_t *)calloc(1, 0x20);

	memcpy(stParam, param_ary[0], 0x20);
	s32Ret = MI_ISP_AE_SetExposureLimit(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_AE_SetPlainLongExpoTable(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_AE_EXPO_TABLE_TYPE_t *stParam = (MI_ISP_AE_EXPO_TABLE_TYPE_t *)calloc(1, 0x104);

	memcpy(stParam, param_ary[0], 0x104);
	s32Ret = MI_ISP_AE_SetPlainLongExpoTable(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_AE_SetPlainShortExpoTable(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_AE_EXPO_TABLE_TYPE_t *stParam = (MI_ISP_AE_EXPO_TABLE_TYPE_t *)calloc(1, 0x104);

	memcpy(stParam, param_ary[0], 0x104);
	s32Ret = MI_ISP_AE_SetPlainShortExpoTable(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_AE_SetWinWgt(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_AE_WIN_WEIGHT_TYPE_t *stParam = (MI_ISP_AE_WIN_WEIGHT_TYPE_t *)calloc(1, 0xc04);

	memcpy(stParam, param_ary[0], 0xc04);
	s32Ret = MI_ISP_AE_SetWinWgt(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_AE_SetFlicker(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_AE_FLICKER_TYPE_e *stParam = (MI_ISP_AE_FLICKER_TYPE_e *)calloc(1, 0x4);

	memcpy(stParam, param_ary[0], 0x4);
	s32Ret = MI_ISP_AE_SetFlicker(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_AE_SetRGBIRAE(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_AE_RGBIR_AE_TYPE_t *stParam = (MI_ISP_AE_RGBIR_AE_TYPE_t *)calloc(1, 0x8);

	memcpy(stParam, param_ary[0], 0x8);
	s32Ret = MI_ISP_AE_SetRGBIRAE(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_AE_SetAEHDR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_AE_HDR_TYPE_t *stParam = (MI_ISP_AE_HDR_TYPE_t *)calloc(1, 0x84);

	memcpy(stParam, param_ary[0], 0x84);
	s32Ret = MI_ISP_AE_SetHDR(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_AE_SetStrategy(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_AE_STRATEGY_TYPE_t *stParam = (MI_ISP_AE_STRATEGY_TYPE_t *)calloc(1, 0x128);

	memcpy(stParam, param_ary[0], 0x128);
	s32Ret = MI_ISP_AE_SetStrategy(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_AWB_SetAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_AWB_ATTR_TYPE_t *stParam = (MI_ISP_AWB_ATTR_TYPE_t *)calloc(1, 0x5c0);

	memcpy(stParam, param_ary[0], 0x5c0);
	s32Ret = MI_ISP_AWB_SetAttr(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_AWB_SetAttrEx(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_AWB_ATTR_EX_TYPE_t *stParam = (MI_ISP_AWB_ATTR_EX_TYPE_t *)calloc(1, 0x38);

	memcpy(stParam, param_ary[0], 0x38);
	s32Ret = MI_ISP_AWB_SetAttrEx(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_AWB_SetMultiLSAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_AWB_MULTILS_LS_TYPE_t *stParam = (MI_ISP_AWB_MULTILS_LS_TYPE_t *)calloc(1, 0x2c);

	memcpy(stParam, param_ary[0], 0x2c);
	s32Ret = MI_ISP_AWB_SetMultiLSAttr(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_AWB_SetCTCaliAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_AWB_CT_CALI_TYPE_t *stParam = (MI_ISP_AWB_CT_CALI_TYPE_t *)calloc(1, 0x54);

	memcpy(stParam, param_ary[0], 0x54);
	s32Ret = MI_ISP_AWB_SetCTCaliAttr(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetFPN(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_FPN_TYPE_t *stParam = (MI_ISP_IQ_FPN_TYPE_t *)calloc(1, 0x15c);

	memcpy(stParam, param_ary[0], 0x15c);
	s32Ret = MI_ISP_IQ_SetFPN(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetDynamicDP(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_DYNAMIC_DP_TYPE_t *stParam = (MI_ISP_IQ_DYNAMIC_DP_TYPE_t *)calloc(1, 0x2f4);

	memcpy(stParam, param_ary[0], 0x2f4);
	s32Ret = MI_ISP_IQ_SetDynamicDP(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetCrossTalk(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_CROSSTALK_TYPE_t *stParam = (MI_ISP_IQ_CROSSTALK_TYPE_t *)calloc(1, 0x70);

	memcpy(stParam, param_ary[0], 0x70);
	s32Ret = MI_ISP_IQ_SetCrossTalk(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetFalseColor(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_FALSECOLOR_TYPE_t *stParam = (MI_ISP_IQ_FALSECOLOR_TYPE_t *)calloc(1, 0x80);

	memcpy(stParam, param_ary[0], 0x80);
	s32Ret = MI_ISP_IQ_SetFalseColor(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetOBC(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_OBC_TYPE_t *stParam = (MI_ISP_IQ_OBC_TYPE_t *)calloc(1, 0x90);

	memcpy(stParam, param_ary[0], 0x90);
	s32Ret = MI_ISP_IQ_SetOBC(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetOBC_P1(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_OBC_TYPE_t *stParam = (MI_ISP_IQ_OBC_TYPE_t *)calloc(1, 0x90);

	memcpy(stParam, param_ary[0], 0x90);
	s32Ret = MI_ISP_IQ_SetOBC_P1(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetNRDeSpike(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_NRDESPIKE_TYPE_t *stParam = (MI_ISP_IQ_NRDESPIKE_TYPE_t *)calloc(1, 0xb4);

	memcpy(stParam, param_ary[0], 0xb4);
	s32Ret = MI_ISP_IQ_SetNRDeSpike(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetNRLuma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_NRLUMA_TYPE_t *stParam = (MI_ISP_IQ_NRLUMA_TYPE_t *)calloc(1, 0x3c0);

	memcpy(stParam, param_ary[0], 0x3c0);
	s32Ret = MI_ISP_IQ_SetNRLuma(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetNRChroma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_NRChroma_TYPE_t *stParam = (MI_ISP_IQ_NRChroma_TYPE_t *)calloc(1, 0x118);

	memcpy(stParam, param_ary[0], 0x118);
	s32Ret = MI_ISP_IQ_SetNRChroma(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetNR3D(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_NR3D_TYPE_t *stParam = (MI_ISP_IQ_NR3D_TYPE_t *)calloc(1, 0x5e0);

	memcpy(stParam, param_ary[0], 0x5e0);
	s32Ret = MI_ISP_IQ_SetNR3D(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetNR3D_P1(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_NR3D_P1_TYPE_t *stParam = (MI_ISP_IQ_NR3D_P1_TYPE_t *)calloc(1, 0x4b0);

	memcpy(stParam, param_ary[0], 0x4b0);
	s32Ret = MI_ISP_IQ_SetNR3D_P1(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetRGBMatrix(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_RGBMATRIX_TYPE_t *stParam = (MI_ISP_IQ_RGBMATRIX_TYPE_t *)calloc(1, 0x180);

	memcpy(stParam, param_ary[0], 0x180);
	s32Ret = MI_ISP_IQ_SetRGBMatrix(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetHSV(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_HSV_TYPE_t *stParam = (MI_ISP_IQ_HSV_TYPE_t *)calloc(1, 0xcec);

	memcpy(stParam, param_ary[0], 0xcec);
	s32Ret = MI_ISP_IQ_SetHSV(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetRGBGamma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_RGBGAMMA_TYPE_t *stParam = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)calloc(1, 0x6608);

	memcpy(stParam, param_ary[0], 0x6608);
	s32Ret = MI_ISP_IQ_SetRGBGamma(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetBrightness(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_BRIGHTNESS_TYPE_t *stParam = (MI_ISP_IQ_BRIGHTNESS_TYPE_t *)calloc(1, 0x4c);

	memcpy(stParam, param_ary[0], 0x4c);
	s32Ret = MI_ISP_IQ_SetBrightness(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetLightness(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_LIGHTNESS_TYPE_t *stParam = (MI_ISP_IQ_LIGHTNESS_TYPE_t *)calloc(1, 0x4c);

	memcpy(stParam, param_ary[0], 0x4c);
	s32Ret = MI_ISP_IQ_SetLightness(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetContrast(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_CONTRAST_TYPE_t *stParam = (MI_ISP_IQ_CONTRAST_TYPE_t *)calloc(1, 0x4c);

	memcpy(stParam, param_ary[0], 0x4c);
	s32Ret = MI_ISP_IQ_SetContrast(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetColorToGray(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_COLORTOGRAY_TYPE_t *stParam = (MI_ISP_IQ_COLORTOGRAY_TYPE_t *)calloc(1, 0x4);

	memcpy(stParam, param_ary[0], 0x4);
	s32Ret = MI_ISP_IQ_SetColorToGray(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetSharpness(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_SHARPNESS_TYPE_t *stParam = (MI_ISP_IQ_SHARPNESS_TYPE_t *)calloc(1, 0x3c0);

	memcpy(stParam, param_ary[0], 0x3c0);
	s32Ret = MI_ISP_IQ_SetSharpness(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetSaturation(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_SATURATION_TYPE_t *stParam = (MI_ISP_IQ_SATURATION_TYPE_t *)calloc(1, 0x1a0);

	memcpy(stParam, param_ary[0], 0x1a0);
	s32Ret = MI_ISP_IQ_SetSaturation(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetPFC(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_PFC_TYPE_t *stParam = (MI_ISP_IQ_PFC_TYPE_t *)calloc(1, 0x1c4);

	memcpy(stParam, param_ary[0], 0x1c4);
	s32Ret = MI_ISP_IQ_SetPFC(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetYUVGamma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_YUVGAMMA_TYPE_t *stParam = (MI_ISP_IQ_YUVGAMMA_TYPE_t *)calloc(1, 0x4408);

	memcpy(stParam, param_ary[0], 0x4408);
	s32Ret = MI_ISP_IQ_SetYUVGamma(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetWDR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_WDR_TYPE_t *stParam = (MI_ISP_IQ_WDR_TYPE_t *)calloc(1, 0x338);

	memcpy(stParam, param_ary[0], 0x338);
	s32Ret = MI_ISP_IQ_SetWDR(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetWDRCurveAdv(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_WDRCurveAdv_TYPE_t *stParam = (MI_ISP_IQ_WDRCurveAdv_TYPE_t *)calloc(1, 0x70);

	memcpy(stParam, param_ary[0], 0x70);
	s32Ret = MI_ISP_IQ_SetWDRCurveAdv(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetHDR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_HDR_TYPE_t *stParam = (MI_ISP_IQ_HDR_TYPE_t *)calloc(1, 0x15c);

	memcpy(stParam, param_ary[0], 0x15c);
	s32Ret = MI_ISP_IQ_SetHDR(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetCOLORTRANS(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_COLORTRANS_TYPE_t *stParam = (MI_ISP_IQ_COLORTRANS_TYPE_t *)calloc(1, 0x1c);

	memcpy(stParam, param_ary[0], 0x1c);
	s32Ret = MI_ISP_IQ_SetCOLORTRANS(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetRGBIR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_RGBIR_TYPE_t *stParam = (MI_ISP_IQ_RGBIR_TYPE_t *)calloc(1, 0x2f4);

	memcpy(stParam, param_ary[0], 0x2f4);
	s32Ret = MI_ISP_IQ_SetRGBIR(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetLSC(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_LSC_TYPE_t *stParam = (MI_ISP_IQ_LSC_TYPE_t *)calloc(1, 0x600);

	memcpy(stParam, param_ary[0], 0x600);
	s32Ret = MI_ISP_IQ_SetLSC(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetDefog(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_DEFOG_TYPE_t *stParam = (MI_ISP_IQ_DEFOG_TYPE_t *)calloc(1, 0x2c);

	memcpy(stParam, param_ary[0], 0x2c);
	s32Ret = MI_ISP_IQ_SetDefog(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetDeMosaic(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
	MI_S32 s32Ret = 0;
	MI_ISP_IQ_DEMOSAIC_TYPE_t *stParam = (MI_ISP_IQ_DEMOSAIC_TYPE_t *)calloc(1, 0x8);

	memcpy(stParam, param_ary[0], 0x8);
	s32Ret = MI_ISP_IQ_SetDEMOSAIC(Channel, stParam);
	free(stParam);
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetVersionInfo(MI_U32 Channel, MI_ISP_IQ_VERSION_INFO_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0xc;
	stIspApiHeader.u32CtrlID = 0x1001;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetParaInitStatus(MI_U32 Channel, MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x1002;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetFastMode(MI_U32 Channel, MI_ISP_IQ_FAST_MODE_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x1003;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetFastMode(MI_U32 Channel, MI_ISP_IQ_FAST_MODE_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x1003;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetColorToGray(MI_U32 Channel, MI_ISP_IQ_COLORTOGRAY_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x1004;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetColorToGray(MI_U32 Channel, MI_ISP_IQ_COLORTOGRAY_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x1004;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetContrast(MI_U32 Channel, MI_ISP_IQ_CONTRAST_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4c;
	stIspApiHeader.u32CtrlID = 0x1005;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetContrast(MI_U32 Channel, MI_ISP_IQ_CONTRAST_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4c;
	stIspApiHeader.u32CtrlID = 0x1005;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetLightness(MI_U32 Channel, MI_ISP_IQ_LIGHTNESS_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4c;
	stIspApiHeader.u32CtrlID = 0x1007;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetLightness(MI_U32 Channel, MI_ISP_IQ_LIGHTNESS_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4c;
	stIspApiHeader.u32CtrlID = 0x1007;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetBrightness(MI_U32 Channel, MI_ISP_IQ_BRIGHTNESS_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4c;
	stIspApiHeader.u32CtrlID = 0x1006;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetBrightness(MI_U32 Channel, MI_ISP_IQ_BRIGHTNESS_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4c;
	stIspApiHeader.u32CtrlID = 0x1006;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetRGBGamma(MI_U32 Channel, MI_ISP_IQ_RGBGAMMA_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x6608;
	stIspApiHeader.u32CtrlID = 0x1008;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetRGBGamma(MI_U32 Channel, MI_ISP_IQ_RGBGAMMA_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x6608;
	stIspApiHeader.u32CtrlID = 0x1008;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetYUVGamma(MI_U32 Channel, MI_ISP_IQ_YUVGAMMA_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4408;
	stIspApiHeader.u32CtrlID = 0x1009;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetYUVGamma(MI_U32 Channel, MI_ISP_IQ_YUVGAMMA_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4408;
	stIspApiHeader.u32CtrlID = 0x1009;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetSaturation(MI_U32 Channel, MI_ISP_IQ_SATURATION_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x1a0;
	stIspApiHeader.u32CtrlID = 0x100a;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetSaturation(MI_U32 Channel, MI_ISP_IQ_SATURATION_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x1a0;
	stIspApiHeader.u32CtrlID = 0x100a;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetDefog(MI_U32 Channel, MI_ISP_IQ_DEFOG_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x2c;
	stIspApiHeader.u32CtrlID = 0x100b;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetDefog(MI_U32 Channel, MI_ISP_IQ_DEFOG_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x2c;
	stIspApiHeader.u32CtrlID = 0x100b;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetRGBMatrix(MI_U32 Channel, MI_ISP_IQ_RGBMATRIX_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x180;
	stIspApiHeader.u32CtrlID = 0x100c;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetRGBMatrix(MI_U32 Channel, MI_ISP_IQ_RGBMATRIX_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x180;
	stIspApiHeader.u32CtrlID = 0x100c;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetFalseColor(MI_U32 Channel, MI_ISP_IQ_FALSECOLOR_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x80;
	stIspApiHeader.u32CtrlID = 0x100d;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetFalseColor(MI_U32 Channel, MI_ISP_IQ_FALSECOLOR_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x80;
	stIspApiHeader.u32CtrlID = 0x100d;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetNR3D(MI_U32 Channel, MI_ISP_IQ_NR3D_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x5e0;
	stIspApiHeader.u32CtrlID = 0x100e;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetNR3D(MI_U32 Channel, MI_ISP_IQ_NR3D_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x5e0;
	stIspApiHeader.u32CtrlID = 0x100e;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetNR3D_P1(MI_U32 Channel, MI_ISP_IQ_NR3D_P1_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4b0;
	stIspApiHeader.u32CtrlID = 0x1025;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetNR3D_P1(MI_U32 Channel, MI_ISP_IQ_NR3D_P1_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4b0;
	stIspApiHeader.u32CtrlID = 0x1025;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetNRDeSpike(MI_U32 Channel, MI_ISP_IQ_NRDESPIKE_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0xb4;
	stIspApiHeader.u32CtrlID = 0x100f;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetNRDeSpike(MI_U32 Channel, MI_ISP_IQ_NRDESPIKE_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0xb4;
	stIspApiHeader.u32CtrlID = 0x100f;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetNRLuma(MI_U32 Channel, MI_ISP_IQ_NRLUMA_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x3c0;
	stIspApiHeader.u32CtrlID = 0x1010;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetNRLuma(MI_U32 Channel, MI_ISP_IQ_NRLUMA_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x3c0;
	stIspApiHeader.u32CtrlID = 0x1010;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetNRChroma(MI_U32 Channel, MI_ISP_IQ_NRChroma_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x118;
	stIspApiHeader.u32CtrlID = 0x1011;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetNRChroma(MI_U32 Channel, MI_ISP_IQ_NRChroma_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x118;
	stIspApiHeader.u32CtrlID = 0x1011;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetSharpness(MI_U32 Channel, MI_ISP_IQ_SHARPNESS_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x3c0;
	stIspApiHeader.u32CtrlID = 0x1012;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetSharpness(MI_U32 Channel, MI_ISP_IQ_SHARPNESS_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x3c0;
	stIspApiHeader.u32CtrlID = 0x1012;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetCrossTalk(MI_U32 Channel, MI_ISP_IQ_CROSSTALK_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x70;
	stIspApiHeader.u32CtrlID = 0x1013;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetCrossTalk(MI_U32 Channel, MI_ISP_IQ_CROSSTALK_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x70;
	stIspApiHeader.u32CtrlID = 0x1013;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetOBC(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x90;
	stIspApiHeader.u32CtrlID = 0x1014;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetOBC(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x90;
	stIspApiHeader.u32CtrlID = 0x1014;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetOBC_P1(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x90;
	stIspApiHeader.u32CtrlID = 0x1015;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetOBC_P1(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x90;
	stIspApiHeader.u32CtrlID = 0x1015;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetWDR(MI_U32 Channel, MI_ISP_IQ_WDR_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x338;
	stIspApiHeader.u32CtrlID = 0x1016;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetWDR(MI_U32 Channel, MI_ISP_IQ_WDR_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x338;
	stIspApiHeader.u32CtrlID = 0x1016;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetWDRCurveAdv(MI_U32 Channel, MI_ISP_IQ_WDRCurveAdv_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x70;
	stIspApiHeader.u32CtrlID = 0x1026;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetWDRCurveAdv(MI_U32 Channel, MI_ISP_IQ_WDRCurveAdv_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x70;
	stIspApiHeader.u32CtrlID = 0x1026;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetDynamicDP(MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x2f4;
	stIspApiHeader.u32CtrlID = 0x1017;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetDynamicDP(MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x2f4;
	stIspApiHeader.u32CtrlID = 0x1017;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetHSV(MI_U32 Channel, MI_ISP_IQ_HSV_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0xcec;
	stIspApiHeader.u32CtrlID = 0x1018;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetHSV(MI_U32 Channel, MI_ISP_IQ_HSV_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0xcec;
	stIspApiHeader.u32CtrlID = 0x1018;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetRGBIR(MI_U32 Channel, MI_ISP_IQ_RGBIR_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x2f4;
	stIspApiHeader.u32CtrlID = 0x1019;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetRGBIR(MI_U32 Channel, MI_ISP_IQ_RGBIR_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x2f4;
	stIspApiHeader.u32CtrlID = 0x1019;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetFPN(MI_U32 Channel, MI_ISP_IQ_FPN_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x15c;
	stIspApiHeader.u32CtrlID = 0x101a;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetFPN(MI_U32 Channel, MI_ISP_IQ_FPN_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x15c;
	stIspApiHeader.u32CtrlID = 0x101a;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetPFC(MI_U32 Channel, MI_ISP_IQ_PFC_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x1c4;
	stIspApiHeader.u32CtrlID = 0x101b;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetPFC(MI_U32 Channel, MI_ISP_IQ_PFC_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x1c4;
	stIspApiHeader.u32CtrlID = 0x101b;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetDEMOSAIC(MI_U32 Channel, MI_ISP_IQ_DEMOSAIC_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x8;
	stIspApiHeader.u32CtrlID = 0x101c;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetDEMOSAIC(MI_U32 Channel, MI_ISP_IQ_DEMOSAIC_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x8;
	stIspApiHeader.u32CtrlID = 0x101c;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetR2Y(MI_U32 Channel, MI_ISP_IQ_R2Y_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x18;
	stIspApiHeader.u32CtrlID = 0x1027;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetR2Y(MI_U32 Channel, MI_ISP_IQ_R2Y_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x18;
	stIspApiHeader.u32CtrlID = 0x1027;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetCOLORTRANS(MI_U32 Channel, MI_ISP_IQ_COLORTRANS_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x1c;
	stIspApiHeader.u32CtrlID = 0x101d;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetCOLORTRANS(MI_U32 Channel, MI_ISP_IQ_COLORTRANS_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x1c;
	stIspApiHeader.u32CtrlID = 0x101d;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetHDR(MI_U32 Channel, MI_ISP_IQ_HDR_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x15c;
	stIspApiHeader.u32CtrlID = 0x101e;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetHDR(MI_U32 Channel, MI_ISP_IQ_HDR_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x15c;
	stIspApiHeader.u32CtrlID = 0x101e;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetEffect(MI_U32 Channel, MI_ISP_IQ_EFFECT_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_U32 au32Effect[22];
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = sizeof(au32Effect);
	stIspApiHeader.u32CtrlID = 0x101f;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, au32Effect);
	if (s32Ret != 0)
		return s32Ret;
	memcpy(au32Effect, data, 0x40);
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, au32Effect);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetEffect(MI_U32 Channel, MI_ISP_IQ_EFFECT_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_U32 au32Effect[22];
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = sizeof(au32Effect);
	stIspApiHeader.u32CtrlID = 0x101f;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, au32Effect);
	s32Ret = stIspApiHeader.s32Ret;
	if (s32Ret == 0)
		memcpy(data, au32Effect, 0x40);
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetEnSysMcnrMemory(MI_U32 Channel, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x1020;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetEnSysMcnrMemory(MI_U32 Channel, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x1020;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetLSC(MI_U32 Channel, MI_ISP_IQ_LSC_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x600;
	stIspApiHeader.u32CtrlID = 0x1021;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetLSC(MI_U32 Channel, MI_ISP_IQ_LSC_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x600;
	stIspApiHeader.u32CtrlID = 0x1021;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetIQMode(MI_U32 Channel, MI_ISP_IQ_PARAM_MODE_e *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x1022;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetIQMode(MI_U32 Channel, MI_ISP_IQ_PARAM_MODE_e *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x1022;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetIQind(MI_U32 Channel, MI_ISP_IQ_INDEX_e *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x2802;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_SetAPIBypassMode(MI_U32 Channel, MI_ISP_API_BYPASS_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x8;
	stIspApiHeader.u32CtrlID = 0x2803;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_IQ_GetAPIBypassMode(MI_U32 Channel, MI_ISP_API_BYPASS_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x8;
	stIspApiHeader.u32CtrlID = 0x2803;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetHistoWghtY(MI_U32 Channel, MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x208;
	stIspApiHeader.u32CtrlID = 0x1401;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_QueryExposureInfo(MI_U32 Channel, MI_ISP_AE_EXPO_INFO_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x23c;
	stIspApiHeader.u32CtrlID = 0x1402;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_SetEVComp(MI_U32 Channel, MI_ISP_AE_EV_COMP_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x8;
	stIspApiHeader.u32CtrlID = 0x1403;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetEVComp(MI_U32 Channel, MI_ISP_AE_EV_COMP_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x8;
	stIspApiHeader.u32CtrlID = 0x1403;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_SetExpoMode(MI_U32 Channel, MI_ISP_AE_MODE_TYPE_e *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x1404;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetExpoMode(MI_U32 Channel, MI_ISP_AE_MODE_TYPE_e *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x1404;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_SetManualExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x10;
	stIspApiHeader.u32CtrlID = 0x1405;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetManualExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x10;
	stIspApiHeader.u32CtrlID = 0x1405;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_SetManualShortExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x10;
	stIspApiHeader.u32CtrlID = 0x1412;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetManualShortExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x10;
	stIspApiHeader.u32CtrlID = 0x1412;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_SetState(MI_U32 Channel, MI_ISP_SM_STATE_TYPE_e *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x1406;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetState(MI_U32 Channel, MI_ISP_SM_STATE_TYPE_e *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x1406;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_SetTarget(MI_U32 Channel, MI_ISP_AE_INTP_LUT_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x84;
	stIspApiHeader.u32CtrlID = 0x1407;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetTarget(MI_U32 Channel, MI_ISP_AE_INTP_LUT_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x84;
	stIspApiHeader.u32CtrlID = 0x1407;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_SetConverge(MI_U32 Channel, MI_ISP_AE_CONV_CONDITON_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x28;
	stIspApiHeader.u32CtrlID = 0x1408;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetConverge(MI_U32 Channel, MI_ISP_AE_CONV_CONDITON_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x28;
	stIspApiHeader.u32CtrlID = 0x1408;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_SetExposureLimit(MI_U32 Channel, MI_ISP_AE_EXPO_LIMIT_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x20;
	stIspApiHeader.u32CtrlID = 0x1409;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetExposureLimit(MI_U32 Channel, MI_ISP_AE_EXPO_LIMIT_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x20;
	stIspApiHeader.u32CtrlID = 0x1409;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_SetPlainLongExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x104;
	stIspApiHeader.u32CtrlID = 0x140a;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetPlainLongExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x104;
	stIspApiHeader.u32CtrlID = 0x140a;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_SetPlainShortExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x104;
	stIspApiHeader.u32CtrlID = 0x140b;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetPlainShortExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x104;
	stIspApiHeader.u32CtrlID = 0x140b;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_SetWinWgtType(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x140c;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetWinWgtType(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x140c;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_SetWinWgt(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0xc04;
	stIspApiHeader.u32CtrlID = 0x140d;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetWinWgt(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0xc04;
	stIspApiHeader.u32CtrlID = 0x140d;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_SetFlicker(MI_U32 Channel, MI_ISP_AE_FLICKER_TYPE_e *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x140e;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetFlicker(MI_U32 Channel, MI_ISP_AE_FLICKER_TYPE_e *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x140e;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_SetStrategy(MI_U32 Channel, MI_ISP_AE_STRATEGY_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x128;
	stIspApiHeader.u32CtrlID = 0x140f;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetStrategy(MI_U32 Channel, MI_ISP_AE_STRATEGY_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x128;
	stIspApiHeader.u32CtrlID = 0x140f;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_SetRGBIRAE(MI_U32 Channel, MI_ISP_AE_RGBIR_AE_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x8;
	stIspApiHeader.u32CtrlID = 0x1410;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetRGBIRAE(MI_U32 Channel, MI_ISP_AE_RGBIR_AE_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x8;
	stIspApiHeader.u32CtrlID = 0x1410;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_SetHDR(MI_U32 Channel, MI_ISP_AE_HDR_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x84;
	stIspApiHeader.u32CtrlID = 0x1411;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetHDR(MI_U32 Channel, MI_ISP_AE_HDR_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x84;
	stIspApiHeader.u32CtrlID = 0x1411;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AWB_QueryInfo(MI_U32 Channel, MI_ISP_AWB_QUERY_INFO_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x14;
	stIspApiHeader.u32CtrlID = 0x1801;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AWB_SetAttr(MI_U32 Channel, MI_ISP_AWB_ATTR_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x5c0;
	stIspApiHeader.u32CtrlID = 0x1802;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AWB_GetAttr(MI_U32 Channel, MI_ISP_AWB_ATTR_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x5c0;
	stIspApiHeader.u32CtrlID = 0x1802;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AWB_SetAttrEx(MI_U32 Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x38;
	stIspApiHeader.u32CtrlID = 0x1803;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AWB_GetAttrEx(MI_U32 Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x38;
	stIspApiHeader.u32CtrlID = 0x1803;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AWB_SetMultiLSAttr(MI_U32 Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x2c;
	stIspApiHeader.u32CtrlID = 0x1804;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AWB_GetMultiLSAttr(MI_U32 Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x2c;
	stIspApiHeader.u32CtrlID = 0x1804;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AWB_SetCTWeight(MI_U32 Channel, MI_ISP_AWB_CT_WEIGHT_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x16;
	stIspApiHeader.u32CtrlID = 0x1805;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AWB_GetCTWeight(MI_U32 Channel, MI_ISP_AWB_CT_WEIGHT_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x16;
	stIspApiHeader.u32CtrlID = 0x1805;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AWB_SetCTCaliAttr(MI_U32 Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x54;
	stIspApiHeader.u32CtrlID = 0x2c03;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AWB_GetCTCaliAttr(MI_U32 Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x54;
	stIspApiHeader.u32CtrlID = 0x2c03;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AWB_GetCTStats(MI_U32 Channel, MI_ISP_AWB_CT_STATISTICS_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x5a04;
	stIspApiHeader.u32CtrlID = 0x2c04;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AWB_GetHWStats(MI_U32 Channel, MI_ISP_AWB_HW_STATISTICS_TYPE_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x8708;
	stIspApiHeader.u32CtrlID = 0x2e07;
	stIspApiHeader.u32Channel = Channel;


	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_API_CmdLoadCaliData(MI_U32 Channel, MI_ISP_CALI_ITEM_e eCaliItem, char *filepath)
{
	MI_S32 s32Ret = 0;
	MI_U32 BIN_BUF_MAX_LEN = 1024;
	char *bindata_buf = NULL;
	FILE *iqfp;

	iqfp = fopen(filepath, "rb");
	if (iqfp != NULL) {
		fseek(iqfp, 0, SEEK_END);
		BIN_BUF_MAX_LEN = ftell(iqfp);
		bindata_buf = calloc(BIN_BUF_MAX_LEN, 1);
		

		if (bindata_buf == NULL) {
			printf("[%s][%s] cannot load %s\n", "macaron/isp_api.c", __FUNCTION__, filepath);
			fclose(iqfp);
			return -1;
		}
		fseek(iqfp, 0, SEEK_SET);
		memset(bindata_buf, 0, BIN_BUF_MAX_LEN);
		fread(bindata_buf, 1, BIN_BUF_MAX_LEN, iqfp);
		printf("[%s] - Load %s : Data Size = %6d\n", __FUNCTION__, filepath, BIN_BUF_MAX_LEN);

		

		switch (eCaliItem) {
		case SS_CALI_ITEM_AWB: {
			MI_VPE_IspApiHeader_t stIspApiHeader;

			stIspApiHeader.u32HeadSize = 0x14;
			stIspApiHeader.u32DataLen = BIN_BUF_MAX_LEN;
			stIspApiHeader.u32CtrlID = 0x240f;
			stIspApiHeader.u32Channel = Channel;
			stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, bindata_buf);
			s32Ret = stIspApiHeader.s32Ret;
			break;
		}
		case SS_CALI_ITEM_OBC: {
			MI_VPE_IspApiHeader_t stIspApiHeader;

			stIspApiHeader.u32HeadSize = 0x14;
			stIspApiHeader.u32DataLen = BIN_BUF_MAX_LEN;
			stIspApiHeader.u32CtrlID = 0x2410;
			stIspApiHeader.u32Channel = Channel;
			stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, bindata_buf);
			s32Ret = stIspApiHeader.s32Ret;
			break;
		}
		case SS_CALI_ITEM_ALSC: {
			MI_VPE_IspApiHeader_t stIspApiHeader;

			stIspApiHeader.u32HeadSize = 0x14;
			stIspApiHeader.u32DataLen = BIN_BUF_MAX_LEN;
			stIspApiHeader.u32CtrlID = 0x2415;
			stIspApiHeader.u32Channel = Channel;
			stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, bindata_buf);
			s32Ret = stIspApiHeader.s32Ret;
			break;
		}
		default:
			printf("[%s:%d] eCaliItem is not support!\n", __FUNCTION__, 1570);
			s32Ret = -1;
			break;
		}
		if (bindata_buf) {
			free(bindata_buf);
			bindata_buf = NULL;
		}
	} else {
		s32Ret = -1;
		printf("[%s][%s] File path does not exist. %s not found!\n", "macaron/isp_api.c", __FUNCTION__, filepath);
	}
	if (iqfp) {
		fclose(iqfp);
		iqfp = NULL;
	}
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetAeHwAvgStats(MI_U32 Channel, MI_ISP_AE_HW_STATISTICS_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0xb408;
	stIspApiHeader.u32CtrlID = 0x2e01;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AWB_GetAwbHwAvgStats(MI_U32 Channel, MI_ISP_AWB_HW_STATISTICS_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x8708;
	stIspApiHeader.u32CtrlID = 0x2e07;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetHisto0HwStats(MI_U32 Channel, MI_ISP_HISTO_HW_STATISTICS_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x100;
	stIspApiHeader.u32CtrlID = 0x2e02;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_AE_GetHisto1HwStats(MI_U32 Channel, MI_ISP_HISTO_HW_STATISTICS_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x100;
	stIspApiHeader.u32CtrlID = 0x2e03;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_Enable(MI_U32 Channel, Cus3AEnable_t *data)
{
	MI_S32 s32Ret;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	printf("[%s] AE = %d, AWB = %d, AF = %d\n", __func__, data->bAE, data->bAWB, data->bAF);
	s32Ret = 0;
	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = sizeof(Cus3AEnable_t);
	stIspApiHeader.u32CtrlID = 0x2e08;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_GetAeInitStatus(MI_U32 Channel, CusAEInitParam_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x64;
	stIspApiHeader.u32CtrlID = 0x2e04;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_GetAeStatus(MI_U32 Channel, CusAEInfo_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x30;
	stIspApiHeader.u32CtrlID = 0x2e05;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_SetAeParam(MI_U32 Channel, CusAEResult_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x2c;
	stIspApiHeader.u32CtrlID = 0x2e06;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_GetAwbStatus(MI_U32 Channel, CusAWBInfo_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x1c;
	stIspApiHeader.u32CtrlID = 0x2e09;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_SetAwbParam(MI_U32 Channel, CusAWBResult_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x18;
	stIspApiHeader.u32CtrlID = 0x2e0a;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_SetAEWindowBlockNumber(MI_U32 Channel, MS_CUST_AE_WIN_BLOCK_NUM_TYPE_e *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x2e0b;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_SetAEHistogramWindow(MI_U32 Channel, CusAEHistWin_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0xa;
	stIspApiHeader.u32CtrlID = 0x2e12;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_SetAWBSampling(MI_U32 Channel, CusAWBSample_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0xc;
	stIspApiHeader.u32CtrlID = 0x2e0c;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_GetAFStats(MI_U32 Channel, CusAFStats_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x1b00;
	stIspApiHeader.u32CtrlID = 0x2e0d;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_SetAFWindow(MI_U32 Channel, CusAFWin_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x14;
	stIspApiHeader.u32CtrlID = 0x2e0e;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_GetAFWindow(MI_U32 Channel, CusAFWin_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x14;
	stIspApiHeader.u32CtrlID = 0x2e0e;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_SetAFFilter(MI_U32 Channel, CusAFFilter_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x24;
	stIspApiHeader.u32CtrlID = 0x2e0f;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_GetAFFilter(MI_U32 Channel, CusAFFilter_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x24;
	stIspApiHeader.u32CtrlID = 0x2e0f;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_SetAFFilterSq(MI_U32 Channel, CusAFFilterSq_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x34;
	stIspApiHeader.u32CtrlID = 0x2e10;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_GetAFFilterSq(MI_U32 Channel, CusAFFilterSq_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x34;
	stIspApiHeader.u32CtrlID = 0x2e10;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_SetAFRoiMode(MI_U32 Channel, CusAFRoiMode_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x8;
	stIspApiHeader.u32CtrlID = 0x2e11;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_GetAFRoiMode(MI_U32 Channel, CusAFRoiMode_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x8;
	stIspApiHeader.u32CtrlID = 0x2e11;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_GetImageResolution(MI_U32 Channel, CusImageResolution_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x10;
	stIspApiHeader.u32CtrlID = 0x2e13;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_EnableISPOutImage(MI_U32 Channel, CusISPOutImage_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x14;
	stIspApiHeader.u32CtrlID = 0x2e14;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_GetISPOutImageCount(MI_U32 Channel, MI_U32 *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x2e15;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_CUS3A_CaptureHdrRawImage(MI_U32 Channel, CusHdrRawImage_t *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x18;
	stIspApiHeader.u32CtrlID = 0x2e16;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_SetDebugLevel_AE(MI_U32 Channel, MI_S32 *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x3000;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_GetDebugLevel_AE(MI_U32 Channel, MI_S32 *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x3000;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_SetDebugLevel_AWB(MI_U32 Channel, MI_S32 *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x3001;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = 0;
	stIspApiHeader.s32Ret = MI_VPE_SetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}

MI_S32 MI_ISP_GetDebugLevel_AWB(MI_U32 Channel, MI_S32 *data)
{
	MI_S32 s32Ret = 0;
	MI_VPE_IspApiHeader_t stIspApiHeader;

	stIspApiHeader.u32HeadSize = 0x14;
	stIspApiHeader.u32DataLen = 0x4;
	stIspApiHeader.u32CtrlID = 0x3001;
	stIspApiHeader.u32Channel = Channel;
	stIspApiHeader.s32Ret = MI_VPE_GetIspApiData(&stIspApiHeader, data);
	s32Ret = stIspApiHeader.s32Ret;
	return s32Ret;
}
