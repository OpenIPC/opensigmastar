/*
 * Types, prototypes and globals of libmi_ao.so. Names and types are from a later
 * SigmaStar build of the library with debug information, corrected to this one.
 */
#ifndef LIBMI_AO_H
#define LIBMI_AO_H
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

struct MI_AO_AdecConfig_s;
struct MI_AO_ChnParam_s;
struct MI_AUDIO_Attr_s;
struct MI_AO_VqeConfig_s;
struct MI_AO_ChnState_s;
struct MI_AUDIO_Frame_s;
struct stG726State_s;
struct _MI_AO_QueueInfo_s;
struct _MI_AO_DevInfoUsr_s;
struct MI_AUDIO_I2sConfig_s;
struct _MI_AO_ChanInfoUsr_s;
struct MI_AUDIO_HpfConfig_s;
struct MI_AUDIO_AnrConfig_s;
struct MI_AUDIO_AgcConfig_s;
struct AgcGainInfo_s;
struct MI_AUDIO_EqConfig_s;
struct MI_AUDIO_AdecG711Config_s;
struct MI_AUDIO_AdecG726Config_s;
struct _MI_AO_SendDataInfo_s;
struct MI_AUDIO_VqeLibInfo_s;
struct MI_AUDIO_SrcLibInfo_s;
struct MI_AUDIO_G711LibInfo_s;
struct MI_AUDIO_G726LibInfo_s;
struct MI_AO_ClearChnBuf_s;
struct MI_AO_DisableAdec_s;
struct MI_AO_DisableChn_s;
struct MI_AO_DisableReSmp_s;
struct MI_AO_DisableVqe_s;
struct MI_AO_EnableAdec_s;
struct MI_AO_EnableChn_s;
struct MI_AO_EnableReSmp_s;
struct MI_AO_EnableVqe_s;
struct MI_AO_GetChnParam_s;
struct MI_AO_ChnGainConfig_s;
struct MI_AO_GetMute_s;
struct MI_AO_GetPubAttr_s;
struct MI_AO_GetVolume_s;
struct MI_AO_PauseChn_s;
struct MI_AO_QueryChnStat_s;
struct MI_AO_ResumeChn_s;
struct MI_AO_SetAdecAttr_s;
struct MI_AO_SetChnParam_s;
struct MI_AO_SetMute_s;
struct MI_AO_SetPubAttr_s;
struct MI_AO_SetSrcGain_s;
struct MI_AO_SetVolume_s;
struct MI_AO_SetVqeAttr_s;
struct MI_AO_QueueStatus_s;
struct MI_AO_SendFrame_s;
struct stBitStreamState_s;

typedef int MI_S32;
typedef MI_S32 MI_AUDIO_DEV;
typedef MI_S32 MI_AO_CHN;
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
typedef struct MI_AO_AdecConfig_s MI_AO_AdecConfig_t;
typedef unsigned long long MI_U64;
typedef struct MI_AO_ChnParam_s MI_AO_ChnParam_t;
typedef unsigned char MI_BOOL;
typedef struct MI_AUDIO_Attr_s MI_AUDIO_Attr_t;
typedef struct MI_AO_VqeConfig_s MI_AO_VqeConfig_t;
typedef long long MI_S64;
typedef struct MI_AO_ChnState_s MI_AO_ChnState_t;
typedef unsigned char MI_U8;
typedef unsigned int MI_U32;
typedef struct MI_AUDIO_Frame_s MI_AUDIO_Frame_t;
enum MI_AO_DumpType_e {
	MI_AO_DUMP_USER = 0,
	MI_AO_DUMP_VQE = 1,
	MI_AO_DUMP_RES = 2,
	MI_AO_DUMP_DEC = 3,
};
typedef enum MI_AO_DumpType_e MI_AO_DumpType;
typedef struct stG726State_s stG726State_t;
typedef struct _MI_AO_QueueInfo_s _MI_AO_QueueInfo_t;
typedef enum {
	E_MI_AUDIO_ADEC_TYPE_G711A = 0,
	E_MI_AUDIO_ADEC_TYPE_G711U = 1,
	E_MI_AUDIO_ADEC_TYPE_G726 = 2,
	E_MI_AUDIO_ADEC_TYPE_INVALID = 3,
} MI_AUDIO_AdecType_e;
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
typedef MI_S32 MI_AI_CHN;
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
typedef struct _MI_AO_DevInfoUsr_s _MI_AO_DevInfoUsr_t;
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
typedef struct _MI_AO_ChanInfoUsr_s _MI_AO_ChanInfoUsr_t;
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
typedef short MI_S16;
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
struct MI_AO_VqeConfig_s {
	MI_BOOL bHpfOpen;
	MI_BOOL bAnrOpen;
	MI_BOOL bAgcOpen;
	MI_BOOL bEqOpen;
	MI_S32 s32WorkSampleRate;
	MI_S32 s32FrameSample;
	MI_AUDIO_HpfConfig_t stHpfCfg;
	MI_AUDIO_AnrConfig_t stAnrCfg;
	MI_AUDIO_AgcConfig_t stAgcCfg;
	MI_AUDIO_EqConfig_t stEqCfg;
};
typedef struct MI_AUDIO_AdecG711Config_s MI_AUDIO_AdecG711Config_t;
struct MI_AUDIO_AdecG711Config_s {
	MI_AUDIO_SampleRate_e eSamplerate;
	MI_AUDIO_SoundMode_e eSoundmode;
};
typedef struct MI_AUDIO_AdecG726Config_s MI_AUDIO_AdecG726Config_t;
struct MI_AUDIO_AdecG726Config_s {
	MI_AUDIO_SampleRate_e eSamplerate;
	MI_AUDIO_SoundMode_e eSoundmode;
	MI_AUDIO_G726Mode_e eG726Mode;
};
struct MI_AO_AdecConfig_s {
	MI_AUDIO_AdecType_e eAdecType;
	union {
		MI_AUDIO_AdecG711Config_t stAdecG711Cfg;
		MI_AUDIO_AdecG726Config_t stAdecG726Cfg;
	};
};
typedef void *SRC_HANDLE;
typedef void *APC_HANDLE;
struct _MI_AO_QueueInfo_s {
	MI_S32 s32Front;
	MI_S32 s32Rear;
	MI_S32 s32Max;
	MI_S32 s32Size;
	MI_U8 *pu8Buff;
};
typedef struct _MI_AO_SendDataInfo_s _MI_AO_SendDataInfo_t;
struct _MI_AO_SendDataInfo_s {
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
};
typedef unsigned int u32;
typedef struct {
	u32 nPriv[20];
} CamOsRwsem_t;
_Static_assert(sizeof(CamOsRwsem_t) == 80, "CamOsRwsem_t");
struct _MI_AO_ChanInfoUsr_s {
	MI_BOOL bChanEnable;
	MI_BOOL bPortEnable;
	MI_S32 s32ChnId;
	MI_S32 s32InputPortId;
	MI_S32 s32OutputPortId;
	MI_BOOL bChanPause;			/* 0x010 */
	MI_BOOL bResampleEnable;
	MI_AUDIO_SampleRate_e eInResampleRate;
	MI_BOOL bVqeEnable;			/* 0x018 */
	MI_BOOL bVqeAttrSet;
	MI_AO_VqeConfig_t stAoVqeConfig;	/* 0x01c */
	MI_BOOL bAdecAttrSet;			/* 0x184 */
	MI_BOOL bAdecEnable;
	MI_AO_AdecConfig_t stAoAdecConfig;	/* 0x188 */
	SRC_HANDLE hSrcHandle;			/* 0x198 */
	void *pSrcWorkingBuf;
	APC_HANDLE hApcHandle;
	void *pApcWorkingBuf;
	stG726State_t *hG726Handle;
	_MI_AO_QueueInfo_t stAdecInputQueue;	/* 0x1ac */
	_MI_AO_QueueInfo_t stSrcInputQueue;
	_MI_AO_QueueInfo_t stVqeInputQueue;
	_MI_AO_QueueInfo_t stChnOutputQueue;
	MI_U8 *pu8InputBuff;			/* 0x1fc */
	MI_U8 *pu8OutputBuff;
	/* 0x208: the tv_sec of gettimeofday when the channel was enabled. */
	MI_U64 u64StartTime;
	MI_U64 u64GetTotalSize;
	_MI_AO_SendDataInfo_t stAoSendDataInfo;	/* 0x218 */
	pthread_mutex_t stChnMutex;		/* 0x220 */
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
struct _MI_AO_DevInfoUsr_s {
	MI_BOOL bDevEnable;
	MI_BOOL bDevAttrSet;
	MI_AUDIO_DEV AoDevId;
	MI_AUDIO_Attr_t stDevAttr;
	_MI_AO_ChanInfoUsr_t astChanInfo[1];	/* 0x038 */
	MI_U64 u64PhyBufAddr;			/* 0x270 */
	MI_AUDIO_VqeLibInfo_t stVqeLibInfo;	/* 0x278 */
	MI_AUDIO_SrcLibInfo_t stSrcLibInfo;	/* 0x29c */
	MI_AUDIO_G711LibInfo_t stG711LibInfo;	/* 0x2b0 */
	MI_AUDIO_G726LibInfo_t stG726LibInfo;	/* 0x2c0 */
	pthread_mutex_t stDevMutex;		/* 0x2d0 */
};
typedef struct MI_AO_ClearChnBuf_s MI_AO_ClearChnBuf_t;
struct MI_AO_ClearChnBuf_s {
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
};
typedef struct MI_AO_DisableAdec_s MI_AO_DisableAdec_t;
struct MI_AO_DisableAdec_s {
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
};
typedef struct MI_AO_DisableChn_s MI_AO_DisableChn_t;
struct MI_AO_DisableChn_s {
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
};
typedef struct MI_AO_DisableReSmp_s MI_AO_DisableReSmp_t;
struct MI_AO_DisableReSmp_s {
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
};
typedef struct MI_AO_DisableVqe_s MI_AO_DisableVqe_t;
struct MI_AO_DisableVqe_s {
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
};
typedef struct MI_AO_EnableAdec_s MI_AO_EnableAdec_t;
struct MI_AO_EnableAdec_s {
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
};
typedef struct MI_AO_EnableChn_s MI_AO_EnableChn_t;
struct MI_AO_EnableChn_s {
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
};
typedef struct {
	u32 nSec;
	u32 nNanoSec;
} CamOsTimespec_t;
_Static_assert(sizeof(CamOsTimespec_t) == 8, "CamOsTimespec_t");
typedef struct MI_AO_EnableReSmp_s MI_AO_EnableReSmp_t;
struct MI_AO_EnableReSmp_s {
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
	MI_AUDIO_SampleRate_e eInSampleRate;
};
typedef struct MI_AO_EnableVqe_s MI_AO_EnableVqe_t;
struct MI_AO_EnableVqe_s {
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
};
typedef struct MI_AO_GetChnParam_s MI_AO_GetChnParam_t;
typedef struct MI_AO_ChnGainConfig_s MI_AO_ChnGainConfig_t;
struct MI_AO_ChnGainConfig_s {
	MI_BOOL bEnableGainSet;
	MI_S16 s16Gain;
};
struct MI_AO_ChnParam_s {
	MI_AO_ChnGainConfig_t stChnGain;
	MI_U32 u32Reserved;
};
struct MI_AO_GetChnParam_s {
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
	MI_AO_ChnParam_t stChnParam;
};
typedef struct MI_AO_GetMute_s MI_AO_GetMute_t;
struct MI_AO_GetMute_s {
	MI_AUDIO_DEV AoDevId;
	MI_BOOL bEnable;
};
typedef struct MI_AO_GetPubAttr_s MI_AO_GetPubAttr_t;
struct MI_AO_GetPubAttr_s {
	MI_AUDIO_DEV AoDevId;
	MI_AUDIO_Attr_t stPubAttr;
};
typedef struct MI_AO_GetVolume_s MI_AO_GetVolume_t;
struct MI_AO_GetVolume_s {
	MI_AUDIO_DEV AoDevId;
	MI_S32 s32VolumeDb;
};
typedef struct MI_AO_PauseChn_s MI_AO_PauseChn_t;
struct MI_AO_PauseChn_s {
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
};
typedef struct MI_AO_QueryChnStat_s MI_AO_QueryChnStat_t;
struct MI_AO_ChnState_s {
	MI_U32 u32ChnTotalNum;
	MI_U32 u32ChnFreeNum;
	MI_U32 u32ChnBusyNum;
};
struct MI_AO_QueryChnStat_s {
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
	MI_AO_ChnState_t stStatus;
};
typedef struct MI_AO_ResumeChn_s MI_AO_ResumeChn_t;
struct MI_AO_ResumeChn_s {
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
};
typedef unsigned short MI_U16;
typedef struct MI_AO_SetAdecAttr_s MI_AO_SetAdecAttr_t;
struct MI_AO_SetAdecAttr_s {
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
	MI_AO_AdecConfig_t stAdecConfig;
};
typedef struct MI_AO_SetChnParam_s MI_AO_SetChnParam_t;
struct MI_AO_SetChnParam_s {
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
	MI_AO_ChnParam_t stChnParam;
};
typedef struct MI_AO_SetMute_s MI_AO_SetMute_t;
struct MI_AO_SetMute_s {
	MI_AUDIO_DEV AoDevId;
	MI_BOOL bEnable;
};
typedef struct MI_AO_SetPubAttr_s MI_AO_SetPubAttr_t;
struct MI_AO_SetPubAttr_s {
	MI_AUDIO_DEV AoDevId;
	MI_AUDIO_Attr_t stPubAttr;
};
typedef struct MI_AO_SetSrcGain_s MI_AO_SetSrcGain_t;
struct MI_AO_SetSrcGain_s {
	MI_AUDIO_DEV AoDevId;
	MI_S32 s32VolumeDb;
};
typedef struct MI_AO_SetVolume_s MI_AO_SetVolume_t;
struct MI_AO_SetVolume_s {
	MI_AUDIO_DEV AoDevId;
	MI_S32 s32VolumeDb;
};
typedef struct MI_AO_SetVqeAttr_s MI_AO_SetVqeAttr_t;
struct MI_AO_SetVqeAttr_s {
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
	MI_AO_VqeConfig_t stVqeConfig;
};
typedef struct MI_AO_QueueStatus_s MI_AO_QueueStatus_t;
struct MI_AO_QueueStatus_s {
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
	MI_S32 s32Max;
	MI_S32 s32Size;
	MI_U64 u64RunTime;
	MI_U64 u64GetTotalSize;
};
typedef struct MI_AO_SendFrame_s MI_AO_SendFrame_t;
struct MI_AUDIO_Frame_s {
	MI_AUDIO_BitWidth_e eBitwidth;
	MI_AUDIO_SoundMode_e eSoundmode;
	void *apVirAddr[2];
	MI_U64 u64TimeStamp;
	MI_U32 u32Seq;
	MI_U32 u32Len;
	MI_U32 au32PoolId[2];
};
struct MI_AO_SendFrame_s {
	MI_AUDIO_DEV AoDevId;
	MI_AO_CHN AoChn;
	MI_AUDIO_Frame_t stData;
	MI_S32 s32MilliSec;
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

extern MI_S32 MI_AO_ClearChnBuf(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
extern MI_S32 MI_AO_ClrPubAttr(MI_AUDIO_DEV AoDevId);
extern MI_S32 MI_AO_DeInit(void);
extern MI_S32 MI_AO_Disable(MI_AUDIO_DEV AoDevId);
extern MI_S32 MI_AO_DisableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
extern MI_S32 MI_AO_DisableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
extern MI_S32 MI_AO_DisableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
extern MI_S32 MI_AO_DisableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
extern MI_S32 MI_AO_Enable(MI_AUDIO_DEV AoDevId);
extern MI_S32 MI_AO_EnableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
extern MI_S32 MI_AO_EnableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
extern MI_S32 MI_AO_EnableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_SampleRate_e eInSampleRate);
extern MI_S32 MI_AO_EnableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
extern MI_S32 MI_AO_GetAdecAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_AdecConfig_t *pstAdecConfig);
extern MI_S32 MI_AO_GetAoStartPts(MI_AUDIO_DEV AoDevId, MI_U64 *pu64StartPts);
extern MI_S32 MI_AO_GetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam);
extern MI_S32 MI_AO_GetMute(MI_AUDIO_DEV AoDevId, MI_BOOL *pbEnable);
extern MI_S32 MI_AO_GetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr);
extern MI_S32 MI_AO_GetVolume(MI_AUDIO_DEV AoDevId, MI_S32 *ps32VolumeDb);
extern MI_S32 MI_AO_GetVqeAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_VqeConfig_t *pstVqeConfig);
extern MI_S32 MI_AO_Init(void);
extern MI_S32 MI_AO_LseekAoData(MI_AUDIO_DEV AoDevId, MI_S64 s64Offset, MI_S32 s32Origin);
extern MI_S32 MI_AO_PauseChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
extern MI_S32 MI_AO_QueryChnStat(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnState_t *pstStatus);
extern MI_S32 MI_AO_ReadAoData(MI_AUDIO_DEV AoDevId, MI_U8 *pu8Buff, MI_U32 u32Count);
extern MI_S32 MI_AO_ResumeChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
extern MI_S32 MI_AO_SendFrame(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_Frame_t *pstData, MI_S32 s32MilliSec);
extern MI_S32 MI_AO_SetAdecAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_AdecConfig_t *pstAdecConfig);
extern MI_S32 MI_AO_SetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam);
extern MI_S32 MI_AO_SetMute(MI_AUDIO_DEV AoDevId, MI_BOOL bEnable);
extern MI_S32 MI_AO_SetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr);
extern MI_S32 MI_AO_SetSrcGain(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb);
extern MI_S32 MI_AO_SetVolume(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb);
extern MI_S32 MI_AO_SetVqeAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_VqeConfig_t *pstVqeConfig);
extern MI_S32 _MI_AO_CloseDumpFile(MI_AUDIO_DEV AoDevId, MI_AO_DumpType type);
extern MI_S32 _MI_AO_G726Init(MI_AUDIO_DEV AoDevId, stG726State_t *pstG726Info, MI_S32 s32BitRate);
extern MI_S32 _MI_AO_OpenDumpFile(MI_AUDIO_DEV AoDevId, MI_AO_DumpType type);
extern FILE *__MI_AO_OpenFile(const char *const path, MI_AUDIO_DEV AoDevId, const char *const tail);
__attribute__((visibility("hidden"))) MI_S32 _MI_AO_AdecInit(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
__attribute__((visibility("hidden"))) void _MI_AO_CloseG711Lib(MI_AUDIO_DEV AoDevId);
__attribute__((visibility("hidden"))) void _MI_AO_CloseG726Lib(MI_AUDIO_DEV AoDevId);
__attribute__((visibility("hidden"))) void _MI_AO_CloseSrcLib(MI_AUDIO_DEV AoDevId);
__attribute__((visibility("hidden"))) void _MI_AO_CloseVqeLib(MI_AUDIO_DEV AoDevId);
__attribute__((visibility("hidden"))) MI_S32 _MI_AO_DoAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, _MI_AO_QueueInfo_t *pstInputQueue, _MI_AO_QueueInfo_t *pstOutputQueue, MI_AO_AdecConfig_t *pstAoAdecInfo);
__attribute__((visibility("hidden"))) MI_S32 _MI_AO_DoSrc(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_Frame_t *pstData, _MI_AO_QueueInfo_t *pstInputQueue, _MI_AO_QueueInfo_t *pstOutputQueue);
__attribute__((visibility("hidden"))) MI_S32 _MI_AO_DoVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_Frame_t *pstData, _MI_AO_QueueInfo_t *pstInputQueue, _MI_AO_QueueInfo_t *pstOutputQueue);
__attribute__((visibility("hidden"))) MI_S32 _MI_AO_G711Decoder(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, _MI_AO_QueueInfo_t *pstInputQueue, _MI_AO_QueueInfo_t *pstOutputQueue, MI_AUDIO_AdecType_e eG711Type);
__attribute__((visibility("hidden"))) MI_S32 _MI_AO_G726Decoder(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, _MI_AO_QueueInfo_t *pstInputQueue, _MI_AO_QueueInfo_t *pstOutputQueue, MI_AUDIO_G726Mode_e eG726Mode);
__attribute__((visibility("hidden"))) SrcConversionMode _MI_AO_GetSrcConvertMode(MI_AUDIO_SampleRate_e eInResampleRate, MI_AUDIO_SampleRate_e eOutSamplerate);
__attribute__((visibility("hidden"))) MI_BOOL _MI_AO_OpenG711Lib(MI_AUDIO_DEV AoDevId);
__attribute__((visibility("hidden"))) MI_BOOL _MI_AO_OpenG726Lib(MI_AUDIO_DEV AoDevId);
__attribute__((visibility("hidden"))) MI_BOOL _MI_AO_OpenSrcLib(MI_AUDIO_DEV AoDevId);
__attribute__((visibility("hidden"))) MI_BOOL _MI_AO_OpenVqeLib(MI_AUDIO_DEV AoDevId);
__attribute__((visibility("hidden"))) MI_S32 _MI_AO_QueueClear(_MI_AO_QueueInfo_t *pstQueue);
__attribute__((visibility("hidden"))) MI_S32 _MI_AO_QueueDeinit(_MI_AO_QueueInfo_t *pstQueue);
__attribute__((visibility("hidden"))) MI_S32 _MI_AO_QueueDraw(_MI_AO_QueueInfo_t *pstQueue, MI_U8 *pu8OutputBuff, MI_S32 s32Size);
__attribute__((visibility("hidden"))) MI_S32 _MI_AO_QueueInit(_MI_AO_QueueInfo_t *pstQueue, MI_S32 s32Size);
__attribute__((visibility("hidden"))) MI_S32 _MI_AO_QueueInsert(_MI_AO_QueueInfo_t *pstQueue, MI_U8 *pu8InputBuff, MI_S32 s32Size);
__attribute__((visibility("hidden"))) MI_S32 _MI_AO_ReSmpInit(MI_AUDIO_DEV AoDevId, MI_AI_CHN AoChn, MI_AUDIO_SampleRate_e eInSampleRate);
__attribute__((visibility("hidden"))) MI_S32 _MI_AO_SendToChnInputPort(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, _MI_AO_QueueInfo_t *pstInputQueue, MI_AUDIO_Frame_t *pstData, MI_S32 s32MilliSec, MI_BOOL bReturnErr);
__attribute__((visibility("hidden"))) MI_S32 _MI_AO_VqeInit(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
__attribute__((visibility("hidden"))) MI_S32 _MI_AO_mSleep(MI_S32 s32Time);
__attribute__((visibility("hidden"))) int _MI_WRAPPER_DEVICE_Open(void);
extern MI_DBG_LEVEL_e _MI_PRINT_GetDebugLevel(const char *name);

extern __attribute__((visibility("hidden"))) _MI_AO_DevInfoUsr_t _gastAoDevInfoUsr[4];
extern __attribute__((visibility("hidden"))) int midev_fd;
extern __attribute__((visibility("hidden"))) FILE *_gastUserData;
extern __attribute__((visibility("hidden"))) FILE *_gastVqeInData;
extern __attribute__((visibility("hidden"))) FILE *_gastVqeOutData;
extern __attribute__((visibility("hidden"))) FILE *_gastResInData;
extern __attribute__((visibility("hidden"))) FILE *_gastResOutData;
extern __attribute__((visibility("hidden"))) FILE *_gastDecInData;
extern __attribute__((visibility("hidden"))) FILE *_gastDecOutData;
#endif
