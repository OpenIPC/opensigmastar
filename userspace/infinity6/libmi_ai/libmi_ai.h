/*
 * Types, prototypes and globals of libmi_ai.so. Names and types are from a later
 * SigmaStar build of the library with debug information, corrected to this one.
 */
#ifndef LIBMI_AI_H
#define LIBMI_AI_H
#define HIDDEN __attribute__((visibility("hidden")))
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <dlfcn.h>
#include <stdbool.h>
#include <stdarg.h>
#include <sys/ioctl.h>
#include <sys/select.h>

struct MI_AI_AedConfig_s;
struct MI_AI_AedResult_s;
struct MI_AI_AencConfig_s;
struct MI_AI_ChnParam_s;
struct MI_AUDIO_Frame_s;
struct MI_AUDIO_AecFrame_s;
struct MI_AUDIO_Attr_s;
struct MI_AI_VqeConfig_s;
struct MI_AUDIO_SaveFileInfo_s;
struct stG726State_s;
struct MI_SYS_BufInfo_s;
struct _MI_AI_QueueInfo_s;
struct MI_SYS_FrameData_s;
struct MI_SYS_FrameIspInfo_s;
struct MI_SYS_WindowRect_s;
struct MI_SYS_RawData_s;
struct MI_SYS_MetaData_s;
struct MI_SYS_ChnPort_s;
struct _MI_AI_DevInfoUsr_s;
struct MI_AUDIO_I2sConfig_s;
struct _MI_AI_ChanInfoUsr_s;
struct MI_AUDIO_HpfConfig_s;
struct MI_AI_AecConfig_s;
struct MI_AUDIO_AnrConfig_s;
struct MI_AUDIO_AgcConfig_s;
struct AgcGainInfo_s;
struct MI_AUDIO_EqConfig_s;
struct MI_AUDIO_AencG711Config_s;
struct MI_AUDIO_AencG726Config_s;
struct MI_AI_SslInitAttr_s;
struct MI_AI_SslConfigAttr_s;
struct MI_AI_BfInitAttr_s;
struct MI_AI_BfConfigAttr_s;
struct MI_AUDIO_AecLibInfo_s;
struct MI_AUDIO_VqeLibInfo_s;
struct MI_AUDIO_SrcLibInfo_s;
struct MI_AUDIO_G711LibInfo_s;
struct MI_AUDIO_G726LibInfo_s;
struct MI_AUDIO_AedLibInfo_s;
struct MI_AUDIO_SslLibInfo_s;
struct MI_AUDIO_BfLibInfo_s;
struct MI_AI_DisableAed_s;
struct MI_AI_DisableAenc_s;
struct MI_AI_DisableChn_s;
struct MI_AI_DisableReSmp_s;
struct MI_AI_DisableVqe_s;
struct MI_AI_EnableAed_s;
struct MI_AI_EnableAenc_s;
struct MI_AI_EnableChn_s;
struct MI_AI_EnableReSmp_s;
struct MI_AI_EnableVqe_s;
struct MI_AI_GetChnParam_s;
struct MI_AI_ChnGainConfig_s;
struct MI_AI_GetPubAttr_s;
struct MI_AI_SetAedAttr_s;
struct MI_AI_SetAencAttr_s;
struct MI_AI_SetChnParam_s;
struct MI_AI_SetExtAecChn_s;
struct MI_AI_MuteChn_s;
struct MI_AI_SetPubAttr_s;
struct MI_AI_SetVqeAttr_s;
struct MI_AI_SetVqeVolume_s;
struct stBitStreamState_s;

typedef int MI_S32;
typedef MI_S32 MI_AUDIO_DEV;
typedef MI_S32 MI_AI_CHN;
typedef enum {
	E_MI_AUDIO_SAMPLE_RATE_8000 = 8000,
	E_MI_AUDIO_SAMPLE_RATE_11025 = 11025,
	E_MI_AUDIO_SAMPLE_RATE_12000 = 12000,
	E_MI_AUDIO_SAMPLE_RATE_16000 = 16000,
	E_MI_AUDIO_SAMPLE_RATE_22050 = 22050,
	E_MI_AUDIO_SAMPLE_RATE_24000 = 24000,
	E_MI_AUDIO_SAMPLE_RATE_32000 = 32000,
	E_MI_AUDIO_SAMPLE_RATE_44100 = 44100,
	E_MI_AUDIO_SAMPLE_RATE_48000 = 48000,
	E_MI_AUDIO_SAMPLE_RATE_96000 = 96000,
	E_MI_AUDIO_SAMPLE_RATE_INVALID = 96001,
} MI_AUDIO_SampleRate_e;
typedef struct MI_AI_AedConfig_s MI_AI_AedConfig_t;
typedef struct MI_AI_AedResult_s MI_AI_AedResult_t;
typedef struct MI_AI_AencConfig_s MI_AI_AencConfig_t;
typedef struct MI_AI_ChnParam_s MI_AI_ChnParam_t;
typedef struct MI_AUDIO_Frame_s MI_AUDIO_Frame_t;
typedef struct MI_AUDIO_AecFrame_s MI_AUDIO_AecFrame_t;
typedef unsigned char MI_BOOL;
typedef struct MI_AUDIO_Attr_s MI_AUDIO_Attr_t;
typedef struct MI_AI_VqeConfig_s MI_AI_VqeConfig_t;
typedef struct MI_AUDIO_SaveFileInfo_s MI_AUDIO_SaveFileInfo_t;
typedef MI_S32 MI_AO_CHN;
typedef struct stG726State_s stG726State_t;
enum MI_AI_DumpType_e {
	MI_AI_DUMP_SRC = 0,
	MI_AI_DUMP_AEC = 1,
	MI_AI_DUMP_VQE = 2,
	MI_AI_DUMP_RES = 3,
	MI_AI_DUMP_ENC = 4,
	MI_AI_DUMP_CHN = 5,
	MI_AI_DUMP_AED = 6,
	MI_AI_DUMP_SSL = 7,
	MI_AI_DUMP_BF = 8,
	MI_AI_DUMP_RES_FOR_VQE = 9,
};
typedef enum MI_AI_DumpType_e MI_AI_DumpType;
typedef struct MI_SYS_BufInfo_s MI_SYS_BufInfo_t;
typedef struct _MI_AI_QueueInfo_s _MI_AI_QueueInfo_t;
typedef enum {
	E_MI_AUDIO_AENC_TYPE_G711A = 0,
	E_MI_AUDIO_AENC_TYPE_G711U = 1,
	E_MI_AUDIO_AENC_TYPE_G726 = 2,
	E_MI_AUDIO_AENC_TYPE_INVALID = 3,
} MI_AUDIO_AencType_e;
typedef enum {
	E_MI_AUDIO_G726_MODE_16 = 0,
	E_MI_AUDIO_G726_MODE_24 = 1,
	E_MI_AUDIO_G726_MODE_32 = 2,
	E_MI_AUDIO_G726_MODE_40 = 3,
	E_MI_AUDIO_G726_MODE_INVALID = 4,
} MI_AUDIO_G726Mode_e;
typedef enum {
	SRC_8k_to_16k = 0,
	SRC_8k_to_32k = 1,
	SRC_8k_to_48k = 2,
	SRC_16k_to_8k = 3,
	SRC_16k_to_32k = 4,
	SRC_16k_to_48k = 5,
	SRC_32k_to_8k = 6,
	SRC_32k_to_16k = 7,
	SRC_32k_to_48k = 8,
	SRC_48k_to_8k = 9,
	SRC_48k_to_16k = 10,
	SRC_48k_to_32k = 11,
} SrcConversionMode;
typedef unsigned long long MI_U64;
typedef enum {
	E_MI_SYS_BUFDATA_RAW = 0,
	E_MI_SYS_BUFDATA_FRAME = 1,
	E_MI_SYS_BUFDATA_META = 2,
} MI_SYS_BufDataType_e;
typedef unsigned int MI_U32;
typedef struct MI_SYS_FrameData_s MI_SYS_FrameData_t;
typedef enum {
	E_MI_SYS_FRAME_TILE_MODE_NONE = 0,
	E_MI_SYS_FRAME_TILE_MODE_16x16 = 1,
	E_MI_SYS_FRAME_TILE_MODE_16x32 = 2,
	E_MI_SYS_FRAME_TILE_MODE_32x16 = 3,
	E_MI_SYS_FRAME_TILE_MODE_32x32 = 4,
	E_MI_SYS_FRAME_TILE_MODE_MAX = 5,
} MI_SYS_FrameTileMode_e;
typedef enum {
	E_MI_SYS_PIXEL_FRAME_YUV422_YUYV = 0,
	E_MI_SYS_PIXEL_FRAME_ARGB8888 = 1,
	E_MI_SYS_PIXEL_FRAME_ABGR8888 = 2,
	E_MI_SYS_PIXEL_FRAME_BGRA8888 = 3,
	E_MI_SYS_PIXEL_FRAME_RGB565 = 4,
	E_MI_SYS_PIXEL_FRAME_ARGB1555 = 5,
	E_MI_SYS_PIXEL_FRAME_ARGB4444 = 6,
	E_MI_SYS_PIXEL_FRAME_I2 = 7,
	E_MI_SYS_PIXEL_FRAME_I4 = 8,
	E_MI_SYS_PIXEL_FRAME_I8 = 9,
	E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 = 10,
	E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 = 11,
	E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 = 12,
	E_MI_SYS_PIXEL_FRAME_YUV_MST_420 = 13,
	E_MI_SYS_PIXEL_FRAME_YUV422_UYVY = 14,
	E_MI_SYS_PIXEL_FRAME_YUV422_YVYU = 15,
	E_MI_SYS_PIXEL_FRAME_YUV422_VYUY = 16,
	E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE1_H264 = 17,
	E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE2_H265 = 18,
	E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE3_H265 = 19,
	E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE = 20,
	E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM = 79,
	E_MI_SYS_PIXEL_FRAME_RGB888 = 80,
	E_MI_SYS_PIXEL_FRAME_BGR888 = 81,
	E_MI_SYS_PIXEL_FRAME_FORMAT_MAX = 82,
} MI_SYS_PixelFormat_e;
typedef enum {
	E_MI_SYS_COMPRESS_MODE_NONE = 0,
	E_MI_SYS_COMPRESS_MODE_SEG = 1,
	E_MI_SYS_COMPRESS_MODE_LINE = 2,
	E_MI_SYS_COMPRESS_MODE_FRAME = 3,
	E_MI_SYS_COMPRESS_MODE_BUTT = 4,
} MI_SYS_CompressMode_e;
typedef enum {
	E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE = 0,
	E_MI_SYS_FRAME_SCAN_MODE_INTERLACE = 1,
	E_MI_SYS_FRAME_SCAN_MODE_MAX = 2,
} MI_SYS_FrameScanMode_e;
typedef enum {
	E_MI_SYS_FIELDTYPE_NONE = 0,
	E_MI_SYS_FIELDTYPE_TOP = 1,
	E_MI_SYS_FIELDTYPE_BOTTOM = 2,
	E_MI_SYS_FIELDTYPE_BOTH = 3,
	E_MI_SYS_FIELDTYPE_NUM = 4,
} MI_SYS_FieldType_e;
typedef enum {
	REALTIME_FRAME_DATA = 0,
	RINGBUF_FRAME_DATA = 1,
	NORMAL_FRAME_DATA = 2,
} MI_SYS_FrameData_PhySignalType;
typedef unsigned short MI_U16;
typedef unsigned long long MI_PHY;
typedef struct MI_SYS_FrameIspInfo_s MI_SYS_FrameIspInfo_t;
typedef enum {
	E_MI_SYS_FRAME_ISP_INFO_TYPE_NONE = 0,
	E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT = 1,
} MI_SYS_FrameIspInfoType_e;
struct MI_SYS_FrameIspInfo_s {
	MI_SYS_FrameIspInfoType_e eType;
	union {
		MI_U32 u32GlobalGradient;
	} uIspInfo;
};
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;
struct MI_SYS_WindowRect_s {
	MI_U16 u16X;
	MI_U16 u16Y;
	MI_U16 u16Width;
	MI_U16 u16Height;
};
struct MI_SYS_FrameData_s {
	MI_SYS_FrameTileMode_e eTileMode;
	MI_SYS_PixelFormat_e ePixelFormat;
	MI_SYS_CompressMode_e eCompressMode;
	MI_SYS_FrameScanMode_e eFrameScanMode;
	MI_SYS_FieldType_e eFieldType;
	MI_SYS_FrameData_PhySignalType ePhylayoutType;
	MI_U16 u16Width;
	MI_U16 u16Height;
	void *pVirAddr[3];
	MI_PHY phyAddr[3];
	MI_U32 u32Stride[3];
	MI_U32 u32BufSize;
	MI_U16 u16RingBufStartLine;
	MI_U16 u16RingBufRealTotalHeight;
	MI_SYS_FrameIspInfo_t stFrameIspInfo;
};
typedef struct MI_SYS_RawData_s MI_SYS_RawData_t;
struct MI_SYS_RawData_s {
	void *pVirAddr;
	MI_PHY phyAddr;
	MI_U32 u32BufSize;
	MI_U32 u32ContentSize;
	MI_BOOL bEndOfFrame;
	MI_U64 u64SeqNum;
};
typedef struct MI_SYS_MetaData_s MI_SYS_MetaData_t;
typedef enum {
	E_MI_MODULE_ID_IVE = 0,
	E_MI_MODULE_ID_VDF = 1,
	E_MI_MODULE_ID_VENC = 2,
	E_MI_MODULE_ID_RGN = 3,
	E_MI_MODULE_ID_AI = 4,
	E_MI_MODULE_ID_AO = 5,
	E_MI_MODULE_ID_VIF = 6,
	E_MI_MODULE_ID_VPE = 7,
	E_MI_MODULE_ID_VDEC = 8,
	E_MI_MODULE_ID_SYS = 9,
	E_MI_MODULE_ID_FB = 10,
	E_MI_MODULE_ID_HDMI = 11,
	E_MI_MODULE_ID_DIVP = 12,
	E_MI_MODULE_ID_GFX = 13,
	E_MI_MODULE_ID_VDISP = 14,
	E_MI_MODULE_ID_DISP = 15,
	E_MI_MODULE_ID_OS = 16,
	E_MI_MODULE_ID_IAE = 17,
	E_MI_MODULE_ID_MD = 18,
	E_MI_MODULE_ID_OD = 19,
	E_MI_MODULE_ID_SHADOW = 20,
	E_MI_MODULE_ID_WARP = 21,
	E_MI_MODULE_ID_UAC = 22,
	E_MI_MODULE_ID_LDC = 23,
	E_MI_MODULE_ID_SD = 24,
	E_MI_MODULE_ID_PANEL = 25,
	E_MI_MODULE_ID_CIPHER = 26,
	E_MI_MODULE_ID_SNR = 27,
	E_MI_MODULE_ID_WLAN = 28,
	E_MI_MODULE_ID_IPU = 29,
	E_MI_MODULE_ID_MIPITX = 30,
	E_MI_MODULE_ID_GYRO = 31,
	E_MI_MODULE_ID_MAX = 32,
} MI_ModuleId_e;
struct MI_SYS_MetaData_s {
	void *pVirAddr;
	MI_PHY phyAddr;
	MI_U32 u32Size;
	MI_U32 u32ExtraData;
	MI_ModuleId_e eDataFromModule;
};
struct MI_SYS_BufInfo_s {
	MI_U64 u64Pts;
	MI_U64 u64SidebandMsg;
	MI_SYS_BufDataType_e eBufType;
	MI_BOOL bEndOfStream;
	MI_BOOL bUsrBuf;
	MI_U32 u32SequenceNumber;
	MI_BOOL bDrop;
	union {
		MI_SYS_FrameData_t stFrameData;
		MI_SYS_RawData_t stRawData;
		MI_SYS_MetaData_t stMetaData;
	};
};
typedef unsigned char MI_U8;
typedef struct MI_SYS_ChnPort_s MI_SYS_ChnPort_t;
typedef MI_S32 MI_SYS_BUF_HANDLE;
typedef enum {
	MI_DBG_NONE = 0,
	MI_DBG_ERR = 1,
	MI_DBG_WRN = 2,
	MI_DBG_API = 3,
	MI_DBG_KMSG = 4,
	MI_DBG_INFO = 5,
	MI_DBG_DEBUG = 6,
	MI_DBG_TRACE = 7,
	MI_DBG_ALL = 8,
} MI_DBG_LEVEL_e;
typedef struct _MI_AI_DevInfoUsr_s _MI_AI_DevInfoUsr_t;
typedef enum {
	E_MI_AUDIO_BIT_WIDTH_16 = 0,
	E_MI_AUDIO_BIT_WIDTH_24 = 1,
	E_MI_AUDIO_BIT_WIDTH_MAX = 2,
} MI_AUDIO_BitWidth_e;
typedef enum {
	E_MI_AUDIO_MODE_I2S_MASTER = 0,
	E_MI_AUDIO_MODE_I2S_SLAVE = 1,
	E_MI_AUDIO_MODE_TDM_MASTER = 2,
	E_MI_AUDIO_MODE_TDM_SLAVE = 3,
	E_MI_AUDIO_MODE_MAX = 4,
} MI_AUDIO_Mode_e;
typedef enum {
	E_MI_AUDIO_SOUND_MODE_MONO = 0,
	E_MI_AUDIO_SOUND_MODE_STEREO = 1,
	E_MI_AUDIO_SOUND_MODE_QUEUE = 2,
	E_MI_AUDIO_SOUND_MODE_MAX = 3,
} MI_AUDIO_SoundMode_e;
typedef struct MI_AUDIO_I2sConfig_s MI_AUDIO_I2sConfig_t;
typedef enum {
	E_MI_AUDIO_I2S_FMT_I2S_MSB = 0,
	E_MI_AUDIO_I2S_FMT_LEFT_JUSTIFY_MSB = 1,
} MI_AUDIO_I2sFmt_e;
typedef enum {
	E_MI_AUDIO_I2S_MCLK_0 = 0,
	E_MI_AUDIO_I2S_MCLK_12_288M = 1,
	E_MI_AUDIO_I2S_MCLK_16_384M = 2,
	E_MI_AUDIO_I2S_MCLK_18_432M = 3,
	E_MI_AUDIO_I2S_MCLK_24_576M = 4,
	E_MI_AUDIO_I2S_MCLK_24M = 5,
	E_MI_AUDIO_I2S_MCLK_48M = 6,
} MI_AUDIO_I2sMclk_e;
struct MI_AUDIO_I2sConfig_s {
	MI_AUDIO_I2sFmt_e eFmt;
	MI_AUDIO_I2sMclk_e eMclk;
	MI_BOOL bSyncClock;
};
struct MI_AUDIO_Attr_s {
	MI_AUDIO_SampleRate_e eSamplerate;
	MI_AUDIO_BitWidth_e eBitwidth;
	MI_AUDIO_Mode_e eWorkmode;
	MI_AUDIO_SoundMode_e eSoundmode;
	MI_U32 u32FrmNum;
	MI_U32 u32PtNumPerFrm;
	MI_U32 u32CodecChnCnt;
	MI_U32 u32ChnCnt;
	union {
		MI_AUDIO_I2sConfig_t stI2sConfig;
	} WorkModeSetting;
};
typedef struct _MI_AI_ChanInfoUsr_s _MI_AI_ChanInfoUsr_t;
struct MI_AUDIO_SaveFileInfo_s {
	MI_BOOL bCfg;
	MI_U8 szFilePath[256];
	MI_U32 u32FileSize;
};
typedef void *SRC_HANDLE;
struct _MI_AI_QueueInfo_s {
	MI_S32 s32Front;
	MI_S32 s32Rear;
	MI_S32 s32Max;
	MI_S32 s32Size;
	MI_U8 *pu8Buff;
};
typedef struct MI_AUDIO_HpfConfig_s MI_AUDIO_HpfConfig_t;
typedef enum {
	E_MI_AUDIO_ALGORITHM_MODE_DEFAULT = 0,
	E_MI_AUDIO_ALGORITHM_MODE_USER = 1,
	E_MI_AUDIO_ALGORITHM_MODE_MUSIC = 2,
	E_MI_AUDIO_ALGORITHM_MODE_INVALID = 3,
} MI_AUDIO_AlgorithmMode_e;
typedef enum {
	E_MI_AUDIO_HPF_FREQ_80 = 80,
	E_MI_AUDIO_HPF_FREQ_120 = 120,
	E_MI_AUDIO_HPF_FREQ_150 = 150,
	E_MI_AUDIO_HPF_FREQ_INVALID = 151,
} MI_AUDIO_HpfFreq_e;
struct MI_AUDIO_HpfConfig_s {
	MI_AUDIO_AlgorithmMode_e eMode;
	MI_AUDIO_HpfFreq_e eHpfFreq;
};
typedef struct MI_AI_AecConfig_s MI_AI_AecConfig_t;
typedef short MI_S16;
struct MI_AI_AecConfig_s {
	MI_BOOL bComfortNoiseEnable;
	MI_S16 s16DelaySample;
	MI_U32 u32AecSupfreq[6];
	MI_U32 u32AecSupIntensity[7];
	MI_S32 s32Reserved;
};
typedef struct MI_AUDIO_AnrConfig_s MI_AUDIO_AnrConfig_t;
typedef enum {
	E_MI_AUDIO_NR_SPEED_LOW = 0,
	E_MI_AUDIO_NR_SPEED_MID = 1,
	E_MI_AUDIO_NR_SPEED_HIGH = 2,
} MI_AUDIO_NrSpeed_e;
struct MI_AUDIO_AnrConfig_s {
	MI_AUDIO_AlgorithmMode_e eMode;
	MI_U32 u32NrIntensity;
	MI_U32 u32NrSmoothLevel;
	MI_AUDIO_NrSpeed_e eNrSpeed;
};
typedef struct MI_AUDIO_AgcConfig_s MI_AUDIO_AgcConfig_t;
typedef struct AgcGainInfo_s AgcGainInfo_t;
struct AgcGainInfo_s {
	MI_S32 s32GainMax;
	MI_S32 s32GainMin;
	MI_S32 s32GainInit;
};
struct MI_AUDIO_AgcConfig_s {
	MI_AUDIO_AlgorithmMode_e eMode;
	AgcGainInfo_t stAgcGainInfo;
	MI_U32 u32DropGainMax;
	MI_U32 u32AttackTime;
	MI_U32 u32ReleaseTime;
	MI_S16 s16Compression_ratio_input[5];
	MI_S16 s16Compression_ratio_output[5];
	MI_S32 s32TargetLevelDb;
	MI_S32 s32NoiseGateDb;
	MI_U32 u32NoiseGateAttenuationDb;
};
typedef struct MI_AUDIO_EqConfig_s MI_AUDIO_EqConfig_t;
struct MI_AUDIO_EqConfig_s {
	MI_AUDIO_AlgorithmMode_e eMode;
	MI_S16 s16EqGainDb[129];
};
struct MI_AI_VqeConfig_s {
	MI_BOOL bHpfOpen;
	MI_BOOL bAecOpen;
	MI_BOOL bAnrOpen;
	MI_BOOL bAgcOpen;
	MI_BOOL bEqOpen;
	MI_S32 s32WorkSampleRate;
	MI_S32 s32FrameSample;
	MI_AUDIO_HpfConfig_t stHpfCfg;
	MI_AI_AecConfig_t stAecCfg;
	MI_AUDIO_AnrConfig_t stAnrCfg;
	MI_AUDIO_AgcConfig_t stAgcCfg;
	MI_AUDIO_EqConfig_t stEqCfg;
};
typedef void *APC_HANDLE;
typedef void *AEC_HANDLE;
typedef struct MI_AUDIO_AencG711Config_s MI_AUDIO_AencG711Config_t;
struct MI_AUDIO_AencG711Config_s {
	MI_AUDIO_SampleRate_e eSamplerate;
	MI_AUDIO_SoundMode_e eSoundmode;
};
typedef struct MI_AUDIO_AencG726Config_s MI_AUDIO_AencG726Config_t;
struct MI_AUDIO_AencG726Config_s {
	MI_AUDIO_SampleRate_e eSamplerate;
	MI_AUDIO_SoundMode_e eSoundmode;
	MI_AUDIO_G726Mode_e eG726Mode;
};
struct MI_AI_AencConfig_s {
	MI_AUDIO_AencType_e eAencType;
	union {
		MI_AUDIO_AencG711Config_t stAencG711Cfg;
		MI_AUDIO_AencG726Config_t stAencG726Cfg;
	};
};
typedef void *MI_AED_HANDLE;
typedef enum {
	E_MI_AUDIO_AED_SEN_LOW = 0,
	E_MI_AUDIO_AED_SEN_MID = 1,
	E_MI_AUDIO_AED_SEN_HIGH = 2,
	E_MI_AUDIO_AED_SEN_INVALID = 3,
} MI_AUDIO_AedSensitivity_e;
struct MI_AI_AedConfig_s {
	MI_BOOL bEnableNr;
	MI_AUDIO_AedSensitivity_e eSensitivity;
	MI_S32 s32OperatingPoint;
	MI_S32 s32VadThresholdDb;
	MI_S32 s32LsdThresholdDb;
};
typedef struct MI_AI_SslInitAttr_s MI_AI_SslInitAttr_t;
struct MI_AI_SslInitAttr_s {
	MI_U32 u32MicDistance;
	MI_BOOL bBfMode;
};
typedef struct MI_AI_SslConfigAttr_s MI_AI_SslConfigAttr_t;
struct MI_AI_SslConfigAttr_s {
	MI_S32 s32Temperature;
	MI_S32 s32NoiseGateDbfs;
	MI_S32 s32DirectionFrameNum;
};
typedef void *SSL_HANDLE;
typedef struct MI_AI_BfInitAttr_s MI_AI_BfInitAttr_t;
struct MI_AI_BfInitAttr_s {
	MI_U32 u32MicDistance;
	MI_U32 u32ChanCnt;
};
typedef struct MI_AI_BfConfigAttr_s MI_AI_BfConfigAttr_t;
typedef float MI_FLOAT;
struct MI_AI_BfConfigAttr_s {
	MI_S32 s32Temperature;
	MI_S32 s32NoiseGateDbfs;
	MI_S32 s32NoiseSupressionMode;
	MI_S32 s32NoiseEstimation;
	MI_FLOAT outputGain;
};
typedef void *BF_HANDLE;
typedef unsigned int u32;
typedef struct {
	u32 nPriv[20];
} CamOsRwsem_t;
_Static_assert(sizeof(CamOsRwsem_t) == 80, "CamOsRwsem_t");
struct _MI_AI_ChanInfoUsr_s {
	MI_BOOL bChanEnable;
	MI_BOOL bPortEnable;
	MI_S32 s32ChnId;
	MI_S32 s32OutputPortId;
	MI_BOOL bResampleEnable;		/* 0x00c */
	MI_AUDIO_SampleRate_e eOutResampleRate;
	MI_BOOL bVqeEnable;			/* 0x014 */
	MI_BOOL bVqeAttrSet;
	MI_S32 s32VolumeDb;			/* 0x018 */
	MI_AI_VqeConfig_t stAiVqeConfig;	/* 0x01c */
	MI_AUDIO_SaveFileInfo_t stSaveFileInfo;	/* 0x1c4 */
	MI_SYS_BUF_HANDLE hBufHandle;		/* 0x2cc */
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
	void *pVirbk;
	SRC_HANDLE hSrcHandle;			/* 0x2dc */
	void *pSrcWorkingBuf;
	APC_HANDLE hApcHandle;
	void *pApcWorkingBuf;
	AEC_HANDLE hAecHandle;
	void *pAecWorkingBuf;
	/* 0x2f8: MI_AI_DisableChn clears it and nothing else touches it. */
	MI_U64 u64Unknown0;
	/* 0x300: "Previous pts" in the log of MI_AI_GetFrame. */
	MI_U64 u64PreviousPts;
	MI_U8 au8Unknown1[1];			/* 0x308 */
	MI_BOOL bAencAttrSet;
	MI_BOOL bAencEnable;
	MI_AI_AencConfig_t stAiAencConfig;	/* 0x30c */
	MI_AED_HANDLE hAedHandle;		/* 0x31c */
	MI_BOOL bAedAttrSet;
	MI_BOOL bAedEnable;
	MI_AI_AedConfig_t stAiAedConfig;	/* 0x324 */
	MI_BOOL bAcousticEventDetected;		/* 0x338 */
	MI_BOOL bLoudSoundDetected;
	_MI_AI_QueueInfo_t stSrcQueue;		/* 0x33c */
	_MI_AI_QueueInfo_t stAecQueue;
	_MI_AI_QueueInfo_t stAecRefQueue;
	_MI_AI_QueueInfo_t stApcQuque;
	_MI_AI_QueueInfo_t stAencQueue;
	_MI_AI_QueueInfo_t stAedQueue;
	_MI_AI_QueueInfo_t stChnQueue;
	stG726State_t *hG726Handle;		/* 0x3c8 */
	MI_U8 *pu8InputBuff;
	MI_U8 *pu8OutputBuff;
	MI_U8 *pu8ChnBuff;
	MI_U8 au8Unknown2[4];			/* 0x3d8 */
	MI_U32 u32FileSize;
	/* 0x3e0: file descriptors here, FILE pointers in the reference. The
	 * names are the ones in the log strings. */
	MI_S32 s32FdAecAiInWr;
	MI_S32 s32FdAecAoInWr;
	MI_S32 s32FdVqeInWr;
	MI_S32 s32FdVqeOutWr;
	pthread_mutex_t stChnMutex;		/* 0x3f0 */
	MI_S32 s32ChnFd;			/* 0x408 */
	/* 0x410: microseconds, kept by MI_AI_GetFrame for its log: when it was
	 * last called, how long it waited for the buffer, and how long the
	 * algorithms ran. */
	MI_U64 u64GetFrameTime;
	MI_U64 u64GetBufUseTime;
	MI_U64 u64AlgorithmUseTime;
	MI_U32 u32Seq;				/* 0x428 */
	MI_BOOL bMute;
};
typedef struct MI_AUDIO_AecLibInfo_s MI_AUDIO_AecLibInfo_t;
typedef enum {
	IAA_AEC_SAMPLE_RATE_8000 = 8000,
	IAA_AEC_SAMPLE_RATE_16000 = 16000,
} IAA_AEC_SAMPLE_RATE;
typedef struct {
	unsigned int point_number;
	unsigned int nearend_channel;
	unsigned int farend_channel;
	IAA_AEC_SAMPLE_RATE sample_rate;
} AudioAecInit;
_Static_assert(sizeof(AudioAecInit) == 16, "AudioAecInit");
typedef enum {
	IAA_AEC_TRUE = 1,
	IAA_AEC_FALSE = 0,
} IAA_AEC_BOOL;
typedef struct {
	IAA_AEC_BOOL comfort_noise_enable;
	short delay_sample;
	unsigned int suppression_mode_freq[6];
	unsigned int suppression_mode_intensity[7];
} AudioAecConfig;
_Static_assert(sizeof(AudioAecConfig) == 60, "AudioAecConfig");
struct MI_AUDIO_AecLibInfo_s {
	void *pAecLibHandle;
	unsigned int (*IaaAec_GetBufferSize)(void);
	AEC_HANDLE (*IaaAec_Init)(char *, AudioAecInit *);
	int (*IaaAec_Config)(AEC_HANDLE, AudioAecConfig *);
	AEC_HANDLE (*IaaAec_Reset)(char *, AudioAecInit *);
	int (*IaaAec_Free)(AEC_HANDLE);
	int (*IaaAec_Run)(AEC_HANDLE, short *, short *);
	int (*IaaAec_GetLibVersion)(unsigned short *, unsigned short *, unsigned short *);
	void (*IaaAec_GenKey)(char *);
	void (*IaaAec_VerifyKey)(char *);
	int (*IaaAec_GetKeyLen)(void);
};
typedef struct MI_AUDIO_VqeLibInfo_s MI_AUDIO_VqeLibInfo_t;
typedef struct {
	unsigned int anr_enable;
	unsigned int eq_enable;
	unsigned int dr_enable;
	unsigned int vad_enable;
	unsigned int agc_enable;
} AudioApcBufferConfig;
_Static_assert(sizeof(AudioApcBufferConfig) == 20, "AudioApcBufferConfig");
typedef enum {
	IAA_APC_SAMPLE_RATE_8000 = 8000,
	IAA_APC_SAMPLE_RATE_16000 = 16000,
	IAA_APC_SAMPLE_RATE_48000 = 48000,
} IAA_APC_SAMPLE_RATE;
typedef struct {
	unsigned int point_number;
	unsigned int channel;
	IAA_APC_SAMPLE_RATE sample_rate;
} AudioProcessInit;
_Static_assert(sizeof(AudioProcessInit) == 12, "AudioProcessInit");
typedef enum {
	NR_SPEED_LOW = 0,
	NR_SPEED_MID = 1,
	NR_SPEED_HIGH = 2,
} NR_CONVERGE_SPEED;
typedef struct {
	unsigned int anr_enable;
	unsigned int user_mode;
	unsigned int anr_intensity;
	unsigned int anr_smooth_level;
	NR_CONVERGE_SPEED anr_converge_speed;
} AudioAnrConfig;
_Static_assert(sizeof(AudioAnrConfig) == 20, "AudioAnrConfig");
typedef struct {
	unsigned int eq_enable;
	unsigned int user_mode;
	short eq_gain_db[129];
} AudioEqConfig;
_Static_assert(sizeof(AudioEqConfig) == 268, "AudioEqConfig");
typedef enum {
	AUDIO_HPF_FREQ_80 = 0,
	AUDIO_HPF_FREQ_120 = 1,
	AUDIO_HPF_FREQ_150 = 2,
	AUDIO_HPF_FREQ_BUTT = 3,
} IAA_HPF_FREQ;
typedef struct {
	unsigned int hpf_enable;
	unsigned int user_mode;
	IAA_HPF_FREQ cutoff_frequency;
} AudioHpfConfig;
_Static_assert(sizeof(AudioHpfConfig) == 12, "AudioHpfConfig");
typedef struct {
	unsigned int vad_enable;
	unsigned int user_mode;
	int vad_threshold;
} AudioVadConfig;
_Static_assert(sizeof(AudioVadConfig) == 12, "AudioVadConfig");
typedef struct {
	unsigned int dereverb_enable;
} AudioDereverbConfig;
_Static_assert(sizeof(AudioDereverbConfig) == 4, "AudioDereverbConfig");
typedef struct {
	int gain_max;
	int gain_min;
	int gain_init;
} AgcGainInfo;
_Static_assert(sizeof(AgcGainInfo) == 12, "AgcGainInfo");
typedef struct {
	unsigned int agc_enable;
	unsigned int user_mode;
	AgcGainInfo gain_info;
	unsigned int drop_gain_max;
	unsigned int attack_time;
	unsigned int release_time;
	short compression_ratio_input[5];
	short compression_ratio_output[5];
	int target_level_db;
	int noise_gate_db;
	unsigned int noise_gate_attenuation_db;
} AudioAgcConfig;
_Static_assert(sizeof(AudioAgcConfig) == 64, "AudioAgcConfig");
struct MI_AUDIO_VqeLibInfo_s {
	void *pApcLibHandle;
	unsigned int (*IaaApc_GetBufferSize)(AudioApcBufferConfig *);
	APC_HANDLE (*IaaApc_Init)(char *const, AudioProcessInit *, AudioApcBufferConfig *);
	unsigned int (*IaaApc_Config)(APC_HANDLE, AudioAnrConfig *, AudioEqConfig *, AudioHpfConfig *, AudioVadConfig *, AudioDereverbConfig *, AudioAgcConfig *);
	int (*IaaApc_Run)(APC_HANDLE, short *);
	void (*IaaApc_Free)(APC_HANDLE);
	int (*IaaApc_GetLibVersion)(unsigned short *, unsigned short *, unsigned short *);
	int (*IaaApc_GetVadOut)(APC_HANDLE);
	unsigned int (*IaaApc_GetConfig)(APC_HANDLE, AudioProcessInit *, AudioAnrConfig *, AudioEqConfig *, AudioHpfConfig *, AudioVadConfig *, AudioDereverbConfig *, AudioAgcConfig *);
};
typedef struct MI_AUDIO_SrcLibInfo_s MI_AUDIO_SrcLibInfo_t;
typedef enum {
	SRATE_8K = 8,
	SRATE_16K = 16,
	SRATE_32K = 32,
	SRATE_48K = 48,
} SrcInSrate;
typedef struct {
	SrcInSrate WaveIn_srate;
	SrcConversionMode mode;
	unsigned int channel;
	unsigned int point_number;
} SRCStructProcess;
_Static_assert(sizeof(SRCStructProcess) == 16, "SRCStructProcess");
struct MI_AUDIO_SrcLibInfo_s {
	void *pSrcLibHandle;
	unsigned int (*IaaSrc_GetBufferSize)(SrcConversionMode);
	SRC_HANDLE (*IaaSrc_Init)(char *, SRCStructProcess *);
	int (*IaaSrc_Run)(SRC_HANDLE, short *, short *, int);
	int (*IaaSrc_Release)(SRC_HANDLE);
};
typedef struct MI_AUDIO_G711LibInfo_s MI_AUDIO_G711LibInfo_t;
struct MI_AUDIO_G711LibInfo_s {
	void *pG711LibHandle;
	void (*G711Encoder)(short *, unsigned char *, int, int);
	void (*G711Decoder)(short *, unsigned char *, int, int);
	void (*G711Covert)(unsigned char *, unsigned char *, int, int);
};
typedef struct MI_AUDIO_G726LibInfo_s MI_AUDIO_G726LibInfo_t;
struct MI_AUDIO_G726LibInfo_s {
	void *pG726LibHandle;
	stG726State_t *(*g726_init)(stG726State_t *, int);
	int (*g726_decode)(stG726State_t *, short *, const unsigned char *, int);
	int (*g726_encode)(stG726State_t *, unsigned char *, const short *, int);
};
typedef struct MI_AUDIO_AedLibInfo_s MI_AUDIO_AedLibInfo_t;
typedef struct {
	unsigned int sample_rate;
	unsigned int channel;
	int enable_nr;
} AedParams;
_Static_assert(sizeof(AedParams) == 12, "AedParams");
typedef enum {
	MI_BCRY_RET_SUCCESS = 0,
	MI_BCRY_RET_INIT_ERROR = 268435969,
	MI_BCRY_RET_IC_CHECK_ERROR = 268435970,
	MI_BCRY_RET_INVALID_HANDLE = 268435971,
	MI_BCRY_RET_INVALID_SAMPLERATE = 268435972,
} MI_AED_RET;
typedef enum {
	AED_SEN_LOW = 0,
	AED_SEN_MID = 1,
	AED_SEN_HIGH = 2,
} AedSensitivity;
struct MI_AUDIO_AedLibInfo_s {
	void *pAedLibHandle;
	MI_AED_HANDLE (*MI_AED_Init)(AedParams *, int32_t *);
	MI_AED_RET (*MI_AED_Uninit)(MI_AED_HANDLE);
	MI_AED_RET (*MI_AED_Run)(MI_AED_HANDLE, int16_t *);
	MI_AED_RET (*MI_AED_GetResult)(MI_AED_HANDLE);
	MI_AED_RET (*MI_AED_SetSensitivity)(MI_AED_HANDLE, AedSensitivity);
	MI_AED_RET (*MI_AED_SetOperatingPoint)(MI_AED_HANDLE, int32_t);
	MI_AED_RET (*MI_AED_SetVadThreshold)(MI_AED_HANDLE, int32_t);
	MI_AED_RET (*MI_AED_RunLsd)(MI_AED_HANDLE, int16_t *, int32_t);
	MI_AED_RET (*MI_AED_SetLsdThreshold)(MI_AED_HANDLE, int32_t);
	MI_AED_RET (*MI_AED_GetLsdResult)(MI_AED_HANDLE);
};
typedef struct MI_AUDIO_SslLibInfo_s MI_AUDIO_SslLibInfo_t;
typedef struct {
	unsigned int point_number;
	unsigned int sample_rate;
	unsigned int mic_distance;
	unsigned int bf_mode;
} AudioSslInit;
_Static_assert(sizeof(AudioSslInit) == 16, "AudioSslInit");
typedef struct {
	unsigned int temperature;
	int noise_gate_dbfs;
	int direction_frame_num;
} AudioSslConfig;
_Static_assert(sizeof(AudioSslConfig) == 12, "AudioSslConfig");
struct MI_AUDIO_SslLibInfo_s {
	void *pSslLibHandle;
	unsigned int (*IaaSsl_GetBufferSize)(void);
	SSL_HANDLE (*IaaSsl_Init)(char *, AudioSslInit *);
	SSL_HANDLE (*IaaSsl_Config)(SSL_HANDLE, AudioSslConfig *);
	int (*IaaSsl_Get_Config)(SSL_HANDLE, AudioSslConfig *);
	int (*IaaSsl_Run)(SSL_HANDLE, short *);
	int (*IaaSsl_Get_Direction)(SSL_HANDLE);
	SSL_HANDLE (*IaaSsl_Reset)(SSL_HANDLE, AudioSslInit *);
	int (*IaaSsl_Free)(SSL_HANDLE);
};
typedef struct MI_AUDIO_BfLibInfo_s MI_AUDIO_BfLibInfo_t;
typedef struct {
	unsigned int point_number;
	unsigned int sample_rate;
	unsigned int mic_distance;
	unsigned int channel;
} AudioBfInit;
_Static_assert(sizeof(AudioBfInit) == 16, "AudioBfInit");
typedef struct {
	unsigned int temperature;
	int noise_gate_dbfs;
	int noise_supression_mode;
	int noise_estimation;
	float output_gain;
} AudioBfConfig;
_Static_assert(sizeof(AudioBfConfig) == 20, "AudioBfConfig");
struct MI_AUDIO_BfLibInfo_s {
	void *pBfLibHandle;
	unsigned int (*IaaBf_GetBufferSize)(void);
	BF_HANDLE (*IaaBf_Init)(char *, AudioBfInit *);
	BF_HANDLE (*IaaBf_Config)(BF_HANDLE, AudioBfConfig *);
	int (*IaaBf_Get_Config)(BF_HANDLE, AudioBfConfig *);
	int (*IaaBf_Run)(BF_HANDLE, short *, int *);
	BF_HANDLE (*IaaBf_Reset)(BF_HANDLE, AudioBfInit *);
	int (*IaaBf_Free)(BF_HANDLE);
};
struct _MI_AI_DevInfoUsr_s {
	MI_BOOL bDevEnable;
	MI_BOOL bDevAttrSet;
	MI_AUDIO_DEV AiDevId;
	MI_AUDIO_Attr_t stDevAttr;
	_MI_AI_ChanInfoUsr_t astChanInfo[2];	/* 0x038 */
	MI_U64 u64PhyBufAddr;			/* 0x898 */
	MI_U32 u32ReSmpPtNumPerFrm;
	MI_AUDIO_AecLibInfo_t stAecLibInfo;	/* 0x8a4 */
	MI_AUDIO_VqeLibInfo_t stVqeLibInfo;	/* 0x8d0 */
	MI_AUDIO_SrcLibInfo_t stSrcLibInfo;	/* 0x8f4 */
	MI_AUDIO_G711LibInfo_t stG711LibInfo;	/* 0x908 */
	MI_AUDIO_G726LibInfo_t stG726LibInfo;	/* 0x918 */
	MI_AUDIO_AedLibInfo_t stAedLibInfo;	/* 0x928 */
	pthread_mutex_t stDevMutex;		/* 0x954 */
};
typedef struct MI_AI_DisableAed_s MI_AI_DisableAed_t;
struct MI_AI_DisableAed_s {
	MI_AUDIO_DEV AiDevId;
	MI_AI_CHN AiChn;
};
typedef struct MI_AI_DisableAenc_s MI_AI_DisableAenc_t;
struct MI_AI_DisableAenc_s {
	MI_AUDIO_DEV AiDevId;
	MI_AI_CHN AiChn;
};
typedef struct MI_AI_DisableChn_s MI_AI_DisableChn_t;
struct MI_AI_DisableChn_s {
	MI_AUDIO_DEV AiDevId;
	MI_AI_CHN AiChn;
};
typedef struct MI_AI_DisableReSmp_s MI_AI_DisableReSmp_t;
struct MI_AI_DisableReSmp_s {
	MI_AUDIO_DEV AiDevId;
	MI_AI_CHN AiChn;
};
typedef struct MI_AI_DisableVqe_s MI_AI_DisableVqe_t;
struct MI_AI_DisableVqe_s {
	MI_AUDIO_DEV AiDevId;
	MI_AI_CHN AiChn;
};
typedef struct MI_AI_EnableAed_s MI_AI_EnableAed_t;
struct MI_AI_EnableAed_s {
	MI_AUDIO_DEV AiDevId;
	MI_AI_CHN AiChn;
};
typedef struct MI_AI_EnableAenc_s MI_AI_EnableAenc_t;
struct MI_AI_EnableAenc_s {
	MI_AUDIO_DEV AiDevId;
	MI_AI_CHN AiChn;
};
typedef struct MI_AI_EnableChn_s MI_AI_EnableChn_t;
struct MI_AI_EnableChn_s {
	MI_AUDIO_DEV AiDevId;
	MI_AI_CHN AiChn;
};
struct MI_SYS_ChnPort_s {
	MI_ModuleId_e eModId;
	MI_U32 u32DevId;
	MI_U32 u32ChnId;
	MI_U32 u32PortId;
};
typedef struct MI_AI_EnableReSmp_s MI_AI_EnableReSmp_t;
struct MI_AI_EnableReSmp_s {
	MI_AUDIO_DEV AiDevId;
	MI_AI_CHN AiChn;
	MI_AUDIO_SampleRate_e eOutSampleRate;
};
typedef struct MI_AI_EnableVqe_s MI_AI_EnableVqe_t;
struct MI_AI_EnableVqe_s {
	MI_AUDIO_DEV AiDevId;
	MI_AI_CHN AiChn;
};
typedef struct MI_AI_GetChnParam_s MI_AI_GetChnParam_t;
typedef struct MI_AI_ChnGainConfig_s MI_AI_ChnGainConfig_t;
struct MI_AI_ChnGainConfig_s {
	MI_BOOL bEnableGainSet;
	MI_S16 s16FrontGain;
	MI_S16 s16RearGain;
};
struct MI_AI_ChnParam_s {
	MI_AI_ChnGainConfig_t stChnGain;
	MI_U32 u32Reserved;
};
struct MI_AI_GetChnParam_s {
	MI_AUDIO_DEV AiDevId;
	MI_AI_CHN AiChn;
	MI_AI_ChnParam_t stChnParam;
};
typedef struct MI_AI_GetPubAttr_s MI_AI_GetPubAttr_t;
struct MI_AI_GetPubAttr_s {
	MI_AUDIO_DEV AiDevId;
	MI_AUDIO_Attr_t stAttr;
};
typedef signed char MI_S8;
typedef struct MI_AI_SetAedAttr_s MI_AI_SetAedAttr_t;
struct MI_AI_SetAedAttr_s {
	MI_AUDIO_DEV AiDevId;
	MI_AI_CHN AiChn;
	MI_AI_AedConfig_t stAedConfig;
};
typedef struct MI_AI_SetAencAttr_s MI_AI_SetAencAttr_t;
struct MI_AI_SetAencAttr_s {
	MI_AUDIO_DEV AiDevId;
	MI_AI_CHN AiChn;
	MI_AI_AencConfig_t stAencConfig;
};
typedef struct MI_AI_SetChnParam_s MI_AI_SetChnParam_t;
struct MI_AI_SetChnParam_s {
	MI_AUDIO_DEV AiDevId;
	MI_AI_CHN AiChn;
	MI_AI_ChnParam_t stChnParam;
};
typedef struct MI_AI_SetExtAecChn_s MI_AI_SetExtAecChn_t;
struct MI_AI_SetExtAecChn_s {
	MI_AUDIO_DEV AiDevId;
	MI_AI_CHN AiChn;
	MI_AI_CHN AiAECSndChn;
};
typedef struct MI_AI_MuteChn_s MI_AI_MuteChn_t;
struct MI_AI_MuteChn_s {
	MI_AUDIO_DEV AiDevId;
	MI_AI_CHN AiChn;
	MI_BOOL bMute;
};
typedef struct MI_AI_SetPubAttr_s MI_AI_SetPubAttr_t;
struct MI_AI_SetPubAttr_s {
	MI_AUDIO_DEV AiDevId;
	MI_AUDIO_Attr_t stAttr;
};
typedef struct MI_AI_SetVqeAttr_s MI_AI_SetVqeAttr_t;
struct MI_AI_SetVqeAttr_s {
	MI_AUDIO_DEV AiDevId;
	MI_AI_CHN AiChn;
	MI_AUDIO_DEV AoDevId;
	MI_AI_CHN AoChn;
	MI_AI_VqeConfig_t stVqeConfig;
};
typedef struct MI_AI_SetVqeVolume_s MI_AI_SetVqeVolume_t;
struct MI_AI_SetVqeVolume_s {
	MI_AUDIO_DEV AiDevId;
	MI_AI_CHN AiChn;
	MI_S32 s32VolumeDb;
};
typedef struct stBitStreamState_s stBitStreamState_t;
struct stBitStreamState_s {
	unsigned int u32BitStream;
	int s32Residue;
};
typedef unsigned char (*G726EncoderFunc_t)(stG726State_t *, short);
typedef short (*G726DecoderFunc_t)(stG726State_t *, unsigned char);
struct stG726State_s {
	int s32Rate;
	int s32BitsPerSample;
	int s32YLocked;
	short s16YUnlocked;
	short s16DMShort;
	short s16DMLong;
	short s16AP;
	short s16PolePortion[2];
	short s16ZeroPortion[6];
	short s16PreviousSigns[2];
	short s16DifferenceQuantized[6];
	short s16SignalRepresented[2];
	int s32ToneDetect;
	stBitStreamState_t stBitStream;
	G726EncoderFunc_t encodeFunc;
	G726DecoderFunc_t decodeFunc;
};
struct MI_AUDIO_Frame_s {
	MI_AUDIO_BitWidth_e eBitwidth;
	MI_AUDIO_SoundMode_e eSoundmode;
	void *apVirAddr[2];
	MI_U64 u64TimeStamp;
	MI_U32 u32Seq;
	MI_U32 u32Len;
	MI_U32 au32PoolId[2];
};
struct MI_AUDIO_AecFrame_s {
	MI_AUDIO_Frame_t stRefFrame;
	MI_BOOL bValid;
};
struct MI_AI_AedResult_s {
	MI_BOOL bAcousticEventDetected;
	MI_BOOL bLoudSoundDetected;
};

extern MI_S32 MI_AI_ClrPubAttr(MI_AUDIO_DEV AiDevId);
extern MI_S32 MI_AI_DeInit(void);
extern MI_S32 MI_AI_Disable(MI_AUDIO_DEV AiDevId);
extern MI_S32 MI_AI_DisableAed(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);
extern MI_S32 MI_AI_DisableAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);
extern MI_S32 MI_AI_DisableChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);
extern MI_S32 MI_AI_DisableReSmp(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);
extern MI_S32 MI_AI_DisableVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);
extern MI_S32 MI_AI_Enable(MI_AUDIO_DEV AiDevId);
extern MI_S32 MI_AI_EnableAed(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);
extern MI_S32 MI_AI_EnableAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);
extern MI_S32 MI_AI_EnableChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);
extern MI_S32 MI_AI_EnableReSmp(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_SampleRate_e eOutSampleRate);
extern MI_S32 MI_AI_EnableVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);
extern MI_S32 MI_AI_GetAedAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedConfig_t *pstAedConfig);
extern MI_S32 MI_AI_GetAedResult(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedResult_t *pstAedResult);
extern MI_S32 MI_AI_GetAencAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AencConfig_t *pstAencConfig);
extern MI_S32 MI_AI_GetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam);
extern MI_S32 MI_AI_GetFrame(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_Frame_t *pstFrm, MI_AUDIO_AecFrame_t *pstAecFrm, MI_S32 s32MilliSec);
extern MI_S32 MI_AI_GetMute(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_BOOL *pbMute);
extern MI_S32 MI_AI_GetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr);
extern MI_S32 MI_AI_GetVqeAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_VqeConfig_t *pstVqeConfig);
extern MI_S32 MI_AI_GetVqeVolume(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 *ps32VolumeDb);
extern MI_S32 MI_AI_Init(void);
extern MI_S32 MI_AI_ReleaseFrame(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_Frame_t *pstFrm, MI_AUDIO_AecFrame_t *pstAecFrm);
extern MI_S32 MI_AI_SaveFile(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_SaveFileInfo_t *pstSaveFileInfo);
extern MI_S32 MI_AI_SetAedAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedConfig_t *pstAedConfig);
extern MI_S32 MI_AI_SetAencAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AencConfig_t *pstAencConfig);
extern MI_S32 MI_AI_SetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam);
extern MI_S32 MI_AI_SetExtAecChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_CHN AiAECSndChn);
extern MI_S32 MI_AI_SetMute(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_BOOL bMute);
extern MI_S32 MI_AI_SetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr);
extern MI_S32 MI_AI_SetVqeAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AI_VqeConfig_t *pstVqeConfig);
extern MI_S32 MI_AI_SetVqeVolume(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 s32VolumeDb);
extern MI_S32 _MI_AI_G726Init(MI_AUDIO_DEV AiDevId, stG726State_t *pstG726Info, MI_S32 s32BitRate);
__attribute__((visibility("hidden"))) MI_BOOL MI_AI_USER_CHECK_DEV_ENABLE(void);
__attribute__((visibility("hidden"))) MI_S32 _MI_AI_AedInit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);
__attribute__((visibility("hidden"))) MI_S32 _MI_AI_AencInit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);
__attribute__((visibility("hidden"))) void _MI_AI_CloseAecLib(MI_AUDIO_DEV AiDevId);
__attribute__((visibility("hidden"))) void _MI_AI_CloseAedLib(MI_AUDIO_DEV AiDevId);
__attribute__((visibility("hidden"))) MI_S32 _MI_AI_CloseDumpFile(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_DumpType type);
__attribute__((visibility("hidden"))) void _MI_AI_CloseG711Lib(MI_AUDIO_DEV AiDevId);
__attribute__((visibility("hidden"))) void _MI_AI_CloseG726Lib(MI_AUDIO_DEV AiDevId);
__attribute__((visibility("hidden"))) void _MI_AI_CloseSrcLib(MI_AUDIO_DEV AiDevId);
__attribute__((visibility("hidden"))) void _MI_AI_CloseVqeLib(MI_AUDIO_DEV AiDevId);
__attribute__((visibility("hidden"))) MI_S32 _MI_AI_DoAecAlgorithm(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_SYS_BufInfo_t *pstAiBufInfo, _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue);
__attribute__((visibility("hidden"))) MI_S32 _MI_AI_DoAed(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstInputQueue);
__attribute__((visibility("hidden"))) MI_S32 _MI_AI_DoAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue, MI_AI_AencConfig_t *pstAiAencInfo);
__attribute__((visibility("hidden"))) MI_S32 _MI_AI_DoSrc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue);
__attribute__((visibility("hidden"))) MI_S32 _MI_AI_DoVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue);
__attribute__((visibility("hidden"))) MI_S32 _MI_AI_G711Encoder(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue, MI_AUDIO_AencType_e eG711Type);
__attribute__((visibility("hidden"))) MI_S32 _MI_AI_G726Encoder(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue, MI_AUDIO_G726Mode_e eG726Mode);
__attribute__((visibility("hidden"))) SrcConversionMode _MI_AI_GetSrcConvertMode(MI_AUDIO_SampleRate_e eInResampleRate, MI_AUDIO_SampleRate_e eOutSamplerate);
__attribute__((visibility("hidden"))) MI_S32 _MI_AI_New_DoAEC(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_SYS_BufInfo_t stAiBufInfo, _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue);
__attribute__((visibility("hidden"))) MI_BOOL _MI_AI_OpenAecLib(MI_AUDIO_DEV AiDevId);
__attribute__((visibility("hidden"))) MI_BOOL _MI_AI_OpenAedLib(MI_AUDIO_DEV AiDevId);
__attribute__((visibility("hidden"))) MI_S32 _MI_AI_OpenDumpFile(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_DumpType type);
__attribute__((visibility("hidden"))) MI_BOOL _MI_AI_OpenG711Lib(MI_AUDIO_DEV AiDevId);
__attribute__((visibility("hidden"))) MI_BOOL _MI_AI_OpenG726Lib(MI_AUDIO_DEV AiDevId);
__attribute__((visibility("hidden"))) MI_BOOL _MI_AI_OpenSrcLib(MI_AUDIO_DEV AiDevId);
__attribute__((visibility("hidden"))) MI_BOOL _MI_AI_OpenVqeLib(MI_AUDIO_DEV AiDevId);
__attribute__((visibility("hidden"))) MI_S32 _MI_AI_QueueDeinit(_MI_AI_QueueInfo_t *pstQueue);
__attribute__((visibility("hidden"))) MI_S32 _MI_AI_QueueDraw(_MI_AI_QueueInfo_t *pstQueue, MI_U8 *pu8OutputBuff, MI_S32 s32Size);
__attribute__((visibility("hidden"))) MI_S32 _MI_AI_QueueInit(_MI_AI_QueueInfo_t *pstQueue, MI_S32 s32Size);
__attribute__((visibility("hidden"))) MI_S32 _MI_AI_QueueInsert(_MI_AI_QueueInfo_t *pstQueue, MI_U8 *pu8InputBuff, MI_S32 s32Size);
__attribute__((visibility("hidden"))) MI_S32 _MI_AI_ReSmpInit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_SampleRate_e eOutSampleRate);
__attribute__((visibility("hidden"))) MI_S32 _MI_AI_SendToChnOutputPort(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstChnQueue, MI_AUDIO_Frame_t *pstFrm, MI_AUDIO_AecFrame_t *pstAecFrm);
__attribute__((visibility("hidden"))) MI_S32 _MI_AI_SendToChnOutputPortForQueueMode(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstChnQueue, MI_AUDIO_Frame_t *pstFrm, MI_AUDIO_AecFrame_t *pstAecFrm);
__attribute__((visibility("hidden"))) int _MI_WRAPPER_DEVICE_Open(void);
__attribute__((visibility("hidden"))) FILE *__MI_AI_OpenFile(const char *const path, MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, const char *const tail);
extern MI_S32 MI_SYS_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *pBufHandle);
extern MI_S32 MI_SYS_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE bufHandle);
extern MI_S32 MI_SYS_CloseFd(MI_S32 s32ChnPortFd);
extern MI_S32 MI_SYS_GetFd(MI_SYS_ChnPort_t *pstChnPort, MI_S32 *ps32Fd);
extern MI_DBG_LEVEL_e _MI_PRINT_GetDebugLevel(const char *name);

extern __attribute__((visibility("hidden"))) _MI_AI_DevInfoUsr_t _gastAiDevInfoUsr[4];
extern __attribute__((visibility("hidden"))) int midev_fd;
extern __attribute__((visibility("hidden"))) FILE *_gastPcmData[8];
extern __attribute__((visibility("hidden"))) FILE *_gastAecAiInData[8];
extern __attribute__((visibility("hidden"))) FILE *_gastAecAoInData[8];
extern __attribute__((visibility("hidden"))) FILE *_gastAecOutData[8];
extern __attribute__((visibility("hidden"))) FILE *_gastVqeInData[8];
extern __attribute__((visibility("hidden"))) FILE *_gastVqeOutData[8];
extern __attribute__((visibility("hidden"))) FILE *_gastResInData[8];
extern __attribute__((visibility("hidden"))) FILE *_gastResOutData[8];
extern __attribute__((visibility("hidden"))) FILE *_gastEncInData[8];
extern __attribute__((visibility("hidden"))) FILE *_gastEncOutData[8];
extern __attribute__((visibility("hidden"))) FILE *_gastChnData[8];
extern __attribute__((visibility("hidden"))) FILE *_gastAedData[8];
#endif
