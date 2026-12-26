/*
 * libmi_venc.so for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
 * library, with the same exports.
 */
#include "libmi_venc.h"
#include "mi_ioctl.h"

HIDDEN int midev_fd = -1;
HIDDEN _MI_VENC_UsrChnInfo_t _astUsrChnInfo[16];
HIDDEN char g_16078[168] = "Sigmastar Module version: project_commit.7b7bb9706 sdk_commit.7b7bb9706/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531 build_time.20200730094023";
HIDDEN void *g_16148;
HIDDEN int g_16450[16];

HIDDEN extern char g_16078[168];
HIDDEN extern void *g_16148;

int _MI_WRAPPER_DEVICE_Open(void)
{
	g_16148 = g_16078;
	if (midev_fd == -1)
		midev_fd = open("/dev/mi_venc", O_RDWR);
	if (midev_fd < 0)
		printf("[%s] failed to open %s!(%s)\n", "venc", "/dev/mi/venc",
		       strerror(errno));
	return midev_fd;
}

MI_S32 MI_VENC_GetChnDevid(MI_VENC_CHN VeChn, MI_U32 *pu32Devid)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetChnDevid_t stGetChnDevid;

	if (pu32Devid == NULL)
		return 0xa0022006;
	memset(&stGetChnDevid, 0, sizeof(stGetChnDevid));
	stGetChnDevid.VeChn = VeChn;
	*pu32Devid = 0xffffffff;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0086942, sizeof(stGetChnDevid),
			  &stGetChnDevid, "venc");
	if (s32Ret == 0)
		*pu32Devid = stGetChnDevid.u32DevId;
	return s32Ret;
}

MI_S32 MI_VENC_SetModParam(MI_VENC_ModParam_t *pstModParam)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_ModParam_t stSetModParam;

	memset(&stSetModParam, 0, sizeof(stSetModParam));
	stSetModParam = *pstModParam;
	

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046900, 4,
			  &stSetModParam, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetModParam(MI_VENC_ModParam_t *pstModParam)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_ModParam_t stGetModParam;

	

	memset(&stGetModParam, 0, sizeof(stGetModParam));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0046901, 4,
			  &stGetModParam, "venc");
	return s32Ret;
}

HIDDEN extern int g_16450[16];

MI_S32 MI_VENC_CreateChn(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_CreateChn_t stCreateChn;

	

	if (VeChn < 0 || VeChn >= 16)
		return 0xa0022002;
	pthread_mutex_init(&_astUsrChnInfo[VeChn].stMutex, NULL);
	if (pstAttr == NULL)
		return 0xa0022006;
	memset(&stCreateChn, 0, sizeof(stCreateChn));
	stCreateChn.VeChn = VeChn;
	stCreateChn.stAttr = *pstAttr;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40506902,
			  sizeof(stCreateChn), &stCreateChn, "venc");
	if (s32Ret == 0) {
		g_16450[VeChn] = 0;
		_astUsrChnInfo[VeChn].stRingPoolInfo.hHandle = 0;
		_astUsrChnInfo[VeChn].stRingPoolInfo.PA = 0;
		_astUsrChnInfo[VeChn].stRingPoolInfo.u32Size = 0;
		_astUsrChnInfo[VeChn].stRingPoolInfo.VA = 0;
	} else if (s32Ret == 0xa0022004) {
		s32Ret = 0;
	}
	return s32Ret;
}

HIDDEN extern int g_16450[16];

MI_S32 MI_VENC_DestroyChn(MI_VENC_CHN VeChn)
{
	MI_S32 s32Ret = 0;
	MI_VENC_CHN stDestroyChn = 0;

	

	if (VeChn < 0 || VeChn >= 16)
		return 0xa0022002;
	stDestroyChn = VeChn;
	pthread_mutex_lock(&_astUsrChnInfo[VeChn].stMutex);
	if (_astUsrChnInfo[VeChn].stRingPoolInfo.VA) {
		s32Ret = MI_SYS_Munmap(_astUsrChnInfo[VeChn].stRingPoolInfo.VA,
				       _astUsrChnInfo[VeChn].stRingPoolInfo.u32Size);
		if (s32Ret) {
			pthread_mutex_unlock(&_astUsrChnInfo[VeChn].stMutex);
			return -1;
		}
	}
	_astUsrChnInfo[VeChn].stRingPoolInfo.hHandle = 0;
	g_16450[VeChn] = 0;
	_astUsrChnInfo[VeChn].stRingPoolInfo.PA = 0;
	_astUsrChnInfo[VeChn].stRingPoolInfo.u32Size = 0;
	_astUsrChnInfo[VeChn].stRingPoolInfo.VA = 0;
	pthread_mutex_unlock(&_astUsrChnInfo[VeChn].stMutex);
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046903, sizeof(stDestroyChn),
			  &stDestroyChn, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_ResetChn(MI_VENC_CHN VeChn)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_CHN stResetChn = 0;

	stResetChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046904,
			  sizeof(stResetChn), &stResetChn, "venc");
	return s32Ret;
}

HIDDEN extern int g_16450[16];

MI_S32 MI_VENC_StartRecvPic(MI_VENC_CHN VeChn)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_CHN stStartRecvPic = 0;
	MI_VENC_RingPoolGetInfo_t stRingPoolGetInfo;
	MI_VENC_RingPoolGetHandle_t stRingPoolGetHandle;

	

	if (VeChn < 0 || VeChn >= 16)
		return 0xa0022002;
	stStartRecvPic = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046905,
			  sizeof(stStartRecvPic), &stStartRecvPic, "venc");
	if (s32Ret)
		return s32Ret;
	pthread_mutex_lock(&_astUsrChnInfo[VeChn].stMutex);
	if (!_astUsrChnInfo[VeChn].stRingPoolInfo.hHandle) {
		stRingPoolGetHandle.u32ChnId = VeChn;
		s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0086943,
				  sizeof(stRingPoolGetHandle),
				  &stRingPoolGetHandle, "venc");
		if (s32Ret) {
			pthread_mutex_unlock(&_astUsrChnInfo[VeChn].stMutex);
			return -1;
		}
		_astUsrChnInfo[VeChn].stRingPoolInfo.hHandle =
			stRingPoolGetHandle.hHandle;
		g_16450[VeChn] = stRingPoolGetHandle.hHandle;
	}
	if (!_astUsrChnInfo[VeChn].stRingPoolInfo.VA) {
		stRingPoolGetInfo.hHandle =
			_astUsrChnInfo[VeChn].stRingPoolInfo.hHandle;
		s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0186944,
				  sizeof(stRingPoolGetInfo), &stRingPoolGetInfo,
				  "venc");
		if (s32Ret) {
			pthread_mutex_unlock(&_astUsrChnInfo[VeChn].stMutex);
			return -1;
		}
		_astUsrChnInfo[VeChn].stRingPoolInfo.PA = stRingPoolGetInfo.PA;
		_astUsrChnInfo[VeChn].stRingPoolInfo.u32Size =
			stRingPoolGetInfo.u32Length;
		s32Ret = MI_SYS_Mmap(stRingPoolGetInfo.PA,
				     stRingPoolGetInfo.u32Length,
				     &_astUsrChnInfo[VeChn].stRingPoolInfo.VA,
				     0);
		if (s32Ret) {
			pthread_mutex_unlock(&_astUsrChnInfo[VeChn].stMutex);
			return -1;
		}
	}
	pthread_mutex_unlock(&_astUsrChnInfo[VeChn].stMutex);
	return s32Ret;
}

MI_S32 MI_VENC_StartRecvPicEx(MI_VENC_CHN VeChn, MI_VENC_RecvPicParam_t *pstRecvParam)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_StartRecvPicEx_t stStartRecvPicEx;

	if (pstRecvParam == NULL)
		return 0xa0022006;
	memset(&stStartRecvPicEx, 0, sizeof(stStartRecvPicEx));
	stStartRecvPicEx.VeChn = VeChn;
	stStartRecvPicEx.stRecvParam = *pstRecvParam;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086906,
			  sizeof(stStartRecvPicEx), &stStartRecvPicEx, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_StopRecvPic(MI_VENC_CHN VeChn)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_U32 cnt = 0;
	MI_VENC_CHN stStopRecvPic = 0;

	stStopRecvPic = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046907, sizeof(stStopRecvPic),
			  &stStopRecvPic, "venc");
	for (; s32Ret == 0xa0022012 && cnt < 100; cnt++) {
		s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046907, sizeof(stStopRecvPic),
				  &stStopRecvPic, "venc");
		usleep(10000);
	}
	return s32Ret;
}

MI_S32 MI_VENC_Query(MI_VENC_CHN VeChn, MI_VENC_ChnStat_t *pstStat)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_Query_t stQuery;

	if (pstStat == NULL)
		return 0xa0022006;
	memset(&stQuery, 0, sizeof(stQuery));
	stQuery.VeChn = VeChn;
	
	stQuery.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc02c6908, sizeof(stQuery),
			  &stQuery, "venc");
	if (s32Ret == 0)
		*pstStat = stQuery.stStat;
	return s32Ret;
}

MI_S32 MI_VENC_SetChnAttr(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetChnAttr_t stSetChnAttr;

	if (pstAttr == NULL)
		return 0xa0022006;
	memset(&stSetChnAttr, 0, sizeof(stSetChnAttr));
	stSetChnAttr.VeChn = VeChn;
	stSetChnAttr.stAttr = *pstAttr;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40506909,
			  sizeof(stSetChnAttr), &stSetChnAttr, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetChnAttr(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetChnAttr_t stGetChnAttr;

	if (pstAttr == NULL)
		return 0xa0022006;
	memset(&stGetChnAttr, 0, sizeof(stGetChnAttr));
	stGetChnAttr.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc050690a, sizeof(stGetChnAttr),
			  &stGetChnAttr, "venc");
	if (s32Ret == 0)
		*pstAttr = stGetChnAttr.stAttr;
	return s32Ret;
}

MI_S32 _MI_VENC_ParseNalu(MI_VENC_Stream_t *pstStream, MI_U8 *pData)
{
	MI_U32 u32ParseLen;
	MI_S32 s32Ret = 0;
	MI_VENC_ModType_e eModType;

	if (pstStream == NULL || pData == NULL)
		return 0xa0022006;
	eModType = pstStream->stH264Info.eRefSliceType;
	pstStream->stH264Info.eRefSliceType = 0;
	u32ParseLen = pstStream->pstPack->u32Len;
	if (u32ParseLen > 1500)
		u32ParseLen = 1500;
	if (eModType == E_MI_VENC_MODTYPE_H264E) {
		MI_U32 u32Code = 0xffffffff;
		MI_U8 u8NaluType;
		MI_U32 i;
		MI_U32 u32Idx = 0;
		MI_BOOL bFoundLastNalu = 0;

		if (u32ParseLen < 4) {
			pstStream->pstPack->stDataType.eH264EType = E_MI_VENC_H264E_NALU_MAX;
			return 0;
		}
		u32Code = (pData[0] << 16) | (pData[1] << 8) | pData[2];
		for (i = 0; i < u32ParseLen - 4 && !bFoundLastNalu; i++) {
			u32Code = (u32Code << 8) + pData[i + 3];
			if (u32Code == 1)
				u8NaluType = pData[i + 4] & 0x1f;
			else if ((u32Code & 0xffffff00) == 0x100)
				u8NaluType = u32Code & 0x1f;
			else
				continue;

			switch (u8NaluType) {
			case E_MI_VENC_H264E_NALU_PSLICE:
				bFoundLastNalu = 1;
				break;
			case E_MI_VENC_H264E_NALU_ISLICE:
			case E_MI_VENC_H264E_NALU_SPS:
			case E_MI_VENC_H264E_NALU_PPS:
				if (u8NaluType == E_MI_VENC_H264E_NALU_ISLICE)
					bFoundLastNalu = 1;
				break;
			case E_MI_VENC_H264E_NALU_SEI:
			case E_MI_VENC_H264E_NALU_PREFIX:
				break;
			default:
				bFoundLastNalu = 1;
				s32Ret = 0xa002201f;
				break;
			}

			if (bFoundLastNalu == 1) {
				pstStream->pstPack->stDataType.eH264EType = u8NaluType;
				pstStream->pstPack->asackInfo[u32Idx].u32PackLength =
					pstStream->pstPack->u32Len - i;
			}
			pstStream->pstPack->asackInfo[u32Idx].stPackType.eH264EType = u8NaluType;
			pstStream->pstPack->asackInfo[u32Idx].u32PackOffset = i;
			if (u32Idx != 0)
				pstStream->pstPack->asackInfo[u32Idx - 1].u32PackLength =
					pstStream->pstPack->asackInfo[u32Idx].u32PackOffset -
					pstStream->pstPack->asackInfo[u32Idx - 1].u32PackOffset;
			u32Code = 0xffffffff;
			u32Idx++;
			if (u32Idx >= 8) {
				if (_MI_PRINT_GetDebugLevel("venc") > 0) {
					printf("\033[1;31m[MI ERR ]: %s[%d]: ", __func__, 483);
					printf("seq:%d, too much NALU in one frame\n", pstStream->u32Seq);
					printf("\033[0m");
				}
				break;
			}
		}
		

		if (!bFoundLastNalu && u32Idx != 0)
			pstStream->pstPack->asackInfo[u32Idx - 1].u32PackLength =
				pstStream->pstPack->u32Len -
				pstStream->pstPack->asackInfo[u32Idx - 1].u32PackOffset;
		pstStream->pstPack->u32DataNum = u32Idx;
	} else if (eModType == E_MI_VENC_MODTYPE_H265E) {
		MI_U32 u32Code = 0xffffffff;
		MI_U8 u8NaluType;
		MI_U32 i;
		MI_U32 u32Idx = 0;
		MI_BOOL bFoundLastNalu = 0;

		if (u32ParseLen < 4) {
			pstStream->pstPack->stDataType.eH265EType = E_MI_VENC_H265E_NALU_MAX;
			return 0;
		}
		u32Code = (pData[0] << 16) | (pData[1] << 8) | pData[2];
		for (i = 0; i < u32ParseLen - 4 && !bFoundLastNalu; i++) {
			u32Code = (u32Code << 8) + pData[i + 3];
			if (u32Code == 1)
				u8NaluType = (pData[i + 4] & 0x7e) >> 1;
			else if ((u32Code & 0xffffff00) == 0x100)
				u8NaluType = (u32Code & 0x7e) >> 1;
			else
				continue;

			switch (u8NaluType) {
			case E_MI_VENC_H265E_NALU_PSLICE:
			case 2:
				u8NaluType = E_MI_VENC_H265E_NALU_PSLICE;
				bFoundLastNalu = 1;
				break;
			case E_MI_VENC_H265E_NALU_ISLICE:
			case E_MI_VENC_H265E_NALU_VPS:
			case E_MI_VENC_H265E_NALU_SPS:
			case E_MI_VENC_H265E_NALU_PPS:
				if (u8NaluType == E_MI_VENC_H265E_NALU_ISLICE)
					bFoundLastNalu = 1;
				break;
			case E_MI_VENC_H265E_NALU_SEI:
				break;
			default:
				bFoundLastNalu = 1;
				s32Ret = 0xa002201f;
				break;
			}

			if (bFoundLastNalu == 1) {
				pstStream->pstPack->stDataType.eH265EType = u8NaluType;
				pstStream->pstPack->asackInfo[u32Idx].u32PackLength =
					pstStream->pstPack->u32Len - i;
			}
			pstStream->pstPack->asackInfo[u32Idx].stPackType.eH265EType = u8NaluType;
			pstStream->pstPack->asackInfo[u32Idx].u32PackOffset = i;
			if (u32Idx != 0)
				pstStream->pstPack->asackInfo[u32Idx - 1].u32PackLength =
					pstStream->pstPack->asackInfo[u32Idx].u32PackOffset -
					pstStream->pstPack->asackInfo[u32Idx - 1].u32PackOffset;
			u32Code = 0xffffffff;
			u32Idx++;
			if (u32Idx >= 8) {
				if (_MI_PRINT_GetDebugLevel("venc") > 0) {
					printf("\033[1;31m[MI ERR ]: %s[%d]: ", __func__, 564);
					printf("seq:%d, too much NALU in one frame\n", pstStream->u32Seq);
					printf("\033[0m");
				}
				break;
			}
		}
		

		if (!bFoundLastNalu && u32Idx != 0)
			pstStream->pstPack->asackInfo[u32Idx - 1].u32PackLength =
				pstStream->pstPack->u32Len -
				pstStream->pstPack->asackInfo[u32Idx - 1].u32PackOffset;
		pstStream->pstPack->u32DataNum = u32Idx;
	}
	return s32Ret;
}

HIDDEN extern int g_16450[16];

MI_S32 MI_VENC_GetStream(MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream, MI_S32 s32MilliSec)
{
	MI_S32 s32Ret;
	MI_U32 i = 0;
	MI_U32 u32Devid;
	MI_VENC_RingPoolGetHeadRecord_t stRingPoolRecord;
	void *pVirAddr;
	MI_VENC_GetStream_t stGetStream;
	MI_VENC_ReleaseStream_t stReleaseStream;

	if (pstStream == NULL)
		return 0xa0022006;
	if (s32MilliSec < -1)
		return 0xa0022003;
	

	if (VeChn < 0 || VeChn >= 16)
		return 0xa0022002;
	s32Ret = MI_VENC_GetChnDevid(VeChn, &u32Devid);
	if (s32Ret != 0)
		return s32Ret;
	if (pstStream->pstPack == NULL || pstStream->u32PackCount == 0) {
		pstStream->u32Seq = 602; 
		return 0xa0022003;
	}
	
	if (pstStream == NULL)
		return 0xa0022006;
	memset(&stGetStream, 0, sizeof(stGetStream));
	stGetStream.VeChn = VeChn;
	if (pstStream == NULL)
		return 0xa0022006;
	memset(&stReleaseStream, 0, sizeof(stReleaseStream));
	
	stReleaseStream.VeChn = VeChn;

	pthread_mutex_lock(&_astUsrChnInfo[VeChn].stMutex);
	if (_astUsrChnInfo[VeChn].stRingPoolInfo.hHandle == 0) {
		pstStream->u32Seq = 614; 
		s32Ret = 0xa0022003;
		pthread_mutex_unlock(&_astUsrChnInfo[VeChn].stMutex);
		return s32Ret;
	}
	stRingPoolRecord.u32MaxMsToWait = s32MilliSec;
	if (_astUsrChnInfo[VeChn].stRingPoolInfo.hHandle != g_16450[VeChn]) {
		if (_MI_PRINT_GetDebugLevel("venc") > 1) {
			printf("\033[1;33m[MI WRN ]: %s[%d]: ", __func__, 622);
			printf("handle has been modified!, new:%d, old:%d\n",
			       _astUsrChnInfo[VeChn].stRingPoolInfo.hHandle, g_16450[VeChn]);
			printf("\033[0m");
		}
		_astUsrChnInfo[VeChn].stRingPoolInfo.hHandle = g_16450[VeChn];
	}
	stRingPoolRecord.hHandle = _astUsrChnInfo[VeChn].stRingPoolInfo.hHandle;

	do {
		s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0386946,
				  sizeof(stRingPoolRecord), &stRingPoolRecord, "venc");
		if (s32Ret == 0) {
			pVirAddr = _astUsrChnInfo[VeChn].stRingPoolInfo.VA +
				   (MI_U32)(stRingPoolRecord.PA -
					    _astUsrChnInfo[VeChn].stRingPoolInfo.PA);
			pstStream->hMiSys = (MI_SYS_BUF_HANDLE)pVirAddr;
			pstStream->u32Seq = stRingPoolRecord.u64SeqNum;
			if ((MI_U32)stRingPoolRecord.u64ExtFlags == 2)
				pstStream->pstPack[i].bFrameEnd = 1;
			else
				pstStream->pstPack[i].bFrameEnd = 0;
			pstStream->pstPack[i].phyAddr = stRingPoolRecord.PA;
			pstStream->pstPack[i].pu8Addr = pVirAddr;
			pstStream->pstPack[i].u32Offset = 0;
			pstStream->pstPack[i].u32Len = stRingPoolRecord.u32Length;
			pstStream->pstPack[i].u64PTS = stRingPoolRecord.u64Pts;
			pstStream->pstPack[i].u32DataNum = 0;
			if (stRingPoolRecord.bEndOfStream)
				pstStream->pstPack[i].bFrameEnd |= 2;
			stGetStream.stStream.pstPack = pstStream->pstPack;
			if (i == 0) {
				s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc050690b,
						  sizeof(stGetStream), &stGetStream, "venc");
				if (s32Ret != 0) {
					MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046949,
						 sizeof(stRingPoolRecord.hHandle),
						 &stRingPoolRecord.hHandle, "venc");
					pstStream->hMiSys = 0;
					MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x404c690c,
						 sizeof(stReleaseStream), &stReleaseStream, "venc");
					pthread_mutex_unlock(&_astUsrChnInfo[VeChn].stMutex);
					return s32Ret;
				}
				
				pstStream->stJpegInfo = stGetStream.stStream.stJpegInfo;
				pstStream->stH264Info = stGetStream.stStream.stH264Info;
				pstStream->stH265Info = stGetStream.stStream.stH265Info;
				s32Ret = _MI_VENC_ParseNalu(pstStream, pVirAddr);
				if (s32Ret != 0) {
					MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046949,
						 sizeof(stRingPoolRecord.hHandle),
						 &stRingPoolRecord.hHandle, "venc");
					pstStream->hMiSys = 0;
					s32Ret = 0xa002201f;
					MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x404c690c,
						 sizeof(stReleaseStream), &stReleaseStream, "venc");
					pthread_mutex_unlock(&_astUsrChnInfo[VeChn].stMutex);
					return s32Ret;
				}
			}
		} else {
			pthread_mutex_unlock(&_astUsrChnInfo[VeChn].stMutex);
			return s32Ret;
		}
	} while (!pstStream->pstPack[i++].bFrameEnd && pstStream->u32PackCount > i);

	pthread_mutex_unlock(&_astUsrChnInfo[VeChn].stMutex);
	return s32Ret;
}

HIDDEN extern int g_16450[16];

MI_S32 MI_VENC_ReleaseStream(MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_ReleaseStream_t stReleaseStream;

	if (VeChn < 0 || VeChn >= 16)
		return 0xa0022002;
	

	if (pstStream == NULL)
		return 0xa0022006;
	if (!pstStream->hMiSys)
		return 0xa0022006;
	memset(&stReleaseStream, 0, sizeof(stReleaseStream));
	stReleaseStream.VeChn = VeChn;
	
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x404c690c,
			  sizeof(stReleaseStream), &stReleaseStream, "venc");
	if (s32Ret)
		return s32Ret;
	pthread_mutex_lock(&_astUsrChnInfo[VeChn].stMutex);
	if (!_astUsrChnInfo[VeChn].stRingPoolInfo.hHandle) {
		pstStream->u32Seq = 809; 
		pthread_mutex_unlock(&_astUsrChnInfo[VeChn].stMutex);
		return 0;
	}
	if (_astUsrChnInfo[VeChn].stRingPoolInfo.hHandle != g_16450[VeChn]) {
		if (_MI_PRINT_GetDebugLevel("venc") >= MI_DBG_WRN) {
			printf("\033[1;33m[MI WRN ]: %s[%d]: ", __FUNCTION__,
			       816);
			printf("handle has been modified!, new:%d, old:%d\n",
			       _astUsrChnInfo[VeChn].stRingPoolInfo.hHandle,
			       g_16450[VeChn]);
			printf("\033[0m");
		}
		_astUsrChnInfo[VeChn].stRingPoolInfo.hHandle = g_16450[VeChn];
	}
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046949,
			  sizeof(_astUsrChnInfo[VeChn].stRingPoolInfo.hHandle),
			  &_astUsrChnInfo[VeChn].stRingPoolInfo.hHandle,
			  "venc");
	pstStream->hMiSys = 0;
	if (s32Ret) {
		pthread_mutex_unlock(&_astUsrChnInfo[VeChn].stMutex);
		return s32Ret;
	}
	pthread_mutex_unlock(&_astUsrChnInfo[VeChn].stMutex);
	return s32Ret;
}

MI_S32 MI_VENC_InsertUserData(MI_VENC_CHN VeChn, MI_U8 *pu8Data, MI_U32 u32Len)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_InsertUserData_t stInsertUserData;

	if (pu8Data == NULL)
		return 0xa0022006;
	memset(&stInsertUserData, 0, sizeof(stInsertUserData));
	stInsertUserData.VeChn = VeChn;
	stInsertUserData.u8Data = pu8Data;
	stInsertUserData.u32Len = u32Len;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x400c690d,
			  sizeof(stInsertUserData), &stInsertUserData, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_SetMaxStreamCnt(MI_VENC_CHN VeChn, MI_U32 u32MaxStrmCnt)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetMaxStreamCnt_t stSetMaxStreamCnt;

	memset(&stSetMaxStreamCnt, 0, sizeof(stSetMaxStreamCnt));
	stSetMaxStreamCnt.VeChn = VeChn;
	stSetMaxStreamCnt.u32MaxStrmCnt = u32MaxStrmCnt;
	if (u32MaxStrmCnt <= 1)
		return 0xa0022003;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008690e,
			  sizeof(stSetMaxStreamCnt), &stSetMaxStreamCnt, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetMaxStreamCnt(MI_VENC_CHN VeChn, MI_U32 *pu32MaxStrmCnt)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetMaxStreamCnt_t stGetMaxStreamCnt;

	if (pu32MaxStrmCnt == NULL)
		return 0xa0022006;
	memset(&stGetMaxStreamCnt, 0, sizeof(stGetMaxStreamCnt));
	stGetMaxStreamCnt.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc008690f,
			  sizeof(stGetMaxStreamCnt), &stGetMaxStreamCnt, "venc");
	if (s32Ret == 0)
		*pu32MaxStrmCnt = stGetMaxStreamCnt.u32MaxStrmCnt;
	return s32Ret;
}

MI_S32 MI_VENC_RequestIdr(MI_VENC_CHN VeChn, MI_BOOL bInstant)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_RequestIdr_t stRequestIdr;

	memset(&stRequestIdr, 0, sizeof(stRequestIdr));
	stRequestIdr.VeChn = VeChn;
	stRequestIdr.bInstant = bInstant;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086910,
			  sizeof(stRequestIdr), &stRequestIdr, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_EnableIdr(MI_VENC_CHN VeChn, MI_BOOL bEnableIdr)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_EnableIdr_t stEnableIdr;

	memset(&stEnableIdr, 0, sizeof(stEnableIdr));
	stEnableIdr.VeChn = VeChn;
	stEnableIdr.bEnableIdr = bEnableIdr;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086911,
			  sizeof(stEnableIdr), &stEnableIdr, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_SetH264IdrPicId(MI_VENC_CHN VeChn,
			       MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetH264IdrPicId_t stSetH264IdrPicId;

	if (pstH264eIdrPicIdCfg == NULL)
		return 0xa0022006;
	memset(&stSetH264IdrPicId, 0, sizeof(stSetH264IdrPicId));
	stSetH264IdrPicId.VeChn = VeChn;
	stSetH264IdrPicId.stH264eIdrPicIdCfg = *pstH264eIdrPicIdCfg;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x400c6912,
			  sizeof(stSetH264IdrPicId), &stSetH264IdrPicId, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetH264IdrPicId(MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetH264IdrPicId_t stGetH264IdrPicId;

	if (pstH264eIdrPicIdCfg == NULL)
		return 0xa0022006;
	memset(&stGetH264IdrPicId, 0, sizeof(stGetH264IdrPicId));
	stGetH264IdrPicId.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc00c6913,
			  sizeof(stGetH264IdrPicId), &stGetH264IdrPicId, "venc");
	if (s32Ret == 0)
		*pstH264eIdrPicIdCfg = stGetH264IdrPicId.stH264eIdrPicIdCfg;
	return s32Ret;
}

MI_S32 MI_VENC_GetFd(MI_VENC_CHN VeChn)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetPollData_t stGetPollData;

	stGetPollData.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0086914,
			  sizeof(stGetPollData), &stGetPollData, "venc");
	
	return s32Ret == 0 ? (MI_S32)(intptr_t)stGetPollData.pPrivateData : -1;
}

MI_S32 MI_VENC_CloseFd(MI_VENC_CHN VeChn)
{
	MI_S32 s32Ret = 0;
	MI_VENC_GetPollData_t stGetPollData;

	stGetPollData.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0086914, sizeof(stGetPollData),
			  &stGetPollData, "venc");
	if (s32Ret != 0)
		return s32Ret;
	
	close((int)(intptr_t)stGetPollData.pPrivateData);
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046915, sizeof(VeChn),
			  &VeChn, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_SetRoiCfg(MI_VENC_CHN VeChn, MI_VENC_RoiCfg_t *pstVencRoiCfg)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetRoiCfg_t stSetRoiCfg;

	if (pstVencRoiCfg == NULL)
		return 0xa0022006;
	memset(&stSetRoiCfg, 0, sizeof(stSetRoiCfg));
	stSetRoiCfg.VeChn = VeChn;
	stSetRoiCfg.stVencRoiCfg = *pstVencRoiCfg;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40206916,
			  sizeof(stSetRoiCfg), &stSetRoiCfg, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetRoiCfg(MI_VENC_CHN VeChn, MI_U32 u32Index, MI_VENC_RoiCfg_t *pstVencRoiCfg)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetRoiCfg_t stGetRoiCfg;

	if (pstVencRoiCfg == NULL)
		return 0xa0022006;
	memset(&stGetRoiCfg, 0, sizeof(stGetRoiCfg));
	stGetRoiCfg.VeChn = VeChn;
	stGetRoiCfg.u32Index = u32Index;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0246917, sizeof(stGetRoiCfg),
			  &stGetRoiCfg, "venc");
	if (s32Ret == 0)
		*pstVencRoiCfg = stGetRoiCfg.stVencRoiCfg;
	return s32Ret;
}

MI_S32 MI_VENC_SetRoiBgFrameRate(MI_VENC_CHN VeChn,
				 MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetRoiBgFrameRate_t stSetRoiBgFrameRate;

	if (pstRoiBgFrmRate == NULL)
		return 0xa0022006;
	memset(&stSetRoiBgFrameRate, 0, sizeof(stSetRoiBgFrameRate));
	stSetRoiBgFrameRate.VeChn = VeChn;
	stSetRoiBgFrameRate.pstRoiBgFrmRate = *pstRoiBgFrmRate;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x400c6918,
			  sizeof(stSetRoiBgFrameRate), &stSetRoiBgFrameRate, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetRoiBgFrameRate(MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetRoiBgFrameRate_t stGetRoiBgFrameRate;

	if (pstRoiBgFrmRate == NULL)
		return 0xa0022006;
	memset(&stGetRoiBgFrameRate, 0, sizeof(stGetRoiBgFrameRate));
	stGetRoiBgFrameRate.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc00c6919,
			  sizeof(stGetRoiBgFrameRate), &stGetRoiBgFrameRate, "venc");
	if (s32Ret == 0)
		*pstRoiBgFrmRate = stGetRoiBgFrameRate.stRoiBgFrmRate;
	return s32Ret;
}

MI_S32 MI_VENC_SetH264SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetH264SliceSplit_t stSetH264SliceSplit;

	if (pstSliceSplit == NULL)
		return 0xa0022006;
	memset(&stSetH264SliceSplit, 0, sizeof(stSetH264SliceSplit));
	stSetH264SliceSplit.VeChn = VeChn;
	stSetH264SliceSplit.stSliceSplit = *pstSliceSplit;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x400c691a,
			  sizeof(stSetH264SliceSplit), &stSetH264SliceSplit, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetH264SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetH264SliceSplit_t stGetH264SliceSplit;

	if (pstSliceSplit == NULL)
		return 0xa0022006;
	memset(&stGetH264SliceSplit, 0, sizeof(stGetH264SliceSplit));
	stGetH264SliceSplit.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc00c691b,
			  sizeof(stGetH264SliceSplit), &stGetH264SliceSplit, "venc");
	if (s32Ret == 0)
		*pstSliceSplit = stGetH264SliceSplit.stSliceSplit;
	return s32Ret;
}

MI_S32 MI_VENC_SetH264InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetH264InterPred_t stSetH264InterPred;

	if (pstH264InterPred == NULL)
		return 0xa0022006;
	memset(&stSetH264InterPred, 0, sizeof(stSetH264InterPred));
	stSetH264InterPred.VeChn = VeChn;
	stSetH264InterPred.stH264InterPred = *pstH264InterPred;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4014691c,
			  sizeof(stSetH264InterPred), &stSetH264InterPred, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetH264InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetH264InterPred_t stGetH264InterPred;

	if (pstH264InterPred == NULL)
		return 0xa0022006;
	memset(&stGetH264InterPred, 0, sizeof(stGetH264InterPred));
	stGetH264InterPred.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc014691d,
			  sizeof(stGetH264InterPred), &stGetH264InterPred, "venc");
	

	if (s32Ret == 0)
		*pstH264InterPred = stGetH264InterPred.stH264InterPred;
	return s32Ret;
}

MI_S32 MI_VENC_SetH264IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetH264IntraPred_t stSetH264IntraPred;

	if (pstH264IntraPred == NULL)
		return 0xa0022006;
	memset(&stSetH264IntraPred, 0, sizeof(stSetH264IntraPred));
	stSetH264IntraPred.VeChn = VeChn;
	stSetH264IntraPred.stH264IntraPred = *pstH264IntraPred;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4014691e,
			  sizeof(stSetH264IntraPred), &stSetH264IntraPred, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetH264IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetH264IntraPred_t stGetH264IntraPred;

	if (pstH264IntraPred == NULL)
		return 0xa0022006;
	memset(&stGetH264IntraPred, 0, sizeof(stGetH264IntraPred));
	stGetH264IntraPred.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc014691f,
			  sizeof(stGetH264IntraPred), &stGetH264IntraPred, "venc");
	if (s32Ret == 0)
		*pstH264IntraPred = stGetH264IntraPred.stH264IntraPred;
	return s32Ret;
}

MI_S32 MI_VENC_SetH264Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetH264Trans_t stSetH264Trans;

	if (pstH264Trans == NULL)
		return 0xa0022006;
	

	if (pstH264Trans->u32InterTransMode || pstH264Trans->u32IntraTransMode)
		return 0xa0022003;
	memset(&stSetH264Trans, 0, sizeof(stSetH264Trans));
	stSetH264Trans.VeChn = VeChn;
	stSetH264Trans.stH264Trans = *pstH264Trans;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40106920, sizeof(stSetH264Trans),
			  &stSetH264Trans, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetH264Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetH264Trans_t stGetH264Trans;

	if (pstH264Trans == NULL)
		return 0xa0022006;
	memset(&stGetH264Trans, 0, sizeof(stGetH264Trans));
	stGetH264Trans.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0106921,
			  sizeof(stGetH264Trans), &stGetH264Trans, "venc");
	if (s32Ret == 0)
		*pstH264Trans = stGetH264Trans.stH264Trans;
	return s32Ret;
}

MI_S32 MI_VENC_SetH264Entropy(MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetH264Entropy_t stSetH264Entropy;

	if (pstH264EntropyEnc == NULL)
		return 0xa0022006;
	memset(&stSetH264Entropy, 0, sizeof(stSetH264Entropy));
	stSetH264Entropy.VeChn = VeChn;
	stSetH264Entropy.stH264EntropyEnc = *pstH264EntropyEnc;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x400c6922,
			  sizeof(stSetH264Entropy), &stSetH264Entropy, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetH264Entropy(MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetH264Entropy_t stGetH264Entropy;

	if (pstH264EntropyEnc == NULL)
		return 0xa0022006;
	memset(&stGetH264Entropy, 0, sizeof(stGetH264Entropy));
	stGetH264Entropy.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc00c6923,
			  sizeof(stGetH264Entropy), &stGetH264Entropy, "venc");
	if (s32Ret == 0)
		*pstH264EntropyEnc = stGetH264Entropy.stH264EntropyEnc;
	return s32Ret;
}

MI_S32 MI_VENC_SetH264Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetH264Dblk_t stSetH264Dblk;

	if (pstH264Dblk == NULL)
		return 0xa0022006;
	memset(&stSetH264Dblk, 0, sizeof(stSetH264Dblk));
	stSetH264Dblk.VeChn = VeChn;
	stSetH264Dblk.stH264Dblk = *pstH264Dblk;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40106924,
			  sizeof(stSetH264Dblk), &stSetH264Dblk, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetH264Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetH264Dblk_t stGetH264Dblk;

	if (pstH264Dblk == NULL)
		return 0xa0022006;
	memset(&stGetH264Dblk, 0, sizeof(stGetH264Dblk));
	stGetH264Dblk.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0106925,
			  sizeof(stGetH264Dblk), &stGetH264Dblk, "venc");
	if (s32Ret == 0)
		*pstH264Dblk = stGetH264Dblk.stH264Dblk;
	return s32Ret;
}

MI_S32 MI_VENC_SetH264Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetH264Vui_t stSetH264Vui;

	if (pstH264Vui == NULL)
		return 0xa0022006;
	memset(&stSetH264Vui, 0, sizeof(stSetH264Vui));
	stSetH264Vui.VeChn = VeChn;
	stSetH264Vui.stH264Vui = *pstH264Vui;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40206926,
			  sizeof(stSetH264Vui), &stSetH264Vui, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetH264Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetH264Vui_t stGetH264Vui;

	if (pstH264Vui == NULL)
		return 0xa0022006;
	memset(&stGetH264Vui, 0, sizeof(stGetH264Vui));
	stGetH264Vui.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0206927, sizeof(stGetH264Vui),
			  &stGetH264Vui, "venc");
	if (s32Ret == 0)
		*pstH264Vui = stGetH264Vui.stH264Vui;
	return s32Ret;
}

MI_S32 MI_VENC_SetH265SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetH265SliceSplit_t stSetH265SliceSplit;

	if (pstSliceSplit == NULL)
		return 0xa0022006;
	memset(&stSetH265SliceSplit, 0, sizeof(stSetH265SliceSplit));
	stSetH265SliceSplit.VeChn = VeChn;
	stSetH265SliceSplit.stSliceSplit = *pstSliceSplit;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x400c6928,
			  sizeof(stSetH265SliceSplit), &stSetH265SliceSplit, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetH265SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetH265SliceSplit_t stGetH265SliceSplit;

	if (pstSliceSplit == NULL)
		return 0xa0022006;
	memset(&stGetH265SliceSplit, 0, sizeof(stGetH265SliceSplit));
	stGetH265SliceSplit.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc00c6929,
			  sizeof(stGetH265SliceSplit), &stGetH265SliceSplit, "venc");
	if (s32Ret == 0)
		*pstSliceSplit = stGetH265SliceSplit.stSliceSplit;
	return s32Ret;
}

MI_S32 MI_VENC_SetH265InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetH265InterPred_t stSetH265InterPred;

	if (pstH265InterPred == NULL)
		return 0xa0022006;
	memset(&stSetH265InterPred, 0, sizeof(stSetH265InterPred));
	stSetH265InterPred.VeChn = VeChn;
	stSetH265InterPred.stH265InterPred = *pstH265InterPred;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4024692a,
			  sizeof(stSetH265InterPred), &stSetH265InterPred, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetH265InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetH265InterPred_t stGetH265InterPred;

	if (pstH265InterPred == NULL)
		return 0xa0022006;
	memset(&stGetH265InterPred, 0, sizeof(stGetH265InterPred));
	stGetH265InterPred.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc024692b, sizeof(stGetH265InterPred),
			  &stGetH265InterPred, "venc");
	

	if (s32Ret == 0)
		*pstH265InterPred = stGetH265InterPred.stH265InterPred;
	return s32Ret;
}

MI_S32 MI_VENC_SetH265IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetH265IntraPred_t stSetH265IntraPred;

	if (pstH265IntraPred == NULL)
		return 0xa0022006;
	memset(&stSetH265IntraPred, 0, sizeof(stSetH265IntraPred));
	stSetH265IntraPred.VeChn = VeChn;
	stSetH265IntraPred.stH265IntraPred = *pstH265IntraPred;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4014692c,
			  sizeof(stSetH265IntraPred), &stSetH265IntraPred, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetH265IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetH265IntraPred_t stGetH265IntraPred;

	if (pstH265IntraPred == NULL)
		return 0xa0022006;
	memset(&stGetH265IntraPred, 0, sizeof(stGetH265IntraPred));
	stGetH265IntraPred.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc014692d,
			  sizeof(stGetH265IntraPred), &stGetH265IntraPred, "venc");
	if (s32Ret == 0)
		*pstH265IntraPred = stGetH265IntraPred.stH265IntraPred;
	return s32Ret;
}

MI_S32 MI_VENC_SetH265Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetH265Trans_t stSetH265Trans;

	if (pstH265Trans == NULL)
		return 0xa0022006;
	

	if (pstH265Trans->u32InterTransMode || pstH265Trans->u32IntraTransMode)
		return 0xa0022003;
	memset(&stSetH265Trans, 0, sizeof(stSetH265Trans));
	stSetH265Trans.VeChn = VeChn;
	stSetH265Trans.stH265Trans = *pstH265Trans;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4010692e, sizeof(stSetH265Trans),
			  &stSetH265Trans, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetH265Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetH265Trans_t stGetH265Trans;

	if (pstH265Trans == NULL)
		return 0xa0022006;
	memset(&stGetH265Trans, 0, sizeof(stGetH265Trans));
	stGetH265Trans.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc010692f,
			  sizeof(stGetH265Trans), &stGetH265Trans, "venc");
	if (s32Ret == 0)
		*pstH265Trans = stGetH265Trans.stH265Trans;
	return s32Ret;
}

MI_S32 MI_VENC_SetH265Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetH265Dblk_t stSetH265Dblk;

	if (pstH265Dblk == NULL)
		return 0xa0022006;
	memset(&stSetH265Dblk, 0, sizeof(stSetH265Dblk));
	stSetH265Dblk.VeChn = VeChn;
	stSetH265Dblk.stH265Dblk = *pstH265Dblk;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40106930,
			  sizeof(stSetH265Dblk), &stSetH265Dblk, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetH265Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetH265Dblk_t stGetH265Dblk;

	if (pstH265Dblk == NULL)
		return 0xa0022006;
	memset(&stGetH265Dblk, 0, sizeof(stGetH265Dblk));
	stGetH265Dblk.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0106931,
			  sizeof(stGetH265Dblk), &stGetH265Dblk, "venc");
	if (s32Ret == 0)
		*pstH265Dblk = stGetH265Dblk.stH265Dblk;
	return s32Ret;
}

MI_S32 MI_VENC_SetH265Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetH265Vui_t stSetH265Vui;

	if (pstH265Vui == NULL)
		return 0xa0022006;
	memset(&stSetH265Vui, 0, sizeof(stSetH265Vui));
	stSetH265Vui.VeChn = VeChn;
	stSetH265Vui.stH265Vui = *pstH265Vui;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40206932,
			  sizeof(stSetH265Vui), &stSetH265Vui, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetH265Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetH265Vui_t stGetH265Vui;

	if (pstH265Vui == NULL)
		return 0xa0022006;
	memset(&stGetH265Vui, 0, sizeof(stGetH265Vui));
	stGetH265Vui.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0206933, sizeof(stGetH265Vui),
			  &stGetH265Vui, "venc");
	if (s32Ret == 0)
		*pstH265Vui = stGetH265Vui.stH265Vui;
	return s32Ret;
}

MI_S32 MI_VENC_SetJpegParam(MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetJpegParam_t stSetJpegParam;

	if (pstJpegParam == NULL)
		return 0xa0022006;
	memset(&stSetJpegParam, 0, sizeof(stSetJpegParam));
	stSetJpegParam.VeChn = VeChn;
	stSetJpegParam.stParamJpeg = *pstJpegParam;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x408c6934,
			  sizeof(stSetJpegParam), &stSetJpegParam, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetJpegParam(MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetJpegParam_t stGetJpegParam;

	if (pstJpegParam == NULL)
		return 0xa0022006;
	memset(&stGetJpegParam, 0, sizeof(stGetJpegParam));
	stGetJpegParam.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc08c6935, sizeof(stGetJpegParam),
			  &stGetJpegParam, "venc");
	if (s32Ret == 0)
		*pstJpegParam = stGetJpegParam.stParamJpeg;
	return s32Ret;
}

MI_S32 MI_VENC_SetRcParam(MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetRcParam_t stSetRcParam;

	if (pstRcParam == NULL)
		return 0xa0022006;
	memset(&stSetRcParam, 0, sizeof(stSetRcParam));
	stSetRcParam.VeChn = VeChn;
	stSetRcParam.stRcParam = *pstRcParam;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x402c6936,
			  sizeof(stSetRcParam), &stSetRcParam, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetRcParam(MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetRcParam_t stGetRcParam;

	if (pstRcParam == NULL)
		return 0xa0022006;
	memset(&stGetRcParam, 0, sizeof(stGetRcParam));
	stGetRcParam.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc02c6937,
			  sizeof(stGetRcParam), &stGetRcParam, "venc");
	if (s32Ret == 0)
		*pstRcParam = stGetRcParam.stRcParam;
	return s32Ret;
}

MI_S32 MI_VENC_SetRefParam(MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetRefParam_t stSetRefParam;

	if (pstRefParam == NULL)
		return 0xa0022006;
	memset(&stSetRefParam, 0, sizeof(stSetRefParam));
	stSetRefParam.VeChn = VeChn;
	stSetRefParam.stRefParam = *pstRefParam;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40106938,
			  sizeof(stSetRefParam), &stSetRefParam, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetRefParam(MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetRefParam_t stGetRefParam;

	if (pstRefParam == NULL)
		return 0xa0022006;
	memset(&stGetRefParam, 0, sizeof(stGetRefParam));
	stGetRefParam.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0106939,
			  sizeof(stGetRefParam), &stGetRefParam, "venc");
	if (s32Ret == 0)
		*pstRefParam = stGetRefParam.stRefParam;
	return s32Ret;
}

MI_S32 MI_VENC_SetCrop(MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetCrop_t stSetCrop;

	if (pstCropCfg == NULL)
		return 0xa0022006;
	memset(&stSetCrop, 0, sizeof(stSetCrop));
	stSetCrop.VeChn = VeChn;
	stSetCrop.stCropCfg = *pstCropCfg;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4018693b,
			  sizeof(stSetCrop), &stSetCrop, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetCrop(MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetCrop_t stGetCrop;

	if (pstCropCfg == NULL)
		return 0xa0022006;
	memset(&stGetCrop, 0, sizeof(stGetCrop));
	stGetCrop.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc018693a, sizeof(stGetCrop),
			  &stGetCrop, "venc");
	if (s32Ret == 0)
		*pstCropCfg = stGetCrop.stCropCfg;
	return s32Ret;
}

MI_S32 MI_VENC_SetFrameLostStrategy(MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetFrameLostStrategy_t stSetFrameLostStrategy;

	if (pstFrmLostParam == NULL)
		return 0xa0022006;
	memset(&stSetFrameLostStrategy, 0, sizeof(stSetFrameLostStrategy));
	stSetFrameLostStrategy.VeChn = VeChn;
	stSetFrameLostStrategy.stFrmLostParam = *pstFrmLostParam;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4014693c,
			  sizeof(stSetFrameLostStrategy), &stSetFrameLostStrategy, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetFrameLostStrategy(MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetFrameLostStrategy_t stGetFrameLostStrategy;

	if (pstFrmLostParam == NULL)
		return 0xa0022006;
	memset(&stGetFrameLostStrategy, 0, sizeof(stGetFrameLostStrategy));
	stGetFrameLostStrategy.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc014693d,
			  sizeof(stGetFrameLostStrategy), &stGetFrameLostStrategy, "venc");
	if (s32Ret == 0)
		*pstFrmLostParam = stGetFrameLostStrategy.stFrmLostParam;
	return s32Ret;
}

MI_S32 MI_VENC_SetSuperFrameCfg(MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetSuperFrameCfg_t stSetSuperFrameCfg;

	if (pstSuperFrmParam == NULL)
		return 0xa0022006;
	memset(&stSetSuperFrameCfg, 0, sizeof(stSetSuperFrameCfg));
	stSetSuperFrameCfg.VeChn = VeChn;
	stSetSuperFrameCfg.stSuperFrmParam = *pstSuperFrmParam;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4014693e,
			  sizeof(stSetSuperFrameCfg), &stSetSuperFrameCfg, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetSuperFrameCfg(MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetSuperFrameCfg_t stGetSuperFrameCfg;

	if (pstSuperFrmParam == NULL)
		return 0xa0022006;
	memset(&stGetSuperFrameCfg, 0, sizeof(stGetSuperFrameCfg));
	stGetSuperFrameCfg.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc014693f, sizeof(stGetSuperFrameCfg),
			  &stGetSuperFrameCfg, "venc");
	if (s32Ret == 0)
		*pstSuperFrmParam = stGetSuperFrameCfg.stSuperFrmParam;
	return s32Ret;
}

MI_S32 MI_VENC_SetRcPriority(MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_SetRcPriority_t stSetRcPriority;

	if (peRcPriority == NULL)
		return 0xa0022006;
	memset(&stSetRcPriority, 0, sizeof(stSetRcPriority));
	stSetRcPriority.VeChn = VeChn;
	stSetRcPriority.eRcPriority = *peRcPriority;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086940,
			  sizeof(stSetRcPriority), &stSetRcPriority, "venc");
	return s32Ret;
}

MI_S32 MI_VENC_GetRcPriority(MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority)
{
	MI_S32 s32Ret = 0xa002201f;
	MI_VENC_GetRcPriority_t stGetRcPriority;

	if (peRcPriority == NULL)
		return 0xa0022006;
	memset(&stGetRcPriority, 0, sizeof(stGetRcPriority));
	stGetRcPriority.VeChn = VeChn;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0086941,
			  sizeof(stGetRcPriority), &stGetRcPriority, "venc");
	if (s32Ret == 0)
		*peRcPriority = stGetRcPriority.eRcPriority;
	return s32Ret;
}
