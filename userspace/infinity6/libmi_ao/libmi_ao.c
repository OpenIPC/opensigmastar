/*
 * libmi_ao.so for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
 * library, with the same exports.
 */
#include "libmi_ao.h"
#include "mi_ioctl.h"
#include <sys/time.h>

HIDDEN _MI_AO_DevInfoUsr_t _gastAoDevInfoUsr[4] = {
	{.AoDevId = 0}, {.AoDevId = 1}, {.AoDevId = 2}, {.AoDevId = 3},
};
HIDDEN int midev_fd = -1;
HIDDEN FILE *_gastUserData;
HIDDEN FILE *_gastVqeInData;
HIDDEN FILE *_gastVqeOutData;
HIDDEN FILE *_gastResInData;
HIDDEN FILE *_gastResOutData;
HIDDEN FILE *_gastDecInData;
HIDDEN FILE *_gastDecOutData;
HIDDEN char g_210c8[] = "Sigmastar Module version: project_commit.7b7bb9706 sdk_commit.7b7bb9706/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531 build_time.20200730093935";
HIDDEN char *g_21d30;

HIDDEN extern char g_210c8[];
HIDDEN extern char *g_21d30;

int _MI_WRAPPER_DEVICE_Open(void)
{
	g_21d30 = g_210c8;
	if (midev_fd == -1) {
		midev_fd = open("/dev/mi_ao", O_RDWR);
	}
	if (midev_fd < 0)
		printf("[%s] failed to open %s!(%s)\n", "ao", "/dev/mi/ao", strerror(errno));
	return midev_fd;
}

FILE *__MI_AO_OpenFile(const char *const path, MI_AUDIO_DEV AoDevId, const char *const tail)
{
	char tmpDumpFileName[512];
	char fileType[10];
	FILE *pFile = NULL;
	MI_AUDIO_SampleRate_e tmpSampleRate;

	if (path == NULL || tail == NULL)
		return NULL;
	if (AoDevId < 0 || AoDevId >= 4)
		return NULL;

	memset(tmpDumpFileName, 0, sizeof(tmpDumpFileName));

	if (strcmp("DecIn", tail) == 0) {
		if (_gastAoDevInfoUsr[AoDevId].astChanInfo[0].stAoAdecConfig.eAdecType ==
		    E_MI_AUDIO_ADEC_TYPE_G711A)
			strncpy(fileType, "g711a", sizeof(fileType) - 1);
		else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[0].stAoAdecConfig.eAdecType ==
			 E_MI_AUDIO_ADEC_TYPE_G711U)
			strncpy(fileType, "g711u", sizeof(fileType) - 1);
		else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[0].stAoAdecConfig.eAdecType ==
			 E_MI_AUDIO_ADEC_TYPE_G726)
			strncpy(fileType, "g726", sizeof(fileType) - 1);
	} else {
		strncpy(fileType, "pcm", sizeof(fileType) - 1);
	}

	if (strcmp("DecIn", tail) == 0 || strcmp("DecOut", tail) == 0) {
		snprintf(tmpDumpFileName, sizeof(tmpDumpFileName) - 1, "%s/MI_AO_Dev%d_%s.%s", path,
			 AoDevId, tail, fileType);
	} else if (strcmp("ResIn", tail) == 0) {
		tmpSampleRate = _gastAoDevInfoUsr[AoDevId].astChanInfo[0].eInResampleRate;
		snprintf(tmpDumpFileName, sizeof(tmpDumpFileName) - 1, "%s/MI_AO_Dev%d_%dK_%s.%s", path,
			 AoDevId, tmpSampleRate / 1000, tail, fileType);
	} else {
		tmpSampleRate = _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate;
		snprintf(tmpDumpFileName, sizeof(tmpDumpFileName) - 1, "%s/MI_AO_Dev%d_%dK_%s.%s", path,
			 AoDevId, tmpSampleRate / 1000, tail, fileType);
	}

	pFile = fopen(tmpDumpFileName, "w+");
	if (pFile == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 333);
			printf("open file[%s] failed:%s", tmpDumpFileName, strerror(errno));
			printf("\x1b[0m");
		}
	}

	return pFile;
}

MI_S32 _MI_AO_OpenDumpFile(MI_AUDIO_DEV AoDevId, MI_AO_DumpType type)
{
	char *pEnvValue = NULL;

	if (AoDevId < 0 || AoDevId >= 4) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 342);
			printf("AoDevId is invalid! AoDevId = %u.\n", AoDevId);
			printf("\x1b[0m");
		}
		return 0xa0052001;
	}

	switch (type) {
	case MI_AO_DUMP_USER:
		pEnvValue = getenv("MI_AO_DUMP_PCM_ENABLE");
		break;
	case MI_AO_DUMP_VQE:
		pEnvValue = getenv("MI_AO_DUMP_VQE_ENABLE");
		break;
	case MI_AO_DUMP_RES:
		pEnvValue = getenv("MI_AO_DUMP_RES_ENABLE");
		break;
	case MI_AO_DUMP_DEC:
		pEnvValue = getenv("MI_AO_DUMP_DEC_ENABLE");
		break;
	default:
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 372);
			printf("dump type error!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0052003;
	}

	if (pEnvValue != NULL && *pEnvValue != '\0' && atoi(pEnvValue) == 1) {
		pEnvValue = getenv("MI_AO_DUMP_PATH");
		if (pEnvValue != NULL && *pEnvValue != '\0') {
			switch (type) {
			case MI_AO_DUMP_USER:
				_gastUserData = __MI_AO_OpenFile(pEnvValue, AoDevId, "Dst");
				if (_gastUserData == NULL) {
					if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
						printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 390);
						printf("Open dump file failed! Dev[%d] Path[%s] Dst \n",
						       AoDevId, pEnvValue);
						printf("\x1b[0m");
						break;
					}
				}
				break;
			case MI_AO_DUMP_VQE:
				_gastVqeInData = __MI_AO_OpenFile(pEnvValue, AoDevId, "VqeIn");
				_gastVqeOutData = __MI_AO_OpenFile(pEnvValue, AoDevId, "VqeOut");
				if (_gastVqeInData == NULL) {
					if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
						printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 401);
						printf("Open dump file failed! Dev[%d] Path[%s] VqeIn \n",
						       AoDevId, pEnvValue);
						printf("\x1b[0m");
					}
				}
				if (_gastVqeOutData == NULL) {
					if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
						printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 405);
						printf("Open dump file failed! Dev[%d] Path[%s] VqeOut \n",
						       AoDevId, pEnvValue);
						printf("\x1b[0m");
						break;
					}
				}
				break;
			case MI_AO_DUMP_RES:
				_gastResInData = __MI_AO_OpenFile(pEnvValue, AoDevId, "ResIn");
				_gastResOutData = __MI_AO_OpenFile(pEnvValue, AoDevId, "ResOut");
				if (_gastResInData == NULL) {
					if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
						printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 416);
						printf("Open dump file failed! Dev[%d] Path[%s] ResIn \n",
						       AoDevId, pEnvValue);
						printf("\x1b[0m");
					}
				}
				if (_gastResOutData == NULL) {
					if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
						printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 420);
						printf("Open dump file failed! Dev[%d] Path[%s] ResOut \n",
						       AoDevId, pEnvValue);
						printf("\x1b[0m");
						break;
					}
				}
				break;
			case MI_AO_DUMP_DEC:
				_gastDecInData = __MI_AO_OpenFile(pEnvValue, AoDevId, "DecIn");
				_gastDecOutData = __MI_AO_OpenFile(pEnvValue, AoDevId, "DecOut");
				if (_gastDecInData == NULL) {
					if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
						printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 431);
						printf("Open dump file failed! Dev[%d] Path[%s] DecIn \n",
						       AoDevId, pEnvValue);
						printf("\x1b[0m");
					}
				}
				if (_gastDecOutData == NULL) {
					if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
						printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 435);
						printf("Open dump file failed! Dev[%d] Path[%s] DecOut \n",
						       AoDevId, pEnvValue);
						printf("\x1b[0m");
						break;
					}
				}
				break;
			}
		} else {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 443);
				
				printf("Env variable \"MI_AO_DUMP_PATH\" has not set!!!\n");
				printf("\x1b[0m");
			}
		}
	}

	return 0;
}

MI_S32 _MI_AO_CloseDumpFile(MI_AUDIO_DEV AoDevId, MI_AO_DumpType type)
{
	if (AoDevId < 0 || AoDevId >= 4) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 451);
			printf("AoDevId is invalid! AoDevId = %u.\n", AoDevId);
			printf("\x1b[0m");
		}
		return 0xa0052001;
	}

	

	switch (type) {
	case MI_AO_DUMP_USER:
		if (_gastUserData != NULL) {
			fclose(_gastUserData);
			_gastUserData = NULL;
			break;
		}
		break;
	case MI_AO_DUMP_VQE:
		if (_gastVqeInData != NULL)
			fclose(_gastVqeInData);
		_gastVqeInData = NULL;
		if (_gastVqeOutData != NULL) {
			fclose(_gastVqeOutData);
			_gastVqeOutData = NULL;
			break;
		}
		break;
	case MI_AO_DUMP_RES:
		if (_gastResInData != NULL)
			fclose(_gastResInData);
		_gastResInData = NULL;
		if (_gastResOutData != NULL) {
			fclose(_gastResOutData);
			_gastResOutData = NULL;
			break;
		}
		break;
	case MI_AO_DUMP_DEC:
		if (_gastDecInData != NULL)
			fclose(_gastDecInData);
		_gastDecInData = NULL;
		if (_gastDecOutData != NULL) {
			fclose(_gastDecOutData);
			_gastDecOutData = NULL;
			break;
		}
		break;
	default:
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 508);
			printf("dump type error!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0052003;
	}

	return 0;
}

SrcConversionMode _MI_AO_GetSrcConvertMode(MI_AUDIO_SampleRate_e eInResampleRate,
					    MI_AUDIO_SampleRate_e eOutSamplerate)
{
	switch (eInResampleRate) {
	case E_MI_AUDIO_SAMPLE_RATE_8000:
		switch (eOutSamplerate) {
		case E_MI_AUDIO_SAMPLE_RATE_16000:
			return SRC_8k_to_16k;
		case E_MI_AUDIO_SAMPLE_RATE_32000:
			return SRC_8k_to_32k;
		case E_MI_AUDIO_SAMPLE_RATE_48000:
			return SRC_8k_to_48k;
		default:
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 574);
				printf("Can't found correct mode for sample rate %d to %d\n", eInResampleRate,
				       eOutSamplerate);
				printf("\x1b[0m");
			}
			break;
		}
		break;
	case E_MI_AUDIO_SAMPLE_RATE_16000:
		switch (eOutSamplerate) {
		case E_MI_AUDIO_SAMPLE_RATE_8000:
			return SRC_16k_to_8k;
		case E_MI_AUDIO_SAMPLE_RATE_32000:
			return SRC_16k_to_32k;
		case E_MI_AUDIO_SAMPLE_RATE_48000:
			return SRC_16k_to_48k;
		default:
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 592);
				printf("Can't found correct mode for sample rate %d to %d\n", eInResampleRate,
				       eOutSamplerate);
				printf("\x1b[0m");
			}
			break;
		}
		break;
	case E_MI_AUDIO_SAMPLE_RATE_32000:
		switch (eOutSamplerate) {
		case E_MI_AUDIO_SAMPLE_RATE_8000:
			return SRC_32k_to_8k;
		case E_MI_AUDIO_SAMPLE_RATE_16000:
			return SRC_32k_to_16k;
		case E_MI_AUDIO_SAMPLE_RATE_48000:
			return SRC_32k_to_48k;
		default:
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 610);
				printf("Can't found correct mode for sample rate %d to %d\n", eInResampleRate,
				       eOutSamplerate);
				printf("\x1b[0m");
			}
			break;
		}
		break;
	case E_MI_AUDIO_SAMPLE_RATE_48000:
		switch (eOutSamplerate) {
		case E_MI_AUDIO_SAMPLE_RATE_8000:
			return SRC_48k_to_8k;
		case E_MI_AUDIO_SAMPLE_RATE_16000:
			return SRC_48k_to_16k;
		case E_MI_AUDIO_SAMPLE_RATE_32000:
			return SRC_48k_to_32k;
		default:
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 628);
				printf("Can't found correct mode for sample rate %d to %d\n", eInResampleRate,
				       eOutSamplerate);
				printf("\x1b[0m");
			}
			break;
		}
		break;
	default:
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 634);
			printf("Can't found correct mode for sample rate %d to %d\n", eInResampleRate,
			       eOutSamplerate);
			printf("\x1b[0m");
		}
		break;
	}

	
	return 12;
}

extern int nanosleep(const struct timespec *req, struct timespec *rem);

MI_S32 _MI_AO_mSleep(MI_S32 s32Time)
{
	struct timespec ts;

	ts.tv_sec = s32Time / 1000;
	ts.tv_nsec = (s32Time % 1000) * 1000000;
	nanosleep(&ts, NULL);
	return 0;
}

MI_S32 _MI_AO_ReSmpInit(MI_AUDIO_DEV AoDevId, MI_AI_CHN AoChn, MI_AUDIO_SampleRate_e eInSampleRate)
{
	MI_U16 u16ChanlNum;
	MI_U32 u32SrcUnit;
	MI_U32 u32Idx;
	MI_S32 s32Ret = 0;
	MI_U32 u32SrcBufSize = 0;
	MI_AUDIO_SampleRate_e eAttrSampleRate = _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate;
	SRCStructProcess stSrcStruct;
	static const MI_U32 au32SrcUnit[3] = { 1024, 512, 256 };

	switch (_gastAoDevInfoUsr[AoDevId].stDevAttr.eSoundmode) {
	case E_MI_AUDIO_SOUND_MODE_MONO:
	case E_MI_AUDIO_SOUND_MODE_QUEUE:
		u16ChanlNum = 1;
		break;
	case E_MI_AUDIO_SOUND_MODE_STEREO:
		u16ChanlNum = 2;
		break;
	default:
		u16ChanlNum = 0;
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 667);
			printf("eSoundmode is illegal = %u.\n", _gastAoDevInfoUsr[AoDevId].stDevAttr.eSoundmode);
			printf("\x1b[0m");
		}
		break;
	}

	u32SrcUnit = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32PtNumPerFrm;

	stSrcStruct.WaveIn_srate = eInSampleRate / 1000;
	stSrcStruct.channel = u16ChanlNum;
	stSrcStruct.mode = _MI_AO_GetSrcConvertMode(eInSampleRate, eAttrSampleRate);
	for (u32Idx = 0; u32Idx < 3; u32Idx++) {
		if (au32SrcUnit[u32Idx] <= u32SrcUnit) {
			u32SrcUnit = au32SrcUnit[u32Idx];
			break;
		}
	}
	if (u32Idx >= 3)
		u32SrcUnit = 256;
	stSrcStruct.point_number = u32SrcUnit;

	if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_GetBufferSize == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 694);
			printf("IaaSrc_GetBufferSize function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}

	u32SrcBufSize = _gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_GetBufferSize(stSrcStruct.mode);
	if (u32SrcBufSize == 0) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 701);
			printf("Src buffer size is zero!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0052003;
	}
	if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
		printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 704);
		printf("Src Buffer size:%d.\n", u32SrcBufSize);
		printf("\x1b[0m");
	}

	_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf = malloc(u32SrcBufSize);
	if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 709);
			printf("Malloc IaaSrc_GetBufferSize failed.\n");
			printf("\x1b[0m");
		}
		return 0xa005200c;
	}

	if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Init == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 715);
			printf("IaaSrc_Init function pointer is NILL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}

	_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle =
		_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Init(
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf, &stSrcStruct);
	if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 726);
			printf("_MI_AO_ReSmpInit Fail !!!!! \n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}

	return s32Ret;
}

HIDDEN extern MI_S32 mi_ao_2478(AudioAnrConfig *pstAnrConfig, AudioEqConfig *pstEqConfig,
				AudioHpfConfig *pstHpfConfig, AudioVadConfig *pstVadConfig,
				AudioDereverbConfig *pstDereverbConfig, AudioAgcConfig *pstAgcConfig);

MI_S32 mi_ao_2478(AudioAnrConfig *pstAnrConfig, AudioEqConfig *pstEqConfig,
		  AudioHpfConfig *pstHpfConfig, AudioVadConfig *pstVadConfig,
		  AudioDereverbConfig *pstDereverbConfig, AudioAgcConfig *pstAgcConfig)
{
	MI_S32 s32Idx = 0;

	printf("###########Vqe arguments start##########\n");
	printf("=========anr==============\n");
	printf("mode = %d\n", pstAnrConfig->user_mode);
	printf("enabel = %d\n", pstAnrConfig->anr_enable);
	printf("eNrSpeed = %d\n", pstAnrConfig->anr_converge_speed);
	printf("u32NrIntensity = %d\n", pstAnrConfig->anr_intensity);
	printf("u32NrSmoothLevel = %d\n", pstAnrConfig->anr_smooth_level);
	printf("===============eq==========\n");
	printf("mode = %d\n", pstEqConfig->user_mode);
	printf("enable = %d\n", pstEqConfig->eq_enable);
	for (s32Idx = 0; s32Idx < 129; s32Idx++)
		printf("db[%d] = %d\n", s32Idx, pstEqConfig->eq_gain_db[s32Idx]);
	printf("===========hpf==================\n");
	printf("mode = %d\n", pstHpfConfig->user_mode);
	printf("enabel = %d\n", pstHpfConfig->hpf_enable);
	printf("eHpfFreq = %d\n", pstHpfConfig->cutoff_frequency);
	printf("=========agc==================\n");
	printf("mode = %d\n", pstAgcConfig->user_mode);
	printf("enable = %d\n", pstAgcConfig->agc_enable);
	printf("u32AttackTime = %d\n", pstAgcConfig->attack_time);
	printf("u32ReleaseTime = %d\n", pstAgcConfig->release_time);
	for (s32Idx = 0; s32Idx < 5; s32Idx++)
		printf("u32InputCompressionRatio[%d] = %d\n", s32Idx,
		       pstAgcConfig->compression_ratio_input[s32Idx]);
	printf("\n");
	for (s32Idx = 0; s32Idx < 5; s32Idx++)
		printf("u32OutputCompressionRatio[%d] = %d\n", s32Idx,
		       pstAgcConfig->compression_ratio_output[s32Idx]);
	printf("\n");
	printf("u32DropGainMax = %d\n", pstAgcConfig->drop_gain_max);
	printf("stAgcGainInfo.S32GainInit = %d\n", pstAgcConfig->gain_info.gain_init);
	printf("stAgcGainInfo.s32GainMax = %d\n", pstAgcConfig->gain_info.gain_max);
	printf("stAgcGainInfo.S32GainMin = %d\n", pstAgcConfig->gain_info.gain_min);
	printf("u32NoiseGateAttenuationDb = %d\n", pstAgcConfig->noise_gate_attenuation_db);
	printf("s32NoiseGateDb = %d\n", pstAgcConfig->noise_gate_db);
	printf("s32TargetLevelDb = %d\n", pstAgcConfig->target_level_db);
	printf("###########Vqe arguments End##########\n");
	return 0;
}

HIDDEN extern MI_S32 mi_ao_2478(AudioAnrConfig *pstAnrConfig, AudioEqConfig *pstEqConfig,
				AudioHpfConfig *pstHpfConfig, AudioVadConfig *pstVadConfig,
				AudioDereverbConfig *pstDereverbConfig, AudioAgcConfig *pstAgcConfig);

MI_S32 _MI_AO_IaaApc_Print(MI_AUDIO_DEV AoDevId, APC_HANDLE hApcHandle)
{
	MI_S32 s32Ret = 0;
	AudioProcessInit stApProcessInit;
	AudioAnrConfig stAnrConfig;
	AudioEqConfig stEqConfig;
	AudioHpfConfig stHpfConfig;
	AudioVadConfig stVadConfig;
	AudioDereverbConfig stDereverbConfig;
	AudioAgcConfig stAgcConfig;

	memset(&stApProcessInit, 0, sizeof(stApProcessInit));
	memset(&stAnrConfig, 0, sizeof(stAnrConfig));
	memset(&stEqConfig, 0, sizeof(stEqConfig));
	memset(&stHpfConfig, 0, sizeof(stHpfConfig));
	memset(&stVadConfig, 0, sizeof(stVadConfig));
	memset(&stDereverbConfig, 0, sizeof(stDereverbConfig));
	memset(&stAgcConfig, 0, sizeof(stAgcConfig));

	if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetConfig == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao")) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", "_MI_AO_IaaApc_Print", 815);
			printf("IaaApc_GetConfig function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}

	s32Ret = _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetConfig(
		hApcHandle, &stApProcessInit, &stAnrConfig, &stEqConfig, &stHpfConfig, &stVadConfig,
		&stDereverbConfig, &stAgcConfig);
	if (s32Ret != 0) {
		printf("IaaApc_GetConfig failed !!!!!\n");
		return 0xa0052120;
	}

	mi_ao_2478(&stAnrConfig, &stEqConfig, &stHpfConfig, NULL, NULL, &stAgcConfig);
	return 0;
}

HIDDEN extern MI_S32 _MI_AO_IaaApc_Print(MI_AUDIO_DEV AoDevId, APC_HANDLE hApcHandle);

MI_S32 _MI_AO_VqeInit(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
	MI_U16 u16ChanlNum;
	MI_S32 s32Ret = 0;
	MI_U32 u32ApcBufSize = 0;
	AudioProcessInit stApstruct;
	AudioApcBufferConfig stApcBufCfg;
	MI_AO_VqeConfig_t stAoVqeConfig;
	AudioAnrConfig stAnrInfo;
	AudioEqConfig stEqInfo;
	AudioHpfConfig stHpfInfo;
	AudioAgcConfig stAgcInfo;

	stAoVqeConfig = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoVqeConfig;

	memset(&stApstruct, 0, sizeof(stApstruct));
	stApstruct.point_number = 128;
	switch (_gastAoDevInfoUsr[AoDevId].stDevAttr.eSoundmode) {
	case E_MI_AUDIO_SOUND_MODE_MONO:
	case E_MI_AUDIO_SOUND_MODE_QUEUE:
		u16ChanlNum = 1;
		break;
	case E_MI_AUDIO_SOUND_MODE_STEREO:
		u16ChanlNum = 2;
		break;
	default:
		u16ChanlNum = 0;
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 851);
			printf("eSoundmode is illegal = %u.\n", _gastAoDevInfoUsr[AoDevId].stDevAttr.eSoundmode);
			printf("\x1b[0m");
		}
		break;
	}
	stApstruct.channel = u16ChanlNum;

	switch (_gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate) {
	case 8000:
		stApstruct.sample_rate = IAA_APC_SAMPLE_RATE_8000;
		break;
	case 16000:
		stApstruct.sample_rate = IAA_APC_SAMPLE_RATE_16000;
		break;
	case 48000:
		stApstruct.sample_rate = IAA_APC_SAMPLE_RATE_48000;
		break;
	default:
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 853);
			printf("eIaaSampleRate is illegal %d\n", _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate);
			printf("\x1b[0m");
		}
		

		return 0xa0052003;
	}

	memset(&stApcBufCfg, 0, sizeof(stApcBufCfg));
	stApcBufCfg.agc_enable = stAoVqeConfig.bAgcOpen;
	stApcBufCfg.anr_enable = stAoVqeConfig.bAnrOpen;
	stApcBufCfg.dr_enable = 0;
	stApcBufCfg.eq_enable = stAoVqeConfig.bEqOpen || stAoVqeConfig.bHpfOpen;
	stApcBufCfg.vad_enable = 0;

	if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetBufferSize == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 866);
			printf("IaaApc_GetBufferSize function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}
	u32ApcBufSize = _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetBufferSize(&stApcBufCfg);
	if (u32ApcBufSize == 0) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 873);
			printf("Apc buffer size is zero!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0052003;
	}
	if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
		printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 876);
		printf("Apc buffer size:%d.\n", u32ApcBufSize);
		printf("\x1b[0m");
	}

	_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf = malloc(u32ApcBufSize);
	if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 881);
			printf("Malloc IaaApc_GetBuffer failed\n");
			printf("\x1b[0m");
		}
		return 0xa005200d;
	}
	if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Init == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 887);
			printf("IaaApc_Init function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}
	_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle =
		_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Init(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf,
			&stApstruct, &stApcBufCfg);
	if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 899);
			printf("IaaApc_Init FAIL !!!!!!!!!!!!!!!!!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0052120;
	}

	memset(&stAnrInfo, 0, sizeof(stAnrInfo));
	stAnrInfo.anr_enable = stAoVqeConfig.bAnrOpen;
	stAnrInfo.user_mode = stAoVqeConfig.stAnrCfg.eMode;
	switch (stAoVqeConfig.stAnrCfg.eNrSpeed) {
	case E_MI_AUDIO_NR_SPEED_LOW:
		stAnrInfo.anr_converge_speed = NR_SPEED_LOW;
		break;
	case E_MI_AUDIO_NR_SPEED_MID:
		stAnrInfo.anr_converge_speed = NR_SPEED_MID;
		break;
	case E_MI_AUDIO_NR_SPEED_HIGH:
		stAnrInfo.anr_converge_speed = NR_SPEED_HIGH;
		break;
	default:
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 907);
			printf("eIaaNrSpeed is illegal %d\n", stAoVqeConfig.stAnrCfg.eNrSpeed);
			printf("\x1b[0m");
		}
		break;
	}
	stAnrInfo.anr_intensity = stAoVqeConfig.stAnrCfg.u32NrIntensity;
	stAnrInfo.anr_smooth_level = stAoVqeConfig.stAnrCfg.u32NrSmoothLevel;

	memset(&stEqInfo, 0, sizeof(stEqInfo));
	stEqInfo.eq_enable = stAoVqeConfig.bEqOpen;
	stEqInfo.user_mode = stAoVqeConfig.stEqCfg.eMode;
	__builtin_memcpy(stEqInfo.eq_gain_db, stAoVqeConfig.stEqCfg.s16EqGainDb, sizeof(stEqInfo.eq_gain_db));

	memset(&stHpfInfo, 0, sizeof(stHpfInfo));
	stHpfInfo.hpf_enable = stAoVqeConfig.bHpfOpen;
	stHpfInfo.user_mode = stAoVqeConfig.stHpfCfg.eMode;
	switch (stAoVqeConfig.stHpfCfg.eHpfFreq) {
	case E_MI_AUDIO_HPF_FREQ_80:
		stHpfInfo.cutoff_frequency = AUDIO_HPF_FREQ_80;
		break;
	case E_MI_AUDIO_HPF_FREQ_120:
		stHpfInfo.cutoff_frequency = AUDIO_HPF_FREQ_120;
		break;
	case E_MI_AUDIO_HPF_FREQ_150:
		stHpfInfo.cutoff_frequency = AUDIO_HPF_FREQ_150;
		break;
	default:
		stHpfInfo.cutoff_frequency = AUDIO_HPF_FREQ_BUTT;
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 921);
			printf("eHpfFreq is illegal = %d \n", stAoVqeConfig.stHpfCfg.eHpfFreq);
			printf("\x1b[0m");
		}
		break;
	}

	memset(&stAgcInfo, 0, sizeof(stAgcInfo));
	stAgcInfo.agc_enable = stAoVqeConfig.bAgcOpen;
	stAgcInfo.user_mode = stAoVqeConfig.stAgcCfg.eMode;
	stAgcInfo.attack_time = stAoVqeConfig.stAgcCfg.u32AttackTime;
	stAgcInfo.release_time = stAoVqeConfig.stAgcCfg.u32ReleaseTime;
	__builtin_memcpy(stAgcInfo.compression_ratio_input, stAoVqeConfig.stAgcCfg.s16Compression_ratio_input,
		sizeof(stAgcInfo.compression_ratio_input));
	__builtin_memcpy(stAgcInfo.compression_ratio_output, stAoVqeConfig.stAgcCfg.s16Compression_ratio_output,
		sizeof(stAgcInfo.compression_ratio_output));
	stAgcInfo.drop_gain_max = stAoVqeConfig.stAgcCfg.u32DropGainMax;
	stAgcInfo.gain_info.gain_init = stAoVqeConfig.stAgcCfg.stAgcGainInfo.s32GainInit;
	stAgcInfo.gain_info.gain_max = stAoVqeConfig.stAgcCfg.stAgcGainInfo.s32GainMax;
	stAgcInfo.gain_info.gain_min = stAoVqeConfig.stAgcCfg.stAgcGainInfo.s32GainMin;
	stAgcInfo.noise_gate_attenuation_db = stAoVqeConfig.stAgcCfg.u32NoiseGateAttenuationDb;
	stAgcInfo.noise_gate_db = stAoVqeConfig.stAgcCfg.s32NoiseGateDb;
	stAgcInfo.target_level_db = stAoVqeConfig.stAgcCfg.s32TargetLevelDb;

	if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 953);
			printf("hApcHandle is NULL!!!!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0052003;
	}
	if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Config == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 959);
			printf("IaaApc_Config function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}
	s32Ret = _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Config(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle, &stAnrInfo,
		&stEqInfo, &stHpfInfo, NULL, NULL, &stAgcInfo);
	if (s32Ret != 0) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 968);
			printf("IaaPac_config FAIL !!!!!!!!!!!!!!!!!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0052120;
	}
	_MI_AO_IaaApc_Print(AoDevId, _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle);

	return s32Ret;
}

MI_S32 _MI_AO_G726Init(MI_AUDIO_DEV AoDevId, stG726State_t *pstG726Info, MI_S32 s32BitRate)
{
	if (pstG726Info == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao")) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", "_MI_AO_G726Init", 981);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}
	if (_gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_init == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao")) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", "_MI_AO_G726Init", 986);
			printf("g726_init function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}

	_gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_init(pstG726Info, s32BitRate);
	return 0;
}

MI_S32 _MI_AO_AdecInit(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
	MI_S32 s32Ret = 0;
	MI_AO_AdecConfig_t stAoAdecConfig;
	stG726State_t *pstG726Info = NULL;

	stAoAdecConfig = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig;

	if (stAoAdecConfig.eAdecType == E_MI_AUDIO_ADEC_TYPE_G726) {
		pstG726Info = malloc(sizeof(stG726State_t));
		if (pstG726Info == NULL) {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1008);
				printf("Invalid parameter! NULL pointer.\n");
				printf("\x1b[0m");
			}
			return 0xa0052006;
		}
		memset(pstG726Info, 0, sizeof(stG726State_t));

		

		switch (stAoAdecConfig.stAdecG726Cfg.eG726Mode) {
		case E_MI_AUDIO_G726_MODE_16:
			_MI_AO_G726Init(AoDevId, pstG726Info, 16000);
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1015);
				printf("_MI_AO_G726Init 16k\n");
				printf("\x1b[0m");
				break;
			}
			break;
		case E_MI_AUDIO_G726_MODE_24:
			_MI_AO_G726Init(AoDevId, pstG726Info, 24000);
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1019);
				printf("_MI_AO_G726Init 24k\n");
				printf("\x1b[0m");
				break;
			}
			break;
		case E_MI_AUDIO_G726_MODE_32:
			_MI_AO_G726Init(AoDevId, pstG726Info, 32000);
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1023);
				printf("_MI_AO_G726Init 32k\n");
				printf("\x1b[0m");
				break;
			}
			break;
		case E_MI_AUDIO_G726_MODE_40:
			_MI_AO_G726Init(AoDevId, pstG726Info, 40000);
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1027);
				printf("_MI_AO_G726Init 40k\n");
				printf("\x1b[0m");
				break;
			}
			break;
		default:
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1030);
				printf("G726 Mode is not find:%d\n",
				       stAoAdecConfig.stAdecG726Cfg.eG726Mode);
				printf("\x1b[0m");
			}
			free(pstG726Info);
			return 0x121;
		}
	}

	_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hG726Handle = pstG726Info;

	return s32Ret;
}

MI_S32 _MI_AO_QueueInit(_MI_AO_QueueInfo_t *pstQueue, MI_S32 s32Size)
{
	if (pstQueue == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao")) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", "_MI_AO_QueueInit", 1045);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}
	if (s32Size <= 0)
		return 0xa0052003;

	pstQueue->pu8Buff = (MI_U8 *)malloc(s32Size);
	if (pstQueue->pu8Buff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao")) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", "_MI_AO_QueueInit", 1051);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}

	pstQueue->s32Front = 0;
	pstQueue->s32Rear = 0;
	pstQueue->s32Size = 0;
	pstQueue->s32Max = s32Size;
	return 0;
}

MI_S32 _MI_AO_QueueDeinit(_MI_AO_QueueInfo_t *pstQueue)
{
	if (pstQueue == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao")) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", "_MI_AO_QueueDeinit", 1063);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}
	if (pstQueue->pu8Buff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao")) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", "_MI_AO_QueueDeinit", 1064);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}

	free(pstQueue->pu8Buff);
	pstQueue->pu8Buff = NULL;
	pstQueue->s32Front = 0;
	pstQueue->s32Rear = 0;
	pstQueue->s32Size = 0;
	pstQueue->s32Max = 0;
	return 0;
}

MI_S32 _MI_AO_QueueClear(_MI_AO_QueueInfo_t *pstQueue)
{
	if (pstQueue != NULL) {
		pstQueue->s32Front = 0;
		pstQueue->s32Rear = 0;
		pstQueue->s32Size = 0;
	}
	return 0;
}

MI_S32 _MI_AO_QueueInsert(_MI_AO_QueueInfo_t *pstQueue, MI_U8 *pu8InputBuff, MI_S32 s32Size)
{
	MI_S32 s32Tmp = 0;

	if (pstQueue == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1093);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}
	if (pstQueue->pu8Buff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1094);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}
	if (pu8InputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1095);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}

	if (s32Size < 0)
		s32Size = 0;

	s32Tmp = pstQueue->s32Size + s32Size;
	if (pstQueue->s32Max < s32Tmp)
		return 0xa005200d;

	if (pstQueue->s32Front + s32Size > pstQueue->s32Max) {
		s32Tmp = pstQueue->s32Max - pstQueue->s32Front;
		memcpy(pstQueue->pu8Buff + pstQueue->s32Front, pu8InputBuff, s32Tmp);
		memcpy(pstQueue->pu8Buff, pu8InputBuff + s32Tmp, s32Size - s32Tmp);
	} else {
		memcpy(pstQueue->pu8Buff + pstQueue->s32Front, pu8InputBuff, s32Size);
	}

	pstQueue->s32Front = (pstQueue->s32Front + s32Size) % pstQueue->s32Max;
	pstQueue->s32Size += s32Size;

	return 0;
}

MI_S32 _MI_AO_QueueDraw(_MI_AO_QueueInfo_t *pstQueue, MI_U8 *pu8OutputBuff, MI_S32 s32Size)
{
	MI_S32 s32Tmp = 0;

	if (pstQueue == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1131);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}
	if (pu8OutputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1132);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}

	if (s32Size < 0)
		s32Size = 0;

	s32Tmp = pstQueue->s32Size - s32Size;
	if (s32Tmp < 0) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1142);
			printf("Queue has not enough data\n");
			printf("\x1b[0m");
		}
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1143);
			printf("Input Size:%d, Remain data Size:%d\n", s32Size, pstQueue->s32Size);
			printf("\x1b[0m");
		}
		return 0xa005200e;
	}

	if (pstQueue->s32Rear + s32Size > pstQueue->s32Max) {
		s32Tmp = pstQueue->s32Max - pstQueue->s32Rear;
		memcpy(pu8OutputBuff, pstQueue->pu8Buff + pstQueue->s32Rear, s32Tmp);
		memcpy(pu8OutputBuff + s32Tmp, pstQueue->pu8Buff, s32Size - s32Tmp);
	} else {
		memcpy(pu8OutputBuff, pstQueue->pu8Buff + pstQueue->s32Rear, s32Size);
	}

	pstQueue->s32Rear = (pstQueue->s32Rear + s32Size) % pstQueue->s32Max;
	pstQueue->s32Size = pstQueue->s32Size - s32Size;

	return 0;
}

MI_S32 _MI_AO_DoVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_Frame_t *pstData, _MI_AO_QueueInfo_t *pstInputQueue, _MI_AO_QueueInfo_t *pstOutputQueue)
{
	MI_S32 s32Ret = 0;
	MI_S32 s32BitwidthByte;
	MI_U16 u16ChanlNum;
	MI_U8 *pu8InputBuff = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff;
	MI_S32 s32GetSize;
	APC_HANDLE hApcHandle;

	if (pu8InputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1173);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}

	switch (pstData->eBitwidth) {
	case E_MI_AUDIO_BIT_WIDTH_16:
		s32BitwidthByte = 2;
		break;
	case E_MI_AUDIO_BIT_WIDTH_24:
		s32BitwidthByte = 4;
		break;
	default:
		s32BitwidthByte = 0;
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1174);
			printf("BitWidth is illegal = %u.\n", pstData->eBitwidth);
			printf("\x1b[0m");
		}
		break;
	}

	switch (pstData->eSoundmode) {
	case E_MI_AUDIO_SOUND_MODE_MONO:
	case E_MI_AUDIO_SOUND_MODE_QUEUE:
		u16ChanlNum = 1;
		break;
	case E_MI_AUDIO_SOUND_MODE_STEREO:
		u16ChanlNum = 2;
		break;
	default:
		u16ChanlNum = 0;
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1175);
			printf("eSoundmode is illegal = %u.\n", pstData->eSoundmode);
			printf("\x1b[0m");
		}
		break;
	}

	s32GetSize = s32BitwidthByte * 128 * u16ChanlNum;
	hApcHandle = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle;

	if (pstInputQueue->s32Size < s32GetSize)
		return s32Ret;

	while (pstInputQueue->s32Size >= s32GetSize) {
		memset(pu8InputBuff, 0, 0x6400);
		s32Ret = _MI_AO_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
		if (s32Ret != 0)
			return s32Ret;

		if (_gastVqeInData)
			fwrite(pu8InputBuff, s32GetSize, 1, _gastVqeInData);

		if (hApcHandle == NULL) {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1205);
				printf("hApcHandle is NULL!!!!!!\n");
				printf("\x1b[0m");
			}
		} else {
			if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Run == NULL) {
				if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
					printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1211);
					printf("IaaApc_Run function pointer is NULL!!!\n");
					printf("\x1b[0m");
				}
				return 0xa0052006;
			}
			s32Ret = _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Run(hApcHandle, (short *)pu8InputBuff);
		}
		if (s32Ret != 0) {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1219);
				printf("IaaApc_Run failed\n");
				printf("\x1b[0m");
			}
			return 0xa0052120;
		}

		if (_gastVqeOutData)
			fwrite(pu8InputBuff, s32GetSize, 1, _gastVqeOutData);

		s32Ret = _MI_AO_QueueInsert(pstOutputQueue, pu8InputBuff, s32GetSize);
	}

	return s32Ret;
}

MI_S32 _MI_AO_G711Decoder(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, _MI_AO_QueueInfo_t *pstInputQueue, _MI_AO_QueueInfo_t *pstOutputQueue, MI_AUDIO_AdecType_e eG711Type)
{
	MI_S32 s32GetSize = 0;
	MI_S32 s32Ret = 0;
	MI_U8 *pu8InputBuff = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff;
	MI_U8 *pu8OutputBuff = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff;

	if (pu8InputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1243);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}
	if (pu8OutputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1244);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}
	memset(pu8InputBuff, 0, 0x6400);
	memset(pu8OutputBuff, 0, 0x6400);

	if (pstInputQueue->s32Size < 0x3200)
		s32GetSize = pstInputQueue->s32Size;
	else
		s32GetSize = 0x3200;

	s32Ret = _MI_AO_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
	if (s32Ret != 0)
		return s32Ret;

	if (_gastDecInData)
		fwrite(pu8InputBuff, s32GetSize, 1, _gastDecInData);

	if (_gastAoDevInfoUsr[AoDevId].stG711LibInfo.G711Decoder == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1273);
			printf("G711Decoder function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}

	switch (eG711Type) {
	case E_MI_AUDIO_ADEC_TYPE_G711A:
		_gastAoDevInfoUsr[AoDevId].stG711LibInfo.G711Decoder((short *)pu8OutputBuff, pu8InputBuff, s32GetSize, 0);
		break;
	case E_MI_AUDIO_ADEC_TYPE_G711U:
		_gastAoDevInfoUsr[AoDevId].stG711LibInfo.G711Decoder((short *)pu8OutputBuff, pu8InputBuff, s32GetSize, 1);
		break;
	default:
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1286);
			printf("G711 Decoder Type not find:%d\n", eG711Type);
			printf("\x1b[0m");
		}
		return 0xa0052009;
	}

	if (_gastDecOutData)
		fwrite(pu8OutputBuff, s32GetSize * 2, 1, _gastDecOutData);

	s32Ret = _MI_AO_QueueInsert(pstOutputQueue, pu8OutputBuff, s32GetSize * 2);

	return s32Ret;
}

MI_S32 _MI_AO_G726Decoder(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, _MI_AO_QueueInfo_t *pstInputQueue, _MI_AO_QueueInfo_t *pstOutputQueue, MI_AUDIO_G726Mode_e eG726Mode)
{
	MI_S32 s32WriteSize = 0;
	MI_U32 u32AdecUnit;
	MI_S32 s32Ret = 0;
	MI_U8 *pu8InputBuff = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff;
	MI_U8 *pu8OutputBuff = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff;
	stG726State_t *hG726Handle = NULL;

	if (pu8InputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1312);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}
	if (pu8OutputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1313);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}

	u32AdecUnit = pstInputQueue->s32Size;
	if (u32AdecUnit < 60)
		return 0;
	if (u32AdecUnit > 1200)
		u32AdecUnit = 1200;
	else
		u32AdecUnit -= u32AdecUnit % 60;

	memset(pu8InputBuff, 0, 0x6400);
	memset(pu8OutputBuff, 0, 0x6400);

	s32Ret = _MI_AO_QueueDraw(pstInputQueue, pu8InputBuff, u32AdecUnit);
	if (s32Ret != 0)
		return s32Ret;

	if (_gastDecInData)
		fwrite(pu8InputBuff, u32AdecUnit, 1, _gastDecInData);

	hG726Handle = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hG726Handle;
	if (hG726Handle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1352);
			printf("hG726Handle is NULL!!!!!!\n");
			printf("\x1b[0m");
		}
	} else {
		if (_gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_decode == NULL) {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1358);
				printf("g726_decode function pointer is NULL!!!\n");
				printf("\x1b[0m");
			}
			return 0xa0052006;
		}
		s32WriteSize = _gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_decode(hG726Handle, (short *)pu8OutputBuff, pu8InputBuff, u32AdecUnit);
	}

	if (s32WriteSize <= 0) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1367);
			printf("s32WriteSize:%d\n", s32WriteSize);
			printf("\x1b[0m");
		}
		return 0x121;
	}
	if (s32WriteSize * 2 > 0x6400) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1373);
			printf("g726 decode size is too big:%d\n", s32WriteSize);
			printf("\x1b[0m");
		}
		return 0x121;
	}

	if (_gastDecOutData)
		fwrite(pu8OutputBuff, s32WriteSize * 2, 1, _gastDecOutData);

	s32Ret = _MI_AO_QueueInsert(pstOutputQueue, pu8OutputBuff, s32WriteSize * 2);

	return s32Ret;
}

MI_S32 _MI_AO_DoAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, _MI_AO_QueueInfo_t *pstInputQueue, _MI_AO_QueueInfo_t *pstOutputQueue, MI_AO_AdecConfig_t *pstAoAdecInfo)
{
	MI_S32 s32Ret = 0;

	switch (pstAoAdecInfo->eAdecType) {
	case E_MI_AUDIO_ADEC_TYPE_G711A:
	case E_MI_AUDIO_ADEC_TYPE_G711U:
		s32Ret = _MI_AO_G711Decoder(AoDevId, AoChn, pstInputQueue, pstOutputQueue,
					    pstAoAdecInfo->eAdecType);
		break;
	case E_MI_AUDIO_ADEC_TYPE_G726:
		s32Ret = _MI_AO_G726Decoder(AoDevId, AoChn, pstInputQueue, pstOutputQueue,
					    pstAoAdecInfo->stAdecG726Cfg.eG726Mode);
		break;
	default:
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1403);
			printf("AdecType is not find:%d\n", pstAoAdecInfo->eAdecType);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052009;
		break;
	}

	return s32Ret;
}

MI_S32 _MI_AO_DoSrc(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_Frame_t *pstData,
		    _MI_AO_QueueInfo_t *pstInputQueue, _MI_AO_QueueInfo_t *pstOutputQueue)
{
	MI_S32 s32BitwidthByte;
	MI_U16 u16ChanlNum;
	MI_U32 u32SrcUnit;
	MI_S32 s32SrcOutSample;
	MI_U32 u32Idx;
	MI_S32 s32GetSize = 0;
	MI_S32 s32Ret = 0;
	MI_U8 *pu8InputBuff = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff;
	MI_U8 *pu8OutputBuff = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff;
	SRC_HANDLE hSrcHandle;
	static const MI_U32 au32SrcUnit[3] = { 1024, 512, 256 };

	if (pu8InputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1425);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}
	if (pu8OutputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1426);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0052006;
	}

	switch (pstData->eBitwidth) {
	case E_MI_AUDIO_BIT_WIDTH_16:
		s32BitwidthByte = 2;
		break;
	case E_MI_AUDIO_BIT_WIDTH_24:
		s32BitwidthByte = 4;
		break;
	default:
		s32BitwidthByte = 0;
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1427);
			printf("BitWidth is illegal = %u.\n", pstData->eBitwidth);
			printf("\x1b[0m");
		}
		break;
	}

	switch (pstData->eSoundmode) {
	case E_MI_AUDIO_SOUND_MODE_MONO:
	case E_MI_AUDIO_SOUND_MODE_QUEUE:
		u16ChanlNum = 1;
		break;
	case E_MI_AUDIO_SOUND_MODE_STEREO:
		u16ChanlNum = 2;
		break;
	default:
		u16ChanlNum = 0;
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1428);
			printf("eSoundmode is illegal = %u.\n", pstData->eSoundmode);
			printf("\x1b[0m");
		}
		break;
	}

	hSrcHandle = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle;
	u32SrcUnit = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32PtNumPerFrm;
	for (u32Idx = 0; u32Idx < 3; u32Idx++) {
		if (au32SrcUnit[u32Idx] <= u32SrcUnit) {
			u32SrcUnit = au32SrcUnit[u32Idx];
			break;
		}
	}
	if (u32Idx >= 3)
		u32SrcUnit = 256;
	s32GetSize = s32BitwidthByte * u32SrcUnit * u16ChanlNum;

	while (pstInputQueue->s32Size > s32GetSize) {
		memset(pu8InputBuff, 0, 0x6400);
		memset(pu8OutputBuff, 0, 0x6400);

		s32Ret = _MI_AO_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
		if (s32Ret != 0)
			return s32Ret;

		s32SrcOutSample = 0;
		if (_gastResInData)
			fwrite(pu8InputBuff, s32GetSize, 1, _gastResInData);

		if (hSrcHandle == NULL) {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1472);
				printf("hSrcHandle is NULL!!!!!!.\n");
				printf("\x1b[0m");
			}
		} else {
			if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Run == NULL) {
				if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
					printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1478);
					printf("IaaSrc_Run function pointer is NULL!!!\n");
					printf("\x1b[0m");
				}
				return 0xa0052006;
			}
			s32SrcOutSample = _gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Run(
				hSrcHandle, (short *)pu8InputBuff, (short *)pu8OutputBuff, u32SrcUnit);
		}

		if (s32SrcOutSample * s32BitwidthByte * u16ChanlNum > 0x6400) {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1486);
				printf("Src out size is too big:%d\n", s32SrcOutSample * s32BitwidthByte * u16ChanlNum);
				printf("\x1b[0m");
			}
			return 0xa005200d;
		}

		if (_gastResOutData)
			fwrite(pu8OutputBuff, s32SrcOutSample * s32BitwidthByte * u16ChanlNum, 1, _gastResOutData);

		s32Ret = _MI_AO_QueueInsert(pstOutputQueue, pu8OutputBuff,
					    s32SrcOutSample * s32BitwidthByte * u16ChanlNum);
		if (s32Ret != 0)
			return s32Ret;
	}

	return 0;
}

MI_S32 _MI_AO_SendToChnInputPort(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, _MI_AO_QueueInfo_t *pstInputQueue, MI_AUDIO_Frame_t *pstData, MI_S32 s32MilliSec, MI_BOOL bReturnErr)
{
	MI_S32 s32Ret = 0;
	MI_S32 s32BitwidthByte;
	MI_S32 s32GetSize;
	MI_U16 u16ChanlNum;
	MI_S32 s32CheckTimes;
	MI_BOOL bBlockEndless;
	MI_U64 u64CurrentTime = 0;
	MI_U8 *pu8OutputBuff = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff;
	MI_U32 u32NumPerFrm;
	MI_AO_QueueStatus_t stQueueStatusInfo;
	MI_AO_SendFrame_t stSendFrame;
	MI_AO_ChnState_t stStatus;
	struct timeval stTime;

	s32CheckTimes = 0;

	switch (pstData->eBitwidth) {
	case E_MI_AUDIO_BIT_WIDTH_16:
		s32BitwidthByte = 2;
		break;
	case E_MI_AUDIO_BIT_WIDTH_24:
		s32BitwidthByte = 4;
		break;
	default:
		s32BitwidthByte = 0;
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1529);
			printf("BitWidth is illegal = %u.\n", pstData->eBitwidth);
			printf("\x1b[0m");
		}
		break;
	}

	switch (pstData->eSoundmode) {
	case E_MI_AUDIO_SOUND_MODE_MONO:
	case E_MI_AUDIO_SOUND_MODE_QUEUE:
		u16ChanlNum = 1;
		break;
	case E_MI_AUDIO_SOUND_MODE_STEREO:
		u16ChanlNum = 2;
		break;
	default:
		u16ChanlNum = 0;
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1530);
			printf("eSoundmode is illegal = %u.\n", pstData->eSoundmode);
			printf("\x1b[0m");
		}
		break;
	}

	if (s32MilliSec == -1) {
		bBlockEndless = 1;
	} else if (s32MilliSec < 0) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1538);
			printf("The timeour param is illegal!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0052003;
	} else if (s32MilliSec <= 4) {
		bBlockEndless = 0;
		s32CheckTimes = 1;
	} else {
		s32CheckTimes = s32MilliSec / 5;
		bBlockEndless = 0;
	}

	u32NumPerFrm = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32PtNumPerFrm;
	s32GetSize = s32BitwidthByte * u32NumPerFrm * u16ChanlNum;

	while (pstInputQueue->s32Size > 0) {
		s32GetSize = pstInputQueue->s32Size;
		if (s32GetSize >= 0x6400)
			s32GetSize = 0x6400;

		while (bBlockEndless || s32CheckTimes >= 0) {
			s32Ret = MI_AO_QueryChnStat(AoDevId, AoChn, &stStatus);
			if (s32Ret != 0)
				return s32Ret;
			if (u16ChanlNum == 1) {
				if ((s32GetSize + 0x40) * 2 >= stStatus.u32ChnFreeNum) {
					if (bBlockEndless || s32CheckTimes-- > 0)
						_MI_AO_mSleep(5);
					else
						return 0xa005200d;
				} else {
					break;
				}
			} else {
				if (s32GetSize + 0x80 >= stStatus.u32ChnFreeNum) {
					if (bBlockEndless || s32CheckTimes-- > 0)
						_MI_AO_mSleep(5);
					else
						return 0xa005200d;
				} else {
					break;
				}
			}
		}

		s32Ret = _MI_AO_QueueDraw(pstInputQueue, pu8OutputBuff, s32GetSize);
		if (s32Ret != 0) {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1619);
				printf("Input Queue has not enough data!!!!\n");
				printf("\x1b[0m");
			}
			return s32Ret;
		}

		if (_gastUserData)
			fwrite(pu8OutputBuff, s32GetSize, 1, _gastUserData);

		memset(&stSendFrame, 0, sizeof(stSendFrame));
		stSendFrame.AoChn = AoChn;
		stSendFrame.AoDevId = AoDevId;
		stSendFrame.stData.apVirAddr[0] = pu8OutputBuff;
		stSendFrame.stData.u32Len = s32GetSize;
		s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40386906, sizeof(stSendFrame),
				  &stSendFrame, "ao");
		if (s32Ret != 0)
			return s32Ret;

		{
			MI_U64 u64StartTime = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].u64StartTime;

			memset(&stQueueStatusInfo, 0, sizeof(stQueueStatusInfo));
			stQueueStatusInfo.AoDevId = AoDevId;
			stQueueStatusInfo.AoChn = AoChn;
			stQueueStatusInfo.s32Max = pstInputQueue->s32Max;
			stQueueStatusInfo.s32Size = pstInputQueue->s32Size;
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].u64GetTotalSize += s32GetSize;
			stQueueStatusInfo.u64GetTotalSize = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].u64GetTotalSize;
			gettimeofday(&stTime, NULL);
			u64CurrentTime = stTime.tv_sec;
			stQueueStatusInfo.u64RunTime = u64CurrentTime - u64StartTime;
			s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40206918, sizeof(stQueueStatusInfo),
					  &stQueueStatusInfo, "ao");
		}
	}

	return s32Ret;
}

MI_BOOL _MI_AO_OpenVqeLib(MI_AUDIO_DEV AoDevId)
{
	_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle = dlopen("libAPC_LINUX.so", RTLD_NOW);
	if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1676);
			printf(" %s: load libAPC_LINUX.so error \n", __func__);
			printf("\x1b[0m");
		}
		return 0;
	}

	_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetBufferSize = dlsym(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_GetBufferSize");
	if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetBufferSize == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1684);
			printf(" %s: dlsym IaaApc_GetBufferSize failed, %s\n", __func__, dlerror());
			printf("\x1b[0m");
		}
		goto fail;
	} else {
		_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Init = dlsym(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_Init");
		if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Init == NULL) {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1692);
				printf(" %s: dlsym IaaApc_Init failed, %s\n", __func__, dlerror());
				printf("\x1b[0m");
			}
			goto fail;
		} else {
			_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Config = dlsym(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_Config");
			if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Config == NULL) {
				if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
					printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1700);
					printf(" %s: dlsym IaaApc_Config failed, %s\n", __func__, dlerror());
					printf("\x1b[0m");
				}
				goto fail;
			} else {
				_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Run = dlsym(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_Run");
				if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Run == NULL) {
					if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1708);
						printf(" %s: dlsym IaaApc_Run failed, %s\n", __func__, dlerror());
						printf("\x1b[0m");
					}
					goto fail;
				} else {
					_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Free = dlsym(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_Free");
					if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Free == NULL) {
						if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
							printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1716);
							printf(" %s: dlsym IaaApc_Free failed, %s\n", __func__, dlerror());
							printf("\x1b[0m");
						}
						goto fail;
					} else {
						_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetLibVersion = dlsym(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_GetLibVersion");
						if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetLibVersion == NULL) {
							if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
								printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1724);
								printf(" %s: dlsym IaaApc_GetLibVersion failed, %s\n", __func__, dlerror());
								printf("\x1b[0m");
							}
							goto fail;
						} else {
							_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetVadOut = dlsym(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_GetVadOut");
							if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetVadOut == NULL) {
								if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
									printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1732);
									printf(" %s: dlsym IaaApc_GetVadOut failed, %s\n", __func__, dlerror());
									printf("\x1b[0m");
								}
								goto fail;
							} else {
								_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetConfig = dlsym(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_GetConfig");
								if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetConfig == NULL) {
									if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
										printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1740);
										printf(" %s: dlsym IaaApc_GetConfig failed, %s\n", __func__, dlerror());
										printf("\x1b[0m");
									}
									goto fail;
								} else {
									if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_INFO) {
										printf("\x1b[1;32m[MI INFO]:%s[%d]: ", __func__, 1743);
										printf(" %s: success\n", __func__);
										printf("\x1b[0m");
									}
									return 1;
								}
							}
						}
					}
				}
			}
		}
	}

fail:
	if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle != NULL) {
		dlclose(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle);
		_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle = NULL;
	}
	memset(&_gastAoDevInfoUsr[AoDevId].stVqeLibInfo, 0, sizeof(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo));

	return 0;
}

void _MI_AO_CloseVqeLib(MI_AUDIO_DEV AoDevId)
{
	if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle != NULL) {
		dlclose(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle);
		_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle = NULL;
	}
	memset(&_gastAoDevInfoUsr[AoDevId].stVqeLibInfo, 0, sizeof(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo));
}

MI_BOOL _MI_AO_OpenSrcLib(MI_AUDIO_DEV AoDevId)
{
	_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle = dlopen("libSRC_LINUX.so", RTLD_NOW);
	if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1774);
			printf(" %s: load libSRC_LINUX.so error \n", __func__);
			printf("\x1b[0m");
		}
		return 0;
	}

	_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_GetBufferSize = dlsym(_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle, "IaaSrc_GetBufferSize");
	if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_GetBufferSize == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1782);
			printf(" %s: dlsym IaaSrc_GetBufferSize failed, %s\n", __func__, dlerror());
			printf("\x1b[0m");
		}
		goto fail;
	} else {
		_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Init = dlsym(_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle, "IaaSrc_Init");
		if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Init == NULL) {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1790);
				printf(" %s: dlsym IaaSrc_Init failed, %s\n", __func__, dlerror());
				printf("\x1b[0m");
			}
			goto fail;
		} else {
			_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Run = dlsym(_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle, "IaaSrc_Run");
			if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Run == NULL) {
				if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
					printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1798);
					printf(" %s: dlsym IaaSrc_Run failed, %s\n", __func__, dlerror());
					printf("\x1b[0m");
				}
				goto fail;
			} else {
				_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Release = dlsym(_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle, "IaaSrc_Release");
				if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Release == NULL) {
					if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1806);
						printf(" %s: dlsym IaaSrc_Release failed, %s\n", __func__, dlerror());
						printf("\x1b[0m");
					}
					goto fail;
				} else {
					if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_INFO) {
						printf("\x1b[1;32m[MI INFO]:%s[%d]: ", __func__, 1810);
						printf(" %s: success\n", __func__);
						printf("\x1b[0m");
					}
					return 1;
				}
			}
		}
	}

fail:
	if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle != NULL) {
		dlclose(_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle);
		_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle = NULL;
	}
	memset(&_gastAoDevInfoUsr[AoDevId].stSrcLibInfo, 0, sizeof(_gastAoDevInfoUsr[AoDevId].stSrcLibInfo));

	return 0;
}

void _MI_AO_CloseSrcLib(MI_AUDIO_DEV AoDevId)
{
	if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle != NULL) {
		dlclose(_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle);
		_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle = NULL;
	}
	memset(&_gastAoDevInfoUsr[AoDevId].stSrcLibInfo, 0, sizeof(_gastAoDevInfoUsr[AoDevId].stSrcLibInfo));
}

MI_BOOL _MI_AO_OpenG711Lib(MI_AUDIO_DEV AoDevId)
{
	_gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle = dlopen("libg711.so", RTLD_NOW);
	if (_gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1841);
			printf(" %s: load libg711.so error \n", __func__);
			printf("\x1b[0m");
		}
		return 0;
	}

	_gastAoDevInfoUsr[AoDevId].stG711LibInfo.G711Encoder =
		(void (*)(short *, unsigned char *, int, int))dlsym(_gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle, "G711Encoder");
	if (_gastAoDevInfoUsr[AoDevId].stG711LibInfo.G711Encoder == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1849);
			printf(" %s: dlsym G711Encoder failed, %s\n", __func__, dlerror());
			printf("\x1b[0m");
		}
		goto FAIL;
	} else {
		_gastAoDevInfoUsr[AoDevId].stG711LibInfo.G711Decoder =
			(void (*)(short *, unsigned char *, int, int))dlsym(_gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle, "G711Decoder");
		if (_gastAoDevInfoUsr[AoDevId].stG711LibInfo.G711Decoder == NULL) {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1857);
				printf(" %s: dlsym G711Decoder failed, %s\n", __func__, dlerror());
				printf("\x1b[0m");
			}
			goto FAIL;
		} else {
			_gastAoDevInfoUsr[AoDevId].stG711LibInfo.G711Covert =
				(void (*)(unsigned char *, unsigned char *, int, int))dlsym(_gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle, "G711Covert");
			if (_gastAoDevInfoUsr[AoDevId].stG711LibInfo.G711Covert == NULL) {
				if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
					printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1865);
					printf(" %s: dlsym G711Covert failed, %s\n", __func__, dlerror());
					printf("\x1b[0m");
				}
				goto FAIL;
			} else {
				if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_INFO) {
					printf("\x1b[1;32m[MI INFO]:%s[%d]: ", __func__, 1869);
					printf(" %s: success\n", __func__);
					printf("\x1b[0m");
				}
				return 1;
			}
		}
	}

FAIL:
	if (_gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle != NULL) {
		dlclose(_gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle);
		_gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle = NULL;
	}
	memset(&_gastAoDevInfoUsr[AoDevId].stG711LibInfo, 0, sizeof(_gastAoDevInfoUsr[AoDevId].stG711LibInfo));
	return 0;
}

void _MI_AO_CloseG711Lib(MI_AUDIO_DEV AoDevId)
{
	if (_gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle != NULL) {
		dlclose(_gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle);
		_gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle = NULL;
	}
	memset(&_gastAoDevInfoUsr[AoDevId].stG711LibInfo, 0, sizeof(_gastAoDevInfoUsr[AoDevId].stG711LibInfo));
}

MI_BOOL _MI_AO_OpenG726Lib(MI_AUDIO_DEV AoDevId)
{
	_gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle = dlopen("libg726.so", RTLD_NOW);
	if (_gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1900);
			printf(" %s: load libg726.so error \n", __func__);
			printf("\x1b[0m");
		}
		return 0;
	}

	_gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_init = dlsym(_gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle, "g726_init");
	if (_gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_init == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1908);
			printf(" %s: dlsym g726_init failed, %s\n", __func__, dlerror());
			printf("\x1b[0m");
		}
		goto fail;
	} else {
		_gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_decode = dlsym(_gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle, "g726_decode");
		if (_gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_decode == NULL) {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1916);
				printf(" %s: dlsym g726_decode failed, %s\n", __func__, dlerror());
				printf("\x1b[0m");
			}
			goto fail;
		} else {
			_gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_encode = dlsym(_gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle, "g726_encode");
			if (_gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_encode == NULL) {
				if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
					printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1924);
					printf(" %s: dlsym g726_encode failed, %s\n", __func__, dlerror());
					printf("\x1b[0m");
				}
				goto fail;
			} else {
				if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_INFO) {
					printf("\x1b[1;32m[MI INFO]:%s[%d]: ", __func__, 1928);
					printf(" %s: success\n", __func__);
					printf("\x1b[0m");
				}
				return 1;
			}
		}
	}

fail:
	if (_gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle != NULL) {
		dlclose(_gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle);
		_gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle = NULL;
	}
	memset(&_gastAoDevInfoUsr[AoDevId].stG726LibInfo, 0, sizeof(_gastAoDevInfoUsr[AoDevId].stG726LibInfo));

	return 0;
}

void _MI_AO_CloseG726Lib(MI_AUDIO_DEV AoDevId)
{
	if (_gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle != NULL) {
		dlclose(_gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle);
		_gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle = NULL;
	}
	memset(&_gastAoDevInfoUsr[AoDevId].stG726LibInfo, 0, sizeof(_gastAoDevInfoUsr[AoDevId].stG726LibInfo));
}

MI_S32 MI_AO_SetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr)
{
	MI_S32 s32Ret = 0;
	MI_AO_SetPubAttr_t stSetPubAttr;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 1961, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 1961, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	if (pstAttr == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1965);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052006;
	} else if (pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_8000 &&
		   pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_16000 &&
		   pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_32000 &&
		   pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_48000) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1976);
			printf("Invalid sample rate!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052003;
	} else if (pstAttr->eBitwidth != E_MI_AUDIO_BIT_WIDTH_16) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1983);
			printf("Invalid bit width!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052003;
	} else if (pstAttr->eSoundmode != E_MI_AUDIO_SOUND_MODE_MONO &&
		   pstAttr->eSoundmode != E_MI_AUDIO_SOUND_MODE_STEREO) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1991);
			printf("Invalid sound mode!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052003;
	} else if ((pstAttr->eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO && pstAttr->u32ChnCnt != 1) ||
		   (pstAttr->eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO && pstAttr->u32ChnCnt != 2)) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2003);
			printf("Sound mode and channel count do not match!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052003;
	} else if (pstAttr->u32PtNumPerFrm == 0 || pstAttr->u32PtNumPerFrm > pstAttr->eSamplerate) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2010);
			printf("Invalid PtNum!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052003;
	} else if (pstAttr->eWorkmode != E_MI_AUDIO_MODE_I2S_MASTER &&
		   pstAttr->eWorkmode != E_MI_AUDIO_MODE_I2S_SLAVE &&
		   pstAttr->eWorkmode != E_MI_AUDIO_MODE_TDM_MASTER) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2020);
			printf("Invalid I2S Mode!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052003;
	} else {
		memset(&stSetPubAttr, 0, sizeof(stSetPubAttr));
		stSetPubAttr.AoDevId = AoDevId;
		memcpy(&stSetPubAttr.stPubAttr, pstAttr, sizeof(stSetPubAttr.stPubAttr));
		s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40306900, sizeof(stSetPubAttr),
				  &stSetPubAttr, "ao");
		if (s32Ret == 0) {
			_gastAoDevInfoUsr[AoDevId].bDevAttrSet = 1;
			memcpy(&_gastAoDevInfoUsr[AoDevId].stDevAttr, pstAttr, sizeof(MI_AUDIO_Attr_t));
		}
	}

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2039, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2039, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_GetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr)
{
	MI_S32 s32Ret = 0;
	MI_AO_GetPubAttr_t stGetPubAttr;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2050, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2050, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	if (pstAttr == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2054);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052006;
	} else {
		memset(&stGetPubAttr, 0, sizeof(stGetPubAttr));
		stGetPubAttr.AoDevId = AoDevId;
		s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0306901, sizeof(stGetPubAttr),
				  &stGetPubAttr, "ao");
		if (s32Ret == 0)
			memcpy(pstAttr, &stGetPubAttr.stPubAttr, sizeof(MI_AUDIO_Attr_t));
	}

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2067, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2067, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_Enable(MI_AUDIO_DEV AoDevId)
{
	MI_S32 s32Ret = 0;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2076, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2076, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046902, sizeof(AoDevId), &AoDevId, "ao");
	if (s32Ret == 0) {
		_MI_AO_OpenVqeLib(AoDevId);
		_MI_AO_OpenSrcLib(AoDevId);
		_MI_AO_OpenG711Lib(AoDevId);
		_MI_AO_OpenG726Lib(AoDevId);
		_gastAoDevInfoUsr[AoDevId].bDevEnable = 1;
	}

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2090, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2090, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_Disable(MI_AUDIO_DEV AoDevId)
{
	MI_S32 s32Ret = 0;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2099, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2099, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046903, sizeof(AoDevId), &AoDevId, "ao");
	if (s32Ret == 0) {
		_MI_AO_CloseVqeLib(AoDevId);
		_MI_AO_CloseSrcLib(AoDevId);
		_MI_AO_CloseG711Lib(AoDevId);
		_MI_AO_CloseG726Lib(AoDevId);
		_gastAoDevInfoUsr[AoDevId].bDevEnable = 0;
	}

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2115, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2115, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_EnableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
	MI_S32 s32Ret = 0;
	MI_AO_EnableChn_t stEnableChn;
	MI_BOOL bInitSuccess = 1;
	struct timeval tv;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2127, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2127, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 2127, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 2127, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);

	memset(&stEnableChn, 0, sizeof(stEnableChn));
	stEnableChn.AoDevId = AoDevId;
	stEnableChn.AoChn = AoChn;

	if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable == 1) {
		s32Ret = 0;
		goto EXIT;
	}

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086904, sizeof(stEnableChn),
			  &stEnableChn, "ao");
	if (s32Ret == 0) {
		s32Ret = _MI_AO_QueueInit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnOutputQueue,
					  25600);
		_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff = malloc(25600);
		_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff = malloc(25600);
		if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff == NULL ||
		    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff == NULL ||
		    s32Ret != 0)
			bInitSuccess = 0;

		if (!bInitSuccess) {
			
			MI_AO_DisableChn_t stDisableChn;

			memset(&stDisableChn, 0, sizeof(stDisableChn));
			stDisableChn.AoDevId = AoDevId;
			stDisableChn.AoChn = AoChn;
			MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086905, sizeof(stDisableChn),
				 &stDisableChn, "ao");
			_MI_AO_QueueDeinit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnOutputQueue);
			if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff != NULL) {
				free(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff);
				_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff = NULL;
			}
			if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff != NULL) {
				free(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff);
				_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff = NULL;
			}
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2175);
				printf("Enable chn fail!!!\n");
				printf("\x1b[0m");
			}
			s32Ret = 0xa005200c;
			goto EXIT;
		} else {
			gettimeofday(&tv, NULL);
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].u64StartTime = tv.tv_sec;
			_MI_AO_OpenDumpFile(AoDevId, MI_AO_DUMP_USER);

			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoSendDataInfo.AoDevId = AoDevId;
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoSendDataInfo.AoChn = AoChn;
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].u64GetTotalSize = 0;
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable = 1;
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].s32ChnId = AoChn;
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bPortEnable = 1;
		}
	}

EXIT:
	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2201, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2201, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 2201, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 2201, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_DisableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
	MI_S32 s32Ret = 0;
	MI_AO_DisableChn_t stDisableChn;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2211, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2211, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 2211, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 2211, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);

	memset(&stDisableChn, 0, sizeof(stDisableChn));
	stDisableChn.AoDevId = AoDevId;
	stDisableChn.AoChn = AoChn;

	if (!_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable) {
		s32Ret = 0;
		goto EXIT;
	}

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086905, sizeof(stDisableChn),
			  &stDisableChn, "ao");
	if (s32Ret == 0) {
		_MI_AO_QueueDeinit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnOutputQueue);
		if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff != NULL) {
			free(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff);
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff = NULL;
		}
		if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff != NULL) {
			free(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff);
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff = NULL;
		}
		_MI_AO_CloseDumpFile(AoDevId, MI_AO_DUMP_USER);

		_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable = 0;
		_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bPortEnable = 0;
		_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable = 0;
		_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bResampleEnable = 0;
	}

EXIT:
	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2248, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2248, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 2248, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 2248, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_SendFrame(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_Frame_t *pstData, MI_S32 s32MilliSec)
{
	MI_S32 s32Ret = 0;
	MI_AO_AdecConfig_t *pstAoAdecInfo = NULL;
	_MI_AO_QueueInfo_t *pstAdecInputQueue = NULL;
	_MI_AO_QueueInfo_t *pstChnOutputQueue = NULL;
	_MI_AO_QueueInfo_t *pstSrcInputQueue = NULL;
	_MI_AO_QueueInfo_t *pstVqeInputQueue = NULL;
	MI_BOOL bResampleEnable = 0;
	MI_BOOL bAdecEnable = 0;
	MI_BOOL bVqeEnable = 0;
	MI_BOOL bNoBuff = 0;
	MI_U32 u32LenPerChanl;
	MI_U32 u32EstimatedTotalDataSize = 0;
	MI_U32 u32EstimatedAdecQueueSize = 0;
	MI_U32 u32EstimatedSrcQueueSize = 0;
	MI_U32 u32EstimatedVqeQueueSize = 0;
	MI_U32 u32EstimatedChnQueueSize = 0;
	MI_U32 u32AdecUnit;
	MI_U32 u32SrcUnit;
	MI_S32 s32GetSize;
	MI_S32 s32BitwidthByte;
	MI_U16 u16ChanlNum;
	MI_BOOL bHaveEnoughSize = 0;
	MI_AO_ChnState_t stStatus;
	MI_S32 s32CheckTimes = 0;
	MI_BOOL bBlockEndless;
	MI_U32 u32Idx;
	static const MI_U32 au32SrcUnit[3] = { 1024, 512, 256 };

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2288, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2288, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 2288, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 2288, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);

	if (pstData == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2293);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052006;
		goto EXIT;
	}
	if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1) {
		s32Ret = 0xa0052017;
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2301);
			printf("Dev is disable!!!\n");
			printf("\x1b[0m");
		}
		goto EXIT;
	}
	if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1) {
		s32Ret = 0xa0052017;
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2308);
			printf("Chn is disable!!!\n");
			printf("\x1b[0m");
		}
		goto EXIT;
	}
	if (pstData->u32Len == 0 || pstData->u32Len > 25600) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2314);
			printf("pstData->u32Len is error, pstData->u32Len[%d], range(0,%d].\n",
			       pstData->u32Len, 25600);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052003;
		goto EXIT;
	}
	if (s32MilliSec < 0 && s32MilliSec != -1) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2321);
			printf("The timeout param is illegal!!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052003;
		goto EXIT;
	}

	u32LenPerChanl = pstData->u32Len;
	pstData->eBitwidth = _gastAoDevInfoUsr[AoDevId].stDevAttr.eBitwidth;
	pstData->eSoundmode = _gastAoDevInfoUsr[AoDevId].stDevAttr.eSoundmode;
	bResampleEnable = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bResampleEnable;
	bAdecEnable = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable;
	bVqeEnable = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable;
	pstAdecInputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAdecInputQueue;
	pstChnOutputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnOutputQueue;
	pstSrcInputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stSrcInputQueue;
	pstVqeInputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stVqeInputQueue;
	pstAoAdecInfo = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig;

	if (s32MilliSec == -1) {
		bBlockEndless = 1;
	} else if (s32MilliSec < 0) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2348);
			printf("The timeour param is illegal!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052003;
		goto EXIT;
	} else if (s32MilliSec < 5) {
		bBlockEndless = 0;
		s32CheckTimes = 1;
	} else {
		s32CheckTimes = s32MilliSec / 5;
		bBlockEndless = 0;
	}

	switch (pstData->eSoundmode) {
	case E_MI_AUDIO_SOUND_MODE_MONO:
	case E_MI_AUDIO_SOUND_MODE_QUEUE:
		u16ChanlNum = 1;
		break;
	case E_MI_AUDIO_SOUND_MODE_STEREO:
		u16ChanlNum = 2;
		break;
	default:
		u16ChanlNum = 0;
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2363);
			printf("eSoundmode is illegal = %u.\n", pstData->eSoundmode);
			printf("\x1b[0m");
		}
		break;
	}

	
	u32EstimatedTotalDataSize = u32LenPerChanl;
	if (bAdecEnable) {
		u32EstimatedAdecQueueSize = pstAdecInputQueue->s32Size + u32EstimatedTotalDataSize;
		if (pstAdecInputQueue->s32Max < u32EstimatedAdecQueueSize) {
			bNoBuff = 1;
			u32EstimatedAdecQueueSize = pstAdecInputQueue->s32Size;
		}

		if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig.eAdecType == E_MI_AUDIO_ADEC_TYPE_G711A ||
		    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig.eAdecType == E_MI_AUDIO_ADEC_TYPE_G711U) {
			if (u32EstimatedAdecQueueSize >= 12800)
				u32EstimatedTotalDataSize = 25600;
			else
				u32EstimatedTotalDataSize = u32EstimatedAdecQueueSize * 2;
		} else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig.eAdecType == E_MI_AUDIO_ADEC_TYPE_G726) {
			u32AdecUnit = u32EstimatedAdecQueueSize;
			if (u32AdecUnit < 60) {
				u32EstimatedTotalDataSize = 0;
			} else {
				if (u32AdecUnit > 1200)
					u32AdecUnit = 1200;
				else
					u32AdecUnit = u32AdecUnit - u32AdecUnit % 60;

				if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig.stAdecG726Cfg.eG726Mode == E_MI_AUDIO_G726_MODE_16)
					u32EstimatedTotalDataSize = u32AdecUnit / 2 * 16;
				else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig.stAdecG726Cfg.eG726Mode == E_MI_AUDIO_G726_MODE_24)
					u32EstimatedTotalDataSize = u32AdecUnit / 3 * 16;
				else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig.stAdecG726Cfg.eG726Mode == E_MI_AUDIO_G726_MODE_32)
					u32EstimatedTotalDataSize = u32AdecUnit / 4 * 16;
				else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig.stAdecG726Cfg.eG726Mode == E_MI_AUDIO_G726_MODE_40)
					u32EstimatedTotalDataSize = u32AdecUnit / 5 * 16;
			}
		}
	}

	if (bResampleEnable) {
		u32EstimatedSrcQueueSize = pstSrcInputQueue->s32Size + u32EstimatedTotalDataSize;
		if (pstSrcInputQueue->s32Max < u32EstimatedSrcQueueSize) {
			bNoBuff = 1;
			u32EstimatedSrcQueueSize = pstSrcInputQueue->s32Size;
		}

		u32SrcUnit = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32PtNumPerFrm;
		switch (pstData->eBitwidth) {
		case E_MI_AUDIO_BIT_WIDTH_16:
			s32BitwidthByte = 2;
			break;
		case E_MI_AUDIO_BIT_WIDTH_24:
			s32BitwidthByte = 4;
			break;
		default:
			s32BitwidthByte = 0;
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2438);
				printf("BitWidth is illegal = %u.\n", pstData->eBitwidth);
				printf("\x1b[0m");
			}
			break;
		}
		switch (pstData->eSoundmode) {
		case E_MI_AUDIO_SOUND_MODE_MONO:
		case E_MI_AUDIO_SOUND_MODE_QUEUE:
			u16ChanlNum = 1;
			break;
		case E_MI_AUDIO_SOUND_MODE_STEREO:
			u16ChanlNum = 2;
			break;
		default:
			u16ChanlNum = 0;
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2439);
				printf("eSoundmode is illegal = %u.\n", pstData->eSoundmode);
				printf("\x1b[0m");
			}
			break;
		}

		for (u32Idx = 0; u32Idx < 3; u32Idx++) {
			if (au32SrcUnit[u32Idx] <= u32SrcUnit) {
				u32SrcUnit = au32SrcUnit[u32Idx];
				break;
			}
		}
		if (u32Idx >= 3)
			u32SrcUnit = 256;

		s32GetSize = s32BitwidthByte * u32SrcUnit * u16ChanlNum;
		if (s32GetSize <= u32EstimatedSrcQueueSize)
			u32EstimatedTotalDataSize = u32EstimatedSrcQueueSize / s32GetSize * s32BitwidthByte *
						    u16ChanlNum * u32SrcUnit *
						    _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate /
						    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].eInResampleRate;
		else
			u32EstimatedTotalDataSize = 0;
	}

	if (bVqeEnable) {
		u32EstimatedVqeQueueSize = pstVqeInputQueue->s32Size + u32EstimatedTotalDataSize;
		if (pstVqeInputQueue->s32Max < u32EstimatedVqeQueueSize) {
			bNoBuff = 1;
			u32EstimatedVqeQueueSize = pstVqeInputQueue->s32Size;
		}

		switch (pstData->eBitwidth) {
		case E_MI_AUDIO_BIT_WIDTH_16:
			s32BitwidthByte = 2;
			break;
		case E_MI_AUDIO_BIT_WIDTH_24:
			s32BitwidthByte = 4;
			break;
		default:
			s32BitwidthByte = 0;
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2475);
				printf("BitWidth is illegal = %u.\n", pstData->eBitwidth);
				printf("\x1b[0m");
			}
			break;
		}
		switch (pstData->eSoundmode) {
		case E_MI_AUDIO_SOUND_MODE_MONO:
		case E_MI_AUDIO_SOUND_MODE_QUEUE:
			u16ChanlNum = 1;
			break;
		case E_MI_AUDIO_SOUND_MODE_STEREO:
			u16ChanlNum = 2;
			break;
		default:
			u16ChanlNum = 0;
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2476);
				printf("eSoundmode is illegal = %u.\n", pstData->eSoundmode);
				printf("\x1b[0m");
			}
			break;
		}

		s32GetSize = s32BitwidthByte * 128 * u16ChanlNum;
		u32EstimatedTotalDataSize = u32EstimatedVqeQueueSize / s32GetSize * s32GetSize;
	}

	u32EstimatedChnQueueSize = pstChnOutputQueue->s32Size + u32EstimatedTotalDataSize;
	if (pstChnOutputQueue->s32Max < u32EstimatedChnQueueSize) {
		bNoBuff = 1;
		u32EstimatedChnQueueSize = pstChnOutputQueue->s32Size;
	}
	u32EstimatedTotalDataSize = u32EstimatedChnQueueSize;

	
	while (bBlockEndless || s32CheckTimes-- >= 0) {
		s32Ret = MI_AO_QueryChnStat(AoDevId, AoChn, &stStatus);
		if (s32Ret != 0)
			goto EXIT;

		if (u16ChanlNum == 1) {
			if ((u32EstimatedTotalDataSize + 64) * 2 >= stStatus.u32ChnTotalNum) {
				if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
					printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2507);
					printf("Need size[%d] > total Dma buffer size[%d].\n",
					       (u32EstimatedTotalDataSize + 64) * 2, stStatus.u32ChnTotalNum);
					printf("\x1b[0m");
				}
				s32Ret = 0xa005200d;
				goto EXIT;
			}
			if ((u32EstimatedTotalDataSize + 64) * 2 >= stStatus.u32ChnFreeNum) {
				bHaveEnoughSize = 0;
				if (s32CheckTimes >= 0)
					_MI_AO_mSleep(5);
				continue;
			}
			bHaveEnoughSize = 1;
			break;
		} else {
			if (u32EstimatedTotalDataSize + 128 >= stStatus.u32ChnTotalNum) {
				if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
					printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2531);
					printf("Need size[%d] > total Dma buffer size[%d].\n",
					       u32EstimatedTotalDataSize + 128, stStatus.u32ChnTotalNum);
					printf("\x1b[0m");
				}
				s32Ret = 0xa005200d;
				goto EXIT;
			}
			if (u32EstimatedTotalDataSize + 128 >= stStatus.u32ChnFreeNum) {
				bHaveEnoughSize = 0;
				if (s32CheckTimes >= 0)
					_MI_AO_mSleep(5);
				continue;
			}
			bHaveEnoughSize = 1;
			break;
		}
	}
	if (!bHaveEnoughSize) {
		s32Ret = 0xa005200d;
		goto EXIT;
	}

	if (bAdecEnable) {
		s32Ret = _MI_AO_QueueInsert(pstAdecInputQueue, pstData->apVirAddr[0], u32LenPerChanl);
		if (s32Ret == 0xa005200d)
			bNoBuff = 1;
	} else if (bResampleEnable) {
		s32Ret = _MI_AO_QueueInsert(pstSrcInputQueue, pstData->apVirAddr[0], u32LenPerChanl);
		if (s32Ret == 0xa005200d)
			bNoBuff = 1;
	} else if (bVqeEnable) {
		s32Ret = _MI_AO_QueueInsert(pstVqeInputQueue, pstData->apVirAddr[0], u32LenPerChanl);
		if (s32Ret == 0xa005200d)
			bNoBuff = 1;
	} else {
		s32Ret = _MI_AO_QueueInsert(pstChnOutputQueue, pstData->apVirAddr[0], u32LenPerChanl);
		if (s32Ret == 0xa005200d)
			bNoBuff = 1;
	}

	if (bAdecEnable && bResampleEnable) {
		s32Ret = _MI_AO_DoAdec(AoDevId, AoChn, pstAdecInputQueue, pstSrcInputQueue, pstAoAdecInfo);
		if (s32Ret != 0) {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2618);
				printf("_MI_AO_DoAdec failed\n");
				printf("\x1b[0m");
			}
			goto EXIT;
		}
	} else if (bAdecEnable && bVqeEnable) {
		s32Ret = _MI_AO_DoAdec(AoDevId, AoChn, pstAdecInputQueue, pstVqeInputQueue, pstAoAdecInfo);
		if (s32Ret != 0) {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2627);
				printf("_MI_AO_DoAdec failed\n");
				printf("\x1b[0m");
			}
			goto EXIT;
		}
	} else if (bAdecEnable) {
		s32Ret = _MI_AO_DoAdec(AoDevId, AoChn, pstAdecInputQueue, pstChnOutputQueue, pstAoAdecInfo);
		if (s32Ret != 0) {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2636);
				printf("_MI_AO_DoAdec failed\n");
				printf("\x1b[0m");
			}
			goto EXIT;
		}
	}

	if (bResampleEnable && bVqeEnable) {
		s32Ret = _MI_AO_DoSrc(AoDevId, AoChn, pstData, pstSrcInputQueue, pstVqeInputQueue);
		if (s32Ret != 0) {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2646);
				printf("_MI_AO_DoSrc failed\n");
				printf("\x1b[0m");
			}
			goto EXIT;
		}
	} else if (bResampleEnable) {
		s32Ret = _MI_AO_DoSrc(AoDevId, AoChn, pstData, pstSrcInputQueue, pstChnOutputQueue);
		if (s32Ret != 0) {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2655);
				printf("_MI_AO_DoSrc failed\n");
				printf("\x1b[0m");
			}
			goto EXIT;
		}
	}

	if (bVqeEnable) {
		s32Ret = _MI_AO_DoVqe(AoDevId, AoChn, pstData, pstVqeInputQueue, pstChnOutputQueue);
		if (s32Ret != 0) {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2665);
				printf("_MI_AO_DoVqe failed\n");
				printf("\x1b[0m");
			}
			goto EXIT;
		}
	}

	s32Ret = _MI_AO_SendToChnInputPort(AoDevId, AoChn, pstChnOutputQueue, pstData, 0, 1);
	if (s32Ret != 0)
		goto EXIT;
	if (bNoBuff)
		s32Ret = 0xa005200d;

EXIT:
	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2797, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2797, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 2797, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 2797, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_EnableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_SampleRate_e eInSampleRate)
{
	MI_S32 s32Ret = 0;
	MI_AO_EnableReSmp_t stEnableResmp;
	MI_BOOL bInitSuccess = 1;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2808, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2808, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 2808, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 2808, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);

	if (eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 &&
	    eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eInSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2814);
			printf("Sample Rate is illegal = %u.\n", eInSampleRate);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052003;
		goto EXIT;
	}

	if (_gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate == eInSampleRate) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2821);
			printf("Don't need to resample!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052003;
		goto EXIT;
	}

	if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1) {
		s32Ret = 0xa0052017;
		goto EXIT;
	}

	if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1) {
		s32Ret = 0xa0052017;
		goto EXIT;
	}

	memset(&stEnableResmp, 0, sizeof(stEnableResmp));
	stEnableResmp.AoDevId = AoDevId;
	stEnableResmp.AoChn = AoChn;
	stEnableResmp.eInSampleRate = eInSampleRate;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x400c6907, sizeof(stEnableResmp),
			  &stEnableResmp, "ao");
	if (s32Ret == 0) {
		s32Ret = _MI_AO_ReSmpInit(AoDevId, AoChn, eInSampleRate);
		if (s32Ret != 0) {
			bInitSuccess = 0;
		} else {
			s32Ret = _MI_AO_QueueInit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stSrcInputQueue,
						  25600);
			if (s32Ret != 0)
				bInitSuccess = 0;
		}

		if (!bInitSuccess) {
			
			MI_AO_DisableReSmp_t stDisableResmp;

			memset(&stDisableResmp, 0, sizeof(stDisableResmp));
			stDisableResmp.AoDevId = AoDevId;
			stDisableResmp.AoChn = AoChn;
			MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086908, sizeof(stDisableResmp),
				 &stDisableResmp, "ao");
			if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle != NULL) {
				if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Release == NULL) {
					if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
						printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2873);
						printf("IaaSrc_Release function pointer is NULL!!!\n");
						printf("\x1b[0m");
					}
					s32Ret = 0xa0052006;
					goto EXIT;
				}
				_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Release(
					_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle);
				_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle = NULL;
			}
			if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf != NULL) {
				free(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf);
				_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf = NULL;
			}
			_MI_AO_QueueDeinit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stSrcInputQueue);
		} else {
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bResampleEnable = 1;
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].eInResampleRate = eInSampleRate;
			_MI_AO_OpenDumpFile(AoDevId, MI_AO_DUMP_RES);
		}
	}

EXIT:
	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2900, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2900, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 2900, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 2900, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_DisableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
	MI_S32 s32Ret = 0;
	MI_AO_DisableReSmp_t stDisableResmp;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2910, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2910, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 2910, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 2910, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);

	memset(&stDisableResmp, 0, sizeof(stDisableResmp));
	stDisableResmp.AoDevId = AoDevId;
	stDisableResmp.AoChn = AoChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086908, sizeof(stDisableResmp),
			  &stDisableResmp, "ao");
	if (s32Ret == 0) {
		_MI_AO_QueueDeinit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stSrcInputQueue);

		if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle != NULL) {
			if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Release == NULL) {
				if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
					printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2927);
					printf("IaaSrc_Release function pointer is NULL!!!\n");
					printf("\x1b[0m");
				}
				s32Ret = 0xa0052006;
				goto exit;
			}
			_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Release(
				_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle);
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle = NULL;
		}

		if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf != NULL) {
			free(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf);
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf = NULL;
		}

		_MI_AO_CloseDumpFile(AoDevId, MI_AO_DUMP_RES);
		_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bResampleEnable = 0;
	}

exit:
	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2950, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2950, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 2950, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 2950, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_PauseChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
	MI_S32 s32Ret = 0;
	MI_AO_PauseChn_t stPauseChn;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2960, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2960, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 2960, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 2960, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);

	memset(&stPauseChn, 0, sizeof(stPauseChn));
	stPauseChn.AoDevId = AoDevId;
	stPauseChn.AoChn = AoChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086909, sizeof(stPauseChn),
			  &stPauseChn, "ao");

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2967, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2967, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 2967, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 2967, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_ResumeChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
	MI_S32 s32Ret = 0;
	MI_AO_ResumeChn_t stResumeChn;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2977, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2977, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 2977, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 2977, __func__);

	memset(&stResumeChn, 0, sizeof(stResumeChn));
	stResumeChn.AoDevId = AoDevId;
	stResumeChn.AoChn = AoChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008690a, sizeof(stResumeChn),
			  &stResumeChn, "ao");

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 2985, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 2985, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 2985, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 2985, __func__);

	return s32Ret;
}

MI_S32 MI_AO_ClearChnBuf(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
	MI_S32 s32Ret = 0;
	MI_AO_ClearChnBuf_t stClearChnBuf;
	_MI_AO_QueueInfo_t *pstAdecInputQueue = NULL;
	_MI_AO_QueueInfo_t *pstChnOutputQueue = NULL;
	_MI_AO_QueueInfo_t *pstSrcInputQueue = NULL;
	_MI_AO_QueueInfo_t *pstVqeInputQueue = NULL;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3000, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3000, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 3000, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 3000, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);

	memset(&stClearChnBuf, 0, sizeof(stClearChnBuf));
	stClearChnBuf.AoDevId = AoDevId;
	stClearChnBuf.AoChn = AoChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008690b, sizeof(stClearChnBuf),
			  &stClearChnBuf, "ao");
	if (s32Ret == 0) {
		pstAdecInputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAdecInputQueue;
		pstChnOutputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnOutputQueue;
		pstSrcInputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stSrcInputQueue;
		pstVqeInputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stVqeInputQueue;
		_MI_AO_QueueClear(pstAdecInputQueue);
		_MI_AO_QueueClear(pstChnOutputQueue);
		_MI_AO_QueueClear(pstSrcInputQueue);
		_MI_AO_QueueClear(pstVqeInputQueue);
	}

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3020, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3020, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 3020, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 3020, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_QueryChnStat(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnState_t *pstStatus)
{
	MI_S32 s32Ret = 0;
	MI_AO_QueryChnStat_t stQueryChnStat;

	memset(&stQueryChnStat, 0, sizeof(stQueryChnStat));
	stQueryChnStat.AoDevId = AoDevId;
	stQueryChnStat.AoChn = AoChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc014690c, sizeof(stQueryChnStat),
			  &stQueryChnStat, "ao");
	if (s32Ret == 0)
		memcpy(pstStatus, &stQueryChnStat.stStatus, sizeof(stQueryChnStat.stStatus));

	return s32Ret;
}

MI_S32 MI_AO_SetVolume(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb)
{
	MI_S32 s32Ret = 0;
	MI_AO_SetVolume_t stSetVolume;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3048, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3048, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	if (s32VolumeDb > 30 || s32VolumeDb < -60) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3052);
			printf("s32VolumeDb is out of range!!!\n Ao [-60, 30].\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052003;
	} else {
		memset(&stSetVolume, 0, sizeof(stSetVolume));
		stSetVolume.AoDevId = AoDevId;
		stSetVolume.s32VolumeDb = s32VolumeDb;
		s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008690d, sizeof(stSetVolume),
				  &stSetVolume, "ao");
	}

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3062, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3062, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_GetVolume(MI_AUDIO_DEV AoDevId, MI_S32 *ps32VolumeDb)
{
	MI_S32 s32Ret = 0;
	MI_AO_GetVolume_t stGetVolume;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3072, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3072, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	memset(&stGetVolume, 0, sizeof(stGetVolume));
	stGetVolume.AoDevId = AoDevId;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc008690e, sizeof(stGetVolume),
			  &stGetVolume, "ao");
	if (s32Ret == 0)
		memcpy(ps32VolumeDb, &stGetVolume.s32VolumeDb, sizeof(stGetVolume.s32VolumeDb));

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3083, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3083, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_SetMute(MI_AUDIO_DEV AoDevId, MI_BOOL bEnable)
{
	MI_S32 s32Ret = 0;
	MI_AO_SetMute_t stSetMute;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3093, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3093, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	memset(&stSetMute, 0, sizeof(stSetMute));
	stSetMute.AoDevId = AoDevId;
	stSetMute.bEnable = bEnable;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008690f, sizeof(stSetMute),
			  &stSetMute, "ao");

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3101, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3101, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_GetMute(MI_AUDIO_DEV AoDevId, MI_BOOL *pbEnable)
{
	MI_S32 s32Ret = 0;
	MI_AO_GetMute_t stGetMute;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3111, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3111, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	memset(&stGetMute, 0, sizeof(stGetMute));
	stGetMute.AoDevId = AoDevId;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0086910, sizeof(stGetMute),
			  &stGetMute, "ao");
	if (s32Ret == 0)
		*pbEnable = stGetMute.bEnable;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3122, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3122, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_ClrPubAttr(MI_AUDIO_DEV AoDevId)
{
	MI_S32 s32Ret = 0;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3131, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3131, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046911, sizeof(AoDevId),
			  &AoDevId, "ao");

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3136, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3136, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_SetVqeAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_VqeConfig_t *pstVqeConfig)
{
	MI_S32 s32Ret = 0;
	MI_AO_SetVqeAttr_t stSetVqeAttr;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3147, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3147, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 3147, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 3147, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);

	if (pstVqeConfig == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3152);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052006;
	} else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable) {
		s32Ret = 0xa0052009;
	} else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1) {
		s32Ret = 0xa0052017;
	} else {
		memset(&stSetVqeAttr, 0, sizeof(stSetVqeAttr));
		stSetVqeAttr.AoDevId = AoDevId;
		stSetVqeAttr.AoChn = AoChn;
		memcpy(&stSetVqeAttr.stVqeConfig, pstVqeConfig, sizeof(stSetVqeAttr.stVqeConfig));
		s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x41706912, sizeof(stSetVqeAttr),
				  &stSetVqeAttr, "ao");
		if (s32Ret == 0) {
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeAttrSet = 1;
			memcpy(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoVqeConfig, pstVqeConfig,
			       sizeof(MI_AO_VqeConfig_t));
		}
	}

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3186, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3186, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 3186, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 3186, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_GetVqeAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_VqeConfig_t *pstVqeConfig)
{
	MI_S32 s32Ret = 0;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3195, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3195, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 3195, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 3195, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);

	if (pstVqeConfig == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3200);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052006;
	} else {
		memcpy(pstVqeConfig, &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoVqeConfig,
		       sizeof(MI_AO_VqeConfig_t));
	}

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3217, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3217, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 3217, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 3217, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_EnableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
	MI_S32 s32Ret = 0;
	MI_AO_EnableVqe_t stEnableVqe;
	MI_BOOL bInitSuccess = 1;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3228, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3228, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 3228, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 3228, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);

	if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeAttrSet != 1) {
		s32Ret = 0xa0052009;
		goto EXIT;
	}
	if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1) {
		s32Ret = 0xa0052017;
		goto EXIT;
	}
	if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable == 1)
		goto EXIT;

	memset(&stEnableVqe, 0, sizeof(stEnableVqe));
	stEnableVqe.AoDevId = AoDevId;
	stEnableVqe.AoChn = AoChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086913, sizeof(stEnableVqe),
			  &stEnableVqe, "ao");
	if (s32Ret == 0) {
		s32Ret = _MI_AO_VqeInit(AoDevId, AoChn);
		if (s32Ret != 0) {
			bInitSuccess = 0;
		} else {
			s32Ret = _MI_AO_QueueInit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stVqeInputQueue,
						  25600);
			if (s32Ret != 0)
				bInitSuccess = 0;
		}

		if (!bInitSuccess) {
			
			MI_AO_DisableVqe_t stDisableVqe;

			memset(&stDisableVqe, 0, sizeof(stDisableVqe));
			stDisableVqe.AoDevId = AoDevId;
			stDisableVqe.AoChn = AoChn;
			MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086914, sizeof(stDisableVqe),
				 &stDisableVqe, "ao");
			if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle != NULL) {
				if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Free == NULL) {
					if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
						printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3281);
						printf("IaaApc_Free function pointer is NULL!!!\n");
						printf("\x1b[0m");
					}
					s32Ret = 0xa0052006;
					goto EXIT;
				}
				_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Free(
					_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle);
				_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle = NULL;
			}
			if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf != NULL) {
				free(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf);
				_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf = NULL;
			}
			_MI_AO_QueueDeinit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stVqeInputQueue);
			goto EXIT;
		}

		_MI_AO_OpenDumpFile(AoDevId, MI_AO_DUMP_VQE);
		_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable = 1;
	}

EXIT:
	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3305, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3305, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 3305, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 3305, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_DisableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
	MI_S32 s32Ret = 0;
	MI_AO_DisableVqe_t stDisableVqe;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3315, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3315, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 3315, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 3315, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);

	if (!_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable)
		goto EXIT;

	memset(&stDisableVqe, 0, sizeof(stDisableVqe));
	stDisableVqe.AoDevId = AoDevId;
	stDisableVqe.AoChn = AoChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086914, sizeof(stDisableVqe),
			  &stDisableVqe, "ao");
	if (s32Ret == 0) {
		if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle != NULL) {
			if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Free == NULL) {
				if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
					printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3335);
					printf("IaaApc_Free function pointer is NULL!!!\n");
					printf("\x1b[0m");
				}
				s32Ret = 0xa0052006;
				goto EXIT;
			}
			_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Free(
				_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle);
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle = NULL;
		}
		if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf != NULL) {
			free(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf);
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf = NULL;
		}

		_MI_AO_QueueDeinit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stVqeInputQueue);
		_MI_AO_CloseDumpFile(AoDevId, MI_AO_DUMP_VQE);
		_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable = 0;
	}

EXIT:
	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3358, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3358, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 3358, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 3358, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_SetAdecAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_AdecConfig_t *pstAdecConfig)
{
	MI_S32 s32Ret = 0;
	MI_AO_SetAdecAttr_t stSetAdecAttr;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3368, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3368, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 3368, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 3368, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);

	if (pstAdecConfig == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3373);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052006;
	} else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3381);
			printf("Dev%d Chn%d Adec is already enable\n", AoDevId, AoChn);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052009;
	} else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3389);
			printf("Dev%d Chn%d is not enable\n", AoDevId, AoChn);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052017;
	} else {
		memset(&stSetAdecAttr, 0, sizeof(stSetAdecAttr));
		stSetAdecAttr.AoDevId = AoDevId;
		stSetAdecAttr.AoChn = AoChn;
		memcpy(&stSetAdecAttr.stAdecConfig, pstAdecConfig, sizeof(stSetAdecAttr.stAdecConfig));
		s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40186915, sizeof(stSetAdecAttr),
				  &stSetAdecAttr, "ao");
		if (s32Ret == 0) {
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecAttrSet = 1;
			memcpy(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig, pstAdecConfig,
			       sizeof(MI_AO_AdecConfig_t));
		}
	}

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3407, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3407, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 3407, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 3407, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_GetAdecAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_AdecConfig_t *pstAdecConfig)
{
	MI_S32 s32Ret = 0;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3416, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3416, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 3416, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 3416, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);

	if (pstAdecConfig == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3421);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052006;
	} else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecAttrSet != 1) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3428);
			printf("Dev%d Chn%d Adec Attr is not set\n", AoDevId, AoChn);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052009;
	} else {
		memcpy(pstAdecConfig, &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig,
		       sizeof(MI_AO_AdecConfig_t));
	}

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3436, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3436, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 3436, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 3436, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_EnableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
	MI_S32 s32Ret = 0;
	MI_AO_EnableAdec_t stEnableAdec;
	MI_BOOL bInitSuccess = 1;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3447, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3447, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 3447, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 3447, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);

	if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecAttrSet != 1) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3452);
			printf("Dev%d Chn%d Adec Attr is not set\n", AoDevId, AoChn);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052009;
		goto EXIT;
	}

	if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3459);
			printf("Dev%d Chn%d is not enable\n", AoDevId, AoChn);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052017;
		goto EXIT;
	}

	if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable == 1)
		goto EXIT;

	memset(&stEnableAdec, 0, sizeof(stEnableAdec));
	stEnableAdec.AoDevId = AoDevId;
	stEnableAdec.AoChn = AoChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086916, sizeof(stEnableAdec),
			  &stEnableAdec, "ao");
	if (s32Ret == 0) {
		s32Ret = _MI_AO_AdecInit(AoDevId, AoChn);
		if (s32Ret != 0) {
			bInitSuccess = 0;
		} else {
			s32Ret = _MI_AO_QueueInit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAdecInputQueue,
						  0x6400);
			if (s32Ret != 0)
				bInitSuccess = 0;
		}

		if (!bInitSuccess) {
			
			MI_AO_DisableAdec_t stDisableAdec;

			memset(&stDisableAdec, 0, sizeof(stDisableAdec));
			stDisableAdec.AoDevId = AoDevId;
			stDisableAdec.AoChn = AoChn;
			MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086917, sizeof(stDisableAdec),
				 &stDisableAdec, "ao");
			if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hG726Handle != NULL) {
				free(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hG726Handle);
				_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hG726Handle = NULL;
			}
			_MI_AO_QueueDeinit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAdecInputQueue);
		} else {
			_MI_AO_OpenDumpFile(AoDevId, MI_AO_DUMP_DEC);
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable = 1;
		}
	}

EXIT:
	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3512, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3512, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 3512, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 3512, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_DisableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
	MI_S32 s32Ret = 0;
	MI_AO_DisableAdec_t stDisableAdec;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3523, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3523, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 3523, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 3523, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);

	if (!_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable)
		goto EXIT;

	memset(&stDisableAdec, 0, sizeof(stDisableAdec));
	stDisableAdec.AoDevId = AoDevId;
	stDisableAdec.AoChn = AoChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086917, sizeof(stDisableAdec),
			  &stDisableAdec, "ao");
	if (s32Ret == 0) {
		_MI_AO_QueueDeinit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAdecInputQueue);
		if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hG726Handle != NULL) {
			free(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hG726Handle);
			_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hG726Handle = NULL;
		}
		_MI_AO_CloseDumpFile(AoDevId, MI_AO_DUMP_DEC);
		_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable = 0;
	}

EXIT:
	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3552, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3552, __func__);
	if (AoChn < 0)
		__assert("AoChn >= 0", "ao_api.c", 3552, __func__);
	if (AoChn >= 1)
		__assert("AoChn < 1", "ao_api.c", 3552, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnMutex);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_GetAoStartPts(MI_AUDIO_DEV AoDevId, MI_U64 *pu64StartPts)
{
	if (_MI_PRINT_GetDebugLevel("ao")) {
		printf("\033[1;31m[MI ERR ]: %s[%d]: ", __func__, 3560);
		puts("This chip is not supported!!!");
		printf("\033[0m");
	}
	return 0xa0052008;
}

MI_S32 MI_AO_ReadAoData(MI_AUDIO_DEV AoDevId, MI_U8 *pu8Buff, MI_U32 u32Count)
{
	if (_MI_PRINT_GetDebugLevel("ao")) {
		printf("\033[1;31m[MI ERR ]: %s[%d]: ", __func__, 3566);
		puts("This chip is not supported!!!");
		printf("\033[0m");
	}
	return 0xa0052008;
}

MI_S32 MI_AO_LseekAoData(MI_AUDIO_DEV AoDevId, MI_S64 s64Offset, MI_S32 s32Origin)
{
	if (_MI_PRINT_GetDebugLevel("ao")) {
		printf("\033[1;31m[MI ERR ]: %s[%d]: ", __func__, 3572);
		puts("This chip is not supported!!!");
		printf("\033[0m");
	}
	return 0xa0052008;
}

MI_S32 MI_AO_SetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam)
{
	MI_S32 s32Ret = 0;
	MI_AO_SetChnParam_t stSetChnParam;
	MI_BOOL bEnableGainSetting = 0;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3582, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3582, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	if (AoChn < 0 || AoChn >= 2) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3587);
			printf("AoChn is invalid! AoChn = %u.\n", AoChn);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052002;
	} else if (pstChnParam == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3594);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052006;
	} else if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3601);
			printf("Device is not enable!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052017;
	} else {
		bEnableGainSetting = pstChnParam->stChnGain.bEnableGainSet;
		if (bEnableGainSetting == 1 &&
		    (pstChnParam->stChnGain.s16Gain < -60 || pstChnParam->stChnGain.s16Gain > 30)) {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3612);
				printf("Gain only support -60~30dB!!!\n");
				printf("\x1b[0m");
			}
			s32Ret = 0xa0052003;
		} else {
			memset(&stSetChnParam, 0, sizeof(stSetChnParam));
			stSetChnParam.AoDevId = AoDevId;
			stSetChnParam.AoChn = AoChn;
			memcpy(&stSetChnParam.stChnParam, pstChnParam, sizeof(stSetChnParam.stChnParam));
			s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4010691e, sizeof(stSetChnParam),
					  &stSetChnParam, "ao");
		}
	}

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3626, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3626, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_GetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam)
{
	MI_S32 s32Ret = 0;
	MI_AO_GetChnParam_t stGetChnParam;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3636, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3636, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	

	if (AoChn < 0 || AoChn > 1) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3641);
			printf("AoChn is invalid! AoChn = %u.\n", AoChn);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052002;
	} else if (pstChnParam == NULL) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3648);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052006;
	} else {
		memset(&stGetChnParam, 0, sizeof(stGetChnParam));
		stGetChnParam.AoDevId = AoDevId;
		stGetChnParam.AoChn = AoChn;
		s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc010691f, sizeof(stGetChnParam),
				  &stGetChnParam, "ao");
		if (s32Ret == 0)
			memcpy(pstChnParam, &stGetChnParam.stChnParam, sizeof(MI_AO_ChnParam_t));
	}

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3664, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3664, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_SetSrcGain(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb)
{
	MI_S32 s32Ret = 0;
	MI_AO_SetSrcGain_t stSetSrcGain;

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3674, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3674, __func__);
	pthread_mutex_lock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	if (s32VolumeDb > 30 || s32VolumeDb < -60) {
		if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3678);
			printf("s32VolumeDb is out of range!!!\n Ao [-60, 30].\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0052003;
	} else {
		memset(&stSetSrcGain, 0, sizeof(stSetSrcGain));
		stSetSrcGain.AoDevId = AoDevId;
		stSetSrcGain.s32VolumeDb = s32VolumeDb;
		s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086920, sizeof(stSetSrcGain),
				  &stSetSrcGain, "ao");
		if (s32Ret != 0) {
			if (_MI_PRINT_GetDebugLevel("ao") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3690);
				printf("Dev%d failed to set src gain!!! error number:0x%x!!!\n",
				       AoDevId, s32Ret);
				printf("\x1b[0m");
			}
		}
	}

	if (AoDevId < 0)
		__assert("AoDevId >= 0", "ao_api.c", 3694, __func__);
	if (AoDevId >= 4)
		__assert("AoDevId < 4", "ao_api.c", 3694, __func__);
	pthread_mutex_unlock(&_gastAoDevInfoUsr[AoDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AO_Init(void)
{
	return MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x691c, 0, 0, "ao");
}

MI_S32 MI_AO_DeInit(void)
{
	return MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x691d, 0, 0, "ao");
}
