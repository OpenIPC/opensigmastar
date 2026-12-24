/*
 * libmi_iqserver.so for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
 * library, with the same exports.
 */
#include "libmi_iqserver.h"
#include <sys/time.h>
#include <sys/mman.h>
#include <sys/stat.h>

HIDDEN MI_U32 vencCaptureChn = 15;
HIDDEN pthread_t threadHdl;
MI_U16 sensor_height = 1920;
MI_U16 sensor_width = 1080;
char iqserver_data_path[32] = "/config/iqfile/";
char *ConnectPort = "9876";
char *ServerDomain = "";
MI_BOOL iqserver_allocator_mem_mode = 1;
int SleepTime = 1000;
int bExit;
MI_S32 g_vpeChn;
int g_expMode;

extern int bExit;
extern MI_U16 sensor_width;
extern MI_U16 sensor_height;

void thread_cmd_handle(void *arg)
{
	int ret = 1;
	int Sock = *(int *)arg;
	char *CmdBuf = NULL;
	MI_IQSERVER_CmdHeader_t CmdHeader;
	char *GetBuf = NULL;
	int GetLen = 0;
	MI_IQSERVER_ResCode_e ResCode = E_MI_IQSERVER_RES_OK;

	printf("[%s][%s] start \n", "macaron/iqserver_api.c", __FUNCTION__);

	if (Sock >= 0) {
		

		mst_Set_Sock_Attr(Sock, 3000, 3000, 0x2000, 0x2000);
		mst_Set_Sock_NoBlock(Sock);

		CmdBuf = (char *)malloc(0x19000);
		GetBuf = (char *)malloc(sensor_height * sensor_width * 2);
		if (CmdBuf == NULL || GetBuf == NULL) {
			printf("[%s][%s] malloc buffer failed \n", "macaron/iqserver_api.c", __FUNCTION__);
			bExit = 1;
		}

		while (!bExit) {
			ret = mst_Select(&Sock, 1, 1, 1000);
			if (ret == -1) {
				printf("[%s][%s] mst_Select failed \n", "macaron/iqserver_api.c", __FUNCTION__);
				break;
			}
			if (ret == 0 || (Sock | 0x10000) != ret)
				continue;

			int len = sizeof(CmdHeader);

			memset(&CmdHeader, 0, len);
			ret = mst_NoBlock_Recv(Sock, (char *)&CmdHeader, len, len);
			if (ret <= 0) {
				printf("[%s][%s] sock colse:ret=%d \n", "macaron/iqserver_api.c", __FUNCTION__, ret);
				break;
			}
			if (ret != len) {
				printf("[%s][%s] sock ret(%d)!=len(%d) \n", "macaron/iqserver_api.c", __FUNCTION__, ret, len);
				continue;
			}
			if (CmdHeader.CmdLen <= 1) {
				SendResponseHeader(Sock, E_MI_IQSERVER_RES_ERROR, 0);
				continue;
			}
			

			if (CmdHeader.CmdLen > 0x19000) {
				printf("[%s][%s] command too long(%u) \n", "macaron/iqserver_api.c", __FUNCTION__,
				       CmdHeader.CmdLen);
				SendResponseHeader(Sock, E_MI_IQSERVER_RES_ERROR, 0);
				break;
			}

			ret = mst_NoBlock_Recv(Sock, CmdBuf, CmdHeader.CmdLen, CmdHeader.CmdLen);
			if (ret != CmdHeader.CmdLen) {
				printf("[%s][%s] receive error ret(%d)!=len(%d) \n", "macaron/iqserver_api.c", __FUNCTION__,
				       ret, CmdHeader.CmdLen);
				SendResponseHeader(Sock, E_MI_IQSERVER_RES_ERROR, 0);
				continue;
			}

			ret = MI_IQSERVER_ProcessCmd(CmdHeader, CmdBuf, CmdHeader.CmdLen, &GetBuf, &GetLen);
			if (ret != 0) {
				printf("[%s][%s] Parse Command error ret = 0x%x\n", "macaron/iqserver_api.c", __FUNCTION__, ret);
				SendResponseHeader(Sock, E_MI_IQSERVER_RES_ERROR, 0);
				continue;
			}

			ret = SendResponseHeader(Sock, ResCode, GetLen);
			if (ret == 0 && GetLen > 0) {
				ret = SendResponseData(Sock, (MI_U8 *)GetBuf, GetLen);
				printf("[%s][%s] send data ret = %d\n", "macaron/iqserver_api.c", __FUNCTION__, ret);
			}
		}

		if (CmdBuf != NULL)
			free(CmdBuf);
		if (GetBuf != NULL)
			free(GetBuf);
		mst_Sock_Close(Sock);
		printf("[%s][%s] end \n", "macaron/iqserver_api.c", __FUNCTION__);
	}
}

extern int bExit;

void thread_listen_handle(void)
{
	int ret;
	int hConnSock;
	int hListenSock;
	struct sockaddr_in addr;
	pthread_t threadConn;

	printf("[%s][%s] start \n", "macaron/iqserver_api.c", __func__);

	ret = -1;
	hConnSock = 0;
	hListenSock = 0;

	while (!bExit) {
		if (hListenSock <= 0) {
			hListenSock = mst_ListenSockCreate(0, 9876);
			if (hListenSock <= 0) {
				printf("[%s][%s] create listen port failed \n", "macaron/iqserver_api.c", __func__);
				return;
			}
		}

		ret = mst_Select(&hListenSock, 1, 1, 1000);
		if (ret == -1) {
			printf("[%s][%s] mst_Select failed,%s \n", "macaron/iqserver_api.c", __func__, strerror(errno));
			mst_Sock_Close(hListenSock);
			

			hListenSock = 0;
			continue;
		}
		if (ret == 0 || (hListenSock | 0x10000) != ret)
			continue;

		int len = sizeof(addr);

		hConnSock = mst_Sock_Accept(hListenSock, (struct sockaddr *)&addr, &len);
		if (hConnSock < 0) {
			printf("[%s][%s] accept failed,%s \n", "macaron/iqserver_api.c", __func__, strerror(errno));
			continue;
		}

		

		if (pthread_create(&threadConn, NULL, (void *(*)(void *))thread_cmd_handle, &hConnSock) != 0) {
			printf("[%s][%s] create thread failed \n", "macaron/iqserver_api.c", __func__);
			mst_Sock_Close(hConnSock);
			continue;
		}
		pthread_join(threadConn, NULL);
	}

	mst_Sock_Close(hListenSock);
	printf("[%s][%s] end \n", "macaron/iqserver_api.c", __func__);
}

extern int bExit;
extern char *ServerDomain;
extern char *ConnectPort;

void thread_connect_handle(void)
{
	printf("[%s][%s] start \n", "macaron/iqserver_api.c", __func__);

	int ret = -1;
	int hConnSock = 0;
	char *ServerSend = "LinkFromIQServer";
	char *ReturnHead = "your ID:";
	char ServerReturn[16];
	char CharID[8];
	int ID;
	pthread_t threadConn;

	while (!bExit) {
		hConnSock = mst_ConnectSockCreate(ServerDomain, ConnectPort);
		if (hConnSock <= 0) {
			printf("[%s][%s] create connect port failed \n", "macaron/iqserver_api.c", __func__);
			return;
		}

		ret = mst_Select(&hConnSock, 1, 2, 1000);
		if (ret == -1) {
			printf("[%s][%s] mst_Select failed,%s \n", "macaron/iqserver_api.c", __func__, strerror(errno));
			mst_Sock_Close(hConnSock);
			continue;
		}
		

		if (ret == 0 || (hConnSock | 0x20000) != ret) {
			mst_Sock_Close(hConnSock);
			continue;
		}

		ret = mst_NoBlock_Send(hConnSock, ServerSend, strlen(ServerSend));
		if (ret != strlen(ServerSend)) {
			printf("[%s][%s] mst_NoBlock_Send failed \n", "macaron/iqserver_api.c", __func__);
			mst_Sock_Close(hConnSock);
			continue;
		}

		memset(ServerReturn, 0, sizeof(ServerReturn));
		ret = mst_NoBlock_Recv(hConnSock, ServerReturn, sizeof(ServerReturn), strlen(ReturnHead) + 4);
		if (ret <= 0) {
			printf("[%s][%s] mst_NoBlock_Recv failed \n", "macaron/iqserver_api.c", __func__);
			mst_Sock_Close(hConnSock);
			continue;
		}
		if (ret != strlen(ReturnHead) + 4) {
			printf("[%s][%s] Recv lenth is not match :%d\n", "macaron/iqserver_api.c", __func__, ret);
			mst_Sock_Close(hConnSock);
			continue;
		}

		strcpy(CharID, ServerReturn + strlen(ReturnHead));
		ID = atoi(CharID);
		if (ID == 0) {
			printf("[%s][%s] CharID is not match :%s\n", "macaron/iqserver_api.c", __func__, CharID);
			mst_Sock_Close(hConnSock);
			continue;
		}
		printf("ID:%d\n", ID);

		

		if (pthread_create(&threadConn, NULL, (void *(*)(void *))thread_cmd_handle, &hConnSock) != 0) {
			printf("[%s][%s] create thread failed \n", "macaron/iqserver_api.c", __func__);
			mst_Sock_Close(hConnSock);
			continue;
		}
		pthread_join(threadConn, NULL);
	}

	

	printf("[%s][%s] end \n", "macaron/iqserver_api.c", __func__);
}

#ifndef R_OK
#define R_OK 4
#endif

extern char iqserver_data_path[32];

MI_S32 MI_IQSERVER_SetDataPath(char *path)
{
	

	if (path == NULL || strlen(path) > sizeof(iqserver_data_path) - 2) {
		printf("[%s] SetDataPath failed, path:%s\n", __FUNCTION__, path ? path : "(null)");
		return 1;
	}
	sprintf(iqserver_data_path, "%s/", path);
	if (access(iqserver_data_path, R_OK) != 0) {
		printf("[%s] SetDataPath failed, path:%s\n", __FUNCTION__, iqserver_data_path);
		return 1;
	}
	return 0;
}

extern MI_U16 sensor_width;
extern MI_U16 sensor_height;
extern MI_S32 g_vpeChn;
extern int g_expMode;

MI_S32 MI_IQSERVER_Open(MI_U16 width, MI_U16 height, MI_S32 vpeChn)
{
	MI_S32 s32Ret = -1;
	MI_SNR_PlaneInfo_t stSnrPlane0Info;

	sensor_width = width;
	sensor_height = height;
	g_vpeChn = vpeChn;
	g_expMode = 0;

	memset(&stSnrPlane0Info, 0, sizeof(stSnrPlane0Info));
	s32Ret = MI_SNR_GetPlaneInfo(E_MI_SNR_PAD_ID_0, 0, &stSnrPlane0Info);
	if (s32Ret == 0) {
		sensor_width = stSnrPlane0Info.stCapRect.u16Width;
		sensor_height = stSnrPlane0Info.stCapRect.u16Height;
		printf("[%s] sensor width:%u, height:%u\n", __FUNCTION__, sensor_width, sensor_height);
	}

	

	if (pthread_create(&threadHdl, NULL, (void *(*)(void *))thread_listen_handle, NULL) != 0)
		return -1;
	pthread_setname_np(threadHdl, "IQSERVER_LISTEN");
	return 0;
}

extern int bExit;

MI_S32 MI_IQSERVER_Close(void)
{
	bExit = 1;
	pthread_join(threadHdl, NULL);
	return 0;
}

extern MI_BOOL iqserver_allocator_mem_mode;

void *MI_IQSERVER_pAllocDmaBuffer(const char *pName, MI_U32 nReqSize, MI_U32 *pPhysAddr, MI_U32 *pMiuAddr, MI_U8 bCache)
{
	int s32Ret = 0;
	MI_U64 u64PhyAddr;
	void *pVirtAddr;

	

	pVirtAddr = NULL;

	if (iqserver_allocator_mem_mode) {
		s32Ret = MI_SYS_MMA_Alloc(NULL, nReqSize, &u64PhyAddr);
		if (s32Ret != 0) {
			printf("MI_SYS_MMA_Alloc failed\n");
			return NULL;
		}
		*pMiuAddr = u64PhyAddr;
		*pPhysAddr = *pMiuAddr + 0x20000000;
		s32Ret = MI_SYS_Mmap(u64PhyAddr, nReqSize, &pVirtAddr, bCache);
		if (s32Ret != 0) {
			MI_SYS_MMA_Free(u64PhyAddr);
			printf("MI_SYS_Mmap failed\n");
			return NULL;
		}
		printf("%s, size:%d, cached:%d\n", __FUNCTION__, (int)nReqSize, (int)bCache);
		printf("[MI_SYS] MIU addr = 0x%X\n", *pMiuAddr);
		printf("[MI_SYS] Phys addr = 0x%X\n", *pPhysAddr);
		printf("[MI_SYS] Vir addr=0x%X\n", (MI_U32)pVirtAddr);
	}
	return pVirtAddr;
}

extern MI_U8 iqserver_allocator_mem_mode;

int MI_IQSERVER_FreeDmaBuffer(const char *pName, MI_U32 u32MiuAddr, void *pVirtAddr, MI_U32 u32FreeSize)
{
	if (iqserver_allocator_mem_mode != 0) {
		MI_SYS_Munmap(pVirtAddr, u32FreeSize);
		MI_SYS_MMA_Free(u32MiuAddr);
		printf("%s, size:%d\n", __FUNCTION__, (int)u32FreeSize);
		printf("[MI_SYS] MIU addr = 0x%X\n", u32MiuAddr);
		printf("[MI_SYS] Vir addr=0x%X\n", (unsigned int)pVirtAddr);
	}
	return 0;
}

int MI_IQSERVER_GetVpeOutput(MI_U32 vpeChn, char **GetBuf, int *GetLen)
{
	MI_SYS_ChnPort_t stChnPort;
	MI_SYS_BufInfo_t stBufInfo;
	MI_SYS_BUF_HANDLE hHandle = 0;
	int ret = -1;
	int TryTimes = 20;
	MI_VIF_ChnPortAttr_t stVifChnPortAttr;
	MI_VPE_PortMode_t stVpePortMode;

	memset(&stVpePortMode, 0, sizeof(stVpePortMode));
	memset(&stVifChnPortAttr, 0, sizeof(stVifChnPortAttr));

	MI_VPE_GetPortMode(0, 0, &stVpePortMode);
	if (stVpePortMode.u16Width == 0 && stVpePortMode.u16Height == 0) {
		MI_VIF_GetChnPortAttr(0, 0, &stVifChnPortAttr);
		stVpePortMode.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
		stVpePortMode.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
		stVpePortMode.u16Width = stVifChnPortAttr.stDestSize.u16Width;
		stVpePortMode.u16Height = stVifChnPortAttr.stDestSize.u16Height;
		printf("[%s] MI_VPE_SetPortMode  VpePortId = %d, u16Width= %u, u16Height = %u, ePixelFormat = %d\n",
		       __FUNCTION__, 0, stVpePortMode.u16Width, stVpePortMode.u16Height, stVpePortMode.ePixelFormat);
		MI_VPE_SetPortMode(0, 0, &stVpePortMode);

		MI_SYS_WindowRect_t stPortCrop;

		stPortCrop.u16X = 0;
		stPortCrop.u16Y = 0;
		stPortCrop.u16Width = stVifChnPortAttr.stDestSize.u16Width;
		stPortCrop.u16Height = stVifChnPortAttr.stDestSize.u16Height;
		MI_VPE_SetPortCrop(0, 0, &stPortCrop);
		MI_VPE_EnablePort(0, 0);
	}

	memset(&stChnPort, 0, sizeof(stChnPort));
	stChnPort.eModId = E_MI_MODULE_ID_VPE;
	stChnPort.u32ChnId = vpeChn;
	stChnPort.u32DevId = 0;
	stChnPort.u32PortId = 0;
	MI_SYS_SetChnOutputPortDepth(&stChnPort, 1, 4);

	memset(&stBufInfo, 0, sizeof(stBufInfo));
	while (TryTimes--) {
		ret = MI_SYS_ChnOutputPortGetBuf(&stChnPort, &stBufInfo, &hHandle);
		if (ret == 0) {
			if (hHandle == 0) {
				printf("%s NULL output port buffer handle.\n", __FUNCTION__);
				continue;
			}
			if (stBufInfo.stFrameData.pVirAddr[0] == NULL) {
				printf("%s unable to read buffer. Addr is NULL\n", __FUNCTION__);
			} else if (stBufInfo.stFrameData.u32BufSize == 0) {
				printf("%s unable to read buffer. buffer size is 0\n", __FUNCTION__);
			} else {
				int size = stBufInfo.stFrameData.u32BufSize;

				if (*GetLen < size) {
					free(*GetBuf);
					*GetBuf = (char *)malloc(size);
					if (*GetBuf == NULL) {
						printf("[%s][%s] realloc GetBuf failed \n", "macaron/iqserver_cmd_handle.c", __FUNCTION__);
						ret = -1;
					}
				}
				if (*GetBuf != NULL) {
					*GetLen = size;
					__builtin_memcpy(*GetBuf, stBufInfo.stFrameData.pVirAddr[0], size);
					printf("Vpe Output size:%d\n", size);
					ret = 0;
				}
			}
			MI_SYS_ChnOutputPortPutBuf(hHandle);
			break;
		}
		usleep(10000);
	}

	return ret;
}

int MI_IQSERVER_GetIspOutput(MI_U32 vpeChn, char **GetBuf, int *GetLen)
{
	MI_U32 u32PhysAddr = 0;
	MI_U32 u32MiuAddr = 0;
	MI_U32 u32isp_out_image_count = 0;
	MI_U32 u32timeout = 0;
	int ret = -1;
	CameraRawStoreNode_e eNode = eRawStoreNode_ISPOUT;
	MI_U32 buffersize;
	void *virt_addr;
	CusImageResolution_t timage_resolution;
	CusISPOutImage_t tisp_out_image;

	

	memset(&timage_resolution, 0, sizeof(timage_resolution));
	timage_resolution.u32Node = eNode;
	MI_ISP_CUS3A_GetImageResolution(vpeChn, &timage_resolution);
	printf("Image width=%d, height=%d\n", timage_resolution.u32image_width, timage_resolution.u32image_height);
	buffersize = timage_resolution.u32image_width * timage_resolution.u32image_height * 2;

	if (buffersize == 0) {
		printf("Error! Buffer size is 0.\n");
	} else {
		virt_addr = MI_IQSERVER_pAllocDmaBuffer("ISP_OUT", buffersize, &u32PhysAddr, &u32MiuAddr, 0);
		

		if (virt_addr == NULL) {
			printf("Error! Allocate buffer Error!!!\n");
			return ret;
		}
		tisp_out_image.u32enable = 1;
		tisp_out_image.u32image_width = timage_resolution.u32image_width;
		tisp_out_image.u32image_height = timage_resolution.u32image_height;
		tisp_out_image.u32physical_address = u32PhysAddr;
		tisp_out_image.u32Node = eNode;
		MI_ISP_CUS3A_EnableISPOutImage(vpeChn, &tisp_out_image);

		u32timeout = 100;
		do {
			usleep(10000);
			MI_ISP_CUS3A_GetISPOutImageCount(vpeChn, &u32isp_out_image_count);
		} while (u32isp_out_image_count <= 1 && --u32timeout);
		printf("ISP out image count:%d, time:%d ms.\n", u32isp_out_image_count, (100 - u32timeout) * 10);

		tisp_out_image.u32enable = 0;
		MI_ISP_CUS3A_EnableISPOutImage(vpeChn, &tisp_out_image);

		if (*GetLen < buffersize) {
			free(*GetBuf);
			*GetBuf = (char *)malloc(buffersize);
			if (*GetBuf == NULL) {
				printf("[%s][%s] realloc GetBuf failed \n", "macaron/iqserver_cmd_handle.c", __FUNCTION__);
				ret = -1;
			}
		}

		

		if (*GetBuf != NULL) {
			*GetLen = buffersize;
			memcpy(*GetBuf, virt_addr, buffersize);
			printf("Isp Output size:%d\n", buffersize);
			ret = 0;
		}

		MI_IQSERVER_FreeDmaBuffer("ISP_OUT", u32MiuAddr, virt_addr, buffersize);
	}

	return ret;
}

int MI_IQSERVER_GetJpeg(MI_U32 vpeChn, char **GetBuf, int *GetLen)
{
	int ret = -1;
	int TryTimes = 20;
	MI_VENC_Stream_t stStream;
	

	MI_U64 stPack[0x88 / sizeof(MI_U64)];
	MI_VENC_ChnAttr_t stChnAttr;
	MI_U32 u32DevId = 0;
	MI_VPE_PortMode_t stVpePortMode;
	MI_SYS_ChnPort_t stVpeChnPort;
	MI_SYS_ChnPort_t stVencChnPort;
	MI_VIF_ChnPortAttr_t stVifChnPortAttr;
	MI_VPE_PortMode_t stVpeMode;

	memset(&stVpeMode, 0, sizeof(stVpeMode));
	memset(&stVifChnPortAttr, 0, sizeof(stVifChnPortAttr));

	MI_VPE_GetPortMode(0, 0, &stVpeMode);
	if (stVpeMode.u16Width == 0 && stVpeMode.u16Height == 0) {
		MI_VIF_GetChnPortAttr(0, 0, &stVifChnPortAttr);
		stVpeMode.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
		stVpeMode.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
		stVpeMode.u16Width = stVifChnPortAttr.stDestSize.u16Width;
		stVpeMode.u16Height = stVifChnPortAttr.stDestSize.u16Height;
		printf("[%s] MI_VPE_SetPortMode  VpePortId = %d, u16Width= %u, u16Height = %u, ePixelFormat = %d\n",
		       __FUNCTION__, 0, stVpeMode.u16Width, stVpeMode.u16Height, stVpeMode.ePixelFormat);
		MI_VPE_SetPortMode(0, 0, &stVpeMode);

		MI_SYS_WindowRect_t stPortCrop;

		stPortCrop.u16X = 0;
		stPortCrop.u16Y = 0;
		stPortCrop.u16Width = stVifChnPortAttr.stDestSize.u16Width;
		stPortCrop.u16Height = stVifChnPortAttr.stDestSize.u16Height;
		MI_VPE_SetPortCrop(0, 0, &stPortCrop);
		MI_VPE_EnablePort(0, 0);
	}

	memset(&stVpePortMode, 0, sizeof(stVpePortMode));
	MI_VPE_GetPortMode(vpeChn, 0, &stVpePortMode);

	memset(&stStream, 0, sizeof(stStream));
	memset(&stChnAttr, 0, sizeof(stChnAttr));
	stChnAttr.stVeAttr.eType = E_MI_VENC_MODTYPE_JPEGE;
	stChnAttr.stVeAttr.stAttrJpeg.u32PicWidth = stVpePortMode.u16Width;
	stChnAttr.stVeAttr.stAttrJpeg.u32PicHeight = stVpePortMode.u16Height;
	stChnAttr.stVeAttr.stAttrJpeg.u32MaxPicWidth = stVpePortMode.u16Width;
	stChnAttr.stVeAttr.stAttrJpeg.u32MaxPicHeight = stVpePortMode.u16Height;
	stChnAttr.stVeAttr.stAttrJpeg.bByFrame = 1;
	
	stChnAttr.stRcAttr.eRcMode = (MI_VENC_RcMode_e)6;
	stChnAttr.stRcAttr.stAttrMjpegFixQp.u32Qfactor = 90;
	stChnAttr.stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateNum = 30;
	stChnAttr.stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateDen = 1;
	MI_VENC_CreateChn(vencCaptureChn, &stChnAttr);
	MI_VENC_GetChnDevid(vencCaptureChn, &u32DevId);

	memset(&stVpeChnPort, 0, sizeof(stVpeChnPort));
	memset(&stVencChnPort, 0, sizeof(stVencChnPort));
	stVpeChnPort.eModId = E_MI_MODULE_ID_VPE;
	stVpeChnPort.u32ChnId = vpeChn;
	stVpeChnPort.u32DevId = 0;
	stVpeChnPort.u32PortId = 0;
	stVencChnPort.eModId = E_MI_MODULE_ID_VENC;
	stVencChnPort.u32ChnId = vencCaptureChn;
	stVencChnPort.u32DevId = u32DevId;
	stVencChnPort.u32PortId = 0;
	printf("vpe port=%d\n", 0);
	ret = MI_SYS_BindChnPort2(&stVpeChnPort, &stVencChnPort, 30, 30, E_MI_SYS_BIND_TYPE_FRAME_BASE, 0);
	printf("bind2 ret = 0x%x\n", ret);
	MI_VENC_StartRecvPic(vencCaptureChn);

	while (TryTimes--) {
		memset(stPack, 0, sizeof(stPack));
		stStream.pstPack = (MI_VENC_Pack_t *)stPack;
		stStream.u32PackCount = 1;
		ret = MI_VENC_GetStream(vencCaptureChn, &stStream, 40);
		if (ret == 0) {
			if (stStream.pstPack->u32Len == 0) {
				printf("%s unable to read buffer. buffer size is 0\n", __FUNCTION__);
			} else {
				int size = stStream.pstPack->u32Len;

				if (*GetLen < size) {
					free(*GetBuf);
					*GetBuf = (char *)malloc(size);
					if (*GetBuf == NULL) {
						printf("[%s][%s] realloc GetBuf failed \n", "macaron/iqserver_cmd_handle.c", __FUNCTION__);
						ret = -1;
					}
				}
				if (*GetBuf != NULL) {
					*GetLen = size;
					__builtin_memcpy(*GetBuf, stStream.pstPack->pu8Addr, size);
					printf("JPEG size:%d\n", size);
					ret = 0;
				}
			}
			ret = MI_VENC_ReleaseStream(vencCaptureChn, &stStream);
			printf("release ret = 0x%x\n", ret);
			break;
		}
		usleep(10000);
	}

	ret = MI_VENC_StopRecvPic(vencCaptureChn);
	printf("stop ret = 0x%x\n", ret);
	ret = MI_SYS_UnBindChnPort(&stVpeChnPort, &stVencChnPort);
	printf("unbind ret = 0x%x\n", ret);
	MI_VENC_DestroyChn(vencCaptureChn);
	

	if (*GetLen == 0)
		ret = -1;
	return ret;
}

extern int g_expMode;

int MI_IQSERVER_GetCameraMode(char *CmdBuf, MI_U32 CmdLen, char *GetBuf, int *GetLen)
{
	int ret = 0;
	int *CmdData = (int *)CmdBuf;
	MI_BOOL hdrMode;

	

	hdrMode = 0;

	printf("[%s][%s] start \n", "macaron/iqserver_cmd_handle.c", __FUNCTION__);

	if (CmdBuf == NULL || GetBuf == NULL)
		return ret;

	if (*CmdData < 0 || *CmdData > 0) {
		printf("[%s][%s] Error parameter mode failed \n", "macaron/iqserver_cmd_handle.c", __FUNCTION__);
		return ret;
	}

	if (*CmdData == 0) {
		MI_SNR_GetPlaneMode(E_MI_SNR_PAD_ID_0, &hdrMode);
		printf("[%s] hdrMode:%d\n", __FUNCTION__, hdrMode);
		*(MI_BOOL *)GetBuf = hdrMode;
		*GetLen = 1;
		if (hdrMode)
			g_expMode = 1;
		else
			g_expMode = 0;
	}

	printf("[%s][%s] end \n", "macaron/iqserver_cmd_handle.c", __FUNCTION__);
	return ret;
}

extern int g_expMode;

void MI_IQSERVER_EnableVif(MI_BOOL hdrMode)
{
	MI_U32 u32CapWidth = 0;
	MI_U32 u32CapHeight = 0;
	MI_VIF_FrameRate_e eFrameRate = E_MI_VIF_FRAMERATE_FULL;
	MI_VIF_DEV vifDev = 2;
	MI_VIF_CHN vifChn = 8;
	MI_SYS_PixelFormat_e ePixFormat;
	MI_SNR_PADInfo_t stPad0Info;
	MI_SNR_PlaneInfo_t stSnrPlane0Info;
	MI_VIF_Dev2SnrPadMuxCfg_t stVifDevMap[4];
	MI_VIF_DevAttr_t stDevAttr;
	MI_VIF_ChnPortAttr_t stChnPortAttr;
	MI_SYS_ChnPort_t stChnPort;

	MI_SNR_GetPadInfo(E_MI_SNR_PAD_ID_0, &stPad0Info);
	MI_SNR_GetPlaneInfo(E_MI_SNR_PAD_ID_0, 0, &stSnrPlane0Info);
	u32CapWidth = stSnrPlane0Info.stCapRect.u16Width;
	u32CapHeight = stSnrPlane0Info.stCapRect.u16Height;
	eFrameRate = E_MI_VIF_FRAMERATE_FULL;
	
	ePixFormat = (MI_SYS_PixelFormat_e)(16 + stSnrPlane0Info.ePixPrecision * E_MI_SYS_PIXEL_BAYERID_MAX +
					    stSnrPlane0Info.eBayerId);

	memset(stVifDevMap, 0xff, sizeof(stVifDevMap));
	if (hdrMode) {
		stVifDevMap[0].eSensorPadID = E_MI_VIF_SNRPAD_ID_0;
		stVifDevMap[0].u32PlaneID = 1;
		stVifDevMap[1].eSensorPadID = E_MI_VIF_SNRPAD_ID_0;
		stVifDevMap[1].u32PlaneID = 0;
		stVifDevMap[2].eSensorPadID = E_MI_VIF_SNRPAD_ID_0;
		stVifDevMap[2].u32PlaneID = g_expMode;
		g_expMode ^= 1;
	} else {
		stVifDevMap[0].eSensorPadID = E_MI_VIF_SNRPAD_ID_0;
		stVifDevMap[0].u32PlaneID = 0xff;
		stVifDevMap[2].eSensorPadID = E_MI_VIF_SNRPAD_ID_0;
		stVifDevMap[2].u32PlaneID = 0xff;
	}
	MI_VIF_SetDev2SnrPadMux(stVifDevMap, 4);

	memset(&stDevAttr, 0, sizeof(stDevAttr));
	stDevAttr.eIntfMode = stPad0Info.eIntfMode;
	stDevAttr.eWorkMode = E_MI_VIF_WORK_MODE_RGB_FRAMEMODE;
	stDevAttr.eHDRType = E_MI_VIF_HDR_TYPE_OFF;
	if (stDevAttr.eIntfMode == E_MI_VIF_MODE_BT656)
		stDevAttr.eClkEdge = stPad0Info.unIntfAttr.stBt656Attr.eClkEdge;
	else
		stDevAttr.eClkEdge = E_MI_VIF_CLK_EDGE_DOUBLE;
	if (stDevAttr.eIntfMode == E_MI_VIF_MODE_MIPI)
		stDevAttr.eDataSeq = stPad0Info.unIntfAttr.stMipiAttr.eDataYUVOrder;
	else
		stDevAttr.eDataSeq = E_MI_VIF_INPUT_DATA_YUYV;
	if (stDevAttr.eIntfMode == E_MI_VIF_MODE_BT656)
		stDevAttr.stSyncAttr = stPad0Info.unIntfAttr.stBt656Attr.stSyncAttr;
	stDevAttr.eBitOrder = E_MI_VIF_BITORDER_NORMAL;
	MI_VIF_SetDevAttr(vifDev, &stDevAttr);
	MI_VIF_EnableDev(vifDev);

	memset(&stChnPortAttr, 0, sizeof(stChnPortAttr));
	stChnPortAttr.stCapRect.u16X = 0;
	stChnPortAttr.stCapRect.u16Y = 0;
	stChnPortAttr.stCapRect.u16Width = u32CapWidth;
	stChnPortAttr.stCapRect.u16Height = u32CapHeight;
	stChnPortAttr.stDestSize.u16Width = u32CapWidth;
	stChnPortAttr.stDestSize.u16Height = u32CapHeight;
	stChnPortAttr.eCapSel = E_MI_SYS_FIELDTYPE_BOTH;
	stChnPortAttr.eScanMode = 0;
	stChnPortAttr.ePixFormat = ePixFormat;
	stChnPortAttr.eFrameRate = eFrameRate;
	MI_VIF_SetChnPortAttr(vifChn, 0, &stChnPortAttr);

	memset(&stChnPort, 0, sizeof(stChnPort));
	stChnPort.eModId = E_MI_MODULE_ID_VIF;
	stChnPort.u32DevId = 0;
	stChnPort.u32ChnId = vifChn;
	stChnPort.u32PortId = 0;
	MI_SYS_SetChnOutputPortDepth(&stChnPort, 2, 6);
	MI_VIF_EnableChnPort(vifChn, 0);
	printf("[%s][%s] end \n", "macaron/iqserver_cmd_handle.c", __FUNCTION__);
}

void MI_IQSERVER_DisableVif(void)
{
	MI_VIF_DEV vifDev = 2;
	MI_VIF_CHN vifChn = 8;
	MI_VIF_DisableChnPort(vifChn, 0);
	MI_VIF_DisableDev(vifDev);
	printf("[%s][%s] end \n", "macaron/iqserver_cmd_handle.c", "MI_IQSERVER_DisableVif");
}

int MI_IQSERVER_GetSensorRawData(char **GetBuf, int *GetLen)
{
	int ret = -1;
	int count = 30;
	MI_S32 s32Ret = 0;
	MI_BOOL hdrMode = 0;
	MI_SYS_ChnPort_t stChnPort;
	MI_SYS_BufInfo_t stBufInfo;
	MI_SYS_BUF_HANDLE hHandle;

	MI_SNR_GetPlaneMode(E_MI_SNR_PAD_ID_0, &hdrMode);
	MI_IQSERVER_EnableVif(hdrMode);

	memset(&stChnPort, 0, sizeof(stChnPort));
	stChnPort.eModId = E_MI_MODULE_ID_VIF;
	stChnPort.u32DevId = 0;
	stChnPort.u32ChnId = 8;
	stChnPort.u32PortId = 0;

	while (count--) {
		s32Ret = MI_SYS_ChnOutputPortGetBuf(&stChnPort, &stBufInfo, &hHandle);
		if (s32Ret == 0) {
			int size = stBufInfo.stFrameData.u32BufSize;

			if (*GetLen < size) {
				free(*GetBuf);
				*GetBuf = (char *)malloc(size);
				if (*GetBuf == NULL) {
					printf("[%s][%s] realloc GetBuf failed \n", "macaron/iqserver_cmd_handle.c", __FUNCTION__);
					ret = -1;
				}
			}
			if (*GetBuf != NULL) {
				*GetLen = size;
				memcpy(*GetBuf, stBufInfo.stFrameData.pVirAddr[0], size);
			}
			printf("[%s] size:%d, raw width:%d, height:%d\n", __FUNCTION__, size,
			       stBufInfo.stFrameData.u16Width, stBufInfo.stFrameData.u16Height);
			MI_SYS_ChnOutputPortPutBuf(hHandle);
			
			if (*GetBuf != NULL)
				ret = 0;
			break;
		}
		usleep(10000);
	}

	if (count <= 0)
		printf("[%s] err:%x\n", __FUNCTION__, s32Ret);

	MI_IQSERVER_DisableVif();
	printf("[%s][%s] end \n", "macaron/iqserver_cmd_handle.c", __FUNCTION__);
	return ret;
}

void Convert12BitsTo16Bits(unsigned char *pInbuf, unsigned short *pOutbuf, unsigned long *pu32InSize, unsigned long *pu32OutSize)
{
	pOutbuf[0] = ((pInbuf[0] << 4) & 0xff0) + ((pInbuf[1] << 12) & 0xf000);
	pOutbuf[1] = (pInbuf[1] & 0xf0) + ((pInbuf[2] << 8) & 0xff00);
	pOutbuf[2] = ((pInbuf[3] << 4) & 0xff0) + ((pInbuf[4] << 12) & 0xf000);
	pOutbuf[3] = (pInbuf[4] & 0xf0) + ((pInbuf[5] << 8) & 0xff00);
	*pu32InSize = 6;
	*pu32OutSize = 4;
}

void Convert10BitsTo16Bits(unsigned char *pInbuf, unsigned short *pOutbuf, unsigned long *pu32InSize, unsigned long *pu32OutSize)
{
	pOutbuf[0] = ((pInbuf[0] << 6) & 0x3fc0) + ((pInbuf[1] << 14) & 0xc000);
	pOutbuf[1] = ((pInbuf[1] << 4) & 0xfc0) + ((pInbuf[2] << 12) & 0xf000);
	pOutbuf[2] = ((pInbuf[2] << 2) & 0x3c0) + ((pInbuf[3] << 10) & 0xfc00);
	pOutbuf[3] = (pInbuf[3] & 0xc0) + ((pInbuf[4] << 8) & 0xff00);
	*pu32InSize = 5;
	*pu32OutSize = 4;
}

void Convert8BitsTo16Bits(unsigned char *pInbuf, unsigned short *pOutbuf, unsigned long *pu32InSize, unsigned long *pu32OutSize)
{
	pOutbuf[0] = (pInbuf[0] << 8) & 0xffff;
	pOutbuf[1] = (pInbuf[1] << 8) & 0xffff;
	pOutbuf[2] = (pInbuf[2] << 8) & 0xffff;
	pOutbuf[3] = (pInbuf[3] << 8) & 0xffff;
	*pu32InSize = 4;
	*pu32OutSize = 4;
}

void ConvertOneLineTo16Bits(unsigned char *pbufin, unsigned short *pbufout, unsigned long ulinbufsize, unsigned long uloutbufsize, unsigned short usbitwidth)
{
	unsigned long u32InSize;
	unsigned long u32OutSize;
	unsigned long InCnt;
	unsigned long OutCnt;

	memset(pbufout, 0, uloutbufsize);
	for (InCnt = 0, OutCnt = 0; InCnt < ulinbufsize && OutCnt < uloutbufsize;) {
		if (usbitwidth == 12)
			Convert12BitsTo16Bits(pbufin, pbufout, &u32InSize, &u32OutSize);
		else if (usbitwidth == 10)
			Convert10BitsTo16Bits(pbufin, pbufout, &u32InSize, &u32OutSize);
		else if (usbitwidth == 8)
			Convert8BitsTo16Bits(pbufin, pbufout, &u32InSize, &u32OutSize);
		pbufin += u32InSize;
		pbufout += u32OutSize;
		InCnt += u32InSize;
		OutCnt += u32OutSize;
	}
}

void ConvertRawImageTo16Bits(void *pBufin, void *pBufout, unsigned long u32Width, unsigned long u32Height, unsigned long u32BitDepth)
{
	unsigned char *pbufin;
	unsigned short *pbufout;
	unsigned long buf_size_in;
	unsigned long linecnt = 0;
	unsigned short bitwidth = 0;
	unsigned long buf_size_out;

	if (u32BitDepth == 0) {
		buf_size_in = (u32Width + 15) / 16 * 16;
		bitwidth = 8;
	} else if (u32BitDepth == 1) {
		buf_size_in = (u32Width + 63) / 64 * 64 * 10 / 8;
		bitwidth = 10;
	} else if (u32BitDepth == 3) {
		buf_size_in = (u32Width + 31) / 32 * 32 * 12 / 8;
		bitwidth = 12;
	} else {
		printf("Error! Don't need to convert image!!!u32BitDepth = %lu\n", u32BitDepth);
		return;
	}

	buf_size_out = (u32Width + 7) / 8 * 16 / 2;

	for (linecnt = 0, pbufin = pBufin, pbufout = pBufout; linecnt < u32Height;
	     linecnt++, pbufin += buf_size_in, pbufout += buf_size_out)
		ConvertOneLineTo16Bits(pbufin, pbufout, buf_size_in, buf_size_out, bitwidth);
}

extern int g_expMode;

int MI_IQSERVER_GetSensorRawData_ByWDMA6(MI_U32 vpeChn, char **GetBuf, int *GetLen)
{
	MI_U32 u32PhysAddr = 0;
	MI_U32 u32DstPhysAddr = 0;
	MI_U32 u32MiuAddr = 0;
	MI_U32 u32DstMiuAddr = 0;
	MI_U32 u32isp_out_image_count = 0;
	void *virt_addr;
	void *dst_virt_addr;
	MI_U32 buffersize;
	MI_U32 dstbuffersize;
	MI_U32 u32timeout = 0;
	CameraRawStoreNode_e eNode;
	int ret = -1;
	CusImageResolution_t timage_resolution;
	CusISPOutImage_t tisp_out_image;
	CusHdrRawImage_t thdr_raw_image;

	if (g_expMode == 0)
		eNode = eRawStoreNode_P0TAIL;
	else
		eNode = eRawStoreNode_P1HEAD;
	g_expMode ^= 1;

	

	memset(&timage_resolution, 0, sizeof(timage_resolution));
	timage_resolution.u32Node = eNode;
	MI_ISP_CUS3A_GetImageResolution(vpeChn, &timage_resolution);
	printf("Image width=%d, height=%d\n", timage_resolution.u32image_width, timage_resolution.u32image_height);
	buffersize = timage_resolution.u32image_width * timage_resolution.u32image_height * 2;

	if (buffersize == 0) {
		printf("Error! Buffer size is 0.\n");
		goto exit;
	}

	virt_addr = MI_IQSERVER_pAllocDmaBuffer("SENSOR_OUT", buffersize, &u32PhysAddr, &u32MiuAddr, 0);
	if (virt_addr == NULL) {
		printf("Error! Allocate buffer Error!!!\n");
		goto exit;
	}

	if (eNode == eRawStoreNode_P1HEAD) {
		thdr_raw_image.u32enable = 1;
		thdr_raw_image.u32image_width = timage_resolution.u32image_width;
		thdr_raw_image.u32image_height = timage_resolution.u32image_height;
		thdr_raw_image.u32physical_address = u32MiuAddr;
		thdr_raw_image.u32Node = eNode;
		thdr_raw_image.u32PixelDepth = timage_resolution.u32PixelDepth;
		MI_ISP_CUS3A_CaptureHdrRawImage(vpeChn, &thdr_raw_image);

		u32timeout = 100;
		do {
			usleep(10000);
			MI_ISP_CUS3A_GetISPOutImageCount(vpeChn, &u32isp_out_image_count);
		} while (u32isp_out_image_count <= 1 && --u32timeout);
		printf("HDR raw image count:%d, time:%d ms.\n", u32isp_out_image_count, (100 - u32timeout) * 10);

		thdr_raw_image.u32enable = 0;
		MI_ISP_CUS3A_CaptureHdrRawImage(vpeChn, &thdr_raw_image);

		if (thdr_raw_image.u32PixelDepth != 2) {
			

			dstbuffersize = (thdr_raw_image.u32image_width + 7) / 8 * 8 * thdr_raw_image.u32image_height * 2;
			dst_virt_addr = MI_IQSERVER_pAllocDmaBuffer("ISP_OUT_DST", dstbuffersize, &u32DstPhysAddr,
								    &u32DstMiuAddr, 0);
			if (dst_virt_addr == NULL) {
				printf("Error! Allocate buffer Error!!!\n");
				
				MI_IQSERVER_FreeDmaBuffer("SENSOR_OUT", u32MiuAddr, virt_addr, buffersize);
				goto exit;
			}
			ConvertRawImageTo16Bits(virt_addr, dst_virt_addr, thdr_raw_image.u32image_width,
						thdr_raw_image.u32image_height, thdr_raw_image.u32PixelDepth);
			MI_IQSERVER_FreeDmaBuffer("SENSOR_OUT", u32MiuAddr, virt_addr, buffersize);
			virt_addr = dst_virt_addr;
			
		}
	} else {
		tisp_out_image.u32enable = 1;
		tisp_out_image.u32image_width = timage_resolution.u32image_width;
		tisp_out_image.u32image_height = timage_resolution.u32image_height;
		tisp_out_image.u32physical_address = u32PhysAddr;
		tisp_out_image.u32Node = eNode;
		MI_ISP_CUS3A_EnableISPOutImage(vpeChn, &tisp_out_image);

		u32timeout = 100;
		do {
			usleep(10000);
			MI_ISP_CUS3A_GetISPOutImageCount(vpeChn, &u32isp_out_image_count);
		} while (u32isp_out_image_count <= 1 && --u32timeout);
		printf("sensor raw image count:%d, time:%d ms.\n", u32isp_out_image_count, (100 - u32timeout) * 10);

		tisp_out_image.u32enable = 0;
		MI_ISP_CUS3A_EnableISPOutImage(vpeChn, &tisp_out_image);
	}

	if (*GetLen < buffersize) {
		free(*GetBuf);
		*GetBuf = (char *)malloc(buffersize);
		if (*GetBuf == NULL) {
			printf("[%s][%s] realloc GetBuf failed \n", "macaron/iqserver_cmd_handle.c", __FUNCTION__);
			ret = -1;
		}
	}

	

	if (*GetBuf != NULL) {
		*GetLen = buffersize;
		memcpy(*GetBuf, virt_addr, buffersize);
		printf("sensor raw size:%d\n", buffersize);
		ret = 0;
	}

	if (eNode == eRawStoreNode_P1HEAD && thdr_raw_image.u32PixelDepth != 2)
		MI_IQSERVER_FreeDmaBuffer("ISP_OUT_DST", u32DstMiuAddr, dst_virt_addr, dstbuffersize);
	else
		MI_IQSERVER_FreeDmaBuffer("SENSOR_OUT", u32MiuAddr, virt_addr, buffersize);

exit:
	return ret;
}

extern MI_S32 g_vpeChn;
extern int MI_IQSERVER_GetVpeOutput(MI_U32 vpeChn, char **GetBuf, int *GetLen);
extern int MI_IQSERVER_GetSensorRawData_ByWDMA6(MI_U32 vpeChn, char **GetBuf, int *GetLen);

int MI_IQSERVER_GetPicture(char *CmdBuf, MI_U32 CmdLen, char **GetBuf, int *GetLen)
{
	int ret = -1;
	int *CmdData = (int *)CmdBuf;
	int CmdLength = CmdLen / sizeof(int);

	printf("[%s][%s] start \n", "macaron/iqserver_cmd_handle.c", __FUNCTION__);

	if (CmdBuf == NULL || CmdLength <= 1 || GetBuf == NULL)
		return ret;

	if (*CmdData < 0 || *CmdData > 5) {
		printf("[%s][%s] Error parameter mode failed \n", "macaron/iqserver_cmd_handle.c", __FUNCTION__);
		return ret;
	}

	if (*CmdData == 2) {
		ret = MI_IQSERVER_GetSensorRawData_ByWDMA6(g_vpeChn, GetBuf, GetLen);
	} else if (*CmdData == 5) {
		ret = MI_IQSERVER_GetJpeg(g_vpeChn, GetBuf, GetLen);
	} else if (*CmdData == 0) {
		ret = MI_IQSERVER_GetVpeOutput(g_vpeChn, GetBuf, GetLen);
	} else if (*CmdData == 3) {
		printf("isp out\n");
		ret = MI_IQSERVER_GetIspOutput(g_vpeChn, GetBuf, GetLen);
	}

	printf("[%s][%s] end \n", "macaron/iqserver_cmd_handle.c", __FUNCTION__);
	return ret;
}

int MI_IQSERVER_DownloadFile(char *CmdBuf, MI_U32 CmdLen, char **GetBuf, int *GetLen)
{
	int ret = -1;
	MI_U16 apiId = *(MI_U16 *)CmdBuf;
	MI_U16 paramNum = ((MI_U16 *)CmdBuf)[1];
	MI_U32 *paramOffset = (MI_U32 *)(CmdBuf + 4);
	char *paramArray[6] = { 0 };
	int i = 0;
	struct timeval start;
	struct timeval end;
	MI_U32 diff;
	double elapsed_time;

	gettimeofday(&start, NULL);

	

	if (paramNum > sizeof(paramArray) / sizeof(paramArray[0])) {
		printf("[%s][%s] param error paramNum=%d\n", "macaron/iqserver_cmd_handle.c", __FUNCTION__, paramNum);
		return ret;
	}
	for (i = 0; paramNum > i; i++) {
		paramArray[i] = CmdBuf + (paramNum * 4 + paramOffset[i] + 4);
		paramArray[0] = paramArray[0];
	}

	printf("\n[%s] API ID = %5d\n", __FUNCTION__, apiId);

	switch (apiId) {
	case 2: {
		printf("XML_DATA\n");
		char *pData = NULL;
		MI_S32 data_size;

		ret = IQSERVER_load_xml_data(&pData, &data_size);
		if (ret != -1) {
			paramNum = 1;
			

			free(*GetBuf);
			*GetBuf = (char *)malloc(data_size + (paramNum + 1) * sizeof(MI_U32));
			if (*GetBuf == NULL) {
				printf("[%s][%s] realloc GetBuf failed \n", "macaron/iqserver_cmd_handle.c", __FUNCTION__);
				free(pData);
				return -1;
			}
			*(MI_U32 *)GetLen = data_size + (paramNum + 1) * sizeof(MI_U32);
			paramOffset[0] = 0;
			memcpy(*GetBuf, &apiId, sizeof(apiId));
			memcpy(*GetBuf + 2, &paramNum, sizeof(paramNum));
			memcpy(*GetBuf + 4, paramOffset, 4);
			memcpy(*GetBuf + 8, pData, data_size);
			if (pData)
				free(pData);
			printf("end of XML_DATA\n");
		} else {
			printf("%s not found!\n", "isp_api.xml");
		}
		break;
	}
	default:
		break;
	}

	gettimeofday(&end, NULL);
	diff = (end.tv_sec - start.tv_sec) * 1000000 + end.tv_usec - start.tv_usec;
	elapsed_time = (end.tv_sec - start.tv_sec) * 1000.0 + (end.tv_usec - start.tv_usec) / 1000.0;
	printf("[%s][%s] ID = %5d, cost time(us) = %7d\n", "macaron/iqserver_cmd_handle.c", __FUNCTION__, apiId, diff);

	return ret;
}

int MI_IQSERVER_UploadFile(char *CmdBuf, int CmdLen, char *GetBuf, int *GetLen, MI_IQSERVER_ResCode_e *ResCode)
{
	printf("\n[%s:%d]\n", __FUNCTION__, 1008);

	int ret = -1;
	MI_U16 apiId = *(MI_U16 *)CmdBuf;
	MI_U16 paramNum = ((MI_U16 *)CmdBuf)[1];
	MI_U32 *paramOffset = (MI_U32 *)(CmdBuf + 4);
	char *paramArray[6] = { 0 };
	int i = 0;

	

	if (paramNum > sizeof(paramArray) / sizeof(paramArray[0])) {
		printf("[%s][%s] param error paramNum=%d\n", "macaron/iqserver_cmd_handle.c", __FUNCTION__, paramNum);
		return ret;
	}
	for (i = 0; paramNum > i; i++) {
		paramArray[i] = CmdBuf + (paramNum * 4 + paramOffset[i] + 4);
		paramArray[0] = paramArray[0];
	}

	printf("\napiId=%d\n", apiId);
	printf("[%s][%s] end \n", "macaron/iqserver_cmd_handle.c", __FUNCTION__);
	return ret;
}

extern MI_S32 g_vpeChn;

int MI_IQSERVER_GetApi(int channel, char *CmdBuf, MI_U32 CmdLen, char *GetBuf, int *GetLen)
{
	int ret = -1;

	if (CmdBuf == NULL || CmdLen < 2 || GetBuf == NULL) {
		printf("[%s][%s] param error cmdlen = %d CmdBuf = %p GetBuf = %p\n",
		       "macaron/iqserver_cmd_handle.c", __func__, CmdLen, CmdBuf, GetBuf);
		return ret;
	}

	MI_U16 apiId = *(MI_U16 *)CmdBuf;
	MI_U16 paramNum = 1;
	MI_U32 paramOffset[6] = { 0 };
	struct timeval start;
	struct timeval end;
	MI_U32 diff;
	double elapsed_time;

	gettimeofday(&start, NULL);

	switch (apiId) {
	case 0x1001: {	
		MI_ISP_IQ_VERSION_INFO_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_VERSION_INFO_TYPE_t));

		ret = MI_ISP_IQ_GetVersionInfo(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_VERSION_INFO_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_VERSION_INFO_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1002: {	
		MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t));

		ret = MI_ISP_IQ_GetParaInitStatus(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t));
		free(stParam);
		break;
	}
	case 0x2802: {	
		MI_ISP_IQ_INDEX_e *stParam = calloc(1, sizeof(MI_ISP_IQ_INDEX_e));

		ret = MI_ISP_IQ_GetIQind(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_INDEX_e);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_INDEX_e));
		free(stParam);
		break;
	}
	case 0x1003: {	
		MI_ISP_IQ_FAST_MODE_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_FAST_MODE_TYPE_t));

		ret = MI_ISP_IQ_GetFastMode(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_FAST_MODE_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_FAST_MODE_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1004: {	
		MI_ISP_IQ_COLORTOGRAY_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_COLORTOGRAY_TYPE_t));

		ret = MI_ISP_IQ_GetColorToGray(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_COLORTOGRAY_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_COLORTOGRAY_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1007: {	
		MI_ISP_IQ_LIGHTNESS_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_LIGHTNESS_TYPE_t));

		ret = MI_ISP_IQ_GetLightness(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_LIGHTNESS_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_LIGHTNESS_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1005: {	
		MI_ISP_IQ_CONTRAST_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_CONTRAST_TYPE_t));

		ret = MI_ISP_IQ_GetContrast(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_CONTRAST_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_CONTRAST_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1006: {	
		MI_ISP_IQ_BRIGHTNESS_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_BRIGHTNESS_TYPE_t));

		ret = MI_ISP_IQ_GetBrightness(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_BRIGHTNESS_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_BRIGHTNESS_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1008: {	
		MI_ISP_IQ_RGBGAMMA_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_RGBGAMMA_TYPE_t));

		ret = MI_ISP_IQ_GetRGBGamma(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_RGBGAMMA_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_RGBGAMMA_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1009: {	
		MI_ISP_IQ_YUVGAMMA_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_YUVGAMMA_TYPE_t));

		ret = MI_ISP_IQ_GetYUVGamma(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_YUVGAMMA_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_YUVGAMMA_TYPE_t));
		free(stParam);
		break;
	}
	case 0x100a: {	
		MI_ISP_IQ_SATURATION_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_SATURATION_TYPE_t));

		ret = MI_ISP_IQ_GetSaturation(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_SATURATION_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_SATURATION_TYPE_t));
		free(stParam);
		break;
	}
	case 0x100b: {	
		MI_ISP_IQ_DEFOG_TYPE_t *stParam = calloc(1, 0x2c);

		ret = MI_ISP_IQ_GetDefog(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x2c;
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, 0x2c);
		free(stParam);
		break;
	}
	case 0x100c: {	
		MI_ISP_IQ_RGBMATRIX_TYPE_t *stParam = calloc(1, 0x180);

		ret = MI_ISP_IQ_GetRGBMatrix(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x180;
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, 0x180);
		free(stParam);
		break;
	}
	case 0x100d: {	
		MI_ISP_IQ_FALSECOLOR_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_FALSECOLOR_TYPE_t));

		ret = MI_ISP_IQ_GetFalseColor(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_FALSECOLOR_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_FALSECOLOR_TYPE_t));
		free(stParam);
		break;
	}
	case 0x100e: {	
		MI_ISP_IQ_NR3D_TYPE_t *stParam = calloc(1, 0x5e0);

		ret = MI_ISP_IQ_GetNR3D(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x5e0;
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, 0x5e0);
		free(stParam);
		break;
	}
	case 0x1025: {	
		MI_ISP_IQ_NR3D_P1_TYPE_t *stParam = calloc(1, 0x4b0);

		ret = MI_ISP_IQ_GetNR3D_P1(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x4b0;
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, 0x4b0);
		free(stParam);
		break;
	}
	case 0x100f: {	
		MI_ISP_IQ_NRDESPIKE_TYPE_t *stParam = calloc(1, 0xb4);

		ret = MI_ISP_IQ_GetNRDeSpike(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0xb4;
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, 0xb4);
		free(stParam);
		break;
	}
	case 0x1010: {	
		MI_ISP_IQ_NRLUMA_TYPE_t *stParam = calloc(1, 0x3c0);

		ret = MI_ISP_IQ_GetNRLuma(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x3c0;
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, 0x3c0);
		free(stParam);
		break;
	}
	case 0x1011: {	
		MI_ISP_IQ_NRChroma_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_NRChroma_TYPE_t));

		ret = MI_ISP_IQ_GetNRChroma(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_NRChroma_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_NRChroma_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1012: {	
		MI_ISP_IQ_SHARPNESS_TYPE_t *stParam = calloc(1, 0x3c0);

		ret = MI_ISP_IQ_GetSharpness(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x3c0;
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, 0x3c0);
		free(stParam);
		break;
	}
	case 0x1013: {	
		MI_ISP_IQ_CROSSTALK_TYPE_t *stParam = calloc(1, 0x70);

		ret = MI_ISP_IQ_GetCrossTalk(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x70;
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, 0x70);
		free(stParam);
		break;
	}
	case 0x1014: {	
		MI_ISP_IQ_OBC_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_OBC_TYPE_t));

		ret = MI_ISP_IQ_GetOBC(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_OBC_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_OBC_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1015: {	
		MI_ISP_IQ_OBC_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_OBC_TYPE_t));

		ret = MI_ISP_IQ_GetOBC_P1(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_OBC_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_OBC_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1016: {	
		MI_ISP_IQ_WDR_TYPE_t *stParam = calloc(1, 0x338);

		ret = MI_ISP_IQ_GetWDR(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x338;
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, 0x338);
		free(stParam);
		break;
	}
	case 0x1026: {	
		MI_ISP_IQ_WDRCurveAdv_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_WDRCurveAdv_TYPE_t));

		ret = MI_ISP_IQ_GetWDRCurveAdv(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_WDRCurveAdv_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_WDRCurveAdv_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1017: {	
		MI_ISP_IQ_DYNAMIC_DP_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_DYNAMIC_DP_TYPE_t));

		ret = MI_ISP_IQ_GetDynamicDP(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_DYNAMIC_DP_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_DYNAMIC_DP_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1018: {	
		MI_ISP_IQ_HSV_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_HSV_TYPE_t));

		ret = MI_ISP_IQ_GetHSV(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_HSV_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_HSV_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1019: {	
		MI_ISP_IQ_RGBIR_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_RGBIR_TYPE_t));

		ret = MI_ISP_IQ_GetRGBIR(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_RGBIR_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_RGBIR_TYPE_t));
		free(stParam);
		break;
	}
	case 0x101a: {	
		MI_ISP_IQ_FPN_TYPE_t *stParam = calloc(1, 0x15c);

		ret = MI_ISP_IQ_GetFPN(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x15c;
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, 0x15c);
		free(stParam);
		break;
	}
	case 0x1027: {	
		MI_ISP_IQ_R2Y_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_R2Y_TYPE_t));

		ret = MI_ISP_IQ_GetR2Y(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_R2Y_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_R2Y_TYPE_t));
		free(stParam);
		break;
	}
	case 0x101d: {	
		MI_ISP_IQ_COLORTRANS_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_COLORTRANS_TYPE_t));

		ret = MI_ISP_IQ_GetCOLORTRANS(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_COLORTRANS_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_COLORTRANS_TYPE_t));
		free(stParam);
		break;
	}
	case 0x101e: {	
		MI_ISP_IQ_HDR_TYPE_t *stParam = calloc(1, 0x15c);

		ret = MI_ISP_IQ_GetHDR(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x15c;
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, 0x15c);
		free(stParam);
		break;
	}
	case 0x101b: {	
		MI_ISP_IQ_PFC_TYPE_t *stParam = calloc(1, 0x1c4);

		ret = MI_ISP_IQ_GetPFC(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x1c4;
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, 0x1c4);
		free(stParam);
		break;
	}
	case 0x101c: {	
		MI_ISP_IQ_DEMOSAIC_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_DEMOSAIC_TYPE_t));

		ret = MI_ISP_IQ_GetDEMOSAIC(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_DEMOSAIC_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_DEMOSAIC_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1021: {	
		MI_ISP_IQ_LSC_TYPE_t *stParam = calloc(1, 0x600);

		ret = MI_ISP_IQ_GetLSC(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x600;
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, 0x600);
		free(stParam);
		break;
	}
	case 0x1022: {	
		MI_ISP_IQ_PARAM_MODE_e *stParam = calloc(1, sizeof(MI_ISP_IQ_PARAM_MODE_e));

		ret = MI_ISP_IQ_GetIQMode(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_PARAM_MODE_e);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_PARAM_MODE_e));
		free(stParam);
		break;
	}
	case 0x2803:	
		if (CmdBuf == NULL || CmdLen < 4) {
			printf("[%s][%s] param error cmdlen = %d\n", "macaron/iqserver_cmd_handle.c", __func__, CmdLen);
			ret = -1;
			break;
		}
		{
			MI_ISP_API_BYPASS_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_API_BYPASS_TYPE_t));

			paramNum = *(MI_U16 *)(CmdBuf + 2);
			

			if (paramNum > sizeof(paramOffset) / sizeof(paramOffset[0]) ||
			    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(stParam->eAPIIndex) > CmdLen) {
				printf("[%s][%s] param error cmdlen = %d\n", "macaron/iqserver_cmd_handle.c", __func__, CmdLen);
				ret = -1;
				free(stParam);
				break;
			}
			memset(GetBuf, 0, sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(stParam->bEnable));
			stParam->bEnable = 0;
			stParam->eAPIIndex = *(MI_U32 *)(CmdBuf + (paramNum * 4 + 4));
			ret = MI_ISP_IQ_GetAPIBypassMode(channel, stParam);
			*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(stParam->bEnable);
			paramOffset[0] = 0;
			memcpy(GetBuf, &apiId, sizeof(apiId));
			memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
			memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
			memcpy(GetBuf + 8, stParam, sizeof(stParam->bEnable));
			free(stParam);
			break;
		}
	case 0x101f: {	
		MI_ISP_IQ_EFFECT_TYPE_t *stParam = calloc(1, 0x58);

		ret = MI_ISP_IQ_GetEffect(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x40;
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, 0x40);
		free(stParam);
		break;
	}
	case 0x1020: {	
		MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t));

		ret = MI_ISP_IQ_GetEnSysMcnrMemory(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1401: {	
		MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t));

		ret = MI_ISP_AE_GetHistoWghtY(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1402: {	
		MI_ISP_AE_EXPO_INFO_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_AE_EXPO_INFO_TYPE_t));

		ret = MI_ISP_AE_QueryExposureInfo(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_EXPO_INFO_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AE_EXPO_INFO_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1403: {	
		MI_ISP_AE_EV_COMP_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_AE_EV_COMP_TYPE_t));

		ret = MI_ISP_AE_GetEVComp(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_EV_COMP_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AE_EV_COMP_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1404: {	
		MI_ISP_AE_MODE_TYPE_e *stParam = calloc(1, sizeof(MI_ISP_AE_MODE_TYPE_e));

		ret = MI_ISP_AE_GetExpoMode(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_MODE_TYPE_e);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AE_MODE_TYPE_e));
		free(stParam);
		break;
	}
	case 0x1405: {	
		MI_ISP_AE_EXPO_VALUE_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_AE_EXPO_VALUE_TYPE_t));

		ret = MI_ISP_AE_GetManualExpo(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_EXPO_VALUE_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AE_EXPO_VALUE_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1412: {	
		MI_ISP_AE_EXPO_VALUE_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_AE_EXPO_VALUE_TYPE_t));

		ret = MI_ISP_AE_GetManualShortExpo(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_EXPO_VALUE_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AE_EXPO_VALUE_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1406: {	
		MI_ISP_SM_STATE_TYPE_e *stParam = calloc(1, sizeof(MI_ISP_SM_STATE_TYPE_e));

		ret = MI_ISP_AE_GetState(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_SM_STATE_TYPE_e);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_SM_STATE_TYPE_e));
		free(stParam);
		break;
	}
	case 0x1407: {	
		MI_ISP_AE_INTP_LUT_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_AE_INTP_LUT_TYPE_t));

		ret = MI_ISP_AE_GetTarget(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_INTP_LUT_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AE_INTP_LUT_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1408: {	
		MI_ISP_AE_CONV_CONDITON_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_AE_CONV_CONDITON_TYPE_t));

		ret = MI_ISP_AE_GetConverge(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_CONV_CONDITON_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AE_CONV_CONDITON_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1409: {	
		MI_ISP_AE_EXPO_LIMIT_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_AE_EXPO_LIMIT_TYPE_t));

		ret = MI_ISP_AE_GetExposureLimit(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_EXPO_LIMIT_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AE_EXPO_LIMIT_TYPE_t));
		free(stParam);
		break;
	}
	case 0x140a: {	
		MI_ISP_AE_EXPO_TABLE_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_AE_EXPO_TABLE_TYPE_t));

		ret = MI_ISP_AE_GetPlainLongExpoTable(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_EXPO_TABLE_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AE_EXPO_TABLE_TYPE_t));
		free(stParam);
		break;
	}
	case 0x140b: {	
		MI_ISP_AE_EXPO_TABLE_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_AE_EXPO_TABLE_TYPE_t));

		ret = MI_ISP_AE_GetPlainShortExpoTable(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_EXPO_TABLE_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AE_EXPO_TABLE_TYPE_t));
		free(stParam);
		break;
	}
	case 0x140c: {	
		MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *stParam = calloc(1, sizeof(MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e));

		ret = MI_ISP_AE_GetWinWgtType(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e));
		free(stParam);
		break;
	}
	case 0x140d: {	
		MI_ISP_AE_WIN_WEIGHT_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_AE_WIN_WEIGHT_TYPE_t));

		ret = MI_ISP_AE_GetWinWgt(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_WIN_WEIGHT_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AE_WIN_WEIGHT_TYPE_t));
		free(stParam);
		break;
	}
	case 0x140e: {	
		MI_ISP_AE_FLICKER_TYPE_e *stParam = calloc(1, sizeof(MI_ISP_AE_FLICKER_TYPE_e));

		ret = MI_ISP_AE_GetFlicker(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_FLICKER_TYPE_e);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AE_FLICKER_TYPE_e));
		free(stParam);
		break;
	}
	case 0x140f: {	
		MI_ISP_AE_STRATEGY_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_AE_STRATEGY_TYPE_t));

		ret = MI_ISP_AE_GetStrategy(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_STRATEGY_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AE_STRATEGY_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1410: {	
		MI_ISP_AE_RGBIR_AE_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_AE_RGBIR_AE_TYPE_t));

		ret = MI_ISP_AE_GetRGBIRAE(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_RGBIR_AE_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AE_RGBIR_AE_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1411: {	
		MI_ISP_AE_HDR_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_AE_HDR_TYPE_t));

		ret = MI_ISP_AE_GetHDR(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_HDR_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AE_HDR_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1801: {	
		MI_ISP_AWB_QUERY_INFO_TYPE_t *stParam = calloc(1, 0x14);

		ret = MI_ISP_AWB_QueryInfo(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x14;
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, 0x14);
		free(stParam);
		break;
	}
	case 0x2c04: {	
		MI_ISP_AWB_CT_STATISTICS_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_AWB_CT_STATISTICS_TYPE_t));

		ret = MI_ISP_AWB_GetCTStats(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AWB_CT_STATISTICS_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AWB_CT_STATISTICS_TYPE_t));
		free(stParam);
		break;
	}
	case 0x2c05: {	
		

		MI_ISP_AWB_HW_STATISTICS_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_AWB_HW_STATISTICS_TYPE_t) +
								     2 * sizeof(MI_U32));

		ret = MI_ISP_AWB_GetHWStats(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AWB_HW_STATISTICS_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, (MI_U8 *)stParam + 2 * sizeof(MI_U32), sizeof(MI_ISP_AWB_HW_STATISTICS_TYPE_t));
		free(stParam);
		break;
	}
	case 0x1802: {	
		MI_ISP_AWB_ATTR_TYPE_t *stParam = calloc(1, 0x5c0);

		ret = MI_ISP_AWB_GetAttr(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x5c0;
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, 0x5c0);
		free(stParam);
		break;
	}
	case 0x1803: {	
		MI_ISP_AWB_ATTR_EX_TYPE_t *stParam = calloc(1, 0x38);

		ret = MI_ISP_AWB_GetAttrEx(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x38;
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, 0x38);
		free(stParam);
		break;
	}
	case 0x1804: {	
		MI_ISP_AWB_MULTILS_LS_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_AWB_MULTILS_LS_TYPE_t));

		ret = MI_ISP_AWB_GetMultiLSAttr(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AWB_MULTILS_LS_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AWB_MULTILS_LS_TYPE_t));
		free(stParam);
		break;
	}
	case 0x2c03: {	
		MI_ISP_AWB_CT_CALI_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_AWB_CT_CALI_TYPE_t));

		ret = MI_ISP_AWB_GetCTCaliAttr(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AWB_CT_CALI_TYPE_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_AWB_CT_CALI_TYPE_t));
		free(stParam);
		break;
	}
	case 0x2e0d: {	
		CusAFStats_t *stParam = calloc(1, sizeof(CusAFStats_t));

		ret = MI_ISP_CUS3A_GetAFStats(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(CusAFStats_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(CusAFStats_t));
		free(stParam);
		break;
	}
	case 0x2e0e: {	
		CusAFWin_t *stParam = calloc(1, sizeof(CusAFWin_t));

		ret = MI_ISP_CUS3A_GetAFWindow(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(CusAFWin_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(CusAFWin_t));
		free(stParam);
		break;
	}
	case 0x2e0f: {	
		CusAFFilter_t *stParam = calloc(1, 0x24);

		ret = MI_ISP_CUS3A_GetAFFilter(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x24;
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, 0x24);
		free(stParam);
		break;
	}
	case 0x2e10: {	
		CusAFFilterSq_t *stParam = calloc(1, sizeof(CusAFFilterSq_t));

		ret = MI_ISP_CUS3A_GetAFFilterSq(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(CusAFFilterSq_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(CusAFFilterSq_t));
		free(stParam);
		break;
	}
	case 0x2e11: {	
		CusAFRoiMode_t *stParam = calloc(1, sizeof(CusAFRoiMode_t));

		ret = MI_ISP_CUS3A_GetAFRoiMode(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(CusAFRoiMode_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(CusAFRoiMode_t));
		free(stParam);
		break;
	}
	case 0x2e13: {	
		CusImageResolution_t *stParam = calloc(1, sizeof(CusImageResolution_t));

		ret = MI_ISP_CUS3A_GetImageResolution(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(CusImageResolution_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(CusImageResolution_t));
		free(stParam);
		break;
	}
	case 0x2e14: {	
		CusISPOutImage_t *stParam = calloc(1, sizeof(CusISPOutImage_t));

		ret = MI_ISP_CUS3A_EnableISPOutImage(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(CusISPOutImage_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(CusISPOutImage_t));
		free(stParam);
		break;
	}
	case 0x2e15: {	
		MI_U32 *stParam = calloc(1, sizeof(MI_U32));

		ret = MI_ISP_CUS3A_GetISPOutImageCount(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_U32);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_U32));
		free(stParam);
		break;
	}
	case 0x3000: {	
		MI_S32 *stParam = calloc(1, sizeof(MI_S32));

		ret = MI_ISP_GetDebugLevel_AE(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_S32);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_S32));
		free(stParam);
		break;
	}
	case 0x3001: {	
		MI_S32 *stParam = calloc(1, sizeof(MI_S32));

		ret = MI_ISP_GetDebugLevel_AWB(channel, stParam);
		paramNum = paramNum;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_S32);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, stParam, sizeof(MI_S32));
		free(stParam);
		break;
	}
	case 0x65:	
		if (CmdBuf == NULL || CmdLen < 4) {
			printf("[%s][%s] param error cmdlen = %d\n", "macaron/iqserver_cmd_handle.c", __func__, CmdLen);
			ret = -1;
			break;
		}
		{
			MI_ISP_API_CHANNEL_ID_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_API_CHANNEL_ID_TYPE_t));

			

			paramNum = 1;
			ret = 0;
			stParam->u32ChannelID = g_vpeChn;
			*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_API_CHANNEL_ID_TYPE_t);
			paramOffset[0] = 0;
			memcpy(GetBuf, &apiId, sizeof(apiId));
			memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
			memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
			memcpy(GetBuf + 8, stParam, sizeof(MI_ISP_API_CHANNEL_ID_TYPE_t));
			free(stParam);
			break;
		}
	case 0x64: {	
		FILE *fp = NULL;
		char buffer[1024] = { 0 };

		fp = fopen("/sys/devices/soc0/machine", "r");
		if (fp != NULL) {
			size_t bytes_read = fread(buffer, 1, sizeof(buffer), fp);

			if (bytes_read == 0 || bytes_read == sizeof(buffer)) {
				ret = -1;
			} else {
				MI_U32 file_id = 0;
				char *match = NULL;
				char platform[32] = { 0 };
				char chipname[32] = { 0 };

				buffer[bytes_read] = '\0';
				match = strstr(buffer, "INFINITY");
				

				if (match == NULL) {
					fclose(fp);
					ret = -1;
					break;
				}
				sscanf(match, "%31s %31s", chipname, platform);
				printf("%s %s\n", chipname, platform);
				
				if (strcmp("INFINITY", chipname) == 0)
					file_id = 0x6d65031b;
				if (strcmp("INFINITY3", chipname) == 0)
					file_id = 0x6d65031c;
				if (strcmp("INFINITY2", chipname) == 0)
					file_id = 0x6d65031d;
				if (strcmp("INFINITY5", chipname) == 0)
					file_id = 0x6d65031e;
				if (strcmp("INFINITY6", chipname) == 0)
					file_id = 0x6d650320;
				paramNum = 1;
				*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(file_id);
				paramOffset[0] = 0;
				memcpy(GetBuf, &apiId, sizeof(apiId));
				memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
				memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
				memcpy(GetBuf + 8, &file_id, sizeof(file_id));
				ret = 0;
			}
		} else {
			ret = -1;
		}
		if (fp != NULL) {
			fclose(fp);
			fp = NULL;
		}
		break;
	}
	case 0x2801: {	
		MI_SNR_PlaneInfo_t stSnrPlane0Info;
		MI_IQSERVER_SensorInfo_t sensorinfo;

		ret = MI_SNR_GetPlaneInfo(0, 0, &stSnrPlane0Info);
		memset(&sensorinfo, 0, sizeof(sensorinfo));
		sensorinfo.width = stSnrPlane0Info.stCapRect.u16Width;
		sensorinfo.height = stSnrPlane0Info.stCapRect.u16Height;
		sensorinfo.bayer_id = stSnrPlane0Info.eBayerId;
		sensorinfo.precision = stSnrPlane0Info.ePixPrecision;
		paramNum = 1;
		*(MI_U32 *)GetLen = sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(sensorinfo);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, sizeof(apiId));
		memcpy(GetBuf + 2, &paramNum, sizeof(paramNum));
		memcpy(GetBuf + 4, paramOffset, sizeof(MI_U32));
		memcpy(GetBuf + 8, &sensorinfo, sizeof(sensorinfo));
		printf("[%s] size:%3d, width:%4u, height:%4u, bayer_id:%2d, precision:%2d\n", __func__,
		       sizeof(sensorinfo), sensorinfo.width, sensorinfo.height, sensorinfo.bayer_id,
		       sensorinfo.precision);
		break;
	}
	default:
		break;
	}

	gettimeofday(&end, NULL);
	diff = (end.tv_sec - start.tv_sec) * 1000000 + end.tv_usec - start.tv_usec;
	elapsed_time = (end.tv_sec - start.tv_sec) * 1000.0 + (end.tv_usec - start.tv_usec) / 1000.0;
	elapsed_time = elapsed_time;
	printf("[%s][%s] ID = %5d, cost time(us) = %7d\n", "macaron/iqserver_cmd_handle.c", __func__, apiId, diff);

	return ret;
}

extern MI_S32 g_vpeChn;

int MI_IQSERVER_SetApi(int channel, char *CmdBuf, MI_U32 CmdLen)
{
	int ret = -1;

	if (CmdBuf == NULL || CmdLen < 4) {
		printf("[%s][%s] param error cmdlen=%d\n", "macaron/iqserver_cmd_handle.c", __func__, CmdLen);
		return ret;
	}

	MI_U16 apiId = *(MI_U16 *)CmdBuf;
	MI_U16 paramNum = *(MI_U16 *)(CmdBuf + 2);
	MI_U32 *paramOffset = (MI_U32 *)(CmdBuf + 4);
	MI_U8 *paramArray[6] = { NULL };
	int i = 0;
	struct timeval start;
	struct timeval end;
	MI_U32 diff;
	double elapsed_time;

	

	if (paramNum > sizeof(paramArray) / sizeof(paramArray[0]) ||
	    sizeof(MI_U32) + paramNum * sizeof(MI_U32) > CmdLen ||
	    (paramNum != 0 && paramOffset[0] != 0)) {
		printf("[%s][%s] param error cmdlen=%d\n", "macaron/iqserver_cmd_handle.c", __func__, CmdLen);
		return ret;
	}
	for (i = 0; i < paramNum; i++) {
		paramArray[i] = (MI_U8 *)CmdBuf + (paramNum * 4 + paramOffset[i] + 4);
		paramArray[0] = paramArray[0];
	}

	gettimeofday(&start, NULL);

	switch (apiId) {
	case 0x1003:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_FAST_MODE_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetFastMode(channel, (MI_ISP_IQ_FAST_MODE_TYPE_t *)paramArray[0]);
		break;
	case 0x1004:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_COLORTOGRAY_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetColorToGray(channel, (MI_ISP_IQ_COLORTOGRAY_TYPE_t *)paramArray[0]);
		break;
	case 0x1007:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_LIGHTNESS_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetLightness(channel, (MI_ISP_IQ_LIGHTNESS_TYPE_t *)paramArray[0]);
		break;
	case 0x1005:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_CONTRAST_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetContrast(channel, (MI_ISP_IQ_CONTRAST_TYPE_t *)paramArray[0]);
		break;
	case 0x1006:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_BRIGHTNESS_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetBrightness(channel, (MI_ISP_IQ_BRIGHTNESS_TYPE_t *)paramArray[0]);
		break;
	case 0x1008:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_RGBGAMMA_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetRGBGamma(channel, (MI_ISP_IQ_RGBGAMMA_TYPE_t *)paramArray[0]);
		break;
	case 0x1009:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_YUVGAMMA_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetYUVGamma(channel, (MI_ISP_IQ_YUVGAMMA_TYPE_t *)paramArray[0]);
		break;
	case 0x100a:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_SATURATION_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetSaturation(channel, (MI_ISP_IQ_SATURATION_TYPE_t *)paramArray[0]);
		break;
	case 0x100b:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x2c != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetDefog(channel, (MI_ISP_IQ_DEFOG_TYPE_t *)paramArray[0]);
		break;
	case 0x100c:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x180 != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetRGBMatrix(channel, (MI_ISP_IQ_RGBMATRIX_TYPE_t *)paramArray[0]);
		break;
	case 0x100d:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_FALSECOLOR_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetFalseColor(channel, (MI_ISP_IQ_FALSECOLOR_TYPE_t *)paramArray[0]);
		break;
	case 0x100e:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x5e0 != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetNR3D(channel, (MI_ISP_IQ_NR3D_TYPE_t *)paramArray[0]);
		break;
	case 0x1025:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x4b0 != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetNR3D_P1(channel, (MI_ISP_IQ_NR3D_P1_TYPE_t *)paramArray[0]);
		break;
	case 0x100f:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0xb4 != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetNRDeSpike(channel, (MI_ISP_IQ_NRDESPIKE_TYPE_t *)paramArray[0]);
		break;
	case 0x1010:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x3c0 != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetNRLuma(channel, (MI_ISP_IQ_NRLUMA_TYPE_t *)paramArray[0]);
		break;
	case 0x1011:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_NRChroma_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetNRChroma(channel, (MI_ISP_IQ_NRChroma_TYPE_t *)paramArray[0]);
		break;
	case 0x1012:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x3c0 != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetSharpness(channel, (MI_ISP_IQ_SHARPNESS_TYPE_t *)paramArray[0]);
		break;
	case 0x1013:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x70 != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetCrossTalk(channel, (MI_ISP_IQ_CROSSTALK_TYPE_t *)paramArray[0]);
		break;
	case 0x1014:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_OBC_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetOBC(channel, (MI_ISP_IQ_OBC_TYPE_t *)paramArray[0]);
		break;
	case 0x1015:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_OBC_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetOBC_P1(channel, (MI_ISP_IQ_OBC_TYPE_t *)paramArray[0]);
		break;
	case 0x1016:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x338 != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetWDR(channel, (MI_ISP_IQ_WDR_TYPE_t *)paramArray[0]);
		break;
	case 0x1026:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_WDRCurveAdv_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetWDRCurveAdv(channel, (MI_ISP_IQ_WDRCurveAdv_TYPE_t *)paramArray[0]);
		break;
	case 0x1017:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_DYNAMIC_DP_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetDynamicDP(channel, (MI_ISP_IQ_DYNAMIC_DP_TYPE_t *)paramArray[0]);
		break;
	case 0x1018:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_HSV_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetHSV(channel, (MI_ISP_IQ_HSV_TYPE_t *)paramArray[0]);
		break;
	case 0x1019:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_RGBIR_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetRGBIR(channel, (MI_ISP_IQ_RGBIR_TYPE_t *)paramArray[0]);
		break;
	case 0x101a:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x15c != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetFPN(channel, (MI_ISP_IQ_FPN_TYPE_t *)paramArray[0]);
		break;
	case 0x1027:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_R2Y_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetR2Y(channel, (MI_ISP_IQ_R2Y_TYPE_t *)paramArray[0]);
		break;
	case 0x101d:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_COLORTRANS_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetCOLORTRANS(channel, (MI_ISP_IQ_COLORTRANS_TYPE_t *)paramArray[0]);
		break;
	case 0x101e:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x15c != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetHDR(channel, (MI_ISP_IQ_HDR_TYPE_t *)paramArray[0]);
		break;
	case 0x101b:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x1c4 != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetPFC(channel, (MI_ISP_IQ_PFC_TYPE_t *)paramArray[0]);
		break;
	case 0x101c:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_DEMOSAIC_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetDEMOSAIC(channel, (MI_ISP_IQ_DEMOSAIC_TYPE_t *)paramArray[0]);
		break;
	case 0x1021:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x600 != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetLSC(channel, (MI_ISP_IQ_LSC_TYPE_t *)paramArray[0]);
		break;
	case 0x1022:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_PARAM_MODE_e) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetIQMode(channel, (MI_ISP_IQ_PARAM_MODE_e *)paramArray[0]);
		break;
	case 0x2803:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_API_BYPASS_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			ret = -1;
			break;
		}
		{
			MI_ISP_API_BYPASS_TYPE_t *stParam = calloc(1, sizeof(MI_ISP_API_BYPASS_TYPE_t));

			stParam->bEnable = *(MI_U32 *)(CmdBuf + (paramNum * 4 + 8));
			stParam->eAPIIndex = *(MI_U32 *)(CmdBuf + (paramNum * 4 + 4));
			ret = MI_ISP_IQ_SetAPIBypassMode(channel, stParam);
			free(stParam);
		}
		break;
	case 0x101f:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x40 != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		{
			/* MI_ISP_IQ_SetEffect reads 0x58 bytes, the request holds 0x40. */
			MI_ISP_IQ_EFFECT_TYPE_t stEffect;

			memset(&stEffect, 0, sizeof(stEffect));
			memcpy(&stEffect, paramArray[0], 0x40);
			ret = MI_ISP_IQ_SetEffect(channel, &stEffect);
		}
		break;
	case 0x1020:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_IQ_SetEnSysMcnrMemory(channel, (MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *)paramArray[0]);
		break;
	case 0x1403:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_EV_COMP_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AE_SetEVComp(channel, (MI_ISP_AE_EV_COMP_TYPE_t *)paramArray[0]);
		break;
	case 0x1404:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_MODE_TYPE_e) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AE_SetExpoMode(channel, (MI_ISP_AE_MODE_TYPE_e *)paramArray[0]);
		break;
	case 0x1405:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_EXPO_VALUE_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AE_SetManualExpo(channel, (MI_ISP_AE_EXPO_VALUE_TYPE_t *)paramArray[0]);
		break;
	case 0x1412:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_EXPO_VALUE_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AE_SetManualShortExpo(channel, (MI_ISP_AE_EXPO_VALUE_TYPE_t *)paramArray[0]);
		break;
	case 0x1406:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_SM_STATE_TYPE_e) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AE_SetState(channel, (MI_ISP_SM_STATE_TYPE_e *)paramArray[0]);
		break;
	case 0x1407:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_INTP_LUT_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AE_SetTarget(channel, (MI_ISP_AE_INTP_LUT_TYPE_t *)paramArray[0]);
		break;
	case 0x1408:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_CONV_CONDITON_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AE_SetConverge(channel, (MI_ISP_AE_CONV_CONDITON_TYPE_t *)paramArray[0]);
		break;
	case 0x1409:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_EXPO_LIMIT_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AE_SetExposureLimit(channel, (MI_ISP_AE_EXPO_LIMIT_TYPE_t *)paramArray[0]);
		break;
	case 0x140a:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_EXPO_TABLE_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AE_SetPlainLongExpoTable(channel, (MI_ISP_AE_EXPO_TABLE_TYPE_t *)paramArray[0]);
		break;
	case 0x140b:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_EXPO_TABLE_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AE_SetPlainShortExpoTable(channel, (MI_ISP_AE_EXPO_TABLE_TYPE_t *)paramArray[0]);
		break;
	case 0x140c:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AE_SetWinWgtType(channel, (MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *)paramArray[0]);
		break;
	case 0x140d:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_WIN_WEIGHT_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AE_SetWinWgt(channel, (MI_ISP_AE_WIN_WEIGHT_TYPE_t *)paramArray[0]);
		break;
	case 0x140e:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_FLICKER_TYPE_e) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AE_SetFlicker(channel, (MI_ISP_AE_FLICKER_TYPE_e *)paramArray[0]);
		break;
	case 0x140f:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_STRATEGY_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AE_SetStrategy(channel, (MI_ISP_AE_STRATEGY_TYPE_t *)paramArray[0]);
		break;
	case 0x1410:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_RGBIR_AE_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AE_SetRGBIRAE(channel, (MI_ISP_AE_RGBIR_AE_TYPE_t *)paramArray[0]);
		break;
	case 0x1411:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AE_HDR_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AE_SetHDR(channel, (MI_ISP_AE_HDR_TYPE_t *)paramArray[0]);
		break;
	case 0x1802:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x5c0 != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AWB_SetAttr(channel, (MI_ISP_AWB_ATTR_TYPE_t *)paramArray[0]);
		break;
	case 0x1803:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x38 != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AWB_SetAttrEx(channel, (MI_ISP_AWB_ATTR_EX_TYPE_t *)paramArray[0]);
		break;
	case 0x1804:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AWB_MULTILS_LS_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AWB_SetMultiLSAttr(channel, (MI_ISP_AWB_MULTILS_LS_TYPE_t *)paramArray[0]);
		break;
	case 0x2c03:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_AWB_CT_CALI_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_AWB_SetCTCaliAttr(channel, (MI_ISP_AWB_CT_CALI_TYPE_t *)paramArray[0]);
		break;
	case 0x2e0e:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(CusAFWin_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_CUS3A_SetAFWindow(channel, (CusAFWin_t *)paramArray[0]);
		break;
	case 0x2e0f:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + 0x24 != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_CUS3A_SetAFFilter(channel, (CusAFFilter_t *)paramArray[0]);
		break;
	case 0x2e10:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(CusAFFilterSq_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_CUS3A_SetAFFilterSq(channel, (CusAFFilterSq_t *)paramArray[0]);
		break;
	case 0x2e11:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(CusAFRoiMode_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_CUS3A_SetAFRoiMode(channel, (CusAFRoiMode_t *)paramArray[0]);
		break;
	case 0x3000:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_S32) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_SetDebugLevel_AE(channel, (MI_S32 *)paramArray[0]);
		break;
	case 0x3001:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_S32) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			break;
		}
		ret = MI_ISP_SetDebugLevel_AWB(channel, (MI_S32 *)paramArray[0]);
		break;
	case 0x65:	
		if (paramArray[0] == NULL ||
		    sizeof(MI_U32) + paramNum * sizeof(MI_U32) + sizeof(MI_ISP_API_CHANNEL_ID_TYPE_t) != CmdLen) {
			printf("[%s][%s] APIID:%d error param \n", "macaron/iqserver_cmd_handle.c", __func__,
			       apiId);
			ret = -1;
			break;
		}
		g_vpeChn = *(MI_S32 *)(CmdBuf + (paramNum * 4 + 4));
		printf("[%s] APIID = %04d - Current Channel information = %d\n", __func__, 0x65, g_vpeChn);
		ret = 0;
		break;
	default:
		break;
	}

	gettimeofday(&end, NULL);
	diff = (end.tv_sec - start.tv_sec) * 1000000 + end.tv_usec - start.tv_usec;
	elapsed_time = (end.tv_sec - start.tv_sec) * 1000.0 + (end.tv_usec - start.tv_usec) / 1000.0;
	printf("[%s][%s] ID = %5d, cost time(us) = %7d\n", "macaron/iqserver_cmd_handle.c", __func__, apiId, diff);

	return ret;
}

int SendResponseHeader(int Sock, MI_IQSERVER_ResCode_e ResCode, int DataLen)
{
	int ret = -1;
	MI_IQSERVER_CmdResponse_t CmdResponse;

	if (Sock < 1)
		return ret;
	CmdResponse.ResCode = ResCode;
	CmdResponse.DataLen = DataLen;
	ret = mst_NoBlock_Send(Sock, (char *)&CmdResponse, 8);
	if (ret != 8)
		return -1;
	return 0;
}

int SendResponseData(int Sock, MI_U8 *SndBuf, int SndLen)
{
	int ret = -1;

	if (Sock < 1 || SndBuf == 0 || (int)SndLen < 1)
		return ret;
	ret = mst_NoBlock_Send(Sock, SndBuf, SndLen);
	if (ret != SndLen) {
		printf("[%s][%s][%d][%d]\n", "macaron/iqserver_cmd_handle.c", __func__, ret, SndLen);
		return -1;
	}
	return 0;
}

extern MI_S32 g_vpeChn;

MI_S32 MI_IQSERVER_ProcessCmd(MI_IQSERVER_CmdHeader_t CmdHeader, char *CmdBuf, MI_U32 CmdLen, char **GetBuf, int *GetLen)
{
	int ret = -1;

	printf("[%s][%s] start \n", "macaron/iqserver_cmd_handle.c", __FUNCTION__);

	*GetLen = 0;

	

	if (CmdHeader.CmdType == E_MI_IQSERVER_CMD_GET_MODE || CmdHeader.CmdType == E_MI_IQSERVER_CMD_GET_API) {
		free(*GetBuf);
		*GetBuf = (char *)malloc(0x19000);
		if (*GetBuf == NULL) {
			printf("[%s][%s] realloc GetBuf failed \n", "macaron/iqserver_cmd_handle.c", __FUNCTION__);
			return ret;
		}
	}

	switch (CmdHeader.CmdType) {
	case E_MI_IQSERVER_CMD_GET_MODE:
		ret = MI_IQSERVER_GetCameraMode(CmdBuf, CmdHeader.CmdLen, *GetBuf, GetLen);
		ret = 0;
		break;
	case E_MI_IQSERVER_CMD_SET_MODE:
		ret = 0;
		break;
	case E_MI_IQSERVER_CMD_GET_PIC:
		ret = MI_IQSERVER_GetPicture(CmdBuf, CmdHeader.CmdLen, GetBuf, GetLen);
		break;
	case E_MI_IQSERVER_CMD_SET_API:
		ret = MI_IQSERVER_SetApi(g_vpeChn, CmdBuf, CmdHeader.CmdLen);
		break;
	case E_MI_IQSERVER_CMD_GET_API:
		ret = MI_IQSERVER_GetApi(g_vpeChn, CmdBuf, CmdHeader.CmdLen, *GetBuf, GetLen);
		break;
	case E_MI_IQSERVER_CMD_DOWNLOAD_FILE:
		ret = MI_IQSERVER_DownloadFile(CmdBuf, CmdHeader.CmdLen, GetBuf, GetLen);
		break;
	default:
		break;
	}

	printf("[%s][%s] end \n", "macaron/iqserver_cmd_handle.c", __FUNCTION__);
	return ret;
}

int mst_Set_Sock_NoDelay(int Sock)
{
	int opt = 1;
	if (Sock <= 0)
		return -1;
	return setsockopt(Sock, IPPROTO_TCP, TCP_NODELAY, &opt, sizeof(opt));
}

int mst_Set_Sock_KeepAlive(int Sock)
{
	int opt = 1;
	if (Sock <= 0)
		return -1;
	return setsockopt(Sock, SOL_SOCKET, SO_KEEPALIVE, &opt, sizeof(opt));
}

int mst_Set_Sock_ReuseAddr(int Sock, int ReuseAddr)
{
	if (Sock <= 0)
		return -1;
	return setsockopt(Sock, SOL_SOCKET, SO_REUSEADDR, &ReuseAddr, sizeof(ReuseAddr));
}

int mst_Set_Sock_SendTimeout(int Sock, int SendTimeO)
{
	struct timeval sendTo;

	if (Sock < 1)
		return -1;
	sendTo.tv_sec = SendTimeO / 1000;
	sendTo.tv_usec = (SendTimeO % 1000) * 1000;
	return setsockopt(Sock, SOL_SOCKET, SO_SNDTIMEO, &sendTo, sizeof(sendTo));
}

int mst_Set_Sock_RecvTimeout(int Sock, int RecvTimeO)
{
	struct timeval rcvTo;

	if (Sock < 1)
		return -1;
	rcvTo.tv_sec = RecvTimeO / 1000;
	rcvTo.tv_usec = (RecvTimeO % 1000) * 1000;
	return setsockopt(Sock, SOL_SOCKET, SO_RCVTIMEO, &rcvTo, sizeof(rcvTo));
}

int mst_Set_Sock_SendBuf(int Sock, int SendBuf)
{
	if (Sock <= 0)
		return -1;
	return setsockopt(Sock, SOL_SOCKET, SO_SNDBUF, &SendBuf, sizeof(SendBuf));
}

int mst_Set_Sock_RecvBuf(int Sock, int RcvBuf)
{
	if (Sock <= 0)
		return -1;
	return setsockopt(Sock, SOL_SOCKET, SO_RCVBUF, &RcvBuf, sizeof(RcvBuf));
}

int mst_Set_Sock_NoBlock(int Sock)
{
	int bNoBlock = 1;
	if (Sock <= 0)
		return -1;
	return ioctl(Sock, FIONBIO, &bNoBlock);
}

int mst_Set_Sock_Attr(int Sock, int SndTimeO, int RcvTimeO, int SndBuf, int RcvBuf)
{
	int ret = 0;

	if (Sock <= 0)
		return -1;
	mst_Set_Sock_KeepAlive(Sock);
	if (SndTimeO != 0 && mst_Set_Sock_SendTimeout(Sock, SndTimeO) < 0)
		ret = -1;
	if (RcvTimeO != 0 && mst_Set_Sock_RecvTimeout(Sock, RcvTimeO) < 0)
		ret = -1;
	if (SndBuf != 0 && mst_Set_Sock_SendBuf(Sock, SndBuf) < 0)
		ret = -1;
	if (RcvBuf != 0 && mst_Set_Sock_RecvBuf(Sock, RcvBuf) < 0)
		ret = -1;
	return ret;
}

int mst_Sock_Listen(int Ip, int Port)
{
	int ListenSock = 0;
	struct sockaddr_in SockAddr;

	printf("[%s][%s] start \n", "macaron/iqserver_net_fun.c", __func__);

	ListenSock = socket(AF_INET, SOCK_STREAM, 0);
	if (ListenSock <= 0) {
		printf("[%s][%s] create socket failed\n", "macaron/iqserver_net_fun.c", __func__);
		return -1;
	}
	printf("[%s][%s] ListenSock=%d\n", "macaron/iqserver_net_fun.c", __func__, ListenSock);

	SockAddr.sin_family = AF_INET;
	SockAddr.sin_port = htons(Port);
	SockAddr.sin_addr.s_addr = htonl(INADDR_ANY);

	mst_Set_Sock_ReuseAddr(ListenSock, 1);

	if (bind(ListenSock, (struct sockaddr *)&SockAddr, sizeof(SockAddr)) < 0) {
		mst_Sock_Close(ListenSock);
		printf("[%s][%s] bind failed,%s \n", "macaron/iqserver_net_fun.c", __func__, strerror(errno));
		return -1;
	}
	if (listen(ListenSock, 1) < 0) {
		mst_Sock_Close(ListenSock);
		printf("[%s][%s] listen failed \n", "macaron/iqserver_net_fun.c", __func__);
		return -1;
	}

	printf("[%s][%s] end \n", "macaron/iqserver_net_fun.c", __func__);
	return ListenSock;
}

int mst_Sock_Connect(const char *hostname, const char *serv)
{
	int n;
	struct addrinfo *ressave;
	int sockfd;
	struct addrinfo hints;
	struct addrinfo *res;

	bzero(&hints, sizeof(struct addrinfo));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	n = getaddrinfo(hostname, serv, &hints, &res);
	if (n != 0) {
		printf("tcp connect error for %s, %s:%s\n", hostname, serv, gai_strerror(n));
		return -1;
	}
	ressave = res;
	do {
		sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
		if (sockfd < 0)
			continue;
		if (connect(sockfd, res->ai_addr, res->ai_addrlen) == 0)
			break;
		close(sockfd);
	} while ((res = res->ai_next) != NULL);
	if (res == NULL) {
		printf("tcp_connect error for %s, %s\n", hostname, serv);
		
		freeaddrinfo(ressave);
		return -1;
	}
	freeaddrinfo(ressave);
	return sockfd;
}

extern int SleepTime;

int mst_ListenSockCreate(int Ip, int Port)
{
	int Sock = 0;

	Sock = mst_Sock_Listen(Ip, Port);
	if (Sock > 0) {
		mst_Set_Sock_NoDelay(Sock);
		mst_Set_Sock_Attr(Sock, 0, 0, 0x1000, 0x1000);
		SleepTime = 1000;
	}
	return Sock;
}

extern int SleepTime;

int mst_ConnectSockCreate(const char *Domain, const char *Port)
{
	int Sock = 0;

	Sock = mst_Sock_Connect(Domain, Port);
	if (Sock > 0) {
		mst_Set_Sock_NoDelay(Sock);
		mst_Set_Sock_Attr(Sock, 0, 0, 0x1000, 0x1000);
		SleepTime = 10000;
	}
	return Sock;
}

int mst_Sock_Close(int sock)
{
	if (sock > 0) {
		close(sock);
		return 0;
	}
	return -1;
}

int mst_Select(int *sockfdArray, int sockfdNum, int sockfdType, int timeout)
{
	int maxfd = 0;
	int index = 0;
	int ret = 0;
	fd_set read_fd;
	fd_set *p_read_fd = NULL;
	fd_set write_fd;
	fd_set *p_write_fd = NULL;
	fd_set except_fd;
	fd_set *p_except_fd = NULL;
	struct timeval timeO;
	struct timeval *p_time_out = NULL;

	if (sockfdArray == NULL || sockfdNum <= 0)
		return -1;

	if (timeout > 0) {
		timeO.tv_sec = timeout / 1000;
		timeO.tv_usec = (timeout % 1000) * 1000;
		p_time_out = &timeO;
	}

	if (sockfdType & 1) {
		p_read_fd = &read_fd;
		FD_ZERO(p_read_fd);
	}
	if (sockfdType & 2) {
		p_write_fd = &write_fd;
		FD_ZERO(p_write_fd);
	}
	if (sockfdType & 4) {
		p_except_fd = &except_fd;
		FD_ZERO(p_except_fd);
	}

	for (index = 0; index < sockfdNum; index++) {
		if (sockfdArray[index] <= 0)
			continue;
		maxfd = sockfdArray[index] > maxfd ? sockfdArray[index] : maxfd;
		if (p_read_fd != NULL)
			FD_SET(sockfdArray[index], p_read_fd);
		if (p_write_fd != NULL)
			FD_SET(sockfdArray[index], p_write_fd);
		if (p_except_fd != NULL)
			FD_SET(sockfdArray[index], p_except_fd);
	}

	if (maxfd <= 0) {
		printf("[%s][%s] maxfd=%d \n", "macaron/iqserver_net_fun.c", __func__, maxfd);
		return -1;
	}
	maxfd++;

retry:
	ret = select(maxfd, p_read_fd, p_write_fd, p_except_fd, p_time_out);
	if (ret < 0 && errno == EINTR)
		goto retry;

	if (ret < 0)
		return -1;
	if (ret == 0)
		return ret;

	for (index = 0; index < sockfdNum; index++) {
		if (sockfdArray[index] < 0)
			continue;
		if (p_read_fd != NULL) {
			if (FD_ISSET(sockfdArray[index], p_read_fd))
				return sockfdArray[index] | 0x10000;
		} else if (p_write_fd != NULL) {
			if (FD_ISSET(sockfdArray[index], p_write_fd))
				return sockfdArray[index] | 0x20000;
		} else if (p_except_fd != NULL) {
			if (FD_ISSET(sockfdArray[index], p_except_fd))
				return sockfdArray[index] | 0x40000;
		}
	}

	return 0;
}

int mst_Sock_Accept(int Sock, struct sockaddr *pSockAddr, int *pSockAddrLen)
{
	int ret = -1;
again:
	ret = accept(Sock, pSockAddr, (socklen_t *)pSockAddrLen);
	if (ret < 0 && errno == ECONNABORTED)
		goto again;
	return ret;
}

int mst_NoBlock_Recv(int Sock, char *pRcvBuf, int BufSize, int RcvSize)
{
	int ret = -1;
	int TryTime = 0;
	int TotalSize = 0;
	int Received = 0;

	if (Sock <= 0 || pRcvBuf == NULL || BufSize <= 0)
		return ret;

	

	TotalSize = RcvSize <= 0 || RcvSize > BufSize ? BufSize : RcvSize;

	while (Received < TotalSize) {
		ret = recv(Sock, pRcvBuf + Received, TotalSize - Received, 0);
		if (ret == 0)
			return -1;
		if (ret < 0) {
			if (errno == ECONNRESET)
				return -1;
			if (errno == EAGAIN || errno == EINTR || errno == EWOULDBLOCK) {
				if (TryTime++ < 500) {
					usleep(10000);
					continue;
				}
				break;
			}
			return -1;
		}
		TryTime = 0;
		Received += ret;
		if (RcvSize <= 0)
			break;
	}
	return Received;
}

#ifndef EWOULDBLOCK
#define EWOULDBLOCK EAGAIN
#endif

extern int SleepTime;

int mst_NoBlock_Send(int Sock, char *SndBuf, int Size)
{
	int TryTime;
	int TotalSize;
	int Sended;

	Sended = 0;
	TryTime = 0;
	TotalSize = Size;
	if (Sock < 0 || SndBuf == NULL || Size <= 0)
		return 0;
	while (TotalSize > 0) {
		

		Sended = send(Sock, SndBuf, TotalSize, MSG_NOSIGNAL);
		if (Sended == 0)
			return -1;
		if (Sended < 0) {
			if (errno == EAGAIN || errno == EINTR || errno == EWOULDBLOCK) {
				if (TryTime++ < 4000) {
					usleep(SleepTime);
					continue;
				}
				break;
			}
			return -1;
		}
		TryTime = 0;
		SndBuf += Sended;
		TotalSize -= Sended;
	}
	return Size - TotalSize;
}

extern char iqserver_data_path[];
extern int stat_iq(const char *path, struct stat *buf);

int IQSERVER_load_xml_data(char **pData, MI_S32 *data_size)
{
	int ret = 0;
	char filepath[128];

	sprintf(filepath, "%s%s", iqserver_data_path, "isp_api.xml");
	printf("ISP_API_XML .path=%s\n\n", filepath);

	if (access(filepath, F_OK) == 0) {
		char *xml_data_buf = NULL;
		int fd_from;
		struct stat stat_p;

		

		fd_from = open(filepath, O_RDONLY);
		if (fd_from == -1) {
			printf("Unable to open file:%s\n", filepath);
			return -1;
		}
		if (stat_iq(filepath, &stat_p) == -1) {
			printf("file: stat error\n");
			close(fd_from);
			return -1;
		}
		xml_data_buf = (char *)mmap(NULL, stat_p.st_size, PROT_READ, MAP_SHARED, fd_from, 0);
		if (xml_data_buf == MAP_FAILED) {
			printf("mmap error\n");
			close(fd_from);
			return -1;
		}
		*pData = (char *)malloc(stat_p.st_size);
		if (*pData == NULL) {
			printf("malloc error\n");
			munmap(xml_data_buf, stat_p.st_size);
			close(fd_from);
			return -1;
		}
		*data_size = stat_p.st_size;
		printf("[%s]:data_size=%d\n", __FUNCTION__, *data_size);
		memcpy(*pData, xml_data_buf, stat_p.st_size);
		munmap(xml_data_buf, stat_p.st_size);
		close(fd_from);
	} else {
		ret = -1;
	}
	return ret;
}
