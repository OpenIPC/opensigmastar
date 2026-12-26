/*
 * libmi_ai.so for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
 * library, with the same exports.
 */
#include "libmi_ai.h"
#include "mi_ioctl.h"

HIDDEN _MI_AI_DevInfoUsr_t _gastAiDevInfoUsr[4] = {
	{.AiDevId = 0, .astChanInfo = {{.s32ChnFd = -1}, {.s32ChnFd = -1}}},
	{.AiDevId = 1, .astChanInfo = {{.s32ChnFd = -1}, {.s32ChnFd = -1}}},
	{.AiDevId = 2, .astChanInfo = {{.s32ChnFd = -1}, {.s32ChnFd = -1}}},
	{.AiDevId = 3, .astChanInfo = {{.s32ChnFd = -1}, {.s32ChnFd = -1}}},
};
HIDDEN int midev_fd = -1;
HIDDEN FILE *_gastPcmData[8];
HIDDEN FILE *_gastAecAiInData[8];
HIDDEN FILE *_gastAecAoInData[8];
HIDDEN FILE *_gastAecOutData[8];
HIDDEN FILE *_gastVqeInData[8];
HIDDEN FILE *_gastVqeOutData[8];
HIDDEN FILE *_gastResInData[8];
HIDDEN FILE *_gastResOutData[8];
HIDDEN FILE *_gastEncInData[8];
HIDDEN FILE *_gastEncOutData[8];
HIDDEN FILE *_gastChnData[8];
HIDDEN FILE *_gastAedData[8];
HIDDEN char g_2a0d0[] = "Sigmastar Module version: project_commit.7b7bb9706 sdk_commit.7b7bb9706/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531 build_time.20200730093943";
HIDDEN char *g_2c758;

HIDDEN extern char g_2a0d0[];
HIDDEN extern char *g_2c758;

int _MI_WRAPPER_DEVICE_Open(void)
{
	g_2c758 = g_2a0d0;
	if (midev_fd == -1) {
		midev_fd = open("/dev/mi_ai", O_RDWR);
	}
	if (midev_fd < 0)
		printf("[%s] failed to open %s!(%s)\n", "ai", "/dev/mi/ai", strerror(errno));
	return midev_fd;
}

FILE *__MI_AI_OpenFile(const char *const path, MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, const char *const tail)
{
	char tmpDumpFileName[512];
	char fileType[10];
	MI_AI_CHN s32Chn;
	MI_AUDIO_SampleRate_e eSampleRate;
	FILE *pFile = NULL;

	s32Chn = 0;

	if (path == NULL || tail == NULL)
		return NULL;
	if (AiDevId < 0 || AiDevId > 3)
		return NULL;
	if (AiChn < 0 || AiChn > 1)
		return NULL;

	memset(tmpDumpFileName, 0, sizeof(tmpDumpFileName));

	if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
		s32Chn = 0;
	else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		 _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO)
		s32Chn = AiChn;

	if (strcmp("ResOut", tail) == 0) {
		eSampleRate = _gastAiDevInfoUsr[AiDevId].astChanInfo[s32Chn].eOutResampleRate;
		strncpy(fileType, "pcm", sizeof(fileType) - 1);
	} else if (strcmp("EncIn", tail) == 0 || strcmp("EncOut", tail) == 0 || strcmp("ChnOut", tail) == 0) {
		if (_gastAiDevInfoUsr[AiDevId].astChanInfo[s32Chn].bResampleEnable)
			eSampleRate = _gastAiDevInfoUsr[AiDevId].astChanInfo[s32Chn].eOutResampleRate;
		else
			eSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;

		if (strcmp("EncIn", tail) == 0 ||
		    (strcmp("ChnOut", tail) == 0 && !_gastAiDevInfoUsr[AiDevId].astChanInfo[s32Chn].bAencEnable)) {
			strncpy(fileType, "pcm", sizeof(fileType) - 1);
		} else if (strcmp("EncOut", tail) == 0 ||
			   (strcmp("ChnOut", tail) == 0 && _gastAiDevInfoUsr[AiDevId].astChanInfo[s32Chn].bAencEnable)) {
			switch (_gastAiDevInfoUsr[AiDevId].astChanInfo[s32Chn].stAiAencConfig.eAencType) {
			case E_MI_AUDIO_AENC_TYPE_G711A:
				strncpy(fileType, "g711a", sizeof(fileType) - 1);
				break;
			case E_MI_AUDIO_AENC_TYPE_G711U:
				strncpy(fileType, "g711u", sizeof(fileType) - 1);
				break;
			case E_MI_AUDIO_AENC_TYPE_G726:
				strncpy(fileType, "g726", sizeof(fileType) - 1);
				break;
			default:
				if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
					printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 467);
					printf("Invalid Aenc Type!!!\n");
					printf("\x1b[0m");
				}
				return NULL;
			}
		}
	} else {
		strncpy(fileType, "pcm", sizeof(fileType) - 1);
		eSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
	}

	snprintf(tmpDumpFileName, sizeof(tmpDumpFileName) - 1, "%s/MI_AI_Dev%dChn%d_%dK_%s.%s",
		 path, AiDevId, AiChn, eSampleRate / 1000, tail, fileType);

	pFile = fopen(tmpDumpFileName, "w+");
	if (pFile == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 484);
			printf("open file[%s] failed:%s", tmpDumpFileName, strerror(errno));
			printf("\x1b[0m");
		}
	}

	return pFile;
}

MI_S32 _MI_AI_OpenDumpFile(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_DumpType type)
{
	MI_U32 u32ChnIdx = 0;
	MI_U32 u32ChnCnt = 0;
	char *pEnvValue = NULL;

	if (AiDevId < 0 || AiDevId >= 4) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 495);
			printf("AiDevId is invalid! AiDevId = %u.\n", AiDevId);
			printf("\x1b[0m");
		}
		return 0xa0042001;
	}
	if (AiChn < 0 || AiChn >= 2) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 496);
			printf("Aichn is invalid! Aichn = %u.\n", AiChn);
			printf("\x1b[0m");
		}
		return 0xa0042002;
	}

	switch (type) {
	case MI_AI_DUMP_SRC:
		pEnvValue = getenv("MI_AI_DUMP_PCM_ENABLE");
		break;
	case MI_AI_DUMP_AEC:
		pEnvValue = getenv("MI_AI_DUMP_AEC_ENABLE");
		break;
	case MI_AI_DUMP_VQE:
		pEnvValue = getenv("MI_AI_DUMP_VQE_ENABLE");
		break;
	case MI_AI_DUMP_RES:
		pEnvValue = getenv("MI_AI_DUMP_RES_ENABLE");
		break;
	case MI_AI_DUMP_ENC:
		pEnvValue = getenv("MI_AI_DUMP_ENC_ENABLE");
		break;
	case MI_AI_DUMP_CHN:
		pEnvValue = getenv("MI_AI_DUMP_CHN_ENABLE");
		break;
	case MI_AI_DUMP_AED:
		pEnvValue = getenv("MI_AI_DUMP_AED_ENABLE");
		break;
	default:
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 544);
			printf("dump type error!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042003;
	}

	if (pEnvValue != NULL && *pEnvValue != '\0' && atoi(pEnvValue) == 1) {
		pEnvValue = getenv("MI_AI_DUMP_PATH");
		if (pEnvValue != NULL && *pEnvValue != '\0') {
			if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
				u32ChnIdx = 0;
				u32ChnCnt = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
			} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
				   _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
				u32ChnIdx = AiChn;
				u32ChnCnt = AiChn + 1;
			}

			for (; u32ChnIdx < u32ChnCnt; u32ChnIdx++) {
				switch (type) {
				case MI_AI_DUMP_SRC:
					_gastPcmData[u32ChnIdx] = __MI_AI_OpenFile(
						pEnvValue, AiDevId, u32ChnIdx, "Src");
					if (_gastPcmData[u32ChnIdx] == NULL) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
							printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 577);
							printf("Open dump file failed! Dev[%d] Chn[%d] Path[%s] Src \n",
							       AiDevId, u32ChnIdx, pEnvValue);
							printf("\x1b[0m");
						}
					}
					break;
				case MI_AI_DUMP_AEC:
					_gastAecAiInData[u32ChnIdx] = __MI_AI_OpenFile(
						pEnvValue, AiDevId, u32ChnIdx, "AecAiIn");
					_gastAecAoInData[u32ChnIdx] = __MI_AI_OpenFile(
						pEnvValue, AiDevId, u32ChnIdx, "AecAoIn");
					_gastAecOutData[u32ChnIdx] = __MI_AI_OpenFile(
						pEnvValue, AiDevId, u32ChnIdx, "AecOut");
					if (_gastAecAiInData[u32ChnIdx] == NULL) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
							printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 592);
							printf("Open dump file failed! Dev[%d] Chn[%d] Path[%s] AecAiIn \n",
							       AiDevId, u32ChnIdx, pEnvValue);
							printf("\x1b[0m");
						}
					}
					if (_gastAecAoInData[u32ChnIdx] == NULL) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
							printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 597);
							printf("Open dump file failed! Dev[%d] Chn[%d] Path[%s] AecAoIn \n",
							       AiDevId, u32ChnIdx, pEnvValue);
							printf("\x1b[0m");
						}
					}
					if (_gastAecOutData[u32ChnIdx] == NULL) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
							printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 602);
							printf("Open dump file failed! Dev[%d] Chn[%d] Path[%s] AecOut \n",
							       AiDevId, u32ChnIdx, pEnvValue);
							printf("\x1b[0m");
						}
					}
					break;
				case MI_AI_DUMP_VQE:
					_gastVqeInData[u32ChnIdx] = __MI_AI_OpenFile(
						pEnvValue, AiDevId, u32ChnIdx, "VqeIn");
					_gastVqeOutData[u32ChnIdx] = __MI_AI_OpenFile(
						pEnvValue, AiDevId, u32ChnIdx, "VqeOut");
					if (_gastVqeInData[u32ChnIdx] == NULL) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
							printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 615);
							printf("Open dump file failed! Dev[%d] Chn[%d] Path[%s] VqeIn \n",
							       AiDevId, u32ChnIdx, pEnvValue);
							printf("\x1b[0m");
						}
					}
					if (_gastVqeOutData[u32ChnIdx] == NULL) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
							printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 620);
							printf("Open dump file failed! Dev[%d] Chn[%d] Path[%s] VqeOut \n",
							       AiDevId, u32ChnIdx, pEnvValue);
							printf("\x1b[0m");
						}
					}
					break;
				case MI_AI_DUMP_RES:
					_gastResInData[u32ChnIdx] = __MI_AI_OpenFile(
						pEnvValue, AiDevId, u32ChnIdx, "ResIn");
					_gastResOutData[u32ChnIdx] = __MI_AI_OpenFile(
						pEnvValue, AiDevId, u32ChnIdx, "ResOut");
					if (_gastResInData[u32ChnIdx] == NULL) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
							printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 633);
							printf("Open dump file failed! Dev[%d] Chn[%d] Path[%s] ResIn \n",
							       AiDevId, u32ChnIdx, pEnvValue);
							printf("\x1b[0m");
						}
					}
					if (_gastResOutData[u32ChnIdx] == NULL) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
							printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 638);
							printf("Open dump file failed! Dev[%d] Chn[%d] Path[%s] ResOut \n",
							       AiDevId, u32ChnIdx, pEnvValue);
							printf("\x1b[0m");
						}
					}
					break;
				case MI_AI_DUMP_ENC:
					_gastEncInData[u32ChnIdx] = __MI_AI_OpenFile(
						pEnvValue, AiDevId, u32ChnIdx, "EncIn");
					_gastEncOutData[u32ChnIdx] = __MI_AI_OpenFile(
						pEnvValue, AiDevId, u32ChnIdx, "EncOut");
					if (_gastEncInData[u32ChnIdx] == NULL) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
							printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 651);
							printf("Open dump file failed! Dev[%d] Chn[%d] Path[%s] EncIn \n",
							       AiDevId, u32ChnIdx, pEnvValue);
							printf("\x1b[0m");
						}
					}
					if (_gastEncOutData[u32ChnIdx] == NULL) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
							printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 656);
							printf("Open dump file failed! Dev[%d] Chn[%d] Path[%s] EncOut \n",
							       AiDevId, u32ChnIdx, pEnvValue);
							printf("\x1b[0m");
						}
					}
					break;
				case MI_AI_DUMP_CHN:
					_gastChnData[u32ChnIdx] = __MI_AI_OpenFile(
						pEnvValue, AiDevId, u32ChnIdx, "ChnOut");
					if (_gastChnData[u32ChnIdx] == NULL) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
							printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 667);
							printf("Open dump file failed! Dev[%d] Chn[%d] Path[%s] ChnOut \n",
							       AiDevId, u32ChnIdx, pEnvValue);
							printf("\x1b[0m");
						}
					}
					break;
				case MI_AI_DUMP_AED:
					_gastAedData[u32ChnIdx] = __MI_AI_OpenFile(
						pEnvValue, AiDevId, u32ChnIdx, "Aed");
					if (_gastAedData[u32ChnIdx] == NULL) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
							printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 678);
							
							printf("Open dump file failed! Dev[%d] Chn[%d] Path[%s] Aed \n",
							       AiDevId, u32ChnIdx, pEnvValue);
							printf("\x1b[0m");
						}
					}
					break;
				}
			}
		} else {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 687);
				printf("Env variable \"MI_AI_DUMP_PATH\" has not set!!!\n");
				printf("\x1b[0m");
			}
		}
	}

	return 0;
}

MI_S32 _MI_AI_CloseDumpFile(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_DumpType type)
{
	MI_U32 u32ChnIdx = 0;
	MI_U32 u32ChnCnt = 0;

	if (AiDevId < 0 || AiDevId >= 4) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 697);
			printf("AiDevId is invalid! AiDevId = %u.\n", AiDevId);
			printf("\x1b[0m");
		}
		return 0xa0042001;
	}
	if (AiChn < 0 || AiChn >= 2) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 698);
			printf("Aichn is invalid! Aichn = %u.\n", AiChn);
			printf("\x1b[0m");
		}
		return 0xa0042002;
	}

	if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
		u32ChnIdx = 0;
		u32ChnCnt = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
	} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		   _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
		u32ChnIdx = AiChn;
		u32ChnCnt = AiChn + 1;
	}

	

	for (; u32ChnIdx < u32ChnCnt; u32ChnIdx++) {
		switch (type) {
		case MI_AI_DUMP_SRC:
			if (_gastPcmData[u32ChnIdx] != NULL) {
				fclose(_gastPcmData[u32ChnIdx]);
				_gastPcmData[u32ChnIdx] = NULL;
				break;
			}
			break;
		case MI_AI_DUMP_AEC:
			if (_gastAecAiInData[u32ChnIdx] != NULL)
				fclose(_gastAecAiInData[u32ChnIdx]);
			_gastAecAiInData[u32ChnIdx] = NULL;
			if (_gastAecAoInData[u32ChnIdx] != NULL)
				fclose(_gastAecAoInData[u32ChnIdx]);
			_gastAecAoInData[u32ChnIdx] = NULL;
			if (_gastAecOutData[u32ChnIdx] != NULL) {
				fclose(_gastAecOutData[u32ChnIdx]);
				_gastAecOutData[u32ChnIdx] = NULL;
				break;
			}
			break;
		case MI_AI_DUMP_VQE:
			if (_gastVqeInData[u32ChnIdx] != NULL)
				fclose(_gastVqeInData[u32ChnIdx]);
			_gastVqeInData[u32ChnIdx] = NULL;
			if (_gastVqeOutData[u32ChnIdx] != NULL) {
				fclose(_gastVqeOutData[u32ChnIdx]);
				_gastVqeOutData[u32ChnIdx] = NULL;
				break;
			}
			break;
		case MI_AI_DUMP_RES:
			if (_gastResInData[u32ChnIdx] != NULL)
				fclose(_gastResInData[u32ChnIdx]);
			_gastResInData[u32ChnIdx] = NULL;
			if (_gastResOutData[u32ChnIdx] != NULL) {
				fclose(_gastResOutData[u32ChnIdx]);
				_gastResOutData[u32ChnIdx] = NULL;
				break;
			}
			break;
		case MI_AI_DUMP_ENC:
			if (_gastEncInData[u32ChnIdx] != NULL)
				fclose(_gastEncInData[u32ChnIdx]);
			_gastEncInData[u32ChnIdx] = NULL;
			if (_gastEncOutData[u32ChnIdx] != NULL) {
				fclose(_gastEncOutData[u32ChnIdx]);
				_gastEncOutData[u32ChnIdx] = NULL;
				break;
			}
			break;
		case MI_AI_DUMP_CHN:
			if (_gastChnData[u32ChnIdx] != NULL) {
				fclose(_gastChnData[u32ChnIdx]);
				_gastChnData[u32ChnIdx] = NULL;
				break;
			}
			break;
		case MI_AI_DUMP_AED:
			if (_gastAedData[u32ChnIdx] != NULL) {
				fclose(_gastAedData[u32ChnIdx]);
				_gastAedData[u32ChnIdx] = NULL;
				break;
			}
			break;
		default:
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 806);
				printf("dump type error!!!\n");
				printf("\x1b[0m");
			}
			return 0xa0042003;
		}
	}

	return 0;
}

MI_U8 MI_AI_USER_CHECK_DEV_ENABLE(void)
{
	
	typedef struct {
		MI_BOOL bDevEnable;
		MI_BOOL bDevAttrSet;
		MI_U8 au8Rest[0x970 - 2];
	} DevInfo;
	MI_S32 i;

	for (i = 0; i < 4; i++) {
		if ((*(DevInfo (*)[4])_gastAiDevInfoUsr)[i].bDevEnable &&
		    (*(DevInfo (*)[4])_gastAiDevInfoUsr)[i].bDevAttrSet)
			break;
	}
	if (i == 4)
		return 0;

	if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
		printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", "MI_AI_USR_CHECK_DEV_ENABLE", 834);
		printf("AiDevId[%d] is enable!!!", i);
		printf("\x1b[0m");
	}
	return 1;
}

SrcConversionMode _MI_AI_GetSrcConvertMode(MI_AUDIO_SampleRate_e eInResampleRate, MI_AUDIO_SampleRate_e eOutSamplerate)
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
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 900);
				printf("Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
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
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 918);
				printf("Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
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
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 936);
				printf("Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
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
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 954);
				printf("Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
				printf("\x1b[0m");
			}
			break;
		}
		break;
	default:
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 960);
			printf("Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
			printf("\x1b[0m");
		}
		break;
	}

	
	return (SrcConversionMode)12;
}

MI_U32 mi_ai_2984(MI_U32 u32A, MI_U32 u32B, MI_U32 u32C)
{
	MI_U32 u32Ret = 0;

	if ((MI_S32)u32A > (MI_S32)u32B) {
		u32Ret = u32C / ((MI_S32)u32A / (MI_S32)u32B);
		return u32Ret;
	}
	if ((MI_S32)u32A < (MI_S32)u32B) {
		u32Ret = u32C * ((MI_S32)u32B / (MI_S32)u32A);
		return u32Ret;
	}
	return 0xa0042009;
}

HIDDEN extern MI_U32 mi_ai_2984(MI_U32 u32A, MI_U32 u32B, MI_U32 u32C);

MI_S32 _MI_AI_ReSmpInit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_SampleRate_e eOutSampleRate)
{
	MI_U16 u16ChanlNum;
	MI_U32 u32SrcUnit;
	MI_U32 u32Idx;
	MI_S32 s32Ret = 0;
	MI_U32 u32SrcBufSize = 0;
	MI_AUDIO_SampleRate_e eInSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
	SRCStructProcess stSrcStruct;
	static const MI_U32 au32SrcUnit[3] = { 1024, 512, 256 };

	switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode) {
	case E_MI_AUDIO_SOUND_MODE_MONO:
	case E_MI_AUDIO_SOUND_MODE_QUEUE:
		u16ChanlNum = 1;
		break;
	case E_MI_AUDIO_SOUND_MODE_STEREO:
		u16ChanlNum = 2;
		break;
	default:
		u16ChanlNum = 0;
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1001);
			printf("eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
			printf("\x1b[0m");
		}
		break;
	}

	u32SrcUnit = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;
	_gastAiDevInfoUsr[AiDevId].u32ReSmpPtNumPerFrm = mi_ai_2984(eInSampleRate, eOutSampleRate, u32SrcUnit);

	stSrcStruct.WaveIn_srate = eInSampleRate / 1000;
	stSrcStruct.channel = u16ChanlNum;
	stSrcStruct.mode = _MI_AI_GetSrcConvertMode(eInSampleRate, eOutSampleRate);
	for (u32Idx = 0; u32Idx < 3; u32Idx++) {
		if (au32SrcUnit[u32Idx] <= u32SrcUnit) {
			u32SrcUnit = au32SrcUnit[u32Idx];
			break;
		}
	}
	if (u32Idx >= 3)
		u32SrcUnit = 256;
	stSrcStruct.point_number = u32SrcUnit;

	if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_GetBufferSize == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1031);
			printf("IaaSrc_GetBufferSize function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	u32SrcBufSize = _gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_GetBufferSize(stSrcStruct.mode);
	if (u32SrcBufSize == 0) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1038);
			printf("src buffer size is zero!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042003;
	}
	if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
		printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1042);
		printf("Src buffer size:%d.\n", u32SrcBufSize);
		printf("\x1b[0m");
	}

	_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBuf = malloc(u32SrcBufSize);
	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBuf == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1046);
			printf("Malloc IaaSrc_GetBufferSize failed.\n");
			printf("\x1b[0m");
		}
		return 0xa004200c;
	}

	if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Init == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1052);
			printf("IaaSrc_Init function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandle =
		_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Init(
			_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pSrcWorkingBuf, &stSrcStruct);
	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hSrcHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1063);
			printf("_MI_AI_ReSmpInit Fail !!!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	return s32Ret;
}

HIDDEN extern MI_S32 mi_ai_2f00(AudioAnrConfig *pstAnrConfig, AudioEqConfig *pstEqConfig,
				AudioHpfConfig *pstHpfConfig, AudioVadConfig *pstVadConfig,
				AudioDereverbConfig *pstDereverbConfig, AudioAgcConfig *pstAgcConfig);

MI_S32 mi_ai_2f00(AudioAnrConfig *pstAnrConfig, AudioEqConfig *pstEqConfig,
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

HIDDEN extern MI_S32 mi_ai_2f00(AudioAnrConfig *pstAnrConfig, AudioEqConfig *pstEqConfig,
				AudioHpfConfig *pstHpfConfig, AudioVadConfig *pstVadConfig,
				AudioDereverbConfig *pstDereverbConfig, AudioAgcConfig *pstAgcConfig);

MI_S32 _MI_AI_IaaApc_Print(MI_AUDIO_DEV AiDevId, APC_HANDLE hApcHandle)
{
	
	typedef struct {
		MI_U8 au8Reserved0[0x8d0];
		MI_AUDIO_VqeLibInfo_t stVqeLibInfo;
		MI_U8 au8Reserved1[0x970 - 0x8d0 - sizeof(MI_AUDIO_VqeLibInfo_t)];
	} DevInfo_t;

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

	if ((*(DevInfo_t (*)[4])_gastAiDevInfoUsr)[AiDevId].stVqeLibInfo.IaaApc_GetConfig == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai")) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", "_MI_AI_IaaApc_Print", 1152);
			printf("IaaApc_GetConfig function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	s32Ret = (*(DevInfo_t (*)[4])_gastAiDevInfoUsr)[AiDevId].stVqeLibInfo.IaaApc_GetConfig(
		hApcHandle, &stApProcessInit, &stAnrConfig, &stEqConfig, &stHpfConfig, &stVadConfig,
		&stDereverbConfig, &stAgcConfig);
	if (s32Ret != 0) {
		if (_MI_PRINT_GetDebugLevel("ai")) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", "_MI_AI_IaaApc_Print", 1158);
			printf("IaaApc_GetConfig failed !!!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042100;
	}

	mi_ai_2f00(&stAnrConfig, &stEqConfig, &stHpfConfig, NULL, NULL, &stAgcConfig);
	return 0;
}

MI_S32 _MI_AI_QueueInit(_MI_AI_QueueInfo_t *pstQueue, MI_S32 s32Size)
{
	if (pstQueue == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai")) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1171);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	if (s32Size <= 0) {
		return 0xa0042003;
	}

	pstQueue->pu8Buff = malloc(s32Size);
	if (pstQueue->pu8Buff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai")) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1177);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	pstQueue->s32Front = 0;
	pstQueue->s32Rear = 0;
	pstQueue->s32Size = 0;
	pstQueue->s32Max = s32Size;

	return 0;
}

MI_S32 _MI_AI_QueueDeinit(_MI_AI_QueueInfo_t *pstQueue)
{
	if (pstQueue == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai")) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1189);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	if (pstQueue->pu8Buff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai")) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1190);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	free(pstQueue->pu8Buff);
	pstQueue->pu8Buff = NULL;
	pstQueue->s32Front = 0;
	pstQueue->s32Rear = 0;
	pstQueue->s32Size = 0;
	pstQueue->s32Max = 0;

	return 0;
}

MI_S32 _MI_AI_QueueInsert(_MI_AI_QueueInfo_t *pstQueue, MI_U8 *pu8InputBuff, MI_S32 s32Size)
{
	MI_S32 s32Tmp = 0;

	if (pstQueue == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1206);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	if (pstQueue->pu8Buff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1207);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	if (pu8InputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1208);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	if (s32Size < 0)
		s32Size = 0;

	s32Tmp = pstQueue->s32Size + s32Size;
	if (pstQueue->s32Max < s32Tmp) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1218);
			printf("Queue has not enough space\n");
			printf("\x1b[0m");
		}
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1219);
			printf("Input Size:%d, Max Size:%d,Remain Size:%d\n", s32Size,
			       pstQueue->s32Max, pstQueue->s32Max - pstQueue->s32Size);
			printf("\x1b[0m");
		}
		return 0xa004200d;
	}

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

MI_S32 _MI_AI_QueueDraw(_MI_AI_QueueInfo_t *pstQueue, MI_U8 *pu8OutputBuff, MI_S32 s32Size)
{
	MI_S32 s32Tmp = 0;

	if (pstQueue == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1244);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	if (pu8OutputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1245);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	if (s32Size < 0)
		s32Size = 0;

	s32Tmp = pstQueue->s32Size - s32Size;
	if (s32Tmp < 0) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1255);
			printf("Queue has not enough data\n");
			printf("\x1b[0m");
		}
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1256);
			printf("Input Size:%d, Remain data Size:%d\n", s32Size, pstQueue->s32Size);
			printf("\x1b[0m");
		}
		return 0xa004200e;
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

MI_S32 _MI_AI_G726Init(MI_AUDIO_DEV AiDevId, stG726State_t *pstG726Info, MI_S32 s32BitRate)
{
	
	typedef struct {
		MI_U8 au8Head[0x918];
		MI_AUDIO_G726LibInfo_t stG726LibInfo;
		MI_U8 au8Tail[0x970 - 0x918 - sizeof(MI_AUDIO_G726LibInfo_t)];
	} DevInfo;

	if (pstG726Info == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai")) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1279);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	if ((*(DevInfo (*)[4])_gastAiDevInfoUsr)[AiDevId].stG726LibInfo.g726_init == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai")) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1284);
			printf("g726_init function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	(*(DevInfo (*)[4])_gastAiDevInfoUsr)[AiDevId].stG726LibInfo.g726_init(pstG726Info, s32BitRate);
	return 0;
}

MI_S32 _MI_AI_AencInit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
	MI_S32 s32Ret = 0;
	MI_AI_AencConfig_t stAiAencConfig;
	stG726State_t *pstG726Info = NULL;

	stAiAencConfig = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiAencConfig;

	if (stAiAencConfig.eAencType == E_MI_AUDIO_AENC_TYPE_G726) {
		pstG726Info = malloc(sizeof(stG726State_t));
		if (pstG726Info == NULL) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1306);
				printf("Invalid parameter! NULL pointer.\n");
				printf("\x1b[0m");
			}
			return 0xa0042006;
		}
		memset(pstG726Info, 0, sizeof(stG726State_t));

		

		switch (stAiAencConfig.stAencG726Cfg.eG726Mode) {
		case E_MI_AUDIO_G726_MODE_16:
			_MI_AI_G726Init(AiDevId, pstG726Info, 16000);
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_INFO) {
				printf("\x1b[1;32m[MI INFO]:%s[%d]: ", __func__, 1313);
				printf("_MI_AI_G726Init 16k\n");
				printf("\x1b[0m");
				break;
			}
			break;
		case E_MI_AUDIO_G726_MODE_24:
			_MI_AI_G726Init(AiDevId, pstG726Info, 24000);
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_INFO) {
				printf("\x1b[1;32m[MI INFO]:%s[%d]: ", __func__, 1317);
				printf("_MI_AI_G726Init 24k\n");
				printf("\x1b[0m");
				break;
			}
			break;
		case E_MI_AUDIO_G726_MODE_32:
			_MI_AI_G726Init(AiDevId, pstG726Info, 32000);
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_INFO) {
				printf("\x1b[1;32m[MI INFO]:%s[%d]: ", __func__, 1321);
				printf("_MI_AI_G726Init 32k\n");
				printf("\x1b[0m");
				break;
			}
			break;
		case E_MI_AUDIO_G726_MODE_40:
			_MI_AI_G726Init(AiDevId, pstG726Info, 40000);
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_INFO) {
				printf("\x1b[1;32m[MI INFO]:%s[%d]: ", __func__, 1325);
				printf("_MI_AI_G726Init 40k\n");
				printf("\x1b[0m");
				break;
			}
			break;
		default:
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1328);
				printf("G726 Mode is not find:%d\n",
				       stAiAencConfig.stAencG726Cfg.eG726Mode);
				printf("\x1b[0m");
			}
			free(pstG726Info);
			return 0xa0042101;
		}
	}

	_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hG726Handle = pstG726Info;

	return s32Ret;
}

HIDDEN MI_S32 _MI_AI_VqeInit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);
HIDDEN extern MI_S32 _MI_AI_IaaApc_Print(MI_AUDIO_DEV AiDevId, APC_HANDLE hApcHandle);

MI_S32 _MI_AI_VqeInit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
	

	typedef struct {
		MI_S16 as16Val[129];
	} EqGain_t;
	typedef struct {
		MI_S16 as16Val[5];
	} CompressionRatio_t;
	typedef struct {
		MI_U8 au8Head[0x80];
		CompressionRatio_t stCompressionRatioInput;
		CompressionRatio_t stCompressionRatioOutput;
		MI_S32 s32TargetLevelDb;
		MI_S32 s32NoiseGateDb;
		MI_U32 u32NoiseGateAttenuationDb;
		MI_AUDIO_AlgorithmMode_e eEqMode;
		EqGain_t stEqGainDb;
	} VqeConfig_t;
	typedef struct {
		unsigned int eq_enable;
		unsigned int user_mode;
		EqGain_t eq_gain_db;
	} EqConfig_t;
	typedef struct {
		MI_U8 au8Head[0x20];
		CompressionRatio_t compression_ratio_input;
		CompressionRatio_t compression_ratio_output;
		int target_level_db;
		int noise_gate_db;
		unsigned int noise_gate_attenuation_db;
	} AgcConfig_t;

	MI_U16 u16ChnNum;
	MI_S32 s32Ret = 0;
	MI_AUDIO_SampleRate_e eSampleRate;
	MI_U32 u32BufSize;
	AudioProcessInit stApProcessInit;
	AudioApcBufferConfig stApcBufferConfig;
	MI_AI_VqeConfig_t stAiVqeConfig;
	AudioAnrConfig stAnrConfig;
	AudioEqConfig stEqConfig;
	AudioHpfConfig stHpfConfig;
	AudioAgcConfig stAgcConfig;

	eSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
	stAiVqeConfig = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig;

	stApProcessInit.point_number = 128;
	switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode) {
	case E_MI_AUDIO_SOUND_MODE_MONO:
	case E_MI_AUDIO_SOUND_MODE_QUEUE:
		u16ChnNum = 1;
		break;
	case E_MI_AUDIO_SOUND_MODE_STEREO:
		u16ChnNum = 2;
		break;
	default:
		u16ChnNum = 0;
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1364);
			printf("eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
			printf("\x1b[0m");
		}
		break;
	}
	stApProcessInit.channel = u16ChnNum;

	switch (eSampleRate) {
	case 8000:
		stApProcessInit.sample_rate = IAA_APC_SAMPLE_RATE_8000;
		break;
	case 16000:
		stApProcessInit.sample_rate = IAA_APC_SAMPLE_RATE_16000;
		break;
	case 48000:
		stApProcessInit.sample_rate = IAA_APC_SAMPLE_RATE_48000;
		break;
	default:
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1366);
			printf("eIaaSampleRate is illegal %d\n", eSampleRate);
			printf("\x1b[0m");
		}
		

		return 0xa0042003;
	}

	stApcBufferConfig.agc_enable = stAiVqeConfig.bAgcOpen;
	stApcBufferConfig.anr_enable = stAiVqeConfig.bAnrOpen;
	stApcBufferConfig.dr_enable = 0;
	stApcBufferConfig.eq_enable = stAiVqeConfig.bEqOpen || stAiVqeConfig.bHpfOpen;
	stApcBufferConfig.vad_enable = 0;

	if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetBufferSize == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1378);
			printf("IaaApc_GetBufferSize function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	u32BufSize = _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetBufferSize(&stApcBufferConfig);
	if (u32BufSize == 0) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1385);
			printf("Apc buf size is zero!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042003;
	}
	if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
		printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1388);
		printf("Vqe buffer size:%d.\n", u32BufSize);
		printf("\x1b[0m");
	}

	_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pApcWorkingBuf = malloc(u32BufSize);
	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pApcWorkingBuf == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1392);
			printf("Malloc IaaApc_GetBuffer failed\n");
			printf("\x1b[0m");
		}
		return 0xa004200c;
	}
	if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Init == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1398);
			printf("IaaApc_Init function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle =
		_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Init(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pApcWorkingBuf,
			&stApProcessInit, &stApcBufferConfig);
	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1408);
			printf("IaaApc_Init FAIL !!!!!!!!!!!!!!!!!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042100;
	}

	memset(&stAnrConfig, 0, sizeof(stAnrConfig));
	stAnrConfig.anr_enable = stAiVqeConfig.bAnrOpen;
	stAnrConfig.user_mode = stAiVqeConfig.stAnrCfg.eMode;
	switch (stAiVqeConfig.stAnrCfg.eNrSpeed) {
	case E_MI_AUDIO_NR_SPEED_LOW:
		stAnrConfig.anr_converge_speed = NR_SPEED_LOW;
		break;
	case E_MI_AUDIO_NR_SPEED_MID:
		stAnrConfig.anr_converge_speed = NR_SPEED_MID;
		break;
	case E_MI_AUDIO_NR_SPEED_HIGH:
		stAnrConfig.anr_converge_speed = NR_SPEED_HIGH;
		break;
	default:
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1418);
			printf("eIaaNrSpeed is illegal %d\n", stAiVqeConfig.stAnrCfg.eNrSpeed);
			printf("\x1b[0m");
		}
		break;
	}
	stAnrConfig.anr_intensity = stAiVqeConfig.stAnrCfg.u32NrIntensity;
	stAnrConfig.anr_smooth_level = stAiVqeConfig.stAnrCfg.u32NrSmoothLevel;

	memset(&stEqConfig, 0, sizeof(stEqConfig));
	stEqConfig.eq_enable = stAiVqeConfig.bEqOpen;
	stEqConfig.user_mode = stAiVqeConfig.stEqCfg.eMode;
	((EqConfig_t *)&stEqConfig)->eq_gain_db = ((VqeConfig_t *)&stAiVqeConfig)->stEqGainDb;

	memset(&stHpfConfig, 0, sizeof(stHpfConfig));
	stHpfConfig.hpf_enable = stAiVqeConfig.bHpfOpen;
	stHpfConfig.user_mode = stAiVqeConfig.stHpfCfg.eMode;
	if (stAiVqeConfig.bHpfOpen == 1) {
		switch (stAiVqeConfig.stHpfCfg.eHpfFreq) {
		case E_MI_AUDIO_HPF_FREQ_80:
			stHpfConfig.cutoff_frequency = AUDIO_HPF_FREQ_80;
			break;
		case E_MI_AUDIO_HPF_FREQ_120:
			stHpfConfig.cutoff_frequency = AUDIO_HPF_FREQ_120;
			break;
		case E_MI_AUDIO_HPF_FREQ_150:
			stHpfConfig.cutoff_frequency = AUDIO_HPF_FREQ_150;
			break;
		default:
			stHpfConfig.cutoff_frequency = AUDIO_HPF_FREQ_BUTT;
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1435);
				printf("eHpfFreq is illegal = %d \n", stAiVqeConfig.stHpfCfg.eHpfFreq);
				printf("\x1b[0m");
			}
			break;
		}
	} else {
		

		stAiVqeConfig.stHpfCfg.eHpfFreq = E_MI_AUDIO_HPF_FREQ_150;
	}

	memset(&stAgcConfig, 0, sizeof(stAgcConfig));
	stAgcConfig.agc_enable = stAiVqeConfig.bAgcOpen;
	stAgcConfig.user_mode = stAiVqeConfig.stAgcCfg.eMode;
	stAgcConfig.attack_time = stAiVqeConfig.stAgcCfg.u32AttackTime;
	stAgcConfig.release_time = stAiVqeConfig.stAgcCfg.u32ReleaseTime;
	((AgcConfig_t *)&stAgcConfig)->compression_ratio_input =
		((VqeConfig_t *)&stAiVqeConfig)->stCompressionRatioInput;
	((AgcConfig_t *)&stAgcConfig)->compression_ratio_output =
		((VqeConfig_t *)&stAiVqeConfig)->stCompressionRatioOutput;
	stAgcConfig.drop_gain_max = stAiVqeConfig.stAgcCfg.u32DropGainMax;
	stAgcConfig.gain_info.gain_init = stAiVqeConfig.stAgcCfg.stAgcGainInfo.s32GainInit;
	stAgcConfig.gain_info.gain_max = stAiVqeConfig.stAgcCfg.stAgcGainInfo.s32GainMax;
	stAgcConfig.gain_info.gain_min = stAiVqeConfig.stAgcCfg.stAgcGainInfo.s32GainMin;
	stAgcConfig.noise_gate_attenuation_db = stAiVqeConfig.stAgcCfg.u32NoiseGateAttenuationDb;
	stAgcConfig.noise_gate_db = stAiVqeConfig.stAgcCfg.s32NoiseGateDb;
	stAgcConfig.target_level_db = stAiVqeConfig.stAgcCfg.s32TargetLevelDb;

	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1471);
			printf("hApcHandle is NULL!!!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042003;
	}
	if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Config == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1477);
			printf("IaaApc_Config function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	s32Ret = _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle, &stAnrConfig,
		&stEqConfig, &stHpfConfig, NULL, NULL, &stAgcConfig);
	if (s32Ret != 0) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1486);
			printf("IaaApc_config FAIL !!!!!!!!!!!!!!!!!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042100;
	}
	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1492);
			printf("hApcHandle is NULL!!!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042003;
	}
	_MI_AI_IaaApc_Print(AiDevId, _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hApcHandle);

	return s32Ret;
}

MI_S32 _MI_AI_AedInit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
	MI_S32 s32Ret = 0;
	MI_AUDIO_SampleRate_e eSampleRate;
	MI_AED_HANDLE hAedHandle;
	AedSensitivity eSensitivity;
	MI_AED_RET ret;
	MI_S32 s32OperatingPoint;
	MI_S32 s32VadThresholdDb;
	MI_S32 s32LsdThresholdDb;
	MI_S32 s32PointLength = 0;
	AedParams stAedparams;
	MI_AI_AedConfig_t stAiAedConfig;

	stAiAedConfig = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiAedConfig;
	eSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;

	if (eSampleRate == 8000) {
		s32PointLength = 256;
	} else if (eSampleRate == 16000) {
		s32PointLength = 512;
	} else if (eSampleRate == 32000) {
		s32PointLength = 1024;
	} else if (eSampleRate == 48000) {
		s32PointLength = 1536;
	}

	stAedparams.channel = 1;
	stAedparams.sample_rate = eSampleRate;
	stAedparams.enable_nr = stAiAedConfig.bEnableNr;

	if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Init == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1542);
			printf("MI_AED_Init function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	hAedHandle = _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Init(&stAedparams, &s32PointLength);
	if (hAedHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1549);
			printf("MI_AED_Init FAIL !!!!!!!!!!!!!!!!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042102;
	}
	_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAedHandle = hAedHandle;

	eSensitivity = stAiAedConfig.eSensitivity;
	if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetSensitivity == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1558);
			printf("MI_AED_SetSensitivity function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	ret = _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetSensitivity(hAedHandle, eSensitivity);
	if (ret != 0) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1565);
			printf("MI_AED_SetSensitivity FAIL !!! Invalid handle\n");
			printf("\x1b[0m");
		}
		return 0xa0042102;
	}

	s32OperatingPoint = stAiAedConfig.s32OperatingPoint;
	if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetOperatingPoint == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1572);
			printf("MI_AED_SetOperatingPoint function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	ret = _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetOperatingPoint(hAedHandle, s32OperatingPoint);
	if (ret != 0) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1579);
			printf("MI_AED_SetOperatingPoint FAIL !!! Invalid handle\n");
			printf("\x1b[0m");
		}
		return 0xa0042102;
	}

	s32VadThresholdDb = stAiAedConfig.s32VadThresholdDb;
	if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetVadThreshold == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1587);
			printf("MI_AED_SetVadThreshold function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	ret = _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetVadThreshold(hAedHandle, s32VadThresholdDb);
	if (ret != 0) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1594);
			printf("MI_AED_SetVadThreshold FAIL !!! Invalid handle\n");
			printf("\x1b[0m");
		}
		return 0xa0042102;
	}

	s32LsdThresholdDb = stAiAedConfig.s32LsdThresholdDb;
	if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetLsdThreshold == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1601);
			printf("MI_AED_SetLsdThreshold function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	ret = _gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetLsdThreshold(hAedHandle, s32LsdThresholdDb);
	if (ret != 0) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1608);
			printf("MI_AED_SetLsdThreshold FAIL !!! Invalid handle\n");
			printf("\x1b[0m");
		}
		return 0xa0042102;
	}

	return s32Ret;
}

HIDDEN MI_S32 _MI_AI_AECInit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);

MI_S32 _MI_AI_AECInit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
	

	typedef struct {
		MI_U32 au32Val[6];
	} SupFreq_t;
	typedef struct {
		MI_U32 au32Val[7];
	} SupIntensity_t;
	typedef struct {
		MI_U8 au8Head[0x18];
		struct {
			MI_BOOL bComfortNoiseEnable;
			MI_S16 s16DelaySample;
			SupFreq_t stSupFreq;
			SupIntensity_t stSupIntensity;
			MI_S32 s32Reserved;
		} stAecCfg;
		MI_U8 au8Tail[sizeof(MI_AI_VqeConfig_t) - 0x18 - sizeof(MI_AI_AecConfig_t)];
	} VqeConfig_t;
	typedef struct {
		IAA_AEC_BOOL comfort_noise_enable;
		short delay_sample;
		SupFreq_t suppression_mode_freq;
		SupIntensity_t suppression_mode_intensity;
	} AecConfig_t;

	MI_S32 s32Ret = 0;
	MI_U32 u32BufSize = 0;
	MI_AUDIO_SampleRate_e eSampleRate;
	AudioAecInit stAecInit;
	AecConfig_t stAecConfig;
	union {
		MI_AI_VqeConfig_t stCfg;
		VqeConfig_t stView;
	} uAiVqeConfig;

	uAiVqeConfig.stCfg = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig;
	eSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;

	stAecInit.point_number = 128;
	stAecInit.farend_channel = 1;
	stAecInit.nearend_channel = 1;
	switch (eSampleRate) {
	case 8000:
		stAecInit.sample_rate = 8000;
		break;
	case 16000:
		stAecInit.sample_rate = 16000;
		break;
	case 48000:
		stAecInit.sample_rate = 48000;
		break;
	default:
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1730);
			printf("eIaaSampleRate is illegal %d\n", eSampleRate);
			printf("\x1b[0m");
		}
		

		return 0xa0042003;
	}

	stAecConfig.comfort_noise_enable = uAiVqeConfig.stCfg.stAecCfg.bComfortNoiseEnable;
	stAecConfig.delay_sample = uAiVqeConfig.stCfg.stAecCfg.s16DelaySample;
	stAecConfig.suppression_mode_freq = uAiVqeConfig.stView.stAecCfg.stSupFreq;
	stAecConfig.suppression_mode_intensity = uAiVqeConfig.stView.stAecCfg.stSupIntensity;

	if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GetBufferSize == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1740);
			printf("IaaAec_GetBufferSize function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	u32BufSize = _gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GetBufferSize();
	if (u32BufSize == 0) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1747);
			printf("Aec buf size is zero!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042003;
	}
	if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
		printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1750);
		printf("Aec buffer size:%d.\n", u32BufSize);
		printf("\x1b[0m");
	}
	_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pAecWorkingBuf = malloc(u32BufSize);
	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pAecWorkingBuf == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1754);
			printf("Malloc IaaAec_GetBuffer failed\n");
			printf("\x1b[0m");
		}
		return 0xa004200c;
	}
	if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Init == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1760);
			printf("IaaAec_Init function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAecHandle =
		_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Init(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pAecWorkingBuf, &stAecInit);
	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAecHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1769);
			printf("IaaAec_Init FAIL !!!!!!!!!!!!!!!!!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042100;
	}
	if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Config == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1775);
			printf("IaaAec_Config function pointer is NULL!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	s32Ret = _gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Config(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hAecHandle, (AudioAecConfig *)&stAecConfig);
	if (s32Ret != 0) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1783);
			printf("IaaAec_Config FAIL !!!!!!!!!!!!!!!!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042100;
	}

	return s32Ret;
}

MI_S32 _MI_AI_DoSrc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn,
		    _MI_AI_QueueInfo_t *pstInputQueue,
		    _MI_AI_QueueInfo_t *pstOutputQueue)
{
	MI_U32 u32ChnIndex;
	MI_S32 s32BitwidthByte;
	MI_U32 u32SrcUnit;
	MI_S32 s32SrcOutSample;
	MI_U32 u32Idx;
	MI_S32 s32GetSize = 0;
	MI_S32 s32Ret = 0;
	MI_U8 *pu8InputBuff = NULL;
	MI_U8 *pu8OutputBuff = NULL;
	SRC_HANDLE hSrcHandle;
	static const MI_U32 au32SrcUnit[3] = { 1024, 512, 256 };

	u32ChnIndex = 0;
	if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
		for (u32ChnIndex = 0;
		     u32ChnIndex < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
		     u32ChnIndex++) {
			if (&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stSrcQueue ==
			    pstInputQueue)
				break;
		}
		if (u32ChnIndex == _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 1816);
				printf("Can't find Src Channel.\n");
				printf("\x1b[0m");
			}
			return 0xa0042003;
		}
	} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		   _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
		u32ChnIndex = AiChn;
	}

	pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].pu8InputBuff;
	pu8OutputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].pu8OutputBuff;

	if (pu8InputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1828);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	if (pu8OutputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1829);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth) {
	case E_MI_AUDIO_BIT_WIDTH_16:
		s32BitwidthByte = 2;
		break;
	case E_MI_AUDIO_BIT_WIDTH_24:
		s32BitwidthByte = 4;
		break;
	default:
		s32BitwidthByte = 0;
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1831);
			printf("BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
			printf("\x1b[0m");
		}
		break;
	}

	hSrcHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].hSrcHandle;
	u32SrcUnit = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;
	for (u32Idx = 0; u32Idx < 3; u32Idx++) {
		if (au32SrcUnit[u32Idx] <= u32SrcUnit) {
			u32SrcUnit = au32SrcUnit[u32Idx];
			break;
		}
	}
	if (u32Idx >= 3)
		u32SrcUnit = 256;
	s32GetSize = u32SrcUnit * s32BitwidthByte;

	while (pstInputQueue->s32Size >= s32GetSize) {
		memset(pu8InputBuff, 0, 0x6400);
		memset(pu8OutputBuff, 0, 0x6400);

		s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
		if (s32Ret != 0)
			return s32Ret;

		s32SrcOutSample = 0;
		if (_gastResInData[u32ChnIndex] != NULL)
			fwrite(pu8InputBuff, s32GetSize, 1, _gastResInData[u32ChnIndex]);

		if (hSrcHandle == NULL) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1874);
				printf("hSrcHandle is NULL!!!!.\n");
				printf("\x1b[0m");
			}
		} else {
			if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Run == NULL) {
				if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
					printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1880);
					printf("IaaSrc_Run function pointer is NULL!!!\n");
					printf("\x1b[0m");
				}
				return 0xa0042006;
			}
			s32SrcOutSample = _gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Run(
				hSrcHandle, (short *)pu8InputBuff, (short *)pu8OutputBuff, u32SrcUnit);
		}

		if (s32SrcOutSample * s32BitwidthByte > 0x6400) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1888);
				printf("Src out size is too big:%d\n", s32SrcOutSample * s32BitwidthByte);
				printf("\x1b[0m");
			}
			return 0xa004200d;
		}

		if (_gastResOutData[u32ChnIndex] != NULL)
			fwrite(pu8OutputBuff, s32SrcOutSample * s32BitwidthByte, 1,
			       _gastResOutData[u32ChnIndex]);

		s32Ret = _MI_AI_QueueInsert(pstOutputQueue, pu8OutputBuff,
					    s32SrcOutSample * s32BitwidthByte);
		if (s32Ret != 0)
			return s32Ret;
	}

	return 0;
}

MI_S32 _MI_AI_DoAecAlgorithm(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_SYS_BufInfo_t *pstAiBufInfo,
			     _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue)
{
	MI_S32 s32Ret = 0;
	MI_U32 u32FileMaxSize = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.u32FileSize;
	MI_U32 u32FileSize;
	MI_S32 s32FdAecAiInWr;
	MI_S32 s32FdAecAoInWr;
	MI_S32 s32WriteSize;
	MI_U32 u32ChnNum = 0;
	MI_U8 *pu8InputBuff = NULL;
	MI_U8 *pu8OutputBuff = NULL;
	_MI_AI_QueueInfo_t *pstAecRefQueue = NULL;
	AEC_HANDLE hAecHandle;
	MI_U32 u32BitwidthByte;
	MI_U32 u32AECWrPtr = 0;
	MI_U32 u32AECSampleUnitByte = 0;
	MI_U32 u32AECOutBytes = 0;
	MI_S32 s32GetSize = 0;

	switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth) {
	case E_MI_AUDIO_BIT_WIDTH_16:
		u32BitwidthByte = 2;
		break;
	case E_MI_AUDIO_BIT_WIDTH_24:
		u32BitwidthByte = 4;
		break;
	default:
		u32BitwidthByte = 0;
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1936);
			printf("BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
			printf("\x1b[0m");
		}
		break;
	}

	s32GetSize = pstInputQueue->s32Size;
	if (s32GetSize < u32BitwidthByte * 128)
		return 0;
	if (s32GetSize > 0x6400)
		s32GetSize = 0x6400;
	s32GetSize = s32GetSize - s32GetSize % (u32BitwidthByte * 128);

	if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
	    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
		u32ChnNum = AiChn;
	} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
		for (u32ChnNum = 0; u32ChnNum < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt; u32ChnNum++) {
			if (&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].stAecQueue == pstInputQueue)
				break;
		}
		if (u32ChnNum == _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1970);
				printf("Can't find Aec Channel.\n");
				printf("\x1b[0m");
			}
			return 0xa0042003;
		}
	}

	pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].pu8InputBuff;
	pu8OutputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].pu8OutputBuff;
	if (pu8InputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1977);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	if (pu8OutputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1978);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	

	memset(pu8OutputBuff, 0, 0x6400);
	pstAecRefQueue = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].stAecRefQueue;
	s32Ret = _MI_AI_QueueDraw(pstAecRefQueue, pu8OutputBuff, s32GetSize);
	if (s32Ret != 0) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1985);
			printf("AEC Ref Queue have not enough data!!!!\n");
			printf("\x1b[0m");
		}
		return 0;
	}

	hAecHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].hAecHandle;
	memset(pu8InputBuff, 0, 0x6400);
	s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
	if (s32Ret != 0) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 1995);
			printf("AEC Queue have not enough data!!!!\n");
			printf("\x1b[0m");
		}
		return 0;
	}

	if (_gastAecAiInData[u32ChnNum] != NULL)
		fwrite(pu8InputBuff, s32GetSize, 1, _gastAecAiInData[u32ChnNum]);
	if (_gastAecAoInData[u32ChnNum] != NULL)
		fwrite(pu8OutputBuff, s32GetSize, 1, _gastAecAoInData[u32ChnNum]);

	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg == 1) {
		u32FileSize = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].u32FileSize;
		s32FdAecAiInWr = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].s32FdAecAiInWr;
		s32FdAecAoInWr = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].s32FdAecAoInWr;
		if (u32FileMaxSize == 0 || u32FileMaxSize * 1024 > u32FileSize) {
			if (s32FdAecAiInWr >= 0) {
				s32WriteSize = write(s32FdAecAiInWr, pu8InputBuff, s32GetSize);
				if (s32WriteSize < 0) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2021);
						printf("AecAiInWr write failed\n");
						printf("\x1b[0m");
					}
				}
			} else {
				if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
					printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2026);
					printf("Dev%dCh%d s32FdAecAiInWr is error.\n", AiDevId, u32ChnNum);
					printf("\x1b[0m");
				}
			}
			if (s32FdAecAoInWr >= 0) {
				s32WriteSize = write(s32FdAecAoInWr, pu8OutputBuff, s32GetSize);
				if (s32WriteSize < 0) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2034);
						printf("FdAecAoInWr write failed\n");
						printf("\x1b[0m");
					}
				}
			} else {
				if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
					printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2039);
					printf("Dev%dCh%d s32FdAecAoInWr is error.\n", AiDevId, u32ChnNum);
					printf("\x1b[0m");
				}
			}
		}
	}

	u32AECSampleUnitByte = u32BitwidthByte * 128;
	u32AECOutBytes = s32GetSize;
	u32AECWrPtr = 0;
	if (u32AECOutBytes % u32AECSampleUnitByte != 0) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2050);
			printf("u32AECOutBytes[%d] size is not aligned!!!!!\n", u32AECOutBytes);
			printf("\x1b[0m");
		}
	}

	while (u32AECOutBytes >= u32AECSampleUnitByte) {
		if (u32AECWrPtr >= 0x6400) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2057);
				printf("AEC write pointer is out of buffer.\n");
				printf("\x1b[0m");
			}
			return 0xa0042003;
		}
		if (hAecHandle == NULL) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2063);
				printf("hAecHandle is NULL!!!!!!.\n");
				printf("\x1b[0m");
			}
		} else {
			if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Run == NULL) {
				if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
					printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2069);
					printf("IaaAec_Run funtion pointer is NULL!!!\n");
					printf("\x1b[0m");
				}
				return 0xa0042006;
			}
			_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Run(hAecHandle, (short *)(pu8InputBuff + u32AECWrPtr),
				(short *)(pu8OutputBuff + u32AECWrPtr));
		}
		u32AECOutBytes -= u32AECSampleUnitByte;
		u32AECWrPtr += u32AECSampleUnitByte;
	}

	if (s32GetSize != u32AECWrPtr) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2080);
			printf("u32AECWrPtr[%d] != s32GetSize[%d].\n", u32AECWrPtr, s32GetSize);
			printf("\x1b[0m");
		}
	}

	if (_gastAecOutData[u32ChnNum] != NULL)
		fwrite(pu8InputBuff, s32GetSize, 1, _gastAecOutData[u32ChnNum]);

	

	s32Ret = _MI_AI_QueueInsert(pstOutputQueue, pu8InputBuff, s32GetSize);

	return 0;
}

MI_S32 _MI_AI_New_DoAEC(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_SYS_BufInfo_t stAiBufInfo, _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue)
{
	MI_S32 s32Ret = 0;

	s32Ret = _MI_AI_DoAecAlgorithm(AiDevId, AiChn, &stAiBufInfo, pstInputQueue, pstOutputQueue);
	if (s32Ret != 0) {
		return s32Ret;
	}
	return s32Ret;
}

MI_S32 _MI_AI_DoAed(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstInputQueue)
{
	MI_S32 s32Ret = 0;
	MI_BOOL bAcousticEventDetected = 0;
	MI_BOOL bLoudSoundDetected = 0;
	MI_U8 *pu8InputBuff = NULL;
	MI_U32 u32GetSize = 0;
	MI_U32 u32BitwidthByte;
	MI_U32 u32ChnNum = 0;
	MI_AED_HANDLE hAedHandle = NULL;
	MI_AUDIO_SampleRate_e eSampleRate;

	eSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;

	switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth) {
	case E_MI_AUDIO_BIT_WIDTH_16:
		u32BitwidthByte = 2;
		break;
	case E_MI_AUDIO_BIT_WIDTH_24:
		u32BitwidthByte = 4;
		break;
	default:
		u32BitwidthByte = 0;
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2119);
			printf("BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
			printf("\x1b[0m");
		}
		break;
	}

	if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
	    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
		u32ChnNum = AiChn;
	} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
		for (u32ChnNum = 0;
		     u32ChnNum < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
		     u32ChnNum++) {
			if (&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].stAedQueue ==
			    pstInputQueue)
				break;
		}
		if (u32ChnNum == _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2138);
				printf("Can't find Aed Channel.\n");
				printf("\x1b[0m");
			}
			return 0xa0042003;
		}
	}

	pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].pu8InputBuff;
	if (pu8InputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2144);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	if (eSampleRate == E_MI_AUDIO_SAMPLE_RATE_8000)
		u32GetSize = u32BitwidthByte * 256;
	else if (eSampleRate == E_MI_AUDIO_SAMPLE_RATE_16000)
		u32GetSize = u32BitwidthByte * 512;
	else if (eSampleRate == E_MI_AUDIO_SAMPLE_RATE_32000)
		u32GetSize = u32BitwidthByte * 1024;
	else if (eSampleRate == E_MI_AUDIO_SAMPLE_RATE_48000)
		u32GetSize = u32BitwidthByte * 1536;

	if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Run == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2166);
			printf("MI_AED_Run function pointer is NULL !!!!.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_GetResult == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2172);
			printf("MI_AED_GetResult function pointer is NULL !!!!.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_RunLsd == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2178);
			printf("MI_AED_RunLsd function pointer is NULL !!!!.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_GetLsdResult == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2184);
			printf("MI_AED_GetLsdResult function pointer is NULL !!!!.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	hAedHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].hAedHandle;
	if (hAedHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2191);
			printf("Aed handle is NULL !!!\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	while (pstInputQueue->s32Size >= u32GetSize) {
		memset(pu8InputBuff, 0, 0x6400);
		_MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, u32GetSize);

		if (_gastAedData[u32ChnNum] != NULL)
			fwrite(pu8InputBuff, u32GetSize, 1, _gastAedData[u32ChnNum]);

		_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Run(hAedHandle, (int16_t *)pu8InputBuff);
		bAcousticEventDetected =
			(MI_BOOL)_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_GetResult(hAedHandle) ||
			bAcousticEventDetected;

		_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_RunLsd(hAedHandle, (int16_t *)pu8InputBuff, 0);
		bLoudSoundDetected =
			(MI_BOOL)_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_GetLsdResult(hAedHandle) ||
			bLoudSoundDetected;
	}

	_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].bAcousticEventDetected = bAcousticEventDetected;
	_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].bLoudSoundDetected = bLoudSoundDetected;

	return s32Ret;
}

MI_S32 _MI_AI_DoVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn,
		    _MI_AI_QueueInfo_t *pstInputQueue,
		    _MI_AI_QueueInfo_t *pstOutputQueue)
{
	MI_S32 s32Ret = 0;
	MI_S32 s32GetSize;
	MI_S32 s32BitwidthByte;
	MI_U32 u32ChnNum = 0;
	MI_U8 *pu8InputBuff = NULL;
	APC_HANDLE hApcHandle;
	MI_U32 u32FileMaxSize = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.u32FileSize;
	MI_U32 u32FileSize;
	MI_S32 s32FdVqeInWr;
	MI_S32 s32FdVqeOutWr;
	MI_S32 s32WriteSize;

	if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
		for (u32ChnNum = 0;
		     u32ChnNum < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
		     u32ChnNum++) {
			if (&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].stApcQuque ==
			    pstInputQueue)
				break;
		}
		if (u32ChnNum == _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2245);
				printf("Can't find Vqe Channel.\n");
				printf("\x1b[0m");
			}
			return 0xa0042003;
		}
	} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		   _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
		u32ChnNum = AiChn;
	}

	switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth) {
	case E_MI_AUDIO_BIT_WIDTH_16:
		s32BitwidthByte = 2;
		break;
	case E_MI_AUDIO_BIT_WIDTH_24:
		s32BitwidthByte = 4;
		break;
	default:
		s32BitwidthByte = 0;
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2255);
			printf("BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
			printf("\x1b[0m");
		}
		break;
	}

	s32GetSize = s32BitwidthByte * 128;
	if (pstInputQueue->s32Size < s32GetSize)
		return s32Ret;

	pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].pu8InputBuff;
	if (pu8InputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2264);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	hApcHandle = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].hApcHandle;

	while (pstInputQueue->s32Size >= s32GetSize) {
		memset(pu8InputBuff, 0, 0x6400);
		s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
		if (s32Ret != 0)
			return s32Ret;

		if (_gastVqeInData[u32ChnNum] != NULL)
			fwrite(pu8InputBuff, s32GetSize, 1, _gastVqeInData[u32ChnNum]);

		

		if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg == 1) {
			u32FileSize = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].u32FileSize;
			s32FdVqeInWr = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].s32FdVqeInWr;
			s32FdVqeOutWr = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].s32FdVqeOutWr;
			if (u32FileMaxSize == 0 || u32FileMaxSize * 1024 > u32FileSize) {
				if (s32FdVqeInWr >= 0) {
					s32WriteSize = write(s32FdVqeInWr, pu8InputBuff, s32GetSize);
					if (s32WriteSize < 0) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
							printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2296);
							printf("VqeInWr write failed\n");
							printf("\x1b[0m");
						}
					}
				} else {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2301);
						printf("Dev%dCh%d s32FdVqeInWr is error.\n", AiDevId, u32ChnNum);
						printf("\x1b[0m");
					}
				}
			}
		}

		

		if (hApcHandle == NULL) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2308);
				printf("hApcHandle is NULL!!!!!.\n");
				printf("\x1b[0m");
			}
		} else {
			if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Run == NULL) {
				if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
					printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2314);
					printf("IaaApc_Run function pointer is NULL!!!\n");
					printf("\x1b[0m");
				}
				return 0xa0042006;
			}
			s32Ret = _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Run(
				hApcHandle, (short *)pu8InputBuff);
		}

		if (s32Ret != 0) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2322);
				printf("IaaApc_Run failed\n");
				printf("\x1b[0m");
			}
			return 0xa0042100;
		}

		if (_gastVqeOutData[u32ChnNum] != NULL)
			fwrite(pu8InputBuff, s32GetSize, 1, _gastVqeOutData[u32ChnNum]);

		s32Ret = _MI_AI_QueueInsert(pstOutputQueue, pu8InputBuff, s32GetSize);

		if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg == 1) {
			if (u32FileMaxSize == 0 || u32FileMaxSize * 1024 > u32FileSize) {
				if (s32FdVqeOutWr >= 0) {
					s32WriteSize = write(s32FdVqeOutWr, pu8InputBuff, s32GetSize);
					if (s32WriteSize < 0) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
							printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2343);
							printf("VqeOutWr write failed\n");
							printf("\x1b[0m");
						}
					}
				} else {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2349);
						printf("Dev%dCh%d s32FdVqeOutWr is error.\n", AiDevId,
						       _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode !=
						       E_MI_AUDIO_SOUND_MODE_QUEUE ? AiChn : u32ChnNum);
						printf("\x1b[0m");
					}
				}
				u32FileSize += s32GetSize;
			}
			_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnNum].u32FileSize = u32FileSize;
		}
	}

	return s32Ret;
}

MI_S32 _MI_AI_G711Encoder(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn,
			  _MI_AI_QueueInfo_t *pstInputQueue,
			  _MI_AI_QueueInfo_t *pstOutputQueue,
			  MI_AUDIO_AencType_e eG711Type)
{
	MI_S32 s32GetSize = 0;
	MI_S32 s32Ret = 0;
	MI_U32 u32ChnIndex = 0;
	MI_U8 *pu8InputBuff = NULL;
	MI_U8 *pu8OutputBuff = NULL;

	if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
		for (u32ChnIndex = 0;
		     u32ChnIndex < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
		     u32ChnIndex++) {
			if (&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stAencQueue ==
			    pstInputQueue)
				break;
		}
		if (u32ChnIndex == _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2381);
				printf("Can't find Aenc Channel.\n");
				printf("\x1b[0m");
			}
			return 0xa0042003;
		}
	} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		   _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
		u32ChnIndex = AiChn;
	}

	pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].pu8InputBuff;
	pu8OutputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].pu8OutputBuff;

	if (pu8InputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2393);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	if (pu8OutputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2394);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	memset(pu8InputBuff, 0, 0x6400);
	memset(pu8OutputBuff, 0, 0x6400);

	if (pstInputQueue->s32Size > 0 && pstInputQueue->s32Size < 0x6400) {
		s32GetSize = pstInputQueue->s32Size;
		s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
		if (s32Ret != 0)
			return s32Ret;

		if (_gastEncInData[u32ChnIndex] != NULL)
			fwrite(pu8InputBuff, s32GetSize, 1, _gastEncInData[u32ChnIndex]);

		if (_gastAiDevInfoUsr[AiDevId].stG711LibInfo.G711Encoder == NULL) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2417);
				printf("G711Encoder function pointer is NULL!!!\n");
				printf("\x1b[0m");
			}
			return 0xa0042006;
		}

		switch (eG711Type) {
		case E_MI_AUDIO_AENC_TYPE_G711A:
			_gastAiDevInfoUsr[AiDevId].stG711LibInfo.G711Encoder(
				(short *)pu8InputBuff, pu8OutputBuff, s32GetSize >> 1, 0);
			break;
		case E_MI_AUDIO_AENC_TYPE_G711U:
			_gastAiDevInfoUsr[AiDevId].stG711LibInfo.G711Encoder(
				(short *)pu8InputBuff, pu8OutputBuff, s32GetSize >> 1, 1);
			break;
		default:
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2430);
				printf("G711 Enocder Type not find:%d\n", eG711Type);
				printf("\x1b[0m");
			}
			return 0xa0042009;
		}

		if (_gastEncOutData[u32ChnIndex] != NULL)
			fwrite(pu8OutputBuff, s32GetSize >> 1, 1, _gastEncOutData[u32ChnIndex]);

		s32Ret = _MI_AI_QueueInsert(pstOutputQueue, pu8OutputBuff, s32GetSize >> 1);
	} else {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2443);
			printf("Input queue size[%d] is out of range.\n", pstInputQueue->s32Size);
			printf("\x1b[0m");
		}
	}

	return s32Ret;
}

MI_S32 _MI_AI_G726Encoder(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn,
			  _MI_AI_QueueInfo_t *pstInputQueue,
			  _MI_AI_QueueInfo_t *pstOutputQueue,
			  MI_AUDIO_G726Mode_e eG726Mode)
{
	MI_S32 s32WriteSize = 0;
	MI_S32 s32Ret = 0;
	MI_S32 s32GetSize = 0;
	MI_U32 u32ChnIndex = 0;
	MI_U8 *pu8InputBuff = NULL;
	MI_U8 *pu8OutputBuff = NULL;
	stG726State_t *hG726Handle = NULL;

	if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
		for (u32ChnIndex = 0;
		     u32ChnIndex < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
		     u32ChnIndex++) {
			if (&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stAencQueue ==
			    pstInputQueue)
				break;
		}
		if (u32ChnIndex == _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2475);
				printf("Can't find Aenc Channel.\n");
				printf("\x1b[0m");
			}
			return 0xa0042003;
		}
	} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		   _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
		u32ChnIndex = AiChn;
	}

	if (pstInputQueue->s32Size < 16)
		return s32Ret;

	s32GetSize = pstInputQueue->s32Size;
	if (s32GetSize & 0xf)
		s32GetSize -= s32GetSize % 16;

	pu8InputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].pu8InputBuff;
	pu8OutputBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].pu8OutputBuff;

	if (pu8InputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2499);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}
	if (pu8OutputBuff == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2500);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		return 0xa0042006;
	}

	memset(pu8InputBuff, 0, 0x6400);
	memset(pu8OutputBuff, 0, 0x6400);

	s32Ret = _MI_AI_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
	if (s32Ret != 0)
		return s32Ret;

	hG726Handle = _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].hG726Handle;

	if (_gastEncInData[u32ChnIndex] != NULL)
		fwrite(pu8InputBuff, s32GetSize, 1, _gastEncInData[u32ChnIndex]);

	

	if (hG726Handle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2521);
			printf("hG726Handle is NULL!!!!!.\n");
			printf("\x1b[0m");
		}
	} else {
		if (_gastAiDevInfoUsr[AiDevId].stG726LibInfo.g726_encode == NULL) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2527);
				printf("g726_encode function pointer is NULL!!!\n");
				printf("\x1b[0m");
			}
			return 0xa0042006;
		}
		s32WriteSize = _gastAiDevInfoUsr[AiDevId].stG726LibInfo.g726_encode(
			hG726Handle, pu8OutputBuff, (const short *)pu8InputBuff,
			s32GetSize >> 1);
	}

	if (s32WriteSize <= 0) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2536);
			printf("s32WriteSize:%d\n", s32WriteSize);
			printf("\x1b[0m");
		}
		return 0xa0042101;
	}

	if (_gastEncOutData[u32ChnIndex] != NULL)
		fwrite(pu8OutputBuff, s32WriteSize, 1, _gastEncOutData[u32ChnIndex]);

	s32Ret = _MI_AI_QueueInsert(pstOutputQueue, pu8OutputBuff, s32WriteSize);

	return s32Ret;
}

MI_S32 _MI_AI_DoAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstInputQueue, _MI_AI_QueueInfo_t *pstOutputQueue, MI_AI_AencConfig_t *pstAiAencInfo)
{
	MI_S32 s32Ret = 0;

	switch (pstAiAencInfo->eAencType) {
	case E_MI_AUDIO_AENC_TYPE_G711A:
	case E_MI_AUDIO_AENC_TYPE_G711U:
		s32Ret = _MI_AI_G711Encoder(AiDevId, AiChn, pstInputQueue, pstOutputQueue, pstAiAencInfo->eAencType);
		break;
	case E_MI_AUDIO_AENC_TYPE_G726:
		s32Ret = _MI_AI_G726Encoder(AiDevId, AiChn, pstInputQueue, pstOutputQueue, pstAiAencInfo->stAencG726Cfg.eG726Mode);
		break;
	default:
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2564);
			printf("AencType is not find:%d\n", pstAiAencInfo->eAencType);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042009;
		break;
	}

	return s32Ret;
}

MI_S32 _MI_AI_SendToChnOutputPort(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstChnQueue, MI_AUDIO_Frame_t *pstFrm, MI_AUDIO_AecFrame_t *pstAecFrm)
{
	MI_S32 s32Ret = 0;
	MI_U8 *pu8ChnBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pu8ChnBuff;
	MI_S32 s32GetSize = 0;

	

	if (pstChnQueue->s32Size == 0)
		pstFrm->u32Len = 0;
	if (pstChnQueue->s32Size >= 0x6400)
		return 0xa004200d;
	if (pstChnQueue->s32Size > 0 && pstChnQueue->s32Size < 0x6400) {
		memset(pu8ChnBuff, 0, 0x6400);
		s32GetSize = pstChnQueue->s32Size;
		s32Ret = _MI_AI_QueueDraw(pstChnQueue, pu8ChnBuff, s32GetSize);
		if (s32Ret != 0) {
			if (_MI_PRINT_GetDebugLevel("ai") > MI_DBG_ERR) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2586);
				printf("_MI_AI_QueueDraw failed\n");
				printf("\x1b[0m");
			}
			return s32Ret;
		}

		if (_gastChnData[AiChn]) {
			fwrite(pu8ChnBuff, s32GetSize, 1, _gastChnData[AiChn]);
		}

		pstFrm->u32Len = s32GetSize;
		pstFrm->apVirAddr[0] = pu8ChnBuff;
		pstFrm->apVirAddr[1] = NULL;
	}

	return s32Ret;
}

MI_S32 _MI_AI_SendToChnOutputPortForQueueMode(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, _MI_AI_QueueInfo_t *pstChnQueue, MI_AUDIO_Frame_t *pstFrm, MI_AUDIO_AecFrame_t *pstAecFrm)
{
	MI_S32 s32Ret = 0;
	MI_U8 *pu8ChnBuff = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pu8ChnBuff;
	MI_S32 s32GetSize = 0;

	

	if (pstChnQueue->s32Size == 0 && AiChn == 0)
		pstFrm->u32Len = 0;
	if (pstChnQueue->s32Size >= 0x6400)
		return 0xa004200d;
	if (pstChnQueue->s32Size > 0 && pstChnQueue->s32Size < 0x6400) {
		memset(pu8ChnBuff, 0, 0x6400);
		s32GetSize = pstChnQueue->s32Size;
		s32Ret = _MI_AI_QueueDraw(pstChnQueue, pu8ChnBuff, s32GetSize);
		if (s32Ret != 0) {
			if (_MI_PRINT_GetDebugLevel("ai") > MI_DBG_ERR) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2618);
				printf("_MI_AI_QueueDraw failed\n");
				printf("\x1b[0m");
			}
			return s32Ret;
		}

		if (_gastChnData[AiChn]) {
			fwrite(pu8ChnBuff, s32GetSize, 1, _gastChnData[AiChn]);
		}

		if (AiChn == 0) {
			pstFrm->u32Len = 0;
		}
		pstFrm->u32Len += s32GetSize;
		pstFrm->apVirAddr[AiChn] = pu8ChnBuff;
	}

	return s32Ret;
}

MI_S32 MI_AI_SetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr)
{
	MI_S32 s32Ret = 0;
	MI_AI_SetPubAttr_t stSetPubAttr;

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 2648, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 2648, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].stDevMutex);

	if (pstAttr == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2652);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042006;
		goto exit;
	}
	if (pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_8000 &&
	    pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_16000 &&
	    pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_32000 &&
	    pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_48000) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2663);
			printf("Invalid sample rate!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042003;
		goto exit;
	}
	if (pstAttr->eBitwidth != E_MI_AUDIO_BIT_WIDTH_16) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2670);
			printf("Invalid bit width!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042003;
		goto exit;
	}
	if (pstAttr->eSoundmode != E_MI_AUDIO_SOUND_MODE_MONO &&
	    pstAttr->eSoundmode != E_MI_AUDIO_SOUND_MODE_STEREO &&
	    pstAttr->eSoundmode != E_MI_AUDIO_SOUND_MODE_QUEUE) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2679);
			printf("Invalid sound mode!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042003;
		goto exit;
	}
	if (pstAttr->u32PtNumPerFrm == 0 || pstAttr->u32PtNumPerFrm > pstAttr->eSamplerate) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2686);
			printf("Invalid PtNum!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042003;
		goto exit;
	}
	if (pstAttr->eWorkmode != E_MI_AUDIO_MODE_I2S_MASTER &&
	    pstAttr->eWorkmode != E_MI_AUDIO_MODE_I2S_SLAVE &&
	    pstAttr->eWorkmode != E_MI_AUDIO_MODE_TDM_MASTER) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 2696);
			printf("Invalid I2S Mode!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042003;
		goto exit;
	}

	memset(&stSetPubAttr, 0, sizeof(stSetPubAttr));
	stSetPubAttr.AiDevId = AiDevId;
	memcpy(&stSetPubAttr.stAttr, pstAttr, sizeof(MI_AUDIO_Attr_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40306900, sizeof(stSetPubAttr),
			  &stSetPubAttr, "ai");
	if (s32Ret == 0) {
		_gastAiDevInfoUsr[AiDevId].bDevAttrSet = 1;
		memcpy(&_gastAiDevInfoUsr[AiDevId].stDevAttr, pstAttr, sizeof(MI_AUDIO_Attr_t));
	}

exit:
	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 2713, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 2713, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AI_GetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr)
{
	MI_S32 s32Ret = 0;
	MI_AI_GetPubAttr_t stGetPubAttr;

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 2723, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 2723, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].stDevMutex);

	memset(&stGetPubAttr, 0, sizeof(stGetPubAttr));
	stGetPubAttr.AiDevId = AiDevId;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0306901, sizeof(stGetPubAttr),
			  &stGetPubAttr, "ai");
	if (s32Ret == 0)
		memcpy(pstAttr, &stGetPubAttr.stAttr, sizeof(MI_AUDIO_Attr_t));

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 2734, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 2734, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].stDevMutex);

	return s32Ret;
}

MI_BOOL _MI_AI_OpenAecLib(MI_AUDIO_DEV AiDevId)
{
	_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle = dlopen("libAEC_LINUX.so", RTLD_NOW);
	if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2747);
			printf(" %s: load libAEC_LINUX.so error \n", __func__);
			printf("\x1b[0m");
		}
		return 0;
	}

	_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GetBufferSize = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_GetBufferSize");
	if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GetBufferSize == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2755);
			printf(" %s: dlsym IaaAec_GetBufferSize failed, %s\n", __func__, dlerror());
			printf("\x1b[0m");
		}
		goto fail;
	} else {
		_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Init = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_Init");
		if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Init == NULL) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2763);
				printf(" %s: dlsym IaaAec_Init failed, %s\n", __func__, dlerror());
				printf("\x1b[0m");
			}
			goto fail;
		} else {
			_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Config = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_Config");
			if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Config == NULL) {
				if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
					printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2771);
					printf(" %s: dlsym IaaAec_Config failed, %s\n", __func__, dlerror());
					printf("\x1b[0m");
				}
				goto fail;
			} else {
				_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Reset = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_Reset");
				if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Reset == NULL) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2779);
						printf(" %s: dlsym IaaAec_Reset failed, %s\n", __func__, dlerror());
						printf("\x1b[0m");
					}
					goto fail;
				} else {
					_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Free = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_Free");
					if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Free == NULL) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
							printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2787);
							printf(" %s: dlsym IaaAec_Free failed, %s\n", __func__, dlerror());
							printf("\x1b[0m");
						}
						goto fail;
					} else {
						_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Run = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_Run");
						if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Run == NULL) {
							if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
								printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2795);
								printf(" %s: dlsym IaaAec_Run failed, %s\n", __func__, dlerror());
								printf("\x1b[0m");
							}
							goto fail;
						} else {
							_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GetLibVersion = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_GetLibVersion");
							if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GetLibVersion == NULL) {
								if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
									printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2803);
									printf(" %s: dlsym IaaAec_GetLibVersion failed, %s\n", __func__, dlerror());
									printf("\x1b[0m");
								}
								goto fail;
							} else {
								_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GenKey = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_GenKey");
								if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GenKey == NULL) {
									if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
										printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2811);
										printf(" %s: dlsym IaaAec_GenKey failed, %s\n", __func__, dlerror());
										printf("\x1b[0m");
									}
									goto fail;
								} else {
									_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_VerifyKey = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_VerifyKey");
									if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_VerifyKey == NULL) {
										if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
											printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2819);
											printf(" %s: dlsym IaaAec_VerifyKey failed, %s\n", __func__, dlerror());
											printf("\x1b[0m");
										}
										goto fail;
									} else {
										_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GetKeyLen = dlsym(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle, "IaaAec_GetKeyLen");
										if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_GetKeyLen == NULL) {
											if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
												printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2827);
												printf(" %s: dlsym IaaAec_GetKeyLen failed, %s\n", __func__, dlerror());
												printf("\x1b[0m");
											}
											goto fail;
										} else {
											if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
												printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2830);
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
		}
	}

fail:
	if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle != NULL) {
		dlclose(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle);
		_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle = NULL;
	}
	memset(&_gastAiDevInfoUsr[AiDevId].stAecLibInfo, 0, sizeof(_gastAiDevInfoUsr[AiDevId].stAecLibInfo));

	return 0;
}

void _MI_AI_CloseAecLib(MI_AUDIO_DEV AiDevId)
{
	if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle != NULL) {
		dlclose(_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle);
		_gastAiDevInfoUsr[AiDevId].stAecLibInfo.pAecLibHandle = NULL;
	}
	memset(&_gastAiDevInfoUsr[AiDevId].stAecLibInfo, 0, sizeof(_gastAiDevInfoUsr[AiDevId].stAecLibInfo));
}

MI_BOOL _MI_AI_OpenVqeLib(MI_AUDIO_DEV AiDevId)
{
	_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle = dlopen("libAPC_LINUX.so", RTLD_NOW);
	if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2861);
			printf(" %s: load libAPC_LINUX.so error \n", __func__);
			printf("\x1b[0m");
		}
		return 0;
	}

	_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetBufferSize = dlsym(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_GetBufferSize");
	if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetBufferSize == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2869);
			printf(" %s: dlsym IaaApc_GetBufferSize failed, %s\n", __func__, dlerror());
			printf("\x1b[0m");
		}
		goto fail;
	} else {
		_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Init = dlsym(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_Init");
		if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Init == NULL) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2877);
				printf(" %s: dlsym IaaApc_Init failed, %s\n", __func__, dlerror());
				printf("\x1b[0m");
			}
			goto fail;
		} else {
			_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Config = dlsym(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_Config");
			if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Config == NULL) {
				if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
					printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2885);
					printf(" %s: dlsym IaaApc_Config failed, %s\n", __func__, dlerror());
					printf("\x1b[0m");
				}
				goto fail;
			} else {
				_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Run = dlsym(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_Run");
				if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Run == NULL) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2893);
						printf(" %s: dlsym IaaApc_Run failed, %s\n", __func__, dlerror());
						printf("\x1b[0m");
					}
					goto fail;
				} else {
					_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Free = dlsym(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_Free");
					if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Free == NULL) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
							printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2901);
							printf(" %s: dlsym IaaApc_Free failed, %s\n", __func__, dlerror());
							printf("\x1b[0m");
						}
						goto fail;
					} else {
						_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetLibVersion = dlsym(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_GetLibVersion");
						if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetLibVersion == NULL) {
							if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
								printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2909);
								printf(" %s: dlsym IaaApc_GetLibVersion failed, %s\n", __func__, dlerror());
								printf("\x1b[0m");
							}
							goto fail;
						} else {
							_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetVadOut = dlsym(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_GetVadOut");
							if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetVadOut == NULL) {
								if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
									printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2917);
									printf(" %s: dlsym IaaApc_GetVadOut failed, %s\n", __func__, dlerror());
									printf("\x1b[0m");
								}
								goto fail;
							} else {
								_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetConfig = dlsym(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_GetConfig");
								if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_GetConfig == NULL) {
									if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
										printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2925);
										printf(" %s: dlsym IaaApc_GetConfig failed, %s\n", __func__, dlerror());
										printf("\x1b[0m");
									}
									goto fail;
								} else {
									if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
										printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2928);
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
	if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle != NULL) {
		dlclose(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle);
		_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle = NULL;
	}
	memset(&_gastAiDevInfoUsr[AiDevId].stVqeLibInfo, 0, sizeof(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo));

	return 0;
}

void _MI_AI_CloseVqeLib(MI_AUDIO_DEV AiDevId)
{
	if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle != NULL) {
		dlclose(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle);
		_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.pApcLibHandle = NULL;
	}
	memset(&_gastAiDevInfoUsr[AiDevId].stVqeLibInfo, 0, sizeof(_gastAiDevInfoUsr[AiDevId].stVqeLibInfo));
}

MI_BOOL _MI_AI_OpenSrcLib(MI_AUDIO_DEV AiDevId)
{
	_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle = dlopen("libSRC_LINUX.so", RTLD_NOW);
	if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2959);
			printf(" %s: load libSRC_LINUX.so error \n", __func__);
			printf("\x1b[0m");
		}
		return 0;
	}

	_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_GetBufferSize = dlsym(_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle, "IaaSrc_GetBufferSize");
	if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_GetBufferSize == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2967);
			printf(" %s: dlsym IaaSrc_GetBufferSize failed, %s\n", __func__, dlerror());
			printf("\x1b[0m");
		}
		goto fail;
	} else {
		_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Init = dlsym(_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle, "IaaSrc_Init");
		if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Init == NULL) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2975);
				printf(" %s: dlsym IaaSrc_Init failed, %s\n", __func__, dlerror());
				printf("\x1b[0m");
			}
			goto fail;
		} else {
			_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Run = dlsym(_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle, "IaaSrc_Run");
			if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Run == NULL) {
				if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
					printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2983);
					printf(" %s: dlsym IaaSrc_Run failed, %s\n", __func__, dlerror());
					printf("\x1b[0m");
				}
				goto fail;
			} else {
				_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Release = dlsym(_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle, "IaaSrc_Release");
				if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Release == NULL) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2991);
						printf(" %s: dlsym IaaSrc_Release failed, %s\n", __func__, dlerror());
						printf("\x1b[0m");
					}
					goto fail;
				} else {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 2994);
						printf(" %s: success\n", __func__);
						printf("\x1b[0m");
					}
					return 1;
				}
			}
		}
	}

fail:
	if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle != NULL) {
		dlclose(_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle);
		_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle = NULL;
	}
	memset(&_gastAiDevInfoUsr[AiDevId].stSrcLibInfo, 0, sizeof(_gastAiDevInfoUsr[AiDevId].stSrcLibInfo));

	return 0;
}

void _MI_AI_CloseSrcLib(MI_AUDIO_DEV AiDevId)
{
	if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle != NULL) {
		dlclose(_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle);
		_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.pSrcLibHandle = NULL;
	}
	memset(&_gastAiDevInfoUsr[AiDevId].stSrcLibInfo, 0, sizeof(_gastAiDevInfoUsr[AiDevId].stSrcLibInfo));
}

MI_BOOL _MI_AI_OpenG711Lib(MI_AUDIO_DEV AiDevId)
{
	_gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle = dlopen("libg711.so", RTLD_NOW);
	if (_gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3025);
			printf(" %s: load libg711.so error \n", __func__);
			printf("\x1b[0m");
		}
		return 0;
	}

	_gastAiDevInfoUsr[AiDevId].stG711LibInfo.G711Encoder = dlsym(_gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle, "G711Encoder");
	if (_gastAiDevInfoUsr[AiDevId].stG711LibInfo.G711Encoder == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3033);
			printf(" %s: dlsym G711Encoder failed, %s\n", __func__, dlerror());
			printf("\x1b[0m");
		}
		goto fail;
	} else {
		_gastAiDevInfoUsr[AiDevId].stG711LibInfo.G711Decoder = dlsym(_gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle, "G711Decoder");
		if (_gastAiDevInfoUsr[AiDevId].stG711LibInfo.G711Decoder == NULL) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3041);
				printf(" %s: dlsym G711Decoder failed, %s\n", __func__, dlerror());
				printf("\x1b[0m");
			}
			goto fail;
		} else {
			_gastAiDevInfoUsr[AiDevId].stG711LibInfo.G711Covert = dlsym(_gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle, "G711Covert");
			if (_gastAiDevInfoUsr[AiDevId].stG711LibInfo.G711Covert == NULL) {
				if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
					printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3049);
					printf(" %s: dlsym G711Covert failed, %s\n", __func__, dlerror());
					printf("\x1b[0m");
				}
				goto fail;
			} else {
				if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
					printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3053);
					printf(" %s: success\n", __func__);
					printf("\x1b[0m");
				}
				return 1;
			}
		}
	}

fail:
	if (_gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle != NULL) {
		dlclose(_gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle);
		_gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle = NULL;
	}
	memset(&_gastAiDevInfoUsr[AiDevId].stG711LibInfo, 0, sizeof(_gastAiDevInfoUsr[AiDevId].stG711LibInfo));

	return 0;
}

void _MI_AI_CloseG711Lib(MI_AUDIO_DEV AiDevId)
{
	if (_gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle != NULL) {
		dlclose(_gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle);
		_gastAiDevInfoUsr[AiDevId].stG711LibInfo.pG711LibHandle = NULL;
	}
	memset(&_gastAiDevInfoUsr[AiDevId].stG711LibInfo, 0, sizeof(_gastAiDevInfoUsr[AiDevId].stG711LibInfo));
}

MI_BOOL _MI_AI_OpenG726Lib(MI_AUDIO_DEV AiDevId)
{
	_gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle = dlopen("libg726.so", RTLD_NOW);
	if (_gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3084);
			printf(" %s: load libg726.so error \n", __func__);
			printf("\x1b[0m");
		}
		return 0;
	}

	_gastAiDevInfoUsr[AiDevId].stG726LibInfo.g726_init = dlsym(_gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle, "g726_init");
	if (_gastAiDevInfoUsr[AiDevId].stG726LibInfo.g726_init == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3092);
			printf(" %s: dlsym g726_init failed, %s\n", __func__, dlerror());
			printf("\x1b[0m");
		}
		goto fail;
	} else {
		_gastAiDevInfoUsr[AiDevId].stG726LibInfo.g726_decode = dlsym(_gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle, "g726_decode");
		if (_gastAiDevInfoUsr[AiDevId].stG726LibInfo.g726_decode == NULL) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3100);
				printf(" %s: dlsym g726_decode failed, %s\n", __func__, dlerror());
				printf("\x1b[0m");
			}
			goto fail;
		} else {
			_gastAiDevInfoUsr[AiDevId].stG726LibInfo.g726_encode = dlsym(_gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle, "g726_encode");
			if (_gastAiDevInfoUsr[AiDevId].stG726LibInfo.g726_encode == NULL) {
				if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
					printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3108);
					printf(" %s: dlsym g726_encode failed, %s\n", __func__, dlerror());
					printf("\x1b[0m");
				}
				goto fail;
			} else {
				if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
					printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3112);
					printf(" %s: success\n", __func__);
					printf("\x1b[0m");
				}
				return 1;
			}
		}
	}

fail:
	if (_gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle != NULL) {
		dlclose(_gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle);
		_gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle = NULL;
	}
	memset(&_gastAiDevInfoUsr[AiDevId].stG726LibInfo, 0, sizeof(_gastAiDevInfoUsr[AiDevId].stG726LibInfo));

	return 0;
}

void _MI_AI_CloseG726Lib(MI_AUDIO_DEV AiDevId)
{
	if (_gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle != NULL) {
		dlclose(_gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle);
		_gastAiDevInfoUsr[AiDevId].stG726LibInfo.pG726LibHandle = NULL;
	}
	memset(&_gastAiDevInfoUsr[AiDevId].stG726LibInfo, 0, sizeof(_gastAiDevInfoUsr[AiDevId].stG726LibInfo));
}

MI_BOOL _MI_AI_OpenAedLib(MI_AUDIO_DEV AiDevId)
{
	_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle = dlopen("libAED_LINUX.so", RTLD_NOW);
	if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3143);
			printf(" %s: load libAED_LINUX.so error \n", __func__);
			printf("\x1b[0m");
		}
		return 0;
	}

	_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Init = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_Init");
	if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Init == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3151);
			printf(" %s: dlsym MI_AED_Init failed, %s\n", __func__, dlerror());
			printf("\x1b[0m");
		}
		goto fail;
	} else {
		_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Uninit = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_Uninit");
		if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Uninit == NULL) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3159);
				printf(" %s: dlsym MI_AED_Uninit failed, %s\n", __func__, dlerror());
				printf("\x1b[0m");
			}
			goto fail;
		} else {
			_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Run = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_Run");
			if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Run == NULL) {
				if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
					printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3167);
					printf(" %s: dlsym MI_AED_Run failed, %s\n", __func__, dlerror());
					printf("\x1b[0m");
				}
				goto fail;
			} else {
				_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_GetResult = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_GetResult");
				if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_GetResult == NULL) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3175);
						printf(" %s: dlsym MI_AED_GetResult failed, %s\n", __func__, dlerror());
						printf("\x1b[0m");
					}
					goto fail;
				} else {
					_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetSensitivity = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_SetSensitivity");
					if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetSensitivity == NULL) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
							printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3183);
							printf(" %s: dlsym MI_AED_SetSensitivity failed, %s\n", __func__, dlerror());
							printf("\x1b[0m");
						}
						goto fail;
					} else {
						_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetOperatingPoint = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_SetOperatingPoint");
						if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetOperatingPoint == NULL) {
							if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
								printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3191);
								printf(" %s: dlsym MI_AED_SetOperatingPoint failed, %s\n", __func__, dlerror());
								printf("\x1b[0m");
							}
							goto fail;
						} else {
							_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetVadThreshold = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_SetVadThreshold");
							if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetVadThreshold == NULL) {
								if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
									printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3199);
									printf(" %s: dlsym MI_AED_SetVadThreshold failed, %s\n", __func__, dlerror());
									printf("\x1b[0m");
								}
								goto fail;
							} else {
								_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_RunLsd = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_RunLsd");
								if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_RunLsd == NULL) {
									if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
										printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3207);
										printf(" %s: dlsym MI_AED_RunLsd failed, %s\n", __func__, dlerror());
										printf("\x1b[0m");
									}
									goto fail;
								} else {
									_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetLsdThreshold = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_SetLsdThreshold");
									if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_SetLsdThreshold == NULL) {
										if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
											printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3215);
											printf(" %s: dlsym MI_AED_SetLsdThreshold failed, %s\n", __func__, dlerror());
											printf("\x1b[0m");
										}
										goto fail;
									} else {
										_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_GetLsdResult = dlsym(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle, "MI_AED_GetLsdResult");
										if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_GetLsdResult == NULL) {
											if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
												printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3223);
												printf(" %s: dlsym MI_AED_GetLsdResult failed, %s\n", __func__, dlerror());
												printf("\x1b[0m");
											}
											goto fail;
										} else {
											if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
												printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3227);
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
		}
	}

fail:
	if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle != NULL) {
		dlclose(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle);
		_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle = NULL;
	}
	memset(&_gastAiDevInfoUsr[AiDevId].stAedLibInfo, 0, sizeof(_gastAiDevInfoUsr[AiDevId].stAedLibInfo));

	return 0;
}

void _MI_AI_CloseAedLib(MI_AUDIO_DEV AiDevId)
{
	if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle != NULL) {
		dlclose(_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle);
		_gastAiDevInfoUsr[AiDevId].stAedLibInfo.pAedLibHandle = NULL;
	}
	memset(&_gastAiDevInfoUsr[AiDevId].stAedLibInfo, 0, sizeof(_gastAiDevInfoUsr[AiDevId].stAedLibInfo));
}

MI_S32 MI_AI_Enable(MI_AUDIO_DEV AiDevId)
{
	MI_S32 s32Ret = 0;
	MI_BOOL bHasDevEnable;

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 3257, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 3257, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].stDevMutex);

	

	bHasDevEnable = MI_AI_USER_CHECK_DEV_ENABLE();
	if (bHasDevEnable) {
		s32Ret = 0xa0042012;
	} else {
		s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046902, sizeof(AiDevId),
				  &AiDevId, "ai");
		if (s32Ret == 0) {
			_MI_AI_OpenAecLib(AiDevId);
			_MI_AI_OpenVqeLib(AiDevId);
			_MI_AI_OpenSrcLib(AiDevId);
			_MI_AI_OpenG711Lib(AiDevId);
			_MI_AI_OpenG726Lib(AiDevId);
			_MI_AI_OpenAedLib(AiDevId);
			_gastAiDevInfoUsr[AiDevId].bDevEnable = 1;
		}
	}

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 3283, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 3283, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AI_Disable(MI_AUDIO_DEV AiDevId)
{
	MI_U32 u32ChnIdx;
	MI_S32 s32Ret = 0;

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 3293, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 3293, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].stDevMutex);

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046903, sizeof(AiDevId), &AiDevId, "ai");
	if (s32Ret == 0) {
		_MI_AI_CloseAecLib(AiDevId);
		_MI_AI_CloseVqeLib(AiDevId);
		_MI_AI_CloseSrcLib(AiDevId);
		_MI_AI_CloseG711Lib(AiDevId);
		_MI_AI_CloseG726Lib(AiDevId);
		_MI_AI_CloseAedLib(AiDevId);
		_gastAiDevInfoUsr[AiDevId].bDevEnable = 0;
		for (u32ChnIdx = 0;
		     _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt > u32ChnIdx;
		     u32ChnIdx++)
			_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bMute = 0;
	}

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 3315, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 3315, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AI_EnableChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
	MI_S32 s32Ret = 0;
	MI_AI_EnableChn_t stEnableChn;
	MI_U16 u16ChanlNum;
	MI_U32 u32NumPerFrm;
	MI_U32 u32BitWidthByte;
	MI_BOOL bInitSuccess = 1;
	MI_U32 u32ChnIdx;
	MI_U32 u32ChnStart;
	MI_U32 u32ChnEnd;
	MI_SYS_ChnPort_t stChnPort;
	MI_S32 s32Fd;

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 3334, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 3334, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 3334, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 3334, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode) {
	case E_MI_AUDIO_SOUND_MODE_MONO:
	case E_MI_AUDIO_SOUND_MODE_QUEUE:
		u16ChanlNum = 1;
		break;
	case E_MI_AUDIO_SOUND_MODE_STEREO:
		u16ChanlNum = 2;
		break;
	default:
		u16ChanlNum = 0;
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3336);
			printf("eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
			printf("\x1b[0m");
		}
		break;
	}

	switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth) {
	case E_MI_AUDIO_BIT_WIDTH_16:
		u32BitWidthByte = 2;
		break;
	case E_MI_AUDIO_BIT_WIDTH_24:
		u32BitWidthByte = 4;
		break;
	default:
		u32BitWidthByte = 0;
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3337);
			printf("BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
			printf("\x1b[0m");
		}
		break;
	}

	u32NumPerFrm = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;

	if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE &&
	    AiChn != 0) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3343);
			printf("Queue mode only support channel 0!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042003;
		goto exit;
	}

	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable == 1) {
		s32Ret = 0;
		goto exit;
	}

	memset(&stEnableChn, 0, sizeof(stEnableChn));
	stEnableChn.AiDevId = AiDevId;
	stEnableChn.AiChn = AiChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086904, sizeof(stEnableChn),
			  &stEnableChn, "ai");
	if (s32Ret == 0) {
		if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
			u32ChnStart = AiChn;
			u32ChnEnd = AiChn + 1;
		} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
			u32ChnStart = 0;
			u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
		}

		for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++) {
			s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stChnQueue,
						  u32NumPerFrm * u32BitWidthByte * u16ChanlNum * 8);
			if (s32Ret != 0) {
				bInitSuccess = 0;
				break;
			}
		}

		

		if (bInitSuccess && _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd == -1) {
			stChnPort.eModId = E_MI_MODULE_ID_AI;
			stChnPort.u32DevId = AiDevId;
			stChnPort.u32ChnId = AiChn;
			stChnPort.u32PortId = 0;
			s32Ret = MI_SYS_GetFd(&stChnPort, &s32Fd);
			if (s32Ret != 0)
				bInitSuccess = 0;
			else
				_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd = s32Fd;
		}

		if (!bInitSuccess) {
			
			MI_AI_DisableChn_t stDisableChn;

			memset(&stDisableChn, 0, sizeof(stDisableChn));
			stDisableChn.AiDevId = AiDevId;
			stDisableChn.AiChn = AiChn;
			MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086905, sizeof(stDisableChn),
				 &stDisableChn, "ai");
			for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
				_MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stChnQueue);
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3417);
				printf("Enable channel fail!!!\n");
				printf("\x1b[0m");
			}
			goto exit;
		} else {
			_MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_SRC);
			_MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_CHN);

			_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable = 1;
			_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnId = AiChn;
			_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bPortEnable = 1;
			_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u64PreviousPts = 0;
		}
	}

exit:
	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 3442, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 3442, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 3442, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 3442, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_DisableChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
	MI_S32 s32Ret = 0;
	MI_AI_DisableChn_t stDisableChn;
	MI_U32 u32ChnIdx;
	MI_U32 u32ChnStart = 0;
	MI_U32 u32ChnEnd = 0;

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 3455, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 3455, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 3455, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 3455, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (!_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable) {
		s32Ret = 0;
		goto exit;
	}

	memset(&stDisableChn, 0, sizeof(stDisableChn));
	stDisableChn.AiDevId = AiDevId;
	stDisableChn.AiChn = AiChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086905, sizeof(stDisableChn),
			  &stDisableChn, "ai");
	if (s32Ret == 0) {
		if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
			u32ChnStart = AiChn;
			u32ChnEnd = AiChn + 1;
		} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
			u32ChnStart = 0;
			u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
		}

		if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg == 1) {
			for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++) {
				if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAiInWr >= 0) {
					close(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAiInWr);
					_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAiInWr = -1;
				}
				if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAoInWr >= 0) {
					close(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAoInWr);
					_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAoInWr = -1;
				}
				if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeInWr >= 0) {
					close(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeInWr);
					_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeInWr = -1;
				}
				if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeOutWr >= 0) {
					close(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeOutWr);
					_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeOutWr = -1;
				}
			}
			_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg = 0;
		}

		for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
			_MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stChnQueue);

		_MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_SRC);
		_MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_CHN);

		if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd != -1) {
			MI_SYS_CloseFd(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd);
			_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd = -1;
		}

		_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable = 0;
		_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bPortEnable = 0;
		_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable = 0;
		_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnable = 0;
		_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u64Unknown0 = 0;
		_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bMute = 0;
	}

exit:
	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 3561, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 3561, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 3561, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 3561, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_GetFrame(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_Frame_t *pstFrm, MI_AUDIO_AecFrame_t *pstAecFrm, MI_S32 s32MilliSec)
{
	MI_S32 s32Ret = 0;
	MI_U8 *pu8ChnData = NULL;
	MI_U32 u32ChnIndex = 0;
	MI_U32 u32ChnStart = 0;
	MI_U32 u32ChnEnd = 0;
	MI_U32 u32CopySize;
	MI_U32 u32SrcChnCnt = 0;
	MI_U32 u32ChnCnt = 0;
	struct timespec stTime;
	fd_set readFdSet;
	struct timeval stTimeOut;
	MI_SYS_BufInfo_t stAiBufInfo;
	MI_SYS_BUF_HANDLE hAiHandle;
	MI_SYS_ChnPort_t stAiChnOutputPort0;
	MI_U64 *pu64PreviousPts = NULL;
	int64_t s64DeltaPts = 0;
	MI_AI_AencConfig_t *pstAiAencInfo = NULL;
	MI_BOOL bResampleEnbale = 0;
	MI_BOOL bVqeEnable = 0;
	MI_BOOL bAecEnable = 0;
	MI_BOOL bAencEnable = 0;
	MI_BOOL bAedEnable = 0;
	_MI_AI_QueueInfo_t *pstSrcQueue = NULL;
	_MI_AI_QueueInfo_t *pstAecQueue = NULL;
	_MI_AI_QueueInfo_t *pstAecRefQueue = NULL;
	_MI_AI_QueueInfo_t *pstApcQuque = NULL;
	_MI_AI_QueueInfo_t *pstAencQueue = NULL;
	_MI_AI_QueueInfo_t *pstAedQueue = NULL;
	_MI_AI_QueueInfo_t *pstChnQueue = NULL;
	MI_BOOL bMute = 0;
	MI_U64 u64LastGetFrameTime;
	MI_U64 u64GetFrameTime;
	MI_U64 u64GetBufTime;
	MI_U32 u32PtNumPerFrm;
	MI_U64 u64MaxDeltaPts;
	MI_U64 u64FinishTime;

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 3613, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 3613, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 3613, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 3613, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (pstFrm == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3619);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042006;
		goto exit;
	}
	if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1) {
		s32Ret = 0xa0042017;
		goto exit;
	}
	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1) {
		s32Ret = 0xa0042017;
		goto exit;
	}
	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd == -1) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 3640);
			printf("Dev%d Chn%d Fd:%d is error!!!\n", AiDevId, AiChn,
				_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042010;
		goto exit;
	}

	pu64PreviousPts = &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u64PreviousPts;
	pstAiAencInfo = &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiAencConfig;
	bResampleEnbale = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnable;
	bVqeEnable = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable;
	bAecEnable = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bAecOpen && bVqeEnable;
	bAencEnable = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencEnable;
	bAedEnable = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedEnable;
	bMute = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bMute;

	u64LastGetFrameTime = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u64GetFrameTime;
	clock_gettime(CLOCK_MONOTONIC, &stTime);
	

	u64GetFrameTime = (MI_U64)stTime.tv_sec * 1000000 + stTime.tv_nsec / 1000;
	_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u64GetFrameTime = u64GetFrameTime;

	memset(pstFrm, 0, sizeof(*pstFrm));
	stAiChnOutputPort0.eModId = E_MI_MODULE_ID_AI;
	stAiChnOutputPort0.u32DevId = AiDevId;
	stAiChnOutputPort0.u32ChnId = AiChn;
	stAiChnOutputPort0.u32PortId = 0;

	FD_ZERO(&readFdSet);
	FD_SET(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd, &readFdSet);
	if (s32MilliSec != -1) {
		stTimeOut.tv_sec = 0;
		stTimeOut.tv_usec = s32MilliSec * 1000;
		s32Ret = select(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd + 1, &readFdSet, NULL, NULL, &stTimeOut);
	} else {
		s32Ret = select(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd + 1, &readFdSet, NULL, NULL, NULL);
	}

	if (s32Ret <= 0) {
		s32Ret = 0xa004200d;
		goto exit;
	}
	if (FD_ISSET(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd, &readFdSet)) {
		s32Ret = MI_SYS_ChnOutputPortGetBuf(&stAiChnOutputPort0, &stAiBufInfo, &hAiHandle);
	} else {
		s32Ret = 0xa004200d;
		goto exit;
	}

	if (s32Ret == 0) {
		clock_gettime(CLOCK_MONOTONIC, &stTime);
		u64GetBufTime = (MI_U64)stTime.tv_sec * 1000000 + stTime.tv_nsec / 1000;

		pstFrm->eBitwidth = _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth;
		pstFrm->eSoundmode = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode;
		pstFrm->u64TimeStamp = stAiBufInfo.u64Pts;
		pstFrm->u32Seq = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq;
		pstFrm->u32Len = stAiBufInfo.stRawData.u32BufSize;
		pstFrm->apVirAddr[0] = stAiBufInfo.stRawData.pVirAddr;
		for (u32ChnIndex = 1; u32ChnIndex < 2; u32ChnIndex++)
			pstFrm->apVirAddr[u32ChnIndex] = NULL;

		

		if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
			if (AiDevId != 2) {
				u32CopySize = pstFrm->u32Len / 2;
				u32SrcChnCnt = 1;
			} else {
				u32CopySize = pstFrm->u32Len;
				u32SrcChnCnt = 0;
			}
			u32ChnCnt = 1;
			if (bMute == 1)
				memset(pstFrm->apVirAddr[0], 0, u32CopySize);
		} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
			if (AiDevId != 2) {
				if (_gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt == 1)
					u32SrcChnCnt = 1;
				else
					u32SrcChnCnt = 2;
				u32CopySize = pstFrm->u32Len / (_gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt + u32SrcChnCnt);
			} else {
				u32CopySize = pstFrm->u32Len / _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
				u32SrcChnCnt = 0;
			}
			u32ChnCnt = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
			

			if (bMute == 1)
				memset(pstFrm->apVirAddr[0], 0, u32CopySize);
			for (u32ChnIndex = 1; u32ChnIndex < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt; u32ChnIndex++) {
				pstFrm->apVirAddr[u32ChnIndex] = pstFrm->apVirAddr[0] + u32CopySize * u32ChnIndex;
				if (bMute == 1)
					memset(pstFrm->apVirAddr[u32ChnIndex], 0, u32CopySize);
			}
		}

		if (pstAecFrm != NULL) {
			pstAecFrm->stRefFrame.eBitwidth = _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth;
			pstAecFrm->stRefFrame.eSoundmode = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode;
			pstAecFrm->stRefFrame.u64TimeStamp = stAiBufInfo.u64Pts;
			pstAecFrm->stRefFrame.u32Seq = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq;
			for (u32ChnIndex = 0; u32ChnIndex < 2; u32ChnIndex++)
				pstAecFrm->stRefFrame.apVirAddr[u32ChnIndex] = NULL;
			if (AiDevId != 2) {
				pstAecFrm->stRefFrame.u32Len = u32CopySize * u32SrcChnCnt;
				pstAecFrm->bValid = 1;
				for (u32ChnIndex = 0; u32ChnIndex < u32SrcChnCnt; u32ChnIndex++)
					pstAecFrm->stRefFrame.apVirAddr[u32ChnIndex] = stAiBufInfo.stRawData.pVirAddr +
						stAiBufInfo.stRawData.u32BufSize / (u32ChnCnt + u32SrcChnCnt) *
						(u32ChnCnt + u32ChnIndex);
			} else {
				pstAecFrm->stRefFrame.u32Len = 0;
				pstAecFrm->bValid = 0;
			}
		}
		_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq++;

		
		u32PtNumPerFrm = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;
		u64MaxDeltaPts = (MI_U64)u32PtNumPerFrm * 2000000 / _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
		if (stAiBufInfo.u64Pts - *pu64PreviousPts >= u64MaxDeltaPts && *pu64PreviousPts != 0) {
			s64DeltaPts = stAiBufInfo.u64Pts - *pu64PreviousPts;
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3826);
				printf("Ai Current pts: %lluus, Previous pts: %lluus , Delta-pts: %lldus !!!\n",
				       stAiBufInfo.u64Pts, *pu64PreviousPts, s64DeltaPts);
				printf("\x1b[0m");
			}
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3827);
				printf("Time interval of Getting Frame is %lluus.\n",
				       u64GetFrameTime - u64LastGetFrameTime);
				printf("\x1b[0m");
			}
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
				printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3830);
				printf("Last getting frame: Time of getting buffer %lluus, Algorithmic use %lluus.\n",
				       _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u64GetBufUseTime,
				       _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u64AlgorithmUseTime);
				printf("\x1b[0m");
			}
		}
		_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u64GetBufUseTime = u64GetBufTime - u64GetFrameTime;
		*pu64PreviousPts = stAiBufInfo.u64Pts;

		if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
			u32ChnStart = AiChn;
			u32ChnEnd = AiChn + 1;
			pu8ChnData = stAiBufInfo.stRawData.pVirAddr;
		} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
			u32ChnStart = 0;
			u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
		}

		for (u32ChnIndex = u32ChnStart; u32ChnIndex < u32ChnEnd; u32ChnIndex++) {
			if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
				pu8ChnData = pstFrm->apVirAddr[u32ChnIndex];

			pstSrcQueue = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stSrcQueue;
			pstAecQueue = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stAecQueue;
			if (AiDevId != 2)
				pstAecRefQueue = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stAecRefQueue;
			pstApcQuque = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stApcQuque;
			pstAencQueue = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stAencQueue;
			pstChnQueue = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stChnQueue;
			pstAedQueue = &_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIndex].stAedQueue;

			if (bAedEnable) {
				s32Ret = _MI_AI_QueueInsert(pstAedQueue, pu8ChnData, u32CopySize);
				if (s32Ret != 0) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3875);
						printf("_MI_AI_QueueInsert failed\n");
						printf("\x1b[0m");
					}
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3877);
						printf("Aed Queue has not enough size!!!current size[%d] max size[%d].\n",
						       pstAedQueue->s32Size, pstAedQueue->s32Max);
						printf("\x1b[0m");
					}
				}
			}

			
			if (bAecEnable) {
				s32Ret = _MI_AI_QueueInsert(pstAecQueue, pu8ChnData, u32CopySize);
				if (s32Ret != 0) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3886);
						printf("_MI_AI_QueueInsert failed\n");
						printf("\x1b[0m");
					}
					MI_SYS_ChnOutputPortPutBuf(hAiHandle);
					goto exit;
				}

				if (AiDevId != 2) {
					if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
					    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
						s32Ret = _MI_AI_QueueInsert(pstAecRefQueue, pu8ChnData + u32CopySize, u32CopySize);
					} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
						s32Ret = _MI_AI_QueueInsert(pstAecRefQueue,
							stAiBufInfo.stRawData.pVirAddr +
							(_gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt + u32ChnIndex % u32SrcChnCnt) * u32CopySize,
							u32CopySize);
					}
					if (s32Ret != 0) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
							printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3912);
							printf("_MI_AI_QueueInsert failed\n");
							printf("\x1b[0m");
						}
						MI_SYS_ChnOutputPortPutBuf(hAiHandle);
						goto exit;
					}
				}
			} else if (bVqeEnable) {
				s32Ret = _MI_AI_QueueInsert(pstApcQuque, pu8ChnData, u32CopySize);
				if (s32Ret != 0) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3923);
						printf("_MI_AI_QueueInsert failed\n");
						printf("\x1b[0m");
					}
					MI_SYS_ChnOutputPortPutBuf(hAiHandle);
					goto exit;
				}
			} else if (bResampleEnbale) {
				s32Ret = _MI_AI_QueueInsert(pstSrcQueue, pu8ChnData, u32CopySize);
				if (s32Ret != 0) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3933);
						printf("_MI_AI_QueueInsert failed\n");
						printf("\x1b[0m");
					}
					MI_SYS_ChnOutputPortPutBuf(hAiHandle);
					goto exit;
				}
			} else if (bAencEnable) {
				s32Ret = _MI_AI_QueueInsert(pstAencQueue, pu8ChnData, u32CopySize);
				if (s32Ret != 0) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3943);
						printf("_MI_AI_QueueInsert failed\n");
						printf("\x1b[0m");
					}
					MI_SYS_ChnOutputPortPutBuf(hAiHandle);
					goto exit;
				}
			}

			if (_gastPcmData[u32ChnIndex] != NULL)
				fwrite(pu8ChnData, u32CopySize, 1, _gastPcmData[u32ChnIndex]);

			if (bAedEnable) {
				s32Ret = _MI_AI_DoAed(AiDevId, AiChn, pstAedQueue);
				if (s32Ret != 0) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3961);
						printf("_MI_AI_DoAed failed\n");
						printf("\x1b[0m");
					}
					

					s32Ret = 0;
				}
			}

			if (bAecEnable && bVqeEnable) {
				s32Ret = _MI_AI_New_DoAEC(AiDevId, AiChn, stAiBufInfo, pstAecQueue, pstApcQuque);
				if (s32Ret != 0) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3971);
						printf("_MI_AI_DoAEC failed\n");
						printf("\x1b[0m");
					}
					MI_SYS_ChnOutputPortPutBuf(hAiHandle);
					goto exit;
				}
			} else if (bAecEnable && bResampleEnbale) {
				s32Ret = _MI_AI_New_DoAEC(AiDevId, AiChn, stAiBufInfo, pstAecQueue, pstSrcQueue);
				if (s32Ret != 0) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3981);
						printf("_MI_AI_DoAEC failed\n");
						printf("\x1b[0m");
					}
					MI_SYS_ChnOutputPortPutBuf(hAiHandle);
					goto exit;
				}
			} else if (bAecEnable && bAencEnable) {
				s32Ret = _MI_AI_New_DoAEC(AiDevId, AiChn, stAiBufInfo, pstAecQueue, pstAencQueue);
				if (s32Ret != 0) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 3991);
						printf("_MI_AI_DoAEC failed\n");
						printf("\x1b[0m");
					}
					MI_SYS_ChnOutputPortPutBuf(hAiHandle);
					goto exit;
				}
			} else if (bAecEnable) {
				s32Ret = _MI_AI_New_DoAEC(AiDevId, AiChn, stAiBufInfo, pstAecQueue, pstChnQueue);
				if (s32Ret != 0) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 4001);
						printf("_MI_AI_DoAEC failed\n");
						printf("\x1b[0m");
					}
					MI_SYS_ChnOutputPortPutBuf(hAiHandle);
					goto exit;
				}
			}

			if (bVqeEnable && bResampleEnbale) {
				s32Ret = _MI_AI_DoVqe(AiDevId, AiChn, pstApcQuque, pstSrcQueue);
				if (s32Ret != 0) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 4013);
						printf("_MI_AI_DoVqe failed\n");
						printf("\x1b[0m");
					}
					MI_SYS_ChnOutputPortPutBuf(hAiHandle);
					goto exit;
				}
			} else if (bVqeEnable && bAencEnable) {
				s32Ret = _MI_AI_DoVqe(AiDevId, AiChn, pstApcQuque, pstAencQueue);
				if (s32Ret != 0) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 4023);
						printf("_MI_AI_DoVqe failed\n");
						printf("\x1b[0m");
					}
					MI_SYS_ChnOutputPortPutBuf(hAiHandle);
					goto exit;
				}
			} else if (bVqeEnable) {
				s32Ret = _MI_AI_DoVqe(AiDevId, AiChn, pstApcQuque, pstChnQueue);
				if (s32Ret != 0) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 4033);
						printf("_MI_AI_DoVqe failed\n");
						printf("\x1b[0m");
					}
					MI_SYS_ChnOutputPortPutBuf(hAiHandle);
					goto exit;
				}
			}

			if (bResampleEnbale && bAencEnable) {
				s32Ret = _MI_AI_DoSrc(AiDevId, AiChn, pstSrcQueue, pstAencQueue);
				if (s32Ret != 0) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 4045);
						printf("_MI_AI_DoSrc failed\n");
						printf("\x1b[0m");
					}
					MI_SYS_ChnOutputPortPutBuf(hAiHandle);
					goto exit;
				}
			} else if (bResampleEnbale) {
				s32Ret = _MI_AI_DoSrc(AiDevId, AiChn, pstSrcQueue, pstChnQueue);
				if (s32Ret != 0) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 4055);
						printf("_MI_AI_DoSrc failed\n");
						printf("\x1b[0m");
					}
					MI_SYS_ChnOutputPortPutBuf(hAiHandle);
					goto exit;
				}
			}

			if (bAencEnable) {
				s32Ret = _MI_AI_DoAenc(AiDevId, AiChn, pstAencQueue, pstChnQueue, pstAiAencInfo);
				if (s32Ret != 0) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 4067);
						printf("_MI_AI_DoAenc failed\n");
						printf("\x1b[0m");
					}
					MI_SYS_ChnOutputPortPutBuf(hAiHandle);
					goto exit;
				}
			}

			clock_gettime(CLOCK_MONOTONIC, &stTime);
			u64FinishTime = (MI_U64)stTime.tv_sec * 1000000 + stTime.tv_nsec / 1000;
			_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u64AlgorithmUseTime = u64FinishTime - u64GetBufTime;

			if (bResampleEnbale || bAecEnable || bVqeEnable || bAencEnable) {
				if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
				    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
					s32Ret = _MI_AI_SendToChnOutputPort(AiDevId, u32ChnIndex, pstChnQueue, pstFrm, pstAecFrm);
				} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
					s32Ret = _MI_AI_SendToChnOutputPortForQueueMode(AiDevId, u32ChnIndex, pstChnQueue, pstFrm, pstAecFrm);
				}
				if (s32Ret != 0) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
						printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 4096);
						printf("_MI_AI_SendToChnOutputPort failed\n");
						printf("\x1b[0m");
					}
					MI_SYS_ChnOutputPortPutBuf(hAiHandle);
					goto exit;
				}
			} else if (_gastChnData[u32ChnIndex] != NULL) {
				fwrite(pu8ChnData, u32CopySize, 1, _gastChnData[u32ChnIndex]);
			}
		}

		
		if (!bResampleEnbale && !bAecEnable && !bVqeEnable && !bAencEnable && AiDevId != 2)
			pstFrm->u32Len -= u32CopySize * u32SrcChnCnt;

		

		_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = hAiHandle;
	}

exit:
	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 4123, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 4123, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 4123, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 4123, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_ReleaseFrame(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_Frame_t *pstFrm, MI_AUDIO_AecFrame_t *pstAecFrm)
{
	

	typedef struct {
		MI_U8 au8RefFrame[0x28];
		MI_BOOL bValid;
	} AecFrame_t;

	MI_S32 s32Ret = 0;

	if (!(AiDevId >= 0))
		__assert("AiDevId >= 0", "ai_api.c", 4132, __func__);
	if (!(AiDevId < 4))
		__assert("AiDevId < 4", "ai_api.c", 4132, __func__);
	if (!(AiChn >= 0))
		__assert("AiChn >= 0", "ai_api.c", 4132, __func__);
	if (!(AiChn < 2))
		__assert("AiChn < 2", "ai_api.c", 4132, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1) {
		s32Ret = 0xa0042017;
	} else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1) {
		s32Ret = 0xa0042017;
	} else {
		MI_SYS_ChnOutputPortPutBuf(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle);
		

		_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = 0;
		pstFrm->apVirAddr[0] = NULL;
		pstFrm->apVirAddr[1] = NULL;
		pstFrm->u32Len = 0;
		if (pstAecFrm != NULL && ((AecFrame_t *)pstAecFrm)->bValid == 1) {
			pstAecFrm->stRefFrame.apVirAddr[0] = NULL;
			pstAecFrm->stRefFrame.apVirAddr[1] = NULL;
			pstAecFrm->stRefFrame.u32Len = 0;
		}
	}

	if (!(AiDevId >= 0))
		__assert("AiDevId >= 0", "ai_api.c", 4167, __func__);
	if (!(AiDevId < 4))
		__assert("AiDevId < 4", "ai_api.c", 4167, __func__);
	if (!(AiChn >= 0))
		__assert("AiChn >= 0", "ai_api.c", 4167, __func__);
	if (!(AiChn < 2))
		__assert("AiChn < 2", "ai_api.c", 4167, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_SetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam)
{
	MI_S32 s32Ret = 0;
	MI_AI_SetChnParam_t stSetChnParam;
	MI_BOOL bEnableGainSetting = 0;

	if (pstChnParam == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4183);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042006;
		goto exit;
	}

	if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4190);
			printf("Device is not enable!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042017;
		goto exit;
	}

	bEnableGainSetting = pstChnParam->stChnGain.bEnableGainSet;
	if (bEnableGainSetting == 1) {
		if (pstChnParam->stChnGain.s16RearGain < -60 || pstChnParam->stChnGain.s16RearGain > 30) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4200);
				printf("Rear Gain only support -60 ~ 30 dB!!!\n");
				printf("\x1b[0m");
			}
			s32Ret = 0xa0042003;
			goto exit;
		}

		if (AiDevId == 0) {
			if (pstChnParam->stChnGain.s16FrontGain < 0 || pstChnParam->stChnGain.s16FrontGain > 21) {
				if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
					printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4210);
					printf("Amic Front Gain only support 0~21!!!\n");
					printf("\x1b[0m");
				}
				s32Ret = 0xa0042003;
				goto exit;
			}
		} else if (AiDevId == 1) {
			if (pstChnParam->stChnGain.s16FrontGain < -60 || pstChnParam->stChnGain.s16FrontGain > 30) {
				if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
					printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4220);
					printf("Dmic Front Gain only support -60~30dB!!!\n");
					printf("\x1b[0m");
				}
				s32Ret = 0xa0042003;
				goto exit;
			}
		} else if (AiDevId == 3) {
			if (pstChnParam->stChnGain.s16FrontGain < 0 || pstChnParam->stChnGain.s16FrontGain > 7) {
				if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
					printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4230);
					printf("Linein Front Gain only support 0~7!!!\n");
					printf("\x1b[0m");
				}
				s32Ret = 0xa0042003;
				goto exit;
			}
		} else if (AiDevId == 2) {
			if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
				printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4237);
				printf("Device I2S Rx does not support gain setting!!!\n");
				printf("\x1b[0m");
			}
			s32Ret = 0xa0042003;
			goto exit;
		}
	}

	if (bEnableGainSetting == 0) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4245);
			printf("No parameters need to be set!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042003;
		goto exit;
	}

	memset(&stSetChnParam, 0, sizeof(stSetChnParam));
	stSetChnParam.AiDevId = AiDevId;
	stSetChnParam.AiChn = AiChn;
	memcpy(&stSetChnParam.stChnParam, pstChnParam, sizeof(MI_AI_ChnParam_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40146906, sizeof(stSetChnParam),
			  &stSetChnParam, "ai");

exit:
	return s32Ret;
}

MI_S32 MI_AI_GetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam)
{
	MI_S32 s32Ret = 0;
	MI_AI_GetChnParam_t stGetChnParam;

	if (pstChnParam == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai")) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4273);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042006;
	} else if ((*(MI_BOOL (*)[4][0x970])_gastAiDevInfoUsr)[AiDevId][0] != 1) {
		
		if (_MI_PRINT_GetDebugLevel("ai")) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4280);
			printf("Device is not enable!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042017;
	} else {
		memset(&stGetChnParam, 0, sizeof(stGetChnParam));
		stGetChnParam.AiDevId = AiDevId;
		stGetChnParam.AiChn = AiChn;
		s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0146907,
				  sizeof(stGetChnParam), &stGetChnParam, "ai");
		if (s32Ret == 0) {
			memcpy(pstChnParam, &stGetChnParam.stChnParam, sizeof(stGetChnParam.stChnParam));
		}
	}

	return s32Ret;
}

MI_S32 MI_AI_EnableReSmp(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_SampleRate_e eOutSampleRate)
{
	MI_S32 s32Ret = 0;
	MI_AI_EnableReSmp_t stEnableResmp;
	MI_U16 u16ChanlNum;
	MI_U32 u32NumPerFrm;
	MI_U32 u32BitWidthByte;
	MI_U32 u32ChnIdx;
	MI_U32 u32ChnStart = 0;
	MI_U32 u32ChnEnd = 0;
	MI_BOOL bInitSuccess = 1;

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 4312, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 4312, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 4312, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 4312, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 &&
	    eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && eOutSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4318);
			printf("Sample Rate is illegal = %u.\n", eOutSampleRate);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042003;
		goto exit;
	}

	if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate == eOutSampleRate) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4325);
			printf("Don't need to resample!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042003;
		goto exit;
	}

	if (_gastAiDevInfoUsr[AiDevId].bDevEnable != 1) {
		s32Ret = 0xa0042017;
		goto exit;
	}

	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1) {
		s32Ret = 0xa0042017;
		goto exit;
	}

	memset(&stEnableResmp, 0, sizeof(stEnableResmp));
	stEnableResmp.AiDevId = AiDevId;
	stEnableResmp.AiChn = AiChn;
	stEnableResmp.eOutSampleRate = eOutSampleRate;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x400c6908, sizeof(stEnableResmp),
			  &stEnableResmp, "ai");

	switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode) {
	case E_MI_AUDIO_SOUND_MODE_MONO:
	case E_MI_AUDIO_SOUND_MODE_QUEUE:
		u16ChanlNum = 1;
		break;
	case E_MI_AUDIO_SOUND_MODE_STEREO:
		u16ChanlNum = 2;
		break;
	default:
		u16ChanlNum = 0;
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4349);
			printf("eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
			printf("\x1b[0m");
		}
		break;
	}

	switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth) {
	case E_MI_AUDIO_BIT_WIDTH_16:
		u32BitWidthByte = 2;
		break;
	case E_MI_AUDIO_BIT_WIDTH_24:
		u32BitWidthByte = 4;
		break;
	default:
		u32BitWidthByte = 0;
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4350);
			printf("BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
			printf("\x1b[0m");
		}
		break;
	}

	u32NumPerFrm = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;

	if (s32Ret == 0) {
		if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
			u32ChnStart = AiChn;
			u32ChnEnd = AiChn + 1;
		} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
			u32ChnStart = 0;
			u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
		}

		for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++) {
			s32Ret = _MI_AI_ReSmpInit(AiDevId, u32ChnIdx, eOutSampleRate);
			if (s32Ret != 0) {
				bInitSuccess = 0;
				break;
			}

			s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stSrcQueue,
						  u32NumPerFrm * u32BitWidthByte * u16ChanlNum * 8);
			if (s32Ret != 0) {
				bInitSuccess = 0;
				break;
			}
		}

		if (!bInitSuccess) {
			
			MI_AI_DisableReSmp_t stDisableResmp;

			memset(&stDisableResmp, 0, sizeof(stDisableResmp));
			stDisableResmp.AiDevId = AiDevId;
			stDisableResmp.AiChn = AiChn;
			MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086909, sizeof(stDisableResmp),
				 &stDisableResmp, "ai");
			for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++) {
				if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hSrcHandle != NULL) {
					if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Release == NULL) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
							printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4395);
							printf("IaaSrc_Release function pointer is NULL!!!\n");
							printf("\x1b[0m");
						}
						s32Ret = 0xa0042006;
						goto exit;
					}
					_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Release(
						_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hSrcHandle);
					_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hSrcHandle = NULL;
				}
				if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pSrcWorkingBuf != NULL) {
					free(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pSrcWorkingBuf);
					_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pSrcWorkingBuf = NULL;
				}
				_MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stSrcQueue);
			}
		} else {
			_MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_RES);
			_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnable = 1;
			_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].eOutResampleRate = eOutSampleRate;
		}
	}

exit:
	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 4423, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 4423, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 4423, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 4423, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_DisableReSmp(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
	MI_S32 s32Ret = 0;
	MI_AI_DisableReSmp_t stDisableResmp;
	MI_U32 u32ChnIdx;
	MI_U32 u32ChnStart = 0;
	MI_U32 u32ChnEnd = 0;

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 4434, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 4434, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 4434, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 4434, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	memset(&stDisableResmp, 0, sizeof(stDisableResmp));
	stDisableResmp.AiDevId = AiDevId;
	stDisableResmp.AiChn = AiChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086909, sizeof(stDisableResmp),
			  &stDisableResmp, "ai");
	if (s32Ret == 0) {
		if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
			u32ChnStart = AiChn;
			u32ChnEnd = AiChn + 1;
		} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
			u32ChnStart = 0;
			u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
		}

		for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++) {
			if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hSrcHandle != NULL) {
				if (_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Release == NULL) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
						printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4463);
						printf("IaaSrc_Release function pointer is NULL!!!\n");
						printf("\x1b[0m");
					}
					s32Ret = 0xa0042006;
					goto EXIT;
				}
				_gastAiDevInfoUsr[AiDevId].stSrcLibInfo.IaaSrc_Release(
					_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hSrcHandle);
				_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hSrcHandle = NULL;
			}
			if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pSrcWorkingBuf != NULL) {
				free(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pSrcWorkingBuf);
				_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pSrcWorkingBuf = NULL;
			}
			_MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stSrcQueue);
		}
		_MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_RES);
		_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnable = 0;
	}

EXIT:
	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 4488, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 4488, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 4488, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 4488, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_SetVqeAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AI_VqeConfig_t *pstVqeConfig)
{
	MI_S32 s32Ret = 0;
	MI_AI_SetVqeAttr_t stSetVqeAttr;
	MI_U32 u32ChnIdx;
	MI_U32 u32ChnStart = 0;
	MI_U32 u32ChnEnd = 0;

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 4499, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 4499, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 4499, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 4499, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (pstVqeConfig == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4504);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042006;
		goto EXIT;
	}
	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable) {
		s32Ret = 0xa0042009;
		goto EXIT;
	}
	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1) {
		s32Ret = 0xa0042017;
		goto EXIT;
	}

	memset(&stSetVqeAttr, 0, sizeof(stSetVqeAttr));
	stSetVqeAttr.AiDevId = AiDevId;
	stSetVqeAttr.AiChn = AiChn;
	stSetVqeAttr.AoChn = AoChn;
	stSetVqeAttr.AoDevId = AoDevId;
	memcpy(&stSetVqeAttr.stVqeConfig, pstVqeConfig, sizeof(MI_AI_VqeConfig_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x41b8690a, sizeof(stSetVqeAttr),
			  &stSetVqeAttr, "ai");
	if (s32Ret == 0) {
		_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeAttrSet = 1;
		if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
			u32ChnStart = AiChn;
			u32ChnEnd = AiChn + 1;
		} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
			u32ChnStart = 0;
			u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
		}

		for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
			memcpy(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAiVqeConfig,
			       pstVqeConfig, sizeof(MI_AI_VqeConfig_t));

		_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].AoDevId = AoDevId;
		_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].AoChn = AoChn;
	}

EXIT:
	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 4560, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 4560, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 4560, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 4560, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_GetVqeAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_VqeConfig_t *pstVqeConfig)
{
	MI_S32 s32Ret = 0;

	if (!(AiDevId >= 0))
		__assert("AiDevId >= 0", "ai_api.c", 4569, __func__);
	if (!(AiDevId < 4))
		__assert("AiDevId < 4", "ai_api.c", 4569, __func__);
	if (!(AiChn >= 0))
		__assert("AiChn >= 0", "ai_api.c", 4569, __func__);
	if (!(AiChn < 2))
		__assert("AiChn < 2", "ai_api.c", 4569, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (pstVqeConfig == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4574);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042006;
	} else {
		memcpy(pstVqeConfig, &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig,
		       sizeof(MI_AI_VqeConfig_t));
	}

	if (!(AiDevId >= 0))
		__assert("AiDevId >= 0", "ai_api.c", 4590, __func__);
	if (!(AiDevId < 4))
		__assert("AiDevId < 4", "ai_api.c", 4590, __func__);
	if (!(AiChn >= 0))
		__assert("AiChn >= 0", "ai_api.c", 4590, __func__);
	if (!(AiChn < 2))
		__assert("AiChn < 2", "ai_api.c", 4590, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

HIDDEN MI_S32 _MI_AI_VqeInit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);
HIDDEN MI_S32 _MI_AI_AECInit(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);

MI_S32 MI_AI_EnableVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
	MI_S32 s32Ret = 0;
	MI_AI_EnableVqe_t stEnableVqe;
	MI_U16 u16ChanlNum;
	MI_U32 u32NumPerFrm;
	MI_U32 u32BitWidthByte;
	MI_U32 u32ChnIdx;
	MI_U32 u32ChnStart = 0;
	MI_U32 u32ChnEnd = 0;
	MI_BOOL bInitSuccess = 1;

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 4605, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 4605, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 4605, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 4605, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeAttrSet != 1) {
		s32Ret = 0xa0042009;
		goto EXIT;
	}
	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1) {
		s32Ret = 0xa0042017;
		goto EXIT;
	}
	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable == 1) {
		s32Ret = 0;
		goto EXIT;
	}

	memset(&stEnableVqe, 0, sizeof(stEnableVqe));
	stEnableVqe.AiDevId = AiDevId;
	stEnableVqe.AiChn = AiChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008690b, sizeof(stEnableVqe),
			  &stEnableVqe, "ai");

	switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode) {
	case E_MI_AUDIO_SOUND_MODE_MONO:
	case E_MI_AUDIO_SOUND_MODE_QUEUE:
		u16ChanlNum = 1;
		break;
	case E_MI_AUDIO_SOUND_MODE_STEREO:
		u16ChanlNum = 2;
		break;
	default:
		u16ChanlNum = 0;
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4631);
			printf("eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
			printf("\x1b[0m");
		}
		break;
	}

	switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth) {
	case E_MI_AUDIO_BIT_WIDTH_16:
		u32BitWidthByte = 2;
		break;
	case E_MI_AUDIO_BIT_WIDTH_24:
		u32BitWidthByte = 4;
		break;
	default:
		u32BitWidthByte = 0;
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4632);
			printf("BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
			printf("\x1b[0m");
		}
		break;
	}

	u32NumPerFrm = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;

	if (s32Ret == 0) {
		if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
			u32ChnStart = AiChn;
			u32ChnEnd = AiChn + 1;
		} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
			u32ChnStart = 0;
			u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
		}

		for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++) {
			s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stApcQuque,
						  u32NumPerFrm * u32BitWidthByte * u16ChanlNum * 8);
			if (s32Ret != 0) {
				bInitSuccess = 0;
				break;
			}

			s32Ret = _MI_AI_VqeInit(AiDevId, u32ChnIdx);
			if (s32Ret != 0) {
				bInitSuccess = 0;
				break;
			}
		}

		if (!bInitSuccess) {
			
			MI_AI_DisableVqe_t stDisableVqe;

			memset(&stDisableVqe, 0, sizeof(stDisableVqe));
			stDisableVqe.AiDevId = AiDevId;
			stDisableVqe.AiChn = AiChn;
			MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008690c, sizeof(stDisableVqe),
				 &stDisableVqe, "ai");
			for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++) {
				_MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stApcQuque);
				if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hApcHandle != NULL) {
					if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Free == NULL) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
							printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4676);
							printf("IaaApc_Free function pointer is NULL!!!\n");
							printf("\x1b[0m");
						}
						s32Ret = 0xa0042006;
						goto EXIT;
					}
					_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Free(
						_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hApcHandle);
					_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hApcHandle = NULL;
				}
				if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pApcWorkingBuf != NULL) {
					free(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pApcWorkingBuf);
					_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pApcWorkingBuf = NULL;
				}
			}
			goto EXIT;
		}
		_MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_VQE);

		if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bAecOpen == 1) {
			for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++) {
				s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecQueue,
							  u32NumPerFrm * u32BitWidthByte * u16ChanlNum * 8);
				if (s32Ret != 0) {
					bInitSuccess = 0;
					break;
				}

				if (AiDevId != 2) {
					s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecRefQueue,
								  u32NumPerFrm * u32BitWidthByte * u16ChanlNum * 8);
					if (s32Ret != 0) {
						bInitSuccess = 0;
						break;
					}
				}

				s32Ret = _MI_AI_AECInit(AiDevId, u32ChnIdx);
				if (s32Ret != 0) {
					bInitSuccess = 0;
					break;
				}
			}

			if (!bInitSuccess) {
				

				MI_AI_DisableVqe_t stDisableVqe;

				memset(&stDisableVqe, 0, sizeof(stDisableVqe));
				stDisableVqe.AiDevId = AiDevId;
				stDisableVqe.AiChn = AiChn;
				MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008690c, sizeof(stDisableVqe),
					 &stDisableVqe, "ai");
				_MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_VQE);
				for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++) {
					_MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stApcQuque);
					if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hApcHandle != NULL &&
					    _gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Free != NULL) {
						_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Free(
							_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hApcHandle);
						_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hApcHandle = NULL;
					}
					if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pApcWorkingBuf != NULL) {
						free(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pApcWorkingBuf);
						_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pApcWorkingBuf = NULL;
					}
				}
				for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++) {
					_MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecQueue);
					if (AiDevId != 2)
						_MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecRefQueue);
					if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAecHandle != NULL) {
						if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Free == NULL) {
							if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
								printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4744);
								printf("IaaAec_Free function pointer is NULL!!!\n");
								printf("\x1b[0m");
							}
							s32Ret = 0xa0042006;
							goto EXIT;
						}
						_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Free(
							_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAecHandle);
						_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAecHandle = NULL;
					}
					if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pAecWorkingBuf != NULL) {
						free(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pAecWorkingBuf);
						_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pAecWorkingBuf = NULL;
					}
				}
				goto EXIT;
			}
			_MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_AEC);
		}

		_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable = 1;
	}

EXIT:
	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 4770, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 4770, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 4770, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 4770, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_DisableVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
	MI_S32 s32Ret = 0;
	MI_AI_DisableVqe_t stDisableVqe;
	MI_U32 u32ChnIdx;
	MI_U32 u32ChnStart = 0;
	MI_U32 u32ChnEnd = 0;

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 4782, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 4782, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 4782, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 4782, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (!_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable) {
		s32Ret = 0;
		goto EXIT;
	}

	memset(&stDisableVqe, 0, sizeof(stDisableVqe));
	stDisableVqe.AiDevId = AiDevId;
	stDisableVqe.AiChn = AiChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008690c, sizeof(stDisableVqe),
			  &stDisableVqe, "ai");
	if (s32Ret == 0) {
		if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
			u32ChnStart = AiChn;
			u32ChnEnd = AiChn + 1;
		} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
			u32ChnStart = 0;
			u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
		}

		for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++) {
			if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hApcHandle != NULL) {
				if (_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Free == NULL) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
						printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4816);
						printf("IaaApc_Free function pointer is NULL!!!\n");
						printf("\x1b[0m");
					}
					s32Ret = 0xa0042006;
					goto EXIT;
				}
				_gastAiDevInfoUsr[AiDevId].stVqeLibInfo.IaaApc_Free(
					_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hApcHandle);
				_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hApcHandle = NULL;
			}
			if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pApcWorkingBuf != NULL) {
				free(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pApcWorkingBuf);
				_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pApcWorkingBuf = NULL;
			}

			if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAecHandle != NULL) {
				if (_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Free == NULL) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
						printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4835);
						printf("IaaAec_Free function pointer is NULL!!!\n");
						printf("\x1b[0m");
					}
					s32Ret = 0xa0042006;
					goto EXIT;
				}
				_gastAiDevInfoUsr[AiDevId].stAecLibInfo.IaaAec_Free(
					_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAecHandle);
				_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAecHandle = NULL;
			}
			if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pAecWorkingBuf != NULL) {
				free(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pAecWorkingBuf);
				_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pAecWorkingBuf = NULL;
			}

			_MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stApcQuque);
			if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bAecOpen == 1) {
				_MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecQueue);
				if (AiDevId != 2)
					_MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAecRefQueue);
			}
		}

		_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable = 0;
		_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bAecOpen = 0;
		_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeAttrSet = 0;
		_MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_VQE);
		_MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_AEC);
	}

EXIT:
	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 4873, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 4873, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 4873, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 4873, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_SetAencAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AencConfig_t *pstAencConfig)
{
	MI_S32 s32Ret = 0;
	MI_AI_SetAencAttr_t stSetAencAttr;
	MI_U32 u32ChnIdx;
	MI_U32 u32ChnStart = 0;
	MI_U32 u32ChnEnd = 0;

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 4884, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 4884, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 4884, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 4884, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (pstAencConfig == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4889);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042006;
	} else if (pstAencConfig->eAencType != E_MI_AUDIO_AENC_TYPE_G711A &&
		   pstAencConfig->eAencType != E_MI_AUDIO_AENC_TYPE_G711U &&
		   pstAencConfig->eAencType != E_MI_AUDIO_AENC_TYPE_G726) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4899);
			printf("Invalid AencType[%d], Dev[%d]Chn[%d]!!!\n",
			       pstAencConfig->eAencType, AiDevId, AiChn);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042003;
	} else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencEnable) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 4907);
			printf("Dev%d Chn%d Aenc is already enable\n", AiDevId, AiChn);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042009;
	} else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 4915);
			printf("Dev%d Chn%d is not enable\n", AiDevId, AiChn);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042017;
	} else {
		memset(&stSetAencAttr, 0, sizeof(stSetAencAttr));
		stSetAencAttr.AiChn = AiChn;
		stSetAencAttr.AiDevId = AiDevId;
		memcpy(&stSetAencAttr.stAencConfig, pstAencConfig, sizeof(MI_AI_AencConfig_t));
		s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4018690e, sizeof(stSetAencAttr),
				  &stSetAencAttr, "ai");
		if (s32Ret == 0) {
			if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode ==
				    E_MI_AUDIO_SOUND_MODE_MONO ||
			    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode ==
				    E_MI_AUDIO_SOUND_MODE_STEREO) {
				u32ChnStart = AiChn;
				u32ChnEnd = AiChn + 1;
			} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode ==
				   E_MI_AUDIO_SOUND_MODE_QUEUE) {
				u32ChnStart = 0;
				u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
			}

			for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++) {
				memcpy(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAiAencConfig,
				       pstAencConfig, sizeof(MI_AI_AencConfig_t));
			}
			_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencAttrSet = 1;
		}
	}

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 4949, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 4949, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 4949, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 4949, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_GetAencAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AencConfig_t *pstAencConfig)
{
	MI_S32 s32Ret = 0;

	if (!(AiDevId >= 0))
		__assert("AiDevId >= 0", "ai_api.c", 4958, __func__);
	if (!(AiDevId < 4))
		__assert("AiDevId < 4", "ai_api.c", 4958, __func__);
	if (!(AiChn >= 0))
		__assert("AiChn >= 0", "ai_api.c", 4958, __func__);
	if (!(AiChn < 2))
		__assert("AiChn < 2", "ai_api.c", 4958, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (pstAencConfig == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 4963);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042006;
	} else if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencAttrSet != 1) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 4970);
			printf("Dev%d Chn%d Aenc Attr is not set\n", AiDevId, AiChn);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042009;
	} else {
		memcpy(pstAencConfig, &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiAencConfig,
		       sizeof(MI_AI_AencConfig_t));
	}

	if (!(AiDevId >= 0))
		__assert("AiDevId >= 0", "ai_api.c", 4978, __func__);
	if (!(AiDevId < 4))
		__assert("AiDevId < 4", "ai_api.c", 4978, __func__);
	if (!(AiChn >= 0))
		__assert("AiChn >= 0", "ai_api.c", 4978, __func__);
	if (!(AiChn < 2))
		__assert("AiChn < 2", "ai_api.c", 4978, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_EnableAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
	MI_S32 s32Ret = 0;
	MI_AI_EnableAenc_t stEnableAenc;
	MI_U16 u16ChanlNum;
	MI_U32 u32NumPerFrm;
	MI_U32 u32BitWidthByte;
	MI_U32 u32ChnIdx;
	MI_U32 u32ChnStart = 0;
	MI_U32 u32ChnEnd = 0;
	MI_BOOL bInitSuccess = 1;

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 4993, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 4993, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 4993, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 4993, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencAttrSet != 1) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 4998);
			printf("Dev%d Chn%d Aenc Attr is not set\n", AiDevId, AiChn);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042009;
		goto exit;
	}

	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 5005);
			printf("Dev%d Chn%d is not enable\n", AiDevId, AiChn);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042017;
		goto exit;
	}

	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencEnable == 1) {
		s32Ret = 0;
		goto exit;
	}

	switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode) {
	case E_MI_AUDIO_SOUND_MODE_MONO:
	case E_MI_AUDIO_SOUND_MODE_QUEUE:
		u16ChanlNum = 1;
		break;
	case E_MI_AUDIO_SOUND_MODE_STEREO:
		u16ChanlNum = 2;
		break;
	default:
		u16ChanlNum = 0;
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 5016);
			printf("eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
			printf("\x1b[0m");
		}
		break;
	}

	switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth) {
	case E_MI_AUDIO_BIT_WIDTH_16:
		u32BitWidthByte = 2;
		break;
	case E_MI_AUDIO_BIT_WIDTH_24:
		u32BitWidthByte = 4;
		break;
	default:
		u32BitWidthByte = 0;
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 5017);
			printf("BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
			printf("\x1b[0m");
		}
		break;
	}

	u32NumPerFrm = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;

	memset(&stEnableAenc, 0, sizeof(stEnableAenc));
	stEnableAenc.AiChn = AiChn;
	stEnableAenc.AiDevId = AiDevId;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008690f, sizeof(stEnableAenc),
			  &stEnableAenc, "ai");
	if (s32Ret == 0) {
		if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
			u32ChnStart = AiChn;
			u32ChnEnd = AiChn + 1;
		} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
			u32ChnStart = 0;
			u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
		}

		for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++) {
			s32Ret = _MI_AI_AencInit(AiDevId, u32ChnIdx);
			if (s32Ret != 0) {
				bInitSuccess = 0;
				break;
			}

			s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAencQueue,
						  u32NumPerFrm * u32BitWidthByte * u16ChanlNum * 8);
			if (s32Ret != 0) {
				bInitSuccess = 0;
				break;
			}
		}

		if (!bInitSuccess) {
			
			MI_AI_DisableAenc_t stDisableAenc;

			memset(&stDisableAenc, 0, sizeof(stDisableAenc));
			stDisableAenc.AiDevId = AiDevId;
			stDisableAenc.AiChn = AiChn;
			MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086910, sizeof(stDisableAenc),
				 &stDisableAenc, "ai");
			for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++) {
				if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hG726Handle != NULL) {
					free(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hG726Handle);
					_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hG726Handle = NULL;
				}
				_MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAencQueue);
			}
		} else {
			_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencEnable = 1;
			_MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_ENC);
		}
	}

exit:
	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 5077, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 5077, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 5077, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 5077, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_DisableAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
	MI_S32 s32Ret = 0;
	MI_AI_DisableAenc_t stDisableAenc;
	MI_U32 u32ChnIdx;
	MI_U32 u32ChnStart = 0;
	MI_U32 u32ChnEnd = 0;

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 5088, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 5088, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 5088, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 5088, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (!_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencEnable) {
		s32Ret = 0;
		goto exit;
	}

	memset(&stDisableAenc, 0, sizeof(stDisableAenc));
	stDisableAenc.AiChn = AiChn;
	stDisableAenc.AiDevId = AiDevId;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086910, sizeof(stDisableAenc),
			  &stDisableAenc, "ai");
	if (s32Ret == 0) {
		if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
			u32ChnStart = AiChn;
			u32ChnEnd = AiChn + 1;
		} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
			u32ChnStart = 0;
			u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
		}

		for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++) {
			_MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAencQueue);
			if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hG726Handle != NULL) {
				free(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hG726Handle);
				_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hG726Handle = NULL;
			}
		}

		_MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_ENC);
		_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencEnable = 0;
	}

exit:
	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 5132, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 5132, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 5132, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 5132, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_ClrPubAttr(MI_AUDIO_DEV AiDevId)
{
	MI_S32 s32Ret = 0;

	if (!(AiDevId >= 0))
		__assert("AiDevId >= 0", "ai_api.c", 5141, __func__);
	if (!(AiDevId < 4))
		__assert("AiDevId < 4", "ai_api.c", 5141, __func__);
	pthread_mutex_lock((pthread_mutex_t *)&_gastAiDevInfoUsr[AiDevId].stDevMutex);

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4004690d, sizeof(AiDevId), &AiDevId, "ai");

	if (!(AiDevId >= 0))
		__assert("AiDevId >= 0", "ai_api.c", 5145, __func__);
	if (!(AiDevId < 4))
		__assert("AiDevId < 4", "ai_api.c", 5145, __func__);
	pthread_mutex_unlock((pthread_mutex_t *)&_gastAiDevInfoUsr[AiDevId].stDevMutex);

	return s32Ret;
}

MI_S32 MI_AI_SaveFile(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_SaveFileInfo_t *pstSaveFileInfo)
{
	MI_S32 s32Ret = 0;
	MI_U32 u32ChnIdx = 0;
	MI_U32 u32ChnCnt = 0;
	MI_S8 szAecAiInFilePath[256];
	MI_S8 szAecAoInFilePath[256];
	MI_S8 szVqeInFilePath[256];
	MI_S8 szVqeOutFilePath[256];

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 5160, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 5160, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 5160, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 5160, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (pstSaveFileInfo == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 5165);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042006;
		goto EXIT;
	}
	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable != 1) {
		s32Ret = 0xa0042009;
		goto EXIT;
	}
	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg == (MI_BOOL)(pstSaveFileInfo->bCfg != 0)) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 5179);
			printf("save file info function already %s.\n",
			       _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg ? "enable" : "disable");
			printf("\x1b[0m");
		}
		s32Ret = 0;
		goto EXIT;
	}

	memcpy(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo, pstSaveFileInfo,
	       sizeof(MI_AUDIO_SaveFileInfo_t));
	_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg = (pstSaveFileInfo->bCfg != 0);

	if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
	    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
		u32ChnIdx = AiChn;
		u32ChnCnt = u32ChnIdx + 1;
	} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
		u32ChnIdx = 0;
		u32ChnCnt = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
	}

	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg == 1) {
		for (; u32ChnIdx < u32ChnCnt; u32ChnIdx++) {
			

			MI_U8 *subStr = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.szFilePath;

			

			snprintf((char *)szAecAiInFilePath, sizeof(szAecAiInFilePath),
				 "%s/aecAiIn%d.pcm", subStr, u32ChnIdx);
			snprintf((char *)szAecAoInFilePath, sizeof(szAecAoInFilePath),
				 "%s/aecAoIn%d.pcm", subStr, u32ChnIdx);
			snprintf((char *)szVqeInFilePath, sizeof(szVqeInFilePath),
				 "%s/vqeIn%d.pcm", subStr, u32ChnIdx);
			snprintf((char *)szVqeOutFilePath, sizeof(szVqeOutFilePath),
				 "%s/vqeOut%d.pcm", subStr, u32ChnIdx);

			_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAiInWr =
				open((char *)szAecAiInFilePath, O_WRONLY | O_CREAT | O_TRUNC, 0644);
			_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAoInWr =
				open((char *)szAecAoInFilePath, O_WRONLY | O_CREAT | O_TRUNC, 0644);
			_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeInWr =
				open((char *)szVqeInFilePath, O_WRONLY | O_CREAT | O_TRUNC, 0644);
			_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeOutWr =
				open((char *)szVqeOutFilePath, O_WRONLY | O_CREAT | O_TRUNC, 0644);

			if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAiInWr < 0 ||
			    _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAoInWr < 0 ||
			    _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeInWr < 0 ||
			    _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeOutWr < 0) {
				if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
					printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 5217);
					printf("Open files failed, reason:%s.\n", strerror(errno));
					printf("\x1b[0m");
				}
				

				u32ChnCnt = u32ChnIdx + 1;
				if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE)
					u32ChnIdx = 0;
				for (; u32ChnIdx < u32ChnCnt; u32ChnIdx++) {
					if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAiInWr >= 0) {
						close(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAiInWr);
						_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAiInWr = -1;
					}
					if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAoInWr >= 0) {
						close(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAoInWr);
						_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAoInWr = -1;
					}
					if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeInWr >= 0) {
						close(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeInWr);
						_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeInWr = -1;
					}
					if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeOutWr >= 0) {
						close(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeOutWr);
						_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeOutWr = -1;
					}
				}
				_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg = 0;
				s32Ret = 0xa0042003;
				goto EXIT;
			}
			_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].u32FileSize = 0;
		}
	} else {
		for (; u32ChnIdx < u32ChnCnt; u32ChnIdx++) {
			if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAiInWr >= 0) {
				close(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAiInWr);
				_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAiInWr = -1;
			}
			if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAoInWr >= 0) {
				close(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAoInWr);
				_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdAecAoInWr = -1;
			}
			if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeInWr >= 0) {
				close(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeInWr);
				_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeInWr = -1;
			}
			if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeOutWr >= 0) {
				close(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeOutWr);
				_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32FdVqeOutWr = -1;
			}
		}
	}

EXIT:
	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 5258, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 5258, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 5258, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 5258, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_SetVqeVolume(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 s32VolumeDb)
{
	

	typedef struct {
		MI_U8 au8Unknown0[0x18];
		MI_S32 s32VolumeDb;
		MI_U8 au8Unknown1[0x430 - 0x1c];
	} ChnView_t;
	typedef struct {
		MI_U8 au8Unknown0[0x38];
		ChnView_t astChanInfo[2];
		MI_U8 au8Unknown1[0x970 - 0x38 - 2 * 0x430];
	} DevView_t;

	MI_S32 s32Ret = 0;
	MI_AI_SetVqeVolume_t stVqeVolume;

	if ((AiDevId == 0 && (s32VolumeDb < 0 || s32VolumeDb > 21)) ||
	    (AiDevId == 3 && (s32VolumeDb < 0 || s32VolumeDb > 9)) ||
	    (AiDevId == 1 && (s32VolumeDb < -60 || s32VolumeDb > 30))) {
		if (_MI_PRINT_GetDebugLevel("ai")) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 5276);
			printf("s32VolumeDb is out of range!!!\n Amic [0, 21], Line in [0, 9], Dmic [-60, 30].\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042003;
		goto exit;
	}

	memset(&stVqeVolume, 0, sizeof(stVqeVolume));
	stVqeVolume.AiDevId = AiDevId;
	stVqeVolume.AiChn = AiChn;
	stVqeVolume.s32VolumeDb = s32VolumeDb;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x400c6911, sizeof(stVqeVolume),
			  &stVqeVolume, "ai");
	if (s32Ret == 0)
		(*(DevView_t (*)[4])_gastAiDevInfoUsr)[AiDevId].astChanInfo[AiChn].s32VolumeDb =
			s32VolumeDb;

exit:
	return s32Ret;
}

MI_S32 MI_AI_GetVqeVolume(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 *ps32VolumeDb)
{
	MI_S32 s32Ret = 0;

	if (!(AiDevId >= 0))
		__assert("AiDevId >= 0", "ai_api.c", 5303, __func__);
	if (!(AiDevId < 4))
		__assert("AiDevId < 4", "ai_api.c", 5303, __func__);
	if (!(AiChn >= 0))
		__assert("AiChn >= 0", "ai_api.c", 5303, __func__);
	if (!(AiChn < 2))
		__assert("AiChn < 2", "ai_api.c", 5303, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (ps32VolumeDb == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 5308);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042006;
	} else {
		*ps32VolumeDb = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32VolumeDb;
	}

	if (!(AiDevId >= 0))
		__assert("AiDevId >= 0", "ai_api.c", 5316, __func__);
	if (!(AiDevId < 4))
		__assert("AiDevId < 4", "ai_api.c", 5316, __func__);
	if (!(AiChn >= 0))
		__assert("AiChn >= 0", "ai_api.c", 5316, __func__);
	if (!(AiChn < 2))
		__assert("AiChn < 2", "ai_api.c", 5316, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_Init(void)
{
	return MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x6915, 0, 0, "ai");
}

MI_S32 MI_AI_DeInit(void)
{
	return MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x6916, 0, 0, "ai");
}

MI_S32 MI_AI_SetAedAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedConfig_t *pstAedConfig)
{
	MI_S32 s32Ret;
	MI_AI_SetAedAttr_t stSetAedAttr;
	MI_U32 u32ChnIdx;
	MI_U32 u32ChnStart = 0;
	MI_U32 u32ChnEnd = 0;

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 5341, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 5341, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 5341, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 5341, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (pstAedConfig == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 5346);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042006;
		goto exit;
	}

	if (pstAedConfig->eSensitivity >= E_MI_AUDIO_AED_SEN_INVALID) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 5354);
			printf("eSensitivity is invalid!!!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042003;
		goto exit;
	}

	if (pstAedConfig->s32VadThresholdDb < -80 || pstAedConfig->s32VadThresholdDb > 0 ||
	    pstAedConfig->s32LsdThresholdDb < -80 || pstAedConfig->s32LsdThresholdDb > 0) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 5366);
			printf("ThresholdDb is out of range!!!!ThresholdDb[%d,%d].\n", -80, 0);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042003;
		goto exit;
	}

	if (pstAedConfig->s32OperatingPoint < -10 || pstAedConfig->s32OperatingPoint > 10) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_WRN) {
			printf("\x1b[1;33m[MI WRN ]: %s[%d]: ", __func__, 5375);
			printf("Operating point is out of range!!!!Operating point[%d,%d].\n", -10, 10);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042003;
		goto exit;
	}

	stSetAedAttr.AiDevId = AiDevId;
	stSetAedAttr.AiChn = AiChn;
	memcpy(&stSetAedAttr.stAedConfig, pstAedConfig, sizeof(MI_AI_AedConfig_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x401c6912, sizeof(stSetAedAttr),
			  &stSetAedAttr, "ai");

	if (s32Ret == 0) {
		if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
			u32ChnStart = AiChn;
			u32ChnEnd = AiChn + 1;
		} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode ==
			   E_MI_AUDIO_SOUND_MODE_QUEUE) {
			u32ChnStart = 0;
			u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
		}

		for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++) {
			memcpy(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAiAedConfig,
			       pstAedConfig, sizeof(MI_AI_AedConfig_t));
			_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bAedAttrSet = 1;
		}
	}

exit:
	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 5408, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 5408, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 5408, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 5408, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_GetAedAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedConfig_t *pstAedConfig)
{
	MI_S32 s32Ret = 0;

	if (!(AiDevId >= 0))
		__assert("AiDevId >= 0", "ai_api.c", 5417, __func__);
	if (!(AiDevId < 4))
		__assert("AiDevId < 4", "ai_api.c", 5417, __func__);
	if (!(AiChn >= 0))
		__assert("AiChn >= 0", "ai_api.c", 5417, __func__);
	if (!(AiChn < 2))
		__assert("AiChn < 2", "ai_api.c", 5417, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (pstAedConfig == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 5422);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042006;
	} else {
		memcpy(pstAedConfig, &_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiAedConfig,
		       sizeof(MI_AI_AedConfig_t));
	}

	if (!(AiDevId >= 0))
		__assert("AiDevId >= 0", "ai_api.c", 5431, __func__);
	if (!(AiDevId < 4))
		__assert("AiDevId < 4", "ai_api.c", 5431, __func__);
	if (!(AiChn >= 0))
		__assert("AiChn >= 0", "ai_api.c", 5431, __func__);
	if (!(AiChn < 2))
		__assert("AiChn < 2", "ai_api.c", 5431, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_EnableAed(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
	MI_S32 s32Ret = 0;
	MI_AI_EnableAed_t stEnableAed;
	MI_U16 u16ChanlNum;
	MI_U32 u32NumPerFrm;
	MI_U32 u32BitWidthByte;
	MI_U32 u32ChnIdx;
	MI_U32 u32ChnStart = 0;
	MI_U32 u32ChnEnd = 0;
	MI_BOOL bInitSuccess = 1;

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 5446, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 5446, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 5446, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 5446, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedAttrSet != 1) {
		s32Ret = 0xa0042009;
		goto exit;
	}

	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable != 1) {
		s32Ret = 0xa0042017;
		goto exit;
	}

	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedEnable == 1) {
		s32Ret = 0;
		goto exit;
	}

	switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode) {
	case E_MI_AUDIO_SOUND_MODE_MONO:
	case E_MI_AUDIO_SOUND_MODE_QUEUE:
		u16ChanlNum = 1;
		break;
	case E_MI_AUDIO_SOUND_MODE_STEREO:
		u16ChanlNum = 2;
		break;
	default:
		u16ChanlNum = 0;
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 5467);
			printf("eSoundmode is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode);
			printf("\x1b[0m");
		}
		break;
	}

	switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth) {
	case E_MI_AUDIO_BIT_WIDTH_16:
		u32BitWidthByte = 2;
		break;
	case E_MI_AUDIO_BIT_WIDTH_24:
		u32BitWidthByte = 4;
		break;
	default:
		u32BitWidthByte = 0;
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 5468);
			printf("BitWidth is illegal = %u.\n", _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth);
			printf("\x1b[0m");
		}
		break;
	}

	u32NumPerFrm = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32PtNumPerFrm;

	memset(&stEnableAed, 0, sizeof(stEnableAed));
	stEnableAed.AiDevId = AiDevId;
	stEnableAed.AiChn = AiChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086913, sizeof(stEnableAed),
			  &stEnableAed, "ai");
	if (s32Ret == 0) {
		if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
			u32ChnStart = AiChn;
			u32ChnEnd = AiChn + 1;
		} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_QUEUE) {
			u32ChnStart = 0;
			u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
		}

		for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++) {
			s32Ret = _MI_AI_QueueInit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAedQueue,
						  u32NumPerFrm * u32BitWidthByte * u16ChanlNum * 8);
			if (s32Ret != 0) {
				bInitSuccess = 0;
				break;
			}

			s32Ret = _MI_AI_AedInit(AiDevId, u32ChnIdx);
			if (s32Ret != 0) {
				bInitSuccess = 0;
				break;
			}
		}

		if (!bInitSuccess) {
			
			MI_AI_DisableAed_t stDisableAed;

			memset(&stDisableAed, 0, sizeof(stDisableAed));
			stDisableAed.AiDevId = AiDevId;
			stDisableAed.AiChn = AiChn;
			MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086914, sizeof(stDisableAed),
				 &stDisableAed, "ai");
			for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++) {
				if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAedHandle != NULL) {
					if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Uninit == NULL) {
						if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
							printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 5517);
							printf("MI_AED_Uninit function pointer is NULL!!!\n");
							printf("\x1b[0m");
						}
						s32Ret = 0xa0042006;
						goto exit;
					}
					_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Uninit(
						_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAedHandle);
					_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAedHandle = NULL;
				}
				_MI_AI_QueueDeinit(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAedQueue);
			}
		} else {
			_MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_AED);
			for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
				_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bAedEnable = 1;
		}
	}

exit:
	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 5539, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 5539, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 5539, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 5539, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_DisableAed(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
	MI_S32 s32Ret = 0;
	MI_AI_DisableAed_t stDisableAed;
	MI_U32 u32ChnIdx;
	MI_U32 u32ChnStart = 0;
	MI_U32 u32ChnEnd = 0;

	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 5550, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 5550, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 5550, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 5550, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (!_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedEnable) {
		s32Ret = 0;
		goto exit;
	}

	memset(&stDisableAed, 0, sizeof(stDisableAed));
	stDisableAed.AiDevId = AiDevId;
	stDisableAed.AiChn = AiChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086914, sizeof(stDisableAed),
			  &stDisableAed, "ai");

	if (s32Ret == 0) {
		if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_MONO ||
		    _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode == E_MI_AUDIO_SOUND_MODE_STEREO) {
			u32ChnStart = AiChn;
			u32ChnEnd = AiChn + 1;
		} else if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode ==
			   E_MI_AUDIO_SOUND_MODE_QUEUE) {
			u32ChnStart = 0;
			u32ChnEnd = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
		}

		for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++) {
			if (_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAedHandle != NULL) {
				if (_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Uninit == NULL) {
					if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
						printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 5586);
						printf("MI_AED_Uninit function pointer is NULL!!!\n");
						printf("\x1b[0m");
					}
					s32Ret = 0xa0042006;
					goto exit;
				}
				_gastAiDevInfoUsr[AiDevId].stAedLibInfo.MI_AED_Uninit(
					_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAedHandle);
				_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hAedHandle = NULL;
			}
			_MI_AI_QueueDeinit(
				&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stAedQueue);
			_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bAedEnable = 0;
			_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bAedAttrSet = 0;
		}
		_MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_AED);
	}

exit:
	if (AiDevId < 0)
		__assert("AiDevId >= 0", "ai_api.c", 5605, __func__);
	if (AiDevId >= 4)
		__assert("AiDevId < 4", "ai_api.c", 5605, __func__);
	if (AiChn < 0)
		__assert("AiChn >= 0", "ai_api.c", 5605, __func__);
	if (AiChn >= 2)
		__assert("AiChn < 2", "ai_api.c", 5605, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_GetAedResult(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedResult_t *pstAedResult)
{
	MI_S32 s32Ret = 0;

	if (!(AiDevId >= 0))
		__assert("AiDevId >= 0", "ai_api.c", 5614, __func__);
	if (!(AiDevId < 4))
		__assert("AiDevId < 4", "ai_api.c", 5614, __func__);
	if (!(AiChn >= 0))
		__assert("AiChn >= 0", "ai_api.c", 5614, __func__);
	if (!(AiChn < 2))
		__assert("AiChn < 2", "ai_api.c", 5614, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (pstAedResult == NULL) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 5619);
			printf("Invalid parameter! NULL pointer.\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042006;
	} else if (!_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedAttrSet) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 5626);
			printf("Dev%d Chn%d Aed attr is not set!!!\n", AiDevId, AiChn);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042007;
	} else if (!_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedEnable) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 5633);
			printf("Dev%d Chn%d Aed is not enable!!!\n", AiDevId, AiChn);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042017;
	} else {
		pstAedResult->bAcousticEventDetected = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAcousticEventDetected;
		pstAedResult->bLoudSoundDetected = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bLoudSoundDetected;
	}

	if (!(AiDevId >= 0))
		__assert("AiDevId >= 0", "ai_api.c", 5642, __func__);
	if (!(AiDevId < 4))
		__assert("AiDevId < 4", "ai_api.c", 5642, __func__);
	if (!(AiChn >= 0))
		__assert("AiChn >= 0", "ai_api.c", 5642, __func__);
	if (!(AiChn < 2))
		__assert("AiChn < 2", "ai_api.c", 5642, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_SetExtAecChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_CHN AiAECSndChn)
{
	MI_S32 s32Ret = 0;
	MI_AI_SetExtAecChn_t stSetExtAecChn;

	if (!(AiDevId >= 0))
		__assert("AiDevId >= 0", "ai_api.c", 5653, __func__);
	if (!(AiDevId < 4))
		__assert("AiDevId < 4", "ai_api.c", 5653, __func__);
	if (!(AiChn >= 0))
		__assert("AiChn >= 0", "ai_api.c", 5653, __func__);
	if (!(AiChn < 2))
		__assert("AiChn < 2", "ai_api.c", 5653, __func__);
	pthread_mutex_lock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	if (AiAECSndChn < 0 || AiAECSndChn >= 2) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 5658);
			printf("AiAECSndChn is invalid! AiAECSndChn = %u.\n", AiAECSndChn);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042003;
		goto exit;
	}

	if (AiAECSndChn >= _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt ||
	    AiChn >= _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 5666);
			printf("AiAECSndChn or AiChn is invalid!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042003;
		goto exit;
	}

	if (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode != E_MI_AUDIO_SOUND_MODE_MONO) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 5673);
			printf("Ext Aec function only support mono mode!\n");
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042003;
		goto exit;
	}

	if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable) {
		if (_MI_PRINT_GetDebugLevel("ai") >= MI_DBG_ERR) {
			printf("\x1b[1;31m[MI ERR ]: %s[%d]: ", __func__, 5680);
			printf("Dev%d Chn%d is enable, not support Ext Aec!!!\n", AiDevId, AiChn);
			printf("\x1b[0m");
		}
		s32Ret = 0xa0042003;
		goto exit;
	}

	stSetExtAecChn.AiDevId = AiDevId;
	stSetExtAecChn.AiChn = AiChn;
	stSetExtAecChn.AiAECSndChn = AiAECSndChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x400c6917, sizeof(stSetExtAecChn),
			  &stSetExtAecChn, "ai");

exit:
	if (!(AiDevId >= 0))
		__assert("AiDevId >= 0", "ai_api.c", 5692, __func__);
	if (!(AiDevId < 4))
		__assert("AiDevId < 4", "ai_api.c", 5692, __func__);
	if (!(AiChn >= 0))
		__assert("AiChn >= 0", "ai_api.c", 5692, __func__);
	if (!(AiChn < 2))
		__assert("AiChn < 2", "ai_api.c", 5692, __func__);
	pthread_mutex_unlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnMutex);

	return s32Ret;
}

MI_S32 MI_AI_SetMute(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_BOOL bMute)
{
	

	typedef struct {
		MI_U8 au8Head[0x42c];
		MI_BOOL bMute;
		MI_U8 au8Tail[0x430 - 0x42c - 1];
	} ChanInfo;
	typedef struct {
		MI_U8 au8Head[0x38];
		ChanInfo astChanInfo[2];
		MI_U8 au8Tail[0x970 - 0x38 - 2 * 0x430];
	} DevInfo;
	MI_S32 s32Ret = 0;
	MI_AI_MuteChn_t stMuteChn;

	memset(&stMuteChn, 0, sizeof(stMuteChn));
	stMuteChn.AiDevId = AiDevId;
	stMuteChn.AiChn = AiChn;
	stMuteChn.bMute = bMute;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x400c6918, sizeof(stMuteChn),
			  &stMuteChn, "ai");
	if (s32Ret == 0)
		(*(DevInfo (*)[4])_gastAiDevInfoUsr)[AiDevId].astChanInfo[AiChn].bMute = bMute;
	return s32Ret;
}

MI_S32 MI_AI_GetMute(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_BOOL *pbMute)
{
	MI_S32 s32Ret = 0;

	*pbMute = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bMute;

	return s32Ret;
}
