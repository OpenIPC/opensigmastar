#ifndef _IQSERVER_TYPE_H_
#define _IQSERVER_TYPE_H_

#define IQSERVER_PORT "9876"

typedef enum {
	CAMERA_CMD_SET = 0,
	CAMERA_CMD_GET = 1,
	CAMERA_CMD_SET_MODE = 2,
	CAMERA_CMD_GET_MODE = 3,
	CAMERA_CMD_GET_PIC = 4,
	CAMERA_CMD_SET_API = 5,
	CAMERA_CMD_GET_API = 6,
	CAMERA_CMD_UPLOAD_FILE = 7,
	CAMERA_CMD_DOWNLOAD_FILE = 8,
} CAMERA_EXT_CMD_TYPE;

typedef struct _IQ_CMD_HEADER_S {
	CAMERA_EXT_CMD_TYPE CmdType;
	int CmdLen;
} IQ_CMD_HEADER_S;

typedef enum _IQ_RESPONSE_CODE_E {
	IQ_RES_OK = 0,
	IQ_RES_ERROR = 1,
} IQ_RESPONSE_CODE_E;

typedef struct _IQ_CMD_RESPONSE_S {
	IQ_RESPONSE_CODE_E ResCode;
	int DataLen;
} IQ_CMD_RESPONSE_S;

/*
 * Data of CAMERA_CMD_SET_API, CAMERA_CMD_GET_API and of the file commands: number of the
 * function (16 bits), number of parameters (16 bits), offset of each parameter from the
 * end of this table (32 bits), parameters.
 */
#define IQ_PARAM_MAX 6

/* CAMERA_CMD_UPLOAD_FILE, CAMERA_CMD_DOWNLOAD_FILE */
#define FILE_ID_CALIBRATION_DATA 1
#define FILE_ID_XML_DATA 2

/* CAMERA_CMD_SET_API, CAMERA_CMD_GET_API */
#define ID_API_COMMON_I2C_ACCESS 0x0020
#define ID_API_COMMON_SENSOR_INFO 0x0021
#define ID_API_COMMON_OBCCALIB 0x0023
#define ID_API_COMMON_FILE_ID 100

#define ID_API_ISP_ExposureAttr 0x1001
#define ID_API_ISP_ExposureStgyProp 0x1002
#define ID_API_ISP_QueryExposureInfo 0x1003
#define ID_API_ISP_WhiteBalanceAttr 0x1004
#define ID_API_ISP_WhiteBalanceAttrEX 0x1005
#define ID_API_ISP_QueryWBInfo 0x1006
#define ID_API_ISP_BlackLevel 0x1007
#define ID_API_ISP_DP 0x1008
#define ID_API_ISP_Crosstalk 0x1009
#define ID_API_ISP_AntiFalseColor 0x100a
#define ID_API_ISP_AntiFalseColor_EX 0x100b
#define ID_API_ISP_RGBIR 0x100c
#define ID_API_ISP_CCM 0x100d
#define ID_API_ISP_Saturation 0x100e
#define ID_API_ISP_ColorToGray 0x100f
#define ID_API_ISP_ACM 0x1010
#define ID_API_ISP_HSV 0x1011
#define ID_API_ISP_Gamma 0x1012
#define ID_API_ISP_YUVGammaLut 0x1013
#define ID_API_ISP_Contrast 0x1014
#define ID_API_ISP_Brightness 0x1015
#define ID_API_ISP_Lightness 0x1016
#define ID_API_ISP_Sharpness 0x1017
#define ID_API_ISP_Sharpness_EX 0x1018
#define ID_API_ISP_NR2DBayer 0x1019
#define ID_API_ISP_NRDeSpike 0x101a
#define ID_API_ISP_NRLuma 0x101b
#define ID_API_ISP_NR3D 0x101c
#define ID_API_ISP_Defog 0x101d
#define ID_API_ISP_DRC 0x101e
#define ID_API_ISP_WDR 0x101f
#define ID_API_ISP_LSC 0x1020
#define ID_API_ISP_Exposure 0x1021
#define ID_API_ISP_IQMode 0x1022
#define ID_API_VENC_RcParamEx 0x1023
#define ID_API_VI_SensorFrameRate 0x1024
#define ID_API_VENC_Resolution 0x1025
#define ID_API_ISP_FPN 0x1026
#define ID_API_ISP_IQVersionInfo 0x1027
#define ID_API_ISP_AFWindow 0x1028
#define ID_API_ISP_AFFilter 0x1029
#define ID_API_ISP_QueryAFInfo 0x102a
#define ID_API_ISP_BDNRAttr 0x102b
#define ID_API_ISP_HDR16to12 0x102c
#define ID_API_ISP_ColorTransform 0x102d
#define ID_API_ISP_CCM_EX 0x102e
#define ID_API_ISP_HSV_EX 0x102f
#define ID_API_ISP_RGBIRExposureAttr 0x1030

#define ID_API_CALIBRATION_CaliBVAV 0x2001
#define ID_API_CALIBRATION_Apply 0x2002
#define ID_API_CALIBRATION_CaliData 0x2003
#define ID_API_CALIBRATION_CaliPath 0x2004
#define ID_API_CALIBRATION_CaliDBPath 0x2005
#define ID_API_CALIBRATION_CaliInfo 0x2006
#define ID_API_CALIBRATION_CaliAWB 0x2007
#define ID_API_CALIBRATION_CaliOB 0x2008
#define ID_API_CALIBRATION_CaliMinGain 0x2009
#define ID_API_CALIBRATION_CaliShutterLinearity 0x200a
#define ID_API_CALIBRATION_CaliGainLinearity 0x200b
#define ID_API_CALIBRATION_CaliDPC 0x200c
#define ID_API_CALIBRATION_CaliALSC 0x200d
#define ID_API_CALIBRATION_CaliFPN 0x200e

#define ID_API_MAINTOOL_SensorInfo 0x2301
#define ID_API_MAINTOOL_IQInd 0x2302
#define ID_API_MAINTOOL_ByPass 0x2303

#define ID_API_PLUGIN_I2C_ACCESS 0x2601
#define ID_API_PLUGIN_OBCCALIB 0x2602
#define ID_API_PLUGIN_WBCT 0x2603
#define ID_API_PLUGIN_AWBCTStats 0x2604
#define ID_API_PLUGIN_AWBHWStats 0x2605

#endif
