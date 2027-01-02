#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "iqserver.h"
#include "iqserver_cmd_handle.h"
#include "iqserver_mi.h"
#include "iqserver_net_fun.h"
#include "iqserver_util.h"
#include "thread_stack.h"

const char *IQSERVER_VER = "MVX2##I3g716b24bCM_IQSVR####[BR:I3_master]#XVM";
const char *ServerDomain = "invoker.tk";
const char *ConnectPort = IQSERVER_PORT;
IQServer_Mode eMode;
int g_height = 1080;
int g_width = 1920;
int bExit;
pthread_t threadHdl;

void thread_cmd_handle(void *arg)
{
	int ret;
	int Sock = *(int *)arg;
	IQ_CMD_HEADER_S CmdHeader;

	printf("[%s][%s] start \n", __FILE__, __func__);
	printf("version: %s\n", IQSERVER_VER);

	if (Sock < 0)
		return;

	mst_Set_Sock_Attr(Sock, 1, 3000, 3000, 8192);
	mst_Set_Sock_NoBlock(Sock);

	while (!bExit) {
		ret = mst_Select(&Sock, 1, 1, 1000);
		if (ret == -1) {
			printf("[%s][%s] mst_Select failed \n", __FILE__, __func__);
			break;
		} else if (ret == 0) {
			continue;
		}
		if (ret == (Sock | (1 << 16))) {
			int len = sizeof(CmdHeader);

			memset(&CmdHeader, 0, sizeof(CmdHeader));
			ret = mst_NoBlock_Recv(Sock, (char *)&CmdHeader, sizeof(CmdHeader), sizeof(CmdHeader));
			if (ret <= 0) {
				printf("[%s][%s] sock colse:ret=%d \n", __FILE__, __func__, ret);
				break;
			}
			if (ret != len) {
				printf("[%s][%s] sock ret(%d)!=len(%d) \n", __FILE__, __func__, ret, len);
				continue;
			}
			ParseAndHandleCmd(Sock, CmdHeader);
		}
	}

	mst_Sock_Close(Sock);
	printf("[%s][%s] end \n", __FILE__, __func__);
}

void thread_listen_handle(void)
{
	int ret;
	int hConnSock;
	int hListenSock;
	struct sockaddr_in addr;
	pthread_t threadConn;

	printf("[%s][%s] start \n", __FILE__, __func__);
	hConnSock = 0;
	hListenSock = 0;
	MiInit();

	while (!bExit) {
		if (hListenSock <= 0) {
			hListenSock = mst_ListenSockCreate(INADDR_ANY, 9876);
			if (hListenSock <= 0) {
				printf("[%s][%s] create listen port failed \n", __FILE__, __func__);
				MiExit();
				return;
			}
		}

		ret = mst_Select(&hListenSock, 1, 1, 1000);
		if (ret == -1) {
			printf("[%s][%s] mst_Select failed,%s \n", __FILE__, __func__, strerror(errno));
			mst_Sock_Close(hListenSock);
			hListenSock = 0;
			continue;
		} else if (ret == 0) {
			continue;
		}
		if (ret == (hListenSock | (1 << 16))) {
			int len = sizeof(addr);

			hConnSock = mst_Sock_Accept(hListenSock, (struct sockaddr *)&addr, &len);
			if (hConnSock < 0) {
				printf("[%s][%s] accept failed,%s \n", __FILE__, __func__, strerror(errno));
				continue;
			}
			if (thread_create(&threadConn, (void *(*)(void *))thread_cmd_handle, &hConnSock) == 0)
				pthread_join(threadConn, NULL);
			else
				mst_Sock_Close(hConnSock);
		}
	}

	MiExit();
	mst_Sock_Close(hListenSock);
	printf("[%s][%s] end \n", __FILE__, __func__);
}

void thread_connect_handle(void)
{
	int ret;
	int hConnSock = 0;
	char *ServerSend = "LinkFromIQServer";
	char ServerReturn[16];
	char CharID[8];
	int ID;
	pthread_t threadConn;

	printf("[%s][%s] start \n", __FILE__, __func__);
	MiInit();

	while (!bExit) {
		hConnSock = mst_ConnectSockCreate(ServerDomain, ConnectPort);
		if (hConnSock <= 0) {
			printf("[%s][%s] create connect port failed \n", __FILE__, __func__);
			MiExit();
			return;
		}

		ret = mst_Select(&hConnSock, 1, 2, 1000);
		if (ret == -1) {
			printf("[%s][%s] mst_Select failed,%s \n", __FILE__, __func__, strerror(errno));
			mst_Sock_Close(hConnSock);
			continue;
		} else if (ret == 0) {
			continue;
		}
		if (ret != (hConnSock | (2 << 16)))
			continue;

		ret = mst_NoBlock_Send(hConnSock, ServerSend, strlen(ServerSend));
		if (ret != strlen(ServerSend)) {
			printf("[%s][%s] mst_NoBlock_Send failed \n", __FILE__, __func__);
			mst_Sock_Close(hConnSock);
			continue;
		}

		memset(ServerReturn, 0, sizeof(ServerReturn));
		ret = mst_NoBlock_Recv(hConnSock, ServerReturn, sizeof(ServerReturn), 12);
		if (ret <= 0) {
			printf("[%s][%s] mst_NoBlock_Recv failed \n", __FILE__, __func__);
			mst_Sock_Close(hConnSock);
			continue;
		}
		if (ret != 12) {
			printf("[%s][%s] Recv lenth is not match :%d\n", __FILE__, __func__, ret);
			mst_Sock_Close(hConnSock);
			continue;
		}

		strcpy(CharID, ServerReturn + 8);
		ID = atoi(CharID);
		if (ID == 0) {
			printf("[%s][%s] CharID is not match :%s\n", __FILE__, __func__, CharID);
			mst_Sock_Close(hConnSock);
			continue;
		}
		printf("ID:%d\n", ID);
		if (thread_create(&threadConn, (void *(*)(void *))thread_cmd_handle, &hConnSock) == 0)
			pthread_join(threadConn, NULL);
		else
			mst_Sock_Close(hConnSock);
	}

	MiExit();
	mst_Sock_Close(hConnSock);
	printf("[%s][%s] end \n", __FILE__, __func__);
}

int IQSERVER_Open(int width, int height, int serverMode)
{
	g_width = width;
	g_height = height;
	MI_VI_SetDropFrameCount(0);

	if (serverMode == 0) {
		thread_create(&threadHdl, (void *(*)(void *))thread_listen_handle, NULL);
		pthread_setname_np(threadHdl, "IQ_LISTEN");
	} else {
		thread_create(&threadHdl, (void *(*)(void *))thread_connect_handle, NULL);
		pthread_setname_np(threadHdl, "IQ_CONNECT");
	}
	return 0;
}

int IQSERVER_SetMode(IQServer_Mode mode)
{
	eMode = mode;
	return 0;
}

int IQSERVER_Close(void)
{
	bExit = 1;
	pthread_join(threadHdl, NULL);
	iqserver_deinitProp();
	return 0;
}
