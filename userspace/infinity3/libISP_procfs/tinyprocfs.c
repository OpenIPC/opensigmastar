#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include "isp_sys_api.h"
#include "mdrv_msys_io_st.h"
#include "tinyprocfs.h"

#define MSYS_DEV "/dev/msys"
#define MSYS_REQUEST_PROC_DEVICE _IO('S', 0x86)
#define MSYS_REQUEST_PROC_ATTRIBUTE _IO('S', 0x88)

unsigned int device_exist;

int checkProcfsDir(char *path)
{
	char fullpath[32];
	DIR *dir;

	sprintf(fullpath, "/proc/mstar/%s", path);
	printf("check full path: %s\n", fullpath);
	dir = opendir(fullpath);
	if (dir) {
		printf("Directory exists\n");
		closedir(dir);
		device_exist = 1;
		return 0;
	}
	if (errno == ENOENT) {
		printf("Directory no exists\n");
		return 1;
	}
	return 1;
}

MS_PROC_CLASS ms_proc_new_class(char *name)
{
	MSYS_PROC_DEVICE *pstProcDev;
	int fd;

	if (name == NULL || strlen(name) == 0 || strlen(name) >= sizeof(pstProcDev->name)) {
		fprintf(stderr, "ms_proc_new_class: name argument is invalid\n");
		return NULL;
	}
	fd = IspSysOpen(MSYS_DEV, O_RDWR);
	if (fd < 0) {
		perror("ms_proc_new_class open:");
		return NULL;
	}
	pstProcDev = IspSysMalloc(sizeof(*pstProcDev));
	if (!pstProcDev) {
		perror("ms_proc_new_class malloc:");
		IspSysClose(fd);
		return NULL;
	}
	memset(pstProcDev->name, 0, sizeof(pstProcDev->name));
	strcpy(pstProcDev->name, name);
	pstProcDev->size = 0;
	pstProcDev->parentHandle = NULL;
	if (checkProcfsDir(pstProcDev->name) == 0) {
		IspSysClose(fd);
		return pstProcDev;
	}
	ioctl(fd, MSYS_REQUEST_PROC_DEVICE, pstProcDev);
	IspSysClose(fd);
	return pstProcDev;
}

MS_PROC_DEV ms_proc_new_device(char *name, unsigned long size, MS_PROC_CLASS class)
{
	MSYS_PROC_DEVICE *pstProcDev, *pstPProcDev = class;
	int fd = IspSysOpen(MSYS_DEV, O_RDWR);

	if (fd < 0) {
		perror("ms_proc_new_device_sub open:");
		return NULL;
	}
	pstProcDev = IspSysMalloc(sizeof(*pstProcDev));
	if (!pstProcDev) {
		perror("ms_proc_new_device_sub malloc:");
		IspSysClose(fd);
		return NULL;
	}
	memset(pstProcDev->name, 0, sizeof(pstProcDev->name));
	strcpy(pstProcDev->name, name);
	pstProcDev->size = size;
	pstProcDev->parentHandle = pstPProcDev->handle;
	if (!device_exist)
		ioctl(fd, MSYS_REQUEST_PROC_DEVICE, pstProcDev);
	IspSysClose(fd);
	if (strlen(pstPProcDev->name) + strlen(name) >= sizeof(pstProcDev->name) - 1) {
		fprintf(stderr, "ms_proc_new_device: class and device name size is too big\n");
		free(pstProcDev);
		return NULL;
	}
	memset(pstProcDev->name, 0, sizeof(pstProcDev->name));
	sprintf(pstProcDev->name, "%s/%s", pstPProcDev->name, name);
	return pstProcDev;
}

MS_PROC_DEV ms_proc_new_device_sub(char *name, MS_PROC_DEV device)
{
	MSYS_PROC_DEVICE *pstProcDev, *pstPProcDev = device;
	int fd;

	if (name == NULL || strlen(name) == 0 || strlen(name) >= sizeof(pstProcDev->name)) {
		fprintf(stderr, "ms_proc_new_device_sub: name argument is invalid\n");
		return NULL;
	}
	if (pstPProcDev == NULL || pstPProcDev->size == 0 || pstPProcDev->parentHandle == NULL) {
		fprintf(stderr, "ms_proc_new_device_sub: parent argument is not a device\n");
		return NULL;
	}
	fd = IspSysOpen(MSYS_DEV, O_RDWR);
	if (fd < 0) {
		perror("ms_proc_new_device_sub open:");
		return NULL;
	}
	pstProcDev = IspSysMalloc(sizeof(*pstProcDev));
	if (!pstProcDev) {
		perror("ms_proc_new_device_sub malloc:");
		IspSysClose(fd);
		return NULL;
	}
	memset(pstProcDev->name, 0, sizeof(pstProcDev->name));
	strcpy(pstProcDev->name, name);
	pstProcDev->parentHandle = pstPProcDev->handle;
	pstProcDev->size = 0;
	if (!device_exist)
		ioctl(fd, MSYS_REQUEST_PROC_DEVICE, pstProcDev);
	IspSysClose(fd);
	return pstProcDev;
}

unsigned int ms_proc_new_attribute(MS_PROC_DEV device, char *name, unsigned int offset, MS_PROC_ATTR_ENUM type)
{
	MSYS_PROC_DEVICE *pstProcDev = device;
	MSYS_PROC_ATTRIBUTE stProcAttr;
	int fd = IspSysOpen(MSYS_DEV, O_RDWR);

	if (fd < 0) {
		perror("ms_proc_new_attribute open:");
		return 0;
	}
	memset(stProcAttr.name, 0, sizeof(stProcAttr.name));
	strcpy(stProcAttr.name, name);
	stProcAttr.handle = pstProcDev->handle;
	stProcAttr.offset = offset;
	stProcAttr.type = type;
	if (!device_exist)
		ioctl(fd, MSYS_REQUEST_PROC_ATTRIBUTE, &stProcAttr);
	IspSysClose(fd);
	return 0;
}

void *ms_proc_mmap_device(MS_PROC_DEV device)
{
	MSYS_PROC_DEVICE *pstProcDev = device;
	char path[256];
	void *ptr;
	int fd;

	sprintf(path, "/proc/mstar/%s/.mmap", pstProcDev->name);
	printf("ms_proc_mmap_device: mmap path = %s\n", path);
	fd = IspSysOpen(path, O_RDWR);
	if (fd < 0) {
		perror("ms_proc_mmap_device open:");
		return NULL;
	}
	ptr = IspSysMmap(NULL, pstProcDev->size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (ptr == MAP_FAILED) {
		perror("ms_proc_mmap_device mmap:");
		IspSysClose(fd);
		return NULL;
	}
	pstProcDev->mmapPtr = ptr;
	IspSysClose(fd);
	return ptr;
}

int ms_proc_munmap_device(MS_PROC_DEV device)
{
	MSYS_PROC_DEVICE *pstProcDev = device;
	int ret;

	if (pstProcDev == NULL || pstProcDev->parentHandle == NULL || pstProcDev->size == 0) {
		fprintf(stderr, "ms_proc_munmap_device: handle argument is not a device\n");
		return 0;
	}
	ret = IspSysMunmap(pstProcDev->mmapPtr, pstProcDev->size);
	if (ret != 0) {
		perror("ms_proc_munmap_device munmap:");
		return ret;
	}
	return 0;
}
