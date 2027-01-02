#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "iqserver_cfg_handle.h"
#include "mdrv_msys_io_st.h"
#include "mdrv_msys_io.h"

#define CFG_FILE "iqserver.cfg"

char *DmemName[DMEM_NAME_MAX];
int DmemNameNum;

void GetDmemName(void)
{
	FILE *pCfgFile;
	int LineIndex;
	char Line[256];

	pCfgFile = fopen(CFG_FILE, "r");
	if (pCfgFile == NULL) {
		printf("[%s][%s] open file %s failed \n", __FILE__, __func__, CFG_FILE);
		return;
	}
	fseek(pCfgFile, 0, SEEK_SET);

	while (1) {
		LineIndex = 0;
		memset(Line, 0, sizeof(Line));
		while (LineIndex <= 255) {
			Line[LineIndex] = fgetc(pCfgFile);
			if (Line[LineIndex] == '\n' || Line[LineIndex] == '\0' || Line[LineIndex] == (char)EOF) {
				Line[LineIndex] = '\0';
				break;
			}
			if (Line[LineIndex] != '\r' && Line[LineIndex] != ' ')
				LineIndex++;
		}
		if (LineIndex == 0 || LineIndex > 255)
			break;
		if (DmemNameNum >= DMEM_NAME_MAX)
			break;
		DmemName[DmemNameNum] = malloc(LineIndex < DMEM_NAME_LEN ? DMEM_NAME_LEN : LineIndex + 1);
		if (DmemName[DmemNameNum] == NULL)
			break;
		strcpy(DmemName[DmemNameNum], Line);
		printf("[%s][%s] DmemName[%d] = %s  \n", __FILE__, __func__, DmemNameNum, DmemName[DmemNameNum]);
		DmemNameNum++;
	}
	fclose(pCfgFile);
}

void FreeDmemName(void)
{
	while (DmemNameNum--) {
		printf("[%s][%s] DmemName[%d] = %s  \n", __FILE__, __func__, DmemNameNum, DmemName[DmemNameNum]);
		free(DmemName[DmemNameNum]);
		DmemName[DmemNameNum] = NULL;
	}
	DmemNameNum = 0;
}

void SetDmemAtti(int Flag)
{
	int i;
	int ret;
	int fMemFd;
	MSYS_DMEM_INFO MemInfo;

	fMemFd = open("/dev/msys", O_RDWR);
	if (fMemFd == 0) {
		printf("[%s][%s] open /dev/msys failed \n", __FILE__, __func__);
		return;
	}

	for (i = 0; i < DmemNameNum; i++) {
		memset(MemInfo.name, 0, sizeof(MemInfo.name));
		memcpy(MemInfo.name, DmemName[i], sizeof(MemInfo.name));
		if (Flag == 1)
			ret = ioctl(fMemFd, IOCTL_MSYS_FIX_DMEM, &MemInfo);
		else
			ret = ioctl(fMemFd, IOCTL_MSYS_UNFIX_DMEM, &MemInfo);
		if (ret != 0)
			printf("[%s][%s] set dmem atti failed:%s \n", __FILE__, __func__, MemInfo.name);
	}
	close(fMemFd);
}

void SetDmemFixed(void)
{
	GetDmemName();
	SetDmemAtti(1);
}

void SetDmemUnfixed(void)
{
	SetDmemAtti(0);
	FreeDmemName();
}
