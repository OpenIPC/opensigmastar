#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "isp_procfs.h"
#include "isp_sys_api.h"
#include "version_info.h"

ISP_VERSION_INFO

static struct ISPProcDev devTable[ISP_MAXIMUM_CLASSES] = {
	{ "DevInfo", 0x1000, NULL },
	{ "SensorInfo", 0x1000, NULL },
	{ "AE", 0x1000, NULL },
	{ "AWB", 0x1000, NULL },
	{ "IQ", 0x1000, NULL },
};

ISP_PROCFS_HANDLE isp_procfs[ISP_MAXIMUM_CLASSES];
MS_PROC_CLASS handleISPClass;
struct mmap_handle ISPmmapHandle;

MS_PROC_DEV ISP_GetProcDevHandlebyName(char *name)
{
	unsigned int i;

	for (i = 0; i < ISP_MAXIMUM_CLASSES; i++) {
		if (isp_procfs[i].procDev.name && strcmp(isp_procfs[i].procDev.name, name) == 0)
			return isp_procfs[i].procDev.dev;
	}
	return NULL;
}

#define NEW_UINT(dev, type, field) \
	ms_proc_new_attribute(dev, #field, offsetof(struct type, field), MS_PROC_ATTR_UINT)

int ispProcfsMmap(void)
{
	MS_PROC_DEV devDevinfo = ISP_GetProcDevHandlebyName("DevInfo");
	MS_PROC_DEV devSensorInfo = ISP_GetProcDevHandlebyName("SensorInfo");
	MS_PROC_DEV devAE = ISP_GetProcDevHandlebyName("AE");
	MS_PROC_DEV devAWB = ISP_GetProcDevHandlebyName("AWB");
	MS_PROC_DEV devIQ = ISP_GetProcDevHandlebyName("IQ");

	memset(&ISPmmapHandle, 0, sizeof(ISPmmapHandle));
	if (devDevinfo) {
		NEW_UINT(devDevinfo, devinfo_mmap, FrameNumber);
		NEW_UINT(devDevinfo, devinfo_mmap, FrameInterval);
		NEW_UINT(devDevinfo, devinfo_mmap, IntCount);
		NEW_UINT(devDevinfo, devinfo_mmap, RawCropX);
		NEW_UINT(devDevinfo, devinfo_mmap, RawCropY);
		NEW_UINT(devDevinfo, devinfo_mmap, RawCropWidth);
		NEW_UINT(devDevinfo, devinfo_mmap, RawCropHeight);
		NEW_UINT(devDevinfo, devinfo_mmap, RawPixelWidth);
		NEW_UINT(devDevinfo, devinfo_mmap, Rotation);
		ISPmmapHandle.devinfo_mmap_handle = ms_proc_mmap_device(devDevinfo);
		if (!ISPmmapHandle.devinfo_mmap_handle)
			goto fail;
		memset(ISPmmapHandle.devinfo_mmap_handle, 0, sizeof(struct devinfo_mmap));
	}
	if (devSensorInfo) {
		ms_proc_new_attribute(devSensorInfo, "ModuleName", offsetof(struct sensorinfo_mmap, ModuleName),
				      MS_PROC_ATTR_STRING);
		NEW_UINT(devSensorInfo, sensorinfo_mmap, MinExpTime);
		NEW_UINT(devSensorInfo, sensorinfo_mmap, MaxExpTime);
		NEW_UINT(devSensorInfo, sensorinfo_mmap, MinGain);
		NEW_UINT(devSensorInfo, sensorinfo_mmap, MaxGain);
		NEW_UINT(devSensorInfo, sensorinfo_mmap, Gain);
		NEW_UINT(devSensorInfo, sensorinfo_mmap, Shutter);
		NEW_UINT(devSensorInfo, sensorinfo_mmap, Fps);
		ISPmmapHandle.sensorinfo_mmap_handle = ms_proc_mmap_device(devSensorInfo);
		if (!ISPmmapHandle.sensorinfo_mmap_handle)
			goto fail;
		memset(ISPmmapHandle.sensorinfo_mmap_handle, 0, sizeof(struct sensorinfo_mmap));
	}
	if (devAE) {
		NEW_UINT(devAE, ae_mmap, IspGain);
		NEW_UINT(devAE, ae_mmap, IntTime);
		NEW_UINT(devAE, ae_mmap, AntiFlicker);
		NEW_UINT(devAE, ae_mmap, ISO);
		NEW_UINT(devAE, ae_mmap, Exp);
		ISPmmapHandle.ae_mmap_handle = ms_proc_mmap_device(devAE);
		if (!ISPmmapHandle.ae_mmap_handle)
			goto fail;
		memset(ISPmmapHandle.ae_mmap_handle, 0, sizeof(struct ae_mmap));
	}
	if (devAWB) {
		NEW_UINT(devAWB, awb_mmap, GainR);
		NEW_UINT(devAWB, awb_mmap, GainGr);
		NEW_UINT(devAWB, awb_mmap, GainGb);
		NEW_UINT(devAWB, awb_mmap, GainB);
		NEW_UINT(devAWB, awb_mmap, ColorTmp);
		ISPmmapHandle.awb_mmap_handle = ms_proc_mmap_device(devAWB);
		if (!ISPmmapHandle.awb_mmap_handle)
			goto fail;
		memset(ISPmmapHandle.awb_mmap_handle, 0, sizeof(struct awb_mmap));
	}
	if (devIQ) {
		NEW_UINT(devIQ, iq_mmap, IQIndex);
		ISPmmapHandle.iq_mmp_handle = ms_proc_mmap_device(devIQ);
		if (!ISPmmapHandle.iq_mmp_handle)
			goto fail;
		/* the size of the AWB block, not of this one: kept from SigmaStar's library */
		memset((void *)ISPmmapHandle.iq_mmp_handle, 0, sizeof(struct awb_mmap));
	}
	return 0;
fail:
	fprintf(stderr, "man: ms_proc_mmap_device failed\n");
	return -12;
}

int ispProcfsUmmap(void)
{
	MS_PROC_DEV devDevinfo = ISP_GetProcDevHandlebyName("DevInfo");
	MS_PROC_DEV devSensorInfo = ISP_GetProcDevHandlebyName("SensorInfo");
	MS_PROC_DEV devAE = ISP_GetProcDevHandlebyName("AE");
	MS_PROC_DEV devAWB = ISP_GetProcDevHandlebyName("AWB");
	MS_PROC_DEV devIQ = ISP_GetProcDevHandlebyName("IQ");

	ms_proc_munmap_device(devDevinfo);
	ms_proc_munmap_device(devSensorInfo);
	ms_proc_munmap_device(devAE);
	ms_proc_munmap_device(devAWB);
	ms_proc_munmap_device(devIQ);
	return 0;
}

#define SET_VALUE(func, handle) \
int func(void *updateData, int offset, MS_PROC_ATTR_ENUM type) \
{ \
	if (ISPmmapHandle.handle == NULL) { \
		perror(#handle " is NULL"); \
		return -1; \
	} \
	switch (type) { \
	case MS_PROC_ATTR_UINT: \
		*(int *)((char *)ISPmmapHandle.handle + offset) = (int)updateData; \
		break; \
	default: \
		perror("no this data type\n"); \
		return -1; \
	} \
	return 0; \
}

SET_VALUE(ispDevInfo, devinfo_mmap_handle)
SET_VALUE(ispAE, ae_mmap_handle)
SET_VALUE(ispAWB, awb_mmap_handle)
SET_VALUE(ispIQ, iq_mmp_handle)

int ispSensorInfo(void *updateData, int offset, MS_PROC_ATTR_ENUM type)
{
	char *baseAddr;

	if (ISPmmapHandle.sensorinfo_mmap_handle == NULL) {
		perror("sensorinfo_mmap_handle is NULL");
		return -1;
	}
	baseAddr = (char *)ISPmmapHandle.sensorinfo_mmap_handle;
	switch (type) {
	case MS_PROC_ATTR_STRING:
		strcpy(baseAddr + offset, updateData);
		break;
	case MS_PROC_ATTR_UINT:
		*(int *)(baseAddr + offset) = (int)updateData;
		break;
	default:
		perror("no this data type\n");
		return -1;
	}
	return 0;
}

int ispSetProcfsAttr(ISP_PROCFS_HANDLE *handle, void *updateData, int offset, MS_PROC_ATTR_ENUM type)
{
	handle->setValue(updateData, offset, type);
	return 0;
}

int ispProcfsHandleInit(ISP_CLASS class, ISP_PROCFS_HANDLE *handle, MS_PROC_CLASS handleISPClass)
{
	switch (class) {
	case ISP_DEVINFO:
		handle->procDev = devTable[ISP_DEVINFO];
		handle->setValue = ispDevInfo;
		break;
	case ISP_SENSORINFO:
		handle->procDev = devTable[ISP_SENSORINFO];
		handle->setValue = ispSensorInfo;
		break;
	case ISP_AE:
		handle->procDev = devTable[ISP_AE];
		handle->setValue = ispAE;
		break;
	case ISP_AWB:
		handle->procDev = devTable[ISP_AWB];
		handle->setValue = ispAWB;
		break;
	case ISP_IQ:
		handle->procDev = devTable[ISP_IQ];
		handle->setValue = ispIQ;
		break;
	default:
		printf("no this info class = %d\n", class);
		return 0;
	}
	handle->procDev.dev = ms_proc_new_device(handle->procDev.name, handle->procDev.size, handleISPClass);
	return 0;
}

void ispDestory(void)
{
	int i;

	for (i = 0; i < ISP_MAXIMUM_CLASSES; i++) {
		if (isp_procfs[i].procDev.dev) {
			IspSysFree(isp_procfs[i].procDev.dev);
			isp_procfs[i].procDev.dev = NULL;
		}
	}
	IspSysFree(handleISPClass);
	handleISPClass = NULL;
}

int ispProcfsInit(void)
{
	int i;

	handleISPClass = ms_proc_new_class("ISP");
	for (i = 0; i < ISP_MAXIMUM_CLASSES; i++)
		ispProcfsHandleInit(i, &isp_procfs[i], handleISPClass);
	ispProcfsMmap();
	return 0;
}

int ispProcfsUninit(void)
{
	ispProcfsUmmap();
	ispDestory();
	return 0;
}
