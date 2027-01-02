#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <unistd.h>

#include "iqclient.h"
#include "iqserver_type.h"

typedef struct {
	char CmdBuf[32000];
	int sockfd;
	int portno;
	int n;
	struct hostent *server;
	struct sockaddr_in serv_addr;
} IPC_handle;

int IPC_ISP_Init(IPC_ISP_Handle *phnd)
{
	IPC_handle *hnd = malloc(sizeof(IPC_handle));

	if (hnd == NULL) {
		printf("hnd malloc  error");
		return -1;
	}
	hnd->portno = atoi(IQSERVER_PORT);
	hnd->sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (hnd->sockfd < 0) {
		printf("ERROR opening socket");
		free(hnd);
		return -1;
	}
	hnd->server = gethostbyname("127.0.0.1");
	if (hnd->server == NULL) {
		printf("ERROR, no such host\n");
		close(hnd->sockfd);
		free(hnd);
		return -1;
	}
	bzero(&hnd->serv_addr, sizeof(hnd->serv_addr));
	hnd->serv_addr.sin_family = AF_INET;
	bcopy(hnd->server->h_addr, &hnd->serv_addr.sin_addr.s_addr, hnd->server->h_length);
	hnd->serv_addr.sin_port = htons(hnd->portno);
	if (connect(hnd->sockfd, (struct sockaddr *)&hnd->serv_addr, sizeof(hnd->serv_addr)) < 0) {
		printf("ERROR connecting");
		close(hnd->sockfd);
		free(hnd);
		return -1;
	}
	*phnd = hnd;
	return 0;
}

int IPC_ISP_Deinit(IPC_ISP_Handle hnd)
{
	IPC_handle *handle = hnd;

	if (handle == NULL) {
		printf("handle is NULL, return -1");
		return -1;
	}
	close(handle->sockfd);
	free(handle);
	return 0;
}

int IPC_write(IPC_handle *handle, int CmdLen)
{
	int n = write(handle->sockfd, handle->CmdBuf, CmdLen);

	if (n < 0) {
		printf("ERROR reading from socket");
		return -1;
	}
	return 0;
}

int IPC_read(IPC_handle *handle, int DataLen)
{
	int n;

	if (DataLen < 0 || DataLen > sizeof(handle->CmdBuf))
		DataLen = sizeof(handle->CmdBuf);
	n = read(handle->sockfd, handle->CmdBuf, DataLen);
	if (n < 0) {
		perror("ERROR reading from socket");
		return -1;
	}
	return 0;
}

int IPC_write_file(int Sock, char *SndBuf, int Size)
{
	int SleepTime = 1000;
	int Sended;
	int TryTime = 0;
	int TotalSize = Size;

	if (Sock < 0 || SndBuf == NULL || Size <= 0)
		return 0;

	while (TotalSize > 0) {
		Sended = send(Sock, SndBuf, TotalSize, MSG_NOSIGNAL);
		if (Sended == 0)
			return -1;
		if (Sended < 0) {
			if (errno == EAGAIN || errno == EINTR) {
				if (TryTime++ >= 4000)
					break;
				usleep(SleepTime);
				continue;
			}
			return -1;
		}
		TryTime = 0;
		SndBuf += Sended;
		TotalSize -= Sended;
	}
	return Size - TotalSize;
}

int IPC_read_file(int Sock, char *pRcvBuf, int BufSize, int RcvSize)
{
	int ret;
	int TryTime = 0;
	int TotalSize = BufSize;
	int Received = 0;

	if (Sock <= 0 || pRcvBuf == NULL || BufSize <= 0)
		return 0;

	if (RcvSize > 0)
		TotalSize = RcvSize;
	do {
		ret = recv(Sock, pRcvBuf + Received, TotalSize - Received, 0);
		if (ret == 0)
			return -1;
		if (ret < 0) {
			if (errno == ECONNRESET)
				return -1;
			if (errno == EAGAIN || errno == EINTR) {
				if (TryTime++ >= 500)
					break;
				usleep(10000);
				continue;
			}
			return -1;
		}
		TryTime = 0;
		Received += ret;
		if (RcvSize <= 0)
			break;
	} while (Received < TotalSize);
	return Received;
}

IQ_CMD_RESPONSE_S IPC_GetResponse(IPC_ISP_Handle hnd)
{
	IPC_handle *handle = hnd;
	IQ_CMD_RESPONSE_S ResBuf;
	int n = read(handle->sockfd, &ResBuf, sizeof(ResBuf));

	if (n < 0)
		perror("ERROR reading from socket");
	if (n != sizeof(ResBuf)) {
		ResBuf.ResCode = IQ_RES_ERROR;
		ResBuf.DataLen = 0;
	}
	return ResBuf;
}

int IPC_ISP_SetExposureAttr(IPC_ISP_Handle hnd, ExpoAttr_t Attr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_ExposureAttr;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(ExpoAttr_t);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &Attr, sizeof(ExpoAttr_t));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetExposureAttr(IPC_ISP_Handle hnd, ExpoAttr_t *Attr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_ExposureAttr;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(Attr, handle->CmdBuf + 8, sizeof(ExpoAttr_t));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_SetWhiteBalanceAttr(IPC_ISP_Handle hnd, WBAttr_t WBAttr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_WhiteBalanceAttr;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(WBAttr_t);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &WBAttr, sizeof(WBAttr_t));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_QueryWBInfo(IPC_ISP_Handle hnd, AwbInfo_t *pWBInfo)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_QueryWBInfo;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(pWBInfo, handle->CmdBuf + 8, sizeof(AwbInfo_t));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_QueryExposureInfo(IPC_ISP_Handle hnd, ExpoInfo_t *pExpInfo)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_QueryExposureInfo;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(pExpInfo, handle->CmdBuf + 8, sizeof(ExpoInfo_t));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetWhiteBalanceAttr(IPC_ISP_Handle hnd, WBAttr_t *WBAttr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_WhiteBalanceAttr;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(WBAttr, handle->CmdBuf + 8, sizeof(WBAttr_t));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_SetWhiteBalanceAttrEX(IPC_ISP_Handle hnd, WBAttrEX_t WBAttr_ex)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_WhiteBalanceAttrEX;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(WBAttrEX_t);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &WBAttr_ex, sizeof(WBAttrEX_t));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetWhiteBalanceAttrEX(IPC_ISP_Handle hnd, WBAttrEX_t *WBAttr_ex)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_WhiteBalanceAttrEX;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(WBAttr_ex, handle->CmdBuf + 8, sizeof(WBAttrEX_t));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_SetBlackLevel(IPC_ISP_Handle hnd, OBCAttr_t nBlackLevel)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_BlackLevel;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(OBCAttr_t);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &nBlackLevel, sizeof(OBCAttr_t));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetBlackLevel(IPC_ISP_Handle hnd, OBCAttr_t *nBlackLevel)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_BlackLevel;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(nBlackLevel, handle->CmdBuf + 8, sizeof(OBCAttr_t));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_SetDP(IPC_ISP_Handle hnd, DynamicDPAttr_t nDefectPixel)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_DP;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(DynamicDPAttr_t);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &nDefectPixel, sizeof(DynamicDPAttr_t));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetDP(IPC_ISP_Handle hnd, DynamicDPAttr_t *nDefectPixel)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_DP;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(nDefectPixel, handle->CmdBuf + 8, sizeof(DynamicDPAttr_t));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_SetCrosstalk(IPC_ISP_Handle hnd, CrosstalkAttr_t nCrosstalk)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_Crosstalk;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(CrosstalkAttr_t);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &nCrosstalk, sizeof(CrosstalkAttr_t));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetCrosstalk(IPC_ISP_Handle hnd, CrosstalkAttr_t *nCrosstalk)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_Crosstalk;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(nCrosstalk, handle->CmdBuf + 8, sizeof(CrosstalkAttr_t));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_SetAntiFalseColor(IPC_ISP_Handle hnd, FalseColorAttr_t nFalseColor)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_AntiFalseColor;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(FalseColorAttr_t);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &nFalseColor, sizeof(FalseColorAttr_t));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetAntiFalseColor(IPC_ISP_Handle hnd, FalseColorAttr_t *nFalseColor)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_AntiFalseColor;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(nFalseColor, handle->CmdBuf + 8, sizeof(FalseColorAttr_t));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_SetCCM(IPC_ISP_Handle hnd, RGBMatrixAttr_t RGBMatrix)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_CCM;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(RGBMatrixAttr_t);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &RGBMatrix, sizeof(RGBMatrixAttr_t));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetCCM(IPC_ISP_Handle hnd, RGBMatrixAttr_t *RGBMatrix)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_CCM;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(RGBMatrix, handle->CmdBuf + 8, sizeof(RGBMatrixAttr_t));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_SetSaturation(IPC_ISP_Handle hnd, SaturationAttr_t sSaturation)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_Saturation;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(SaturationAttr_t);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &sSaturation, sizeof(SaturationAttr_t));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetSaturation(IPC_ISP_Handle hnd, SaturationAttr_t *sSaturation)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_Saturation;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(sSaturation, handle->CmdBuf + 8, sizeof(SaturationAttr_t));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_SetDRC(IPC_ISP_Handle hnd, DRCAttr_t DRCAttr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_DRC;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(DRCAttr_t);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &DRCAttr, sizeof(DRCAttr_t));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetDRC(IPC_ISP_Handle hnd, DRCAttr_t *DRCAttr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_DRC;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(DRCAttr, handle->CmdBuf + 8, sizeof(DRCAttr_t));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_SetDefog(IPC_ISP_Handle hnd, DefogAttr_t DefogAttr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_Defog;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(DefogAttr_t);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &DefogAttr, sizeof(DefogAttr_t));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetDefog(IPC_ISP_Handle hnd, DefogAttr_t *DefogAttr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_Defog;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(DefogAttr, handle->CmdBuf + 8, sizeof(DefogAttr_t));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_SetSharpness(IPC_ISP_Handle hnd, SharpnessAttr_t SharpnessAttr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_Sharpness;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(SharpnessAttr_t);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &SharpnessAttr, sizeof(SharpnessAttr_t));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetSharpness(IPC_ISP_Handle hnd, SharpnessAttr_t *SharpnessAttr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_Sharpness;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(SharpnessAttr, handle->CmdBuf + 8, sizeof(SharpnessAttr_t));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_SetLightness(IPC_ISP_Handle hnd, LightnessAttr_t LightnessAttr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_Lightness;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(LightnessAttr_t);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &LightnessAttr, sizeof(LightnessAttr_t));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetLightness(IPC_ISP_Handle hnd, LightnessAttr_t *LightnessAttr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_Lightness;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(LightnessAttr, handle->CmdBuf + 8, sizeof(LightnessAttr_t));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_SetBrightness(IPC_ISP_Handle hnd, BrightnessAttr_t BrightnessAttr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_Brightness;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(BrightnessAttr_t);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &BrightnessAttr, sizeof(BrightnessAttr_t));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetBrightness(IPC_ISP_Handle hnd, BrightnessAttr_t *BrightnessAttr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_Brightness;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(BrightnessAttr, handle->CmdBuf + 8, sizeof(BrightnessAttr_t));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetFileID(IPC_ISP_Handle hnd, U32 *file_id)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_COMMON_FILE_ID;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	printf("ret.DataLen=%d\n", ret.DataLen);
	memcpy(file_id, handle->CmdBuf + 8, sizeof(U32));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_SetGamma(IPC_ISP_Handle hnd, GammaAttr_t GammaAttr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_Gamma;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(GammaAttr_t);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &GammaAttr, sizeof(GammaAttr_t));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetGamma(IPC_ISP_Handle hnd, GammaAttr_t *GammaAttr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_Gamma;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(GammaAttr, handle->CmdBuf + 8, sizeof(GammaAttr_t));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_SetContrast(IPC_ISP_Handle hnd, ContrastAttr_t ContrastAttr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_Contrast;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(ContrastAttr_t);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &ContrastAttr, sizeof(ContrastAttr_t));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetContrast(IPC_ISP_Handle hnd, ContrastAttr_t *ContrastAttr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_Contrast;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(ContrastAttr, handle->CmdBuf + 8, sizeof(ContrastAttr_t));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_SetACM(IPC_ISP_Handle hnd, ACMAttr_t ACMAttr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_ACM;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(ACMAttr_t);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &ACMAttr, sizeof(ACMAttr_t));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetACM(IPC_ISP_Handle hnd, ACMAttr_t *ACMAttr)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_ISP_ACM;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(ACMAttr, handle->CmdBuf + 8, sizeof(ACMAttr_t));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetDBPath(IPC_ISP_Handle hnd, CaliDBPath *cali_db_path)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_CALIBRATION_CaliDBPath;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(cali_db_path, handle->CmdBuf + 8, sizeof(CaliDBPath));
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_SetDBPath(IPC_ISP_Handle hnd, CaliDBPath cali_db_path)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_CALIBRATION_CaliDBPath;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(CaliDBPath);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &cali_db_path, sizeof(CaliDBPath));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetCaliPath(IPC_ISP_Handle hnd, CaliDataPath *cali_path)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_CALIBRATION_CaliPath;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(CaliDataPath);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, cali_path, sizeof(CaliDataPath));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(cali_path, handle->CmdBuf + 8, sizeof(CaliDataPath));
	printf("cali_path=%s\n", cali_path->filepath);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_SetCaliPath(IPC_ISP_Handle hnd, CaliDataPath cali_path)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_CALIBRATION_CaliPath;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(CaliDataPath);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &cali_path, sizeof(CaliDataPath));
	printf("cali_path=%s\n\n", cali_path.filepath);

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_CaliBVAV(IPC_ISP_Handle hnd, AeCaliCtrl_t *pCtrl)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_CALIBRATION_CaliBVAV;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(AeCaliCtrl_t);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, pCtrl, sizeof(AeCaliCtrl_t));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_CaliBVAV_Apply(IPC_ISP_Handle hnd, CaliItem cali_item)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_CALIBRATION_Apply;
	short ParamNum = 1;
	int Param1Offset = 0;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_SET_API;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(CaliItem);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &cali_item, sizeof(CaliItem));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetCaliInfo(IPC_ISP_Handle hnd, CalibrationINFO *cali_info)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID = ID_API_CALIBRATION_CaliInfo;
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	CmdHeader.CmdType = CAMERA_CMD_GET_API;
	CmdHeader.CmdLen = sizeof(API_ID);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	IPC_read(handle, ret.DataLen);
	memcpy(cali_info, handle->CmdBuf + 8, sizeof(CalibrationINFO));
	printf("===> cali_info=%d\n", cali_info->bAE);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

int IPC_ISP_GetCaliData(IPC_ISP_Handle hnd, CaliItem cali_item, char **pData, S32 *pDataSize)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID;
	short ParamNum;
	int Param1Offset;
	IQ_CMD_RESPONSE_S ret;
	int data_size;
	char *pBuf;
	int ret_size;

	if (handle == NULL)
		return -1;
	printf("%s:%d\n", __FUNCTION__, 1405);
	API_ID = FILE_ID_CALIBRATION_DATA;
	ParamNum = 1;
	Param1Offset = 0;
	CmdHeader.CmdType = CAMERA_CMD_DOWNLOAD_FILE;
	CmdHeader.CmdLen = sizeof(API_ID) + sizeof(ParamNum) + sizeof(Param1Offset) + sizeof(CaliItem);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, &Param1Offset, sizeof(Param1Offset));
	memcpy(handle->CmdBuf + 16, &cali_item, sizeof(CaliItem));

	IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	ret = IPC_GetResponse(hnd);
	printf("ret.DataLen=%d\n", ret.DataLen);
	data_size = ret.DataLen - 8;
	if (data_size < 0)
		return -1;
	pBuf = malloc(ret.DataLen);
	ret_size = IPC_read_file(handle->sockfd, pBuf, ret.DataLen, ret.DataLen);
	printf("recv data len=%d\n", ret_size);
	if (ret_size != ret.DataLen) {
		free(pBuf);
		return -1;
	}
	printf("data_size=%d\n", data_size);
	*pDataSize = data_size;
	*pData = malloc(data_size);
	if (*pData != NULL)
		memcpy(*pData, pBuf + 8, data_size);
	free(pBuf);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}

static int init_cmd_header(IQ_CMD_HEADER_S *CmdHeader, CAMERA_EXT_CMD_TYPE type, int param_num, int param_size)
{
	CmdHeader->CmdType = type;
	CmdHeader->CmdLen = 4 + param_num * 4 + param_size;
	return 0;
}

int IPC_ISP_SetCaliData(IPC_ISP_Handle hnd, CaliItem cali_item, char *pData, S32 pDataSize)
{
	IPC_handle *handle = hnd;
	IQ_CMD_HEADER_S CmdHeader;
	short API_ID;
	short ParamNum;
	int ParamDataSize;
	int ParamOffset[2];
	IQ_CMD_RESPONSE_S ret;

	if (handle == NULL)
		return -1;
	printf("[%s->%d]:\n\n", __FUNCTION__, 1494);
	API_ID = ID_API_CALIBRATION_CaliData;
	ParamNum = 2;
	ParamDataSize = sizeof(CaliItem) + pDataSize;
	ParamOffset[0] = 0;
	ParamOffset[1] = sizeof(CaliItem);
	init_cmd_header(&CmdHeader, CAMERA_CMD_SET_API, ParamNum, ParamDataSize);
	memcpy(handle->CmdBuf, &CmdHeader, sizeof(CmdHeader));
	memcpy(handle->CmdBuf + 8, &API_ID, sizeof(API_ID));
	memcpy(handle->CmdBuf + 10, &ParamNum, sizeof(ParamNum));
	memcpy(handle->CmdBuf + 12, ParamOffset, sizeof(ParamOffset));
	memcpy(handle->CmdBuf + 20, &cali_item, sizeof(CaliItem));
	if (pData == NULL || pDataSize < 0)
		return -1;
	if (pDataSize <= sizeof(handle->CmdBuf) - 24) {
		memcpy(handle->CmdBuf + 24, pData, pDataSize);
		IPC_write(handle, sizeof(CmdHeader) + CmdHeader.CmdLen);
	} else {
		IPC_write(handle, 24);
		IPC_write_file(handle->sockfd, pData, pDataSize);
	}
	ret = IPC_GetResponse(hnd);
	return ret.ResCode == IQ_RES_OK ? 0 : -1;
}
