#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/mman.h>
#include <sys/stat.h>

#include "mi_common.h"
#include "mi_common_debug.h"
#include "mi_isp.h"
#include "isp_binfile.h"

#define API_BIN_FILE_ID 0x6d65031c
#define ISP_CMD_PARAM_MAX 6

unsigned int mi_crc32(unsigned char *data, unsigned int len);

int call_MI_ISP_SetExposureAttr(char **param_ary, int param_num)
{
	ExpoAttr_t attr;

	memcpy(&attr, param_ary[0], sizeof(attr));

	return MI_ISP_SetExposureAttr(0, attr);
}

int call_MI_ISP_SetRGBIRExposureAttr(char **param_ary, int param_num)
{
	RGBIRExpoAttr_t attr;

	memcpy(&attr, param_ary[0], sizeof(attr));

	return MI_ISP_SetRGBIRExposureAttr(0, attr);
}

int call_MI_ISP_SetExposureStgyProp(char **paramArray, int param_num)
{
	U32 Strength;
	U32 Sensitivity;

	memcpy(&Strength, paramArray[0], sizeof(Strength));
	memcpy(&Sensitivity, paramArray[1], sizeof(Sensitivity));

	return MI_ISP_SetExposureStgyProp(0, Strength, Sensitivity);
}

int call_MI_ISP_SetWhiteBalanceAttr(char **param_ary, int param_num)
{
	WBAttr_t WBAttr;

	memcpy(&WBAttr, param_ary[0], sizeof(WBAttr));

	return MI_ISP_SetWhiteBalanceAttr(0, WBAttr);
}

int call_MI_ISP_SetWhiteBalanceAttrEX(char **paramArray, int param_num)
{
	WBAttrEX_t WBAttr_ex;

	memcpy(&WBAttr_ex, paramArray[0], sizeof(WBAttr_ex));

	return MI_ISP_SetWhiteBalanceAttrEX(0, WBAttr_ex);
}

int call_MI_ISP_SetBlackLevel(char **paramArray, int param_num)
{
	OBCAttr_t blackLevel;

	memcpy(&blackLevel, paramArray[0], sizeof(blackLevel));

	return MI_ISP_SetBlackLevel(0, blackLevel);
}

int call_MI_ISP_SetDP(char **paramArray, int param_num)
{
	DynamicDPAttr_t defectPixel;

	memcpy(&defectPixel, paramArray[0], sizeof(defectPixel));

	return MI_ISP_SetDP(0, defectPixel);
}

int call_MI_ISP_SetCrosstalk(char **paramArray, int param_num)
{
	CrosstalkAttr_t crosstalk;

	memcpy(&crosstalk, paramArray[0], sizeof(crosstalk));

	return MI_ISP_SetCrosstalk(0, crosstalk);
}

int call_MI_ISP_SetAntiFalseColor(char **paramArray, int param_num)
{
	FalseColorAttr_t falseColor;

	memcpy(&falseColor, paramArray[0], sizeof(falseColor));

	return MI_ISP_SetAntiFalseColor(0, falseColor);
}

int call_MI_ISP_SetAntiFalseColor_EX(char **paramArray, int param_num)
{
	FalseColorAttrEX_t falseColor;

	memcpy(&falseColor, paramArray[0], sizeof(falseColor));

	return MI_ISP_SetAntiFalseColor_EX(0, falseColor);
}

int call_MI_ISP_SetRGBIR(char **paramArray, int param_num)
{
	RGBIRAttr_t rgbAttr;

	memcpy(&rgbAttr, paramArray[0], sizeof(rgbAttr));

	return MI_ISP_SetRGBIR(0, rgbAttr);
}

int call_MI_ISP_SetCCM(char **paramArray, int param_num)
{
	RGBMatrixAttr_t RGBMatrix;

	memcpy(&RGBMatrix, paramArray[0], sizeof(RGBMatrix));

	return MI_ISP_SetCCM(0, RGBMatrix);
}

int call_MI_ISP_SetCCM_EX(char **paramArray, int param_num)
{
	RGBMatrixAttrEX_t RGBMatrix2;

	memcpy(&RGBMatrix2, paramArray[0], sizeof(RGBMatrix2));

	return MI_ISP_SetCCM_EX(0, RGBMatrix2);
}

int call_MI_ISP_SetSaturation(char **paramArray, int param_num)
{
	SaturationAttr_t saturation;

	memcpy(&saturation, paramArray[0], sizeof(saturation));

	return MI_ISP_SetSaturation(0, saturation);
}

int call_MI_ISP_SetColorToGray(char **paramArray, int param_num)
{
	ColorToGrayAttr_t ColorToGray;

	memcpy(&ColorToGray, paramArray[0], sizeof(ColorToGray));

	return MI_ISP_SetColorToGray(0, ColorToGray);
}

int call_MI_ISP_SetACM(char **paramArray, int param_num)
{
	ACMAttr_t ACMAttr;

	memcpy(&ACMAttr, paramArray[0], sizeof(ACMAttr));

	return MI_ISP_SetACM(0, ACMAttr);
}

int call_MI_ISP_SetHSV(char **paramArray, int param_num)
{
	HSVAttr_t HSVAttr;

	memcpy(&HSVAttr, paramArray[0], sizeof(HSVAttr));

	return MI_ISP_SetHSV(0, HSVAttr);
}

int call_MI_ISP_SetHSV_EX(char **paramArray, int param_num)
{
	HSVAttrEX_t HSVAttr2;

	memcpy(&HSVAttr2, paramArray[0], sizeof(HSVAttr2));

	return MI_ISP_SetHSV_EX(0, HSVAttr2);
}

int call_MI_ISP_SetGamma(char **paramArray, int param_num)
{
	GammaAttr_t Gamma;

	memcpy(&Gamma, paramArray[0], sizeof(Gamma));

	return MI_ISP_SetGamma(0, Gamma);
}

int call_MI_ISP_SetYUVGammaLut(char **paramArray, int param_num)
{
	YUVGammaLutAttr_t yuvGamma;

	memcpy(&yuvGamma, paramArray[0], sizeof(yuvGamma));

	return MI_ISP_SetYUVGammaLut(0, yuvGamma);
}

int call_MI_ISP_SetContrast(char **paramArray, int param_num)
{
	ContrastAttr_t contrast;

	memcpy(&contrast, paramArray[0], sizeof(contrast));

	return MI_ISP_SetContrast(0, contrast);
}

int call_MI_ISP_SetBrightness(char **paramArray, int param_num)
{
	BrightnessAttr_t brightness;

	memcpy(&brightness, paramArray[0], sizeof(brightness));

	return MI_ISP_SetBrightness(0, brightness);
}

int call_MI_ISP_SetLightness(char **paramArray, int param_num)
{
	LightnessAttr_t lightness;

	memcpy(&lightness, paramArray[0], sizeof(lightness));

	return MI_ISP_SetLightness(0, lightness);
}

int call_MI_ISP_SetSharpness(char **paramArray, int param_num)
{
	SharpnessAttr_t Sharpness;

	memcpy(&Sharpness, paramArray[0], sizeof(Sharpness));

	return MI_ISP_SetSharpness(0, Sharpness);
}

int call_MI_ISP_SetSharpness_EX(char **paramArray, int param_num)
{
	SharpnessAttrEX_t Sharpness;

	memcpy(&Sharpness, paramArray[0], sizeof(Sharpness));

	return MI_ISP_SetSharpness_EX(0, Sharpness);
}

int call_MI_ISP_SetNR2DBayer(char **paramArray, int param_num)
{
	NRBayerAttr_t NRBayer;

	memcpy(&NRBayer, paramArray[0], sizeof(NRBayer));

	return MI_ISP_SetNR2DBayer(0, NRBayer);
}

int call_MI_ISP_SetNRDeSpike(char **paramArray, int param_num)
{
	NRDeSpikeAttr_t NRDeSpike;

	memcpy(&NRDeSpike, paramArray[0], sizeof(NRDeSpike));

	return MI_ISP_SetNRDeSpike(0, NRDeSpike);
}

int call_MI_ISP_SetNRLuma(char **paramArray, int param_num)
{
	NRLumaAttr_t NRLuma;

	memcpy(&NRLuma, paramArray[0], sizeof(NRLuma));

	return MI_ISP_SetNRLuma(0, NRLuma);
}

int call_MI_ISP_SetNR3D(char **paramArray, int param_num)
{
	NR3DAttr_t NR3D;

	memcpy(&NR3D, paramArray[0], sizeof(NR3D));

	return MI_ISP_SetNR3D(0, NR3D);
}

int call_MI_ISP_SetNR3DBayer(char **paramArray, int param_num)
{
	BDNRAttr_t NR3D_B;

	memcpy(&NR3D_B, paramArray[0], sizeof(NR3D_B));

	return MI_ISP_SetNR3DBayer(0, NR3D_B);
}

int call_MI_ISP_SetDefog(char **paramArray, int param_num)
{
	DefogAttr_t Defog;

	memcpy(&Defog, paramArray[0], sizeof(Defog));

	return MI_ISP_SetDefog(0, Defog);
}

int call_MI_ISP_SetDRC(char **paramArray, int param_num)
{
	DRCAttr_t DRC;

	memcpy(&DRC, paramArray[0], sizeof(DRC));

	return MI_ISP_SetDRC(0, DRC);
}

int call_MI_ISP_SetWDR(char **paramArray, int param_num)
{
	WdrAttr_t WDR;

	memcpy(&WDR, paramArray[0], sizeof(WDR));

	return MI_ISP_SetWDR(0, WDR);
}

int call_MI_ISP_SetLSC(char **paramArray, int param_num)
{
	LscAttr_t lsc;

	memcpy(&lsc, paramArray[0], sizeof(lsc));

	return MI_ISP_SetLSC(0, lsc);
}

int call_MI_ISP_SetHDR16to12(char **paramArray, int param_num)
{
	Hdr16to12Attr_t HDR16to12;

	memcpy(&HDR16to12, paramArray[0], sizeof(HDR16to12));

	return MI_ISP_SetHDR16to12(0, HDR16to12);
}

int call_MI_ISP_SetColorTrans(char **paramArray, int param_num)
{
	ColortransAttr_t Colortrans;

	memcpy(&Colortrans, paramArray[0], sizeof(Colortrans));

	return MI_ISP_SetColorTrans(0, Colortrans);
}

int call_MI_ISP_WriteI2C(char **paramArray, int param_num)
{
	U32 SlaveAddr;
	U32 AddrWidth;
	U32 DataWidth;
	U32 I2CSpeed;
	U32 Addr;
	U32 Data;

	memcpy(&SlaveAddr, paramArray[0], sizeof(SlaveAddr));
	memcpy(&AddrWidth, paramArray[1], sizeof(AddrWidth));
	memcpy(&DataWidth, paramArray[2], sizeof(DataWidth));
	memcpy(&I2CSpeed, paramArray[3], sizeof(I2CSpeed));
	memcpy(&Addr, paramArray[4], sizeof(Addr));
	memcpy(&Data, paramArray[5], sizeof(Data));

	return MI_ISP_WriteI2C(SlaveAddr, AddrWidth, DataWidth, I2CSpeed, Addr, Data);
}

int call_MI_ISP_SetWBCT(char **paramArray, int param_num)
{
	AWBCTCaliAttr_t type;

	memcpy(&type, paramArray[0], sizeof(type));

	return MI_ISP_SetWBCT(0, type);
}

static excute_isp_cmd_ary isp_cmd_tbl[] = {
	{IQSERVER_CAMERA_CMD_SET_API, 0x1001, 1, sizeof(ExpoAttr_t), call_MI_ISP_SetExposureAttr},
	{IQSERVER_CAMERA_CMD_SET_API, 0x1030, 1, sizeof(RGBIRExpoAttr_t), call_MI_ISP_SetRGBIRExposureAttr},
	{IQSERVER_CAMERA_CMD_SET_API, 0x1002, 2, sizeof(U32), call_MI_ISP_SetExposureStgyProp},
	{IQSERVER_CAMERA_CMD_SET_API, 0x1004, 1, sizeof(WBAttr_t), call_MI_ISP_SetWhiteBalanceAttr},
	{IQSERVER_CAMERA_CMD_SET_API, 0x1005, 1, sizeof(WBAttrEX_t), call_MI_ISP_SetWhiteBalanceAttrEX},
	{IQSERVER_CAMERA_CMD_SET_API, 0x1007, 1, sizeof(OBCAttr_t), call_MI_ISP_SetBlackLevel},
	{IQSERVER_CAMERA_CMD_SET_API, 0x1008, 1, sizeof(DynamicDPAttr_t), call_MI_ISP_SetDP},
	{IQSERVER_CAMERA_CMD_SET_API, 0x1009, 1, sizeof(CrosstalkAttr_t), call_MI_ISP_SetCrosstalk},
	{IQSERVER_CAMERA_CMD_SET_API, 0x100a, 1, sizeof(FalseColorAttr_t), call_MI_ISP_SetAntiFalseColor},
	{IQSERVER_CAMERA_CMD_SET_API, 0x100b, 1, sizeof(FalseColorAttrEX_t), call_MI_ISP_SetAntiFalseColor_EX},
	{IQSERVER_CAMERA_CMD_SET_API, 0x100c, 1, sizeof(RGBIRAttr_t), call_MI_ISP_SetRGBIR},
	{IQSERVER_CAMERA_CMD_SET_API, 0x100d, 1, sizeof(RGBMatrixAttr_t), call_MI_ISP_SetCCM},
	{IQSERVER_CAMERA_CMD_SET_API, 0x102e, 1, sizeof(RGBMatrixAttrEX_t), call_MI_ISP_SetCCM_EX},
	{IQSERVER_CAMERA_CMD_SET_API, 0x100e, 1, sizeof(SaturationAttr_t), call_MI_ISP_SetSaturation},
	{IQSERVER_CAMERA_CMD_SET_API, 0x100f, 1, sizeof(ColorToGrayAttr_t), call_MI_ISP_SetColorToGray},
	{IQSERVER_CAMERA_CMD_SET_API, 0x1010, 1, sizeof(ACMAttr_t), call_MI_ISP_SetACM},
	{IQSERVER_CAMERA_CMD_SET_API, 0x1011, 1, sizeof(HSVAttr_t), call_MI_ISP_SetHSV},
	{IQSERVER_CAMERA_CMD_SET_API, 0x102f, 1, sizeof(HSVAttrEX_t), call_MI_ISP_SetHSV_EX},
	{IQSERVER_CAMERA_CMD_SET_API, 0x1012, 1, sizeof(GammaAttr_t), call_MI_ISP_SetGamma},
	{IQSERVER_CAMERA_CMD_SET_API, 0x1013, 1, sizeof(YUVGammaLutAttr_t), call_MI_ISP_SetYUVGammaLut},
	{IQSERVER_CAMERA_CMD_SET_API, 0x1014, 1, sizeof(ContrastAttr_t), call_MI_ISP_SetContrast},
	{IQSERVER_CAMERA_CMD_SET_API, 0x1015, 1, sizeof(BrightnessAttr_t), call_MI_ISP_SetBrightness},
	{IQSERVER_CAMERA_CMD_SET_API, 0x1016, 1, sizeof(LightnessAttr_t), call_MI_ISP_SetLightness},
	{IQSERVER_CAMERA_CMD_SET_API, 0x1017, 1, sizeof(SharpnessAttr_t), call_MI_ISP_SetSharpness},
	{IQSERVER_CAMERA_CMD_SET_API, 0x1018, 1, sizeof(SharpnessAttrEX_t), call_MI_ISP_SetSharpness_EX},
	{IQSERVER_CAMERA_CMD_SET_API, 0x1019, 1, sizeof(NRBayerAttr_t), call_MI_ISP_SetNR2DBayer},
	{IQSERVER_CAMERA_CMD_SET_API, 0x101a, 1, sizeof(NRDeSpikeAttr_t), call_MI_ISP_SetNRDeSpike},
	{IQSERVER_CAMERA_CMD_SET_API, 0x101b, 1, sizeof(NRLumaAttr_t), call_MI_ISP_SetNRLuma},
	{IQSERVER_CAMERA_CMD_SET_API, 0x101c, 1, sizeof(NR3DAttr_t), call_MI_ISP_SetNR3D},
	{IQSERVER_CAMERA_CMD_SET_API, 0x102b, 1, sizeof(BDNRAttr_t), call_MI_ISP_SetNR3DBayer},
	{IQSERVER_CAMERA_CMD_SET_API, 0x101d, 1, sizeof(DefogAttr_t), call_MI_ISP_SetDefog},
	{IQSERVER_CAMERA_CMD_SET_API, 0x101e, 1, sizeof(DRCAttr_t), call_MI_ISP_SetDRC},
	{IQSERVER_CAMERA_CMD_SET_API, 0x101f, 1, sizeof(WdrAttr_t), call_MI_ISP_SetWDR},
	{IQSERVER_CAMERA_CMD_SET_API, 0x1020, 1, sizeof(LscAttr_t), call_MI_ISP_SetLSC},
	{IQSERVER_CAMERA_CMD_SET_API, 0x102c, 1, sizeof(Hdr16to12Attr_t), call_MI_ISP_SetHDR16to12},
	{IQSERVER_CAMERA_CMD_SET_API, 0x102d, 1, sizeof(ColortransAttr_t), call_MI_ISP_SetColorTrans},
	{IQSERVER_CAMERA_CMD_SET_API, 0x2601, 6, sizeof(U32), call_MI_ISP_WriteI2C},
	{IQSERVER_CAMERA_CMD_SET_API, 0x20, 6, sizeof(U32), call_MI_ISP_WriteI2C},
	{IQSERVER_CAMERA_CMD_SET_API, 0x2603, 1, sizeof(AWBCTCaliAttr_t), call_MI_ISP_SetWBCT},
	{-1, 0xffff, 0, 0, NULL},
};

/*
 * param_buf: number of the function (16 bits), number of parameters (16 bits),
 * offset of each parameter (32 bits), parameters
 */
static int excute_isp_cmd_len(U32 cmd_type, char *param_buf, U32 len)
{
	int i;
	excute_isp_cmd_ary *cmd;
	U16 apiId;
	U16 paramNum;
	U32 *paramOffset = (U32 *)(param_buf + 4);
	char *paramArray[ISP_CMD_PARAM_MAX] = {0};
	U32 paramRoom[ISP_CMD_PARAM_MAX] = {0};
	U32 hdr_len;
	int ret = 0;

	if (len < 4) {
		LOG_ERROR(DBG_MODULE_ISP, "command is cut off\n");
		return -1;
	}
	apiId = *(U16 *)param_buf;
	paramNum = *(U16 *)(param_buf + 2);
	hdr_len = 4 + paramNum * 4;
	if (paramNum > ISP_CMD_PARAM_MAX || hdr_len > len) {
		LOG_ERROR(DBG_MODULE_ISP, "API ID=%d: wrong number of parameters %d\n", apiId, paramNum);
		return -1;
	}

	for (i = 0; i < paramNum; i++) {
		if (paramOffset[i] > len - hdr_len)
			continue;
		paramArray[i] = param_buf + paramOffset[i] + hdr_len;
		paramRoom[i] = len - hdr_len - paramOffset[i];
	}

	for (cmd = isp_cmd_tbl; cmd->callback != NULL; cmd++) {
		if (cmd->cmd_type == cmd_type && cmd->nAPIID == apiId) {
			for (i = 0; i < cmd->nParamNum; i++) {
				if (paramRoom[i] < cmd->nParamSize) {
					LOG_ERROR(DBG_MODULE_ISP, "API ID=%d: parameter %d is missing\n", apiId, i);
					return -1;
				}
			}
			ret = cmd->callback(paramArray, paramNum);
			if (ret == -1)
				LOG_ERROR(DBG_MODULE_ISP, "\nFailed !! API ID=%d ret = %d\n", cmd->nAPIID, ret);
		}
	}

	return ret;
}

int excute_isp_cmd(U32 cmd_type, char *param_buf)
{
	return excute_isp_cmd_len(cmd_type, param_buf, 0x7fffffff);
}

void dump_param_hdr(Param_hdr *param_hdr)
{
}

S32 isp_load_bin_file(char *filepath, unsigned int user_key)
{
	int ret = 0;
	int cmd_ret;
	int fd_from;
	struct stat stat_p;
	char *bindata_buf;
	APIBinFile_hdr file_hdr = {0};
	Param_hdr param_hdr = {0};
	char *p_packet;
	unsigned int magic_key;
	unsigned int datalen;
	U32 checksum;
	U32 ISPVersion;
	U16 iqmajor_version;
	U16 iqminor_version;
	U16 sdkmajor_version;
	U16 sdkminor_version;

	fd_from = open(filepath, O_RDONLY);
	if (fd_from == -1) {
		LOG_ERROR(DBG_MODULE_ISP, "Unable to open file:%s\n", filepath);
		LOG_ERROR(DBG_MODULE_ISP, "errno = %d\n", errno);
		return -1;
	}
	if (stat(filepath, &stat_p) == -1) {
		LOG_ERROR(DBG_MODULE_ISP, "get file stat failed\n");
		close(fd_from);
		return -1;
	}
	bindata_buf = mmap(NULL, stat_p.st_size, PROT_READ, MAP_SHARED, fd_from, 0);
	if (bindata_buf == MAP_FAILED) {
		LOG_ERROR(DBG_MODULE_ISP, "mmap error\n");
		ret = -1;
		goto end;
	}

	if (stat_p.st_size < (off_t)sizeof(file_hdr)) {
		LOG_ERROR(DBG_MODULE_ISP, "file is too short\n");
		ret = -1;
		goto end;
	}
	memcpy(&file_hdr, bindata_buf, sizeof(file_hdr));
	if (file_hdr.nFileID != API_BIN_FILE_ID) {
		LOG_ERROR(DBG_MODULE_ISP, "Failed to Compare File ID:0x%x\n", file_hdr.nFileID);
		ret = -1;
		goto end;
	}
	p_packet = bindata_buf + sizeof(file_hdr);
	magic_key = file_hdr.nMagicKey;
	datalen = file_hdr.nDataLen;
	checksum = file_hdr.nChecksum;
	if (datalen > stat_p.st_size - sizeof(file_hdr) || checksum != mi_crc32((unsigned char *)p_packet, datalen)) {
		LOG_ERROR(DBG_MODULE_ISP, "Failed to Compare Checksum:0x%x\n", checksum);
		ret = -1;
		goto end;
	}
	ISPVersion = file_hdr.nISPVer;
	iqmajor_version = ISPVersion >> 16;
	iqminor_version = ISPVersion & 0xffff;
	MI_ISP_GetIQVersionInfo(0, &sdkmajor_version, &sdkminor_version);
	LOG_INFO(DBG_MODULE_ISP, "[MAJOR]: ispversion(%d) in sdk, ispversion(%d) in binfile.\n", sdkmajor_version, iqmajor_version);
	LOG_INFO(DBG_MODULE_ISP, "[MINOR]: ispversion(%d) in sdk, ispversion(%d) in binfile.\n", sdkminor_version, iqminor_version);
	if (sdkmajor_version != iqmajor_version) {
		LOG_ERROR(DBG_MODULE_ISP, "ooooops,SDK & iqbinfile major version is not match.\n");
		ret = -1;
		goto end;
	}
	if (sdkminor_version != iqminor_version)
		LOG_WARNING(DBG_MODULE_ISP, "warning warning!!!SDK & iqbinfile minor version is not match.\n");
	if (user_key != 0 && user_key != magic_key) {
		LOG_ERROR(DBG_MODULE_ISP, "Key check failed!\n");
		LOG_ERROR(DBG_MODULE_ISP, "magic_key = %x , user key=%x \n", magic_key, user_key);
		ret = -1;
		goto end;
	}

	while (datalen != 0) {
		if (datalen < sizeof(param_hdr)) {
			LOG_ERROR(DBG_MODULE_ISP, "command is cut off\n");
			ret = -1;
			break;
		}
		memcpy(&param_hdr, p_packet, sizeof(param_hdr));
		dump_param_hdr(&param_hdr);
		if (param_hdr.nMagicKey != magic_key) {
			LOG_ERROR(DBG_MODULE_ISP, "Failed to Compare magic key:0x%x\n", magic_key);
			ret = -1;
			break;
		}
		p_packet += sizeof(U32) + sizeof(IQSERVER_CMD_HEADER);
		datalen -= sizeof(U32) + sizeof(IQSERVER_CMD_HEADER);
		if (param_hdr.cmdheader.CmdLen < 0 || param_hdr.cmdheader.CmdLen > datalen) {
			LOG_ERROR(DBG_MODULE_ISP, "wrong length of a command %d\n", param_hdr.cmdheader.CmdLen);
			ret = -1;
			break;
		}
		cmd_ret = excute_isp_cmd_len(param_hdr.cmdheader.CmdType, p_packet, param_hdr.cmdheader.CmdLen);
		if (ret == 0)
			ret = cmd_ret;
		p_packet += param_hdr.cmdheader.CmdLen;
		datalen -= param_hdr.cmdheader.CmdLen;
	}

end:
	close(fd_from);
	if (bindata_buf != MAP_FAILED)
		munmap(bindata_buf, stat_p.st_size);

	return ret;
}
