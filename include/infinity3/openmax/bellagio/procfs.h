#ifndef __ST_PROCFS_H__
#define __ST_PROCFS_H__

#include <stddef.h>

#include <OMX_Component.h>
#include <OMX_Types.h>

typedef enum {
	MS_PROC_ATTR_CHAR,
	MS_PROC_ATTR_UINT,
	MS_PROC_ATTR_INT,
	MS_PROC_ATTR_XINT,
	MS_PROC_ATTR_ULONG,
	MS_PROC_ATTR_LONG,
	MS_PROC_ATTR_XLONG,
	MS_PROC_ATTR_ULLONG,
	MS_PROC_ATTR_LLONG,
	MS_PROC_ATTR_XLLONG,
	MS_PROC_ATTR_STRING,
} MS_PROC_ATTR_ENUM;

typedef void * MS_PROC_CLASS;
typedef void * MS_PROC_DEV;
typedef void * MS_PROC_DATA;

typedef OMX_ERRORTYPE (*CreateSubDeviceAndAttribute)(MS_PROC_DEV hDevice);

MS_PROC_DEV OMX_Procfs_CreateSubDevice(MS_PROC_DEV hDevice, char *SubDeviceName);
int OMX_Procfs_CreateAttribute(MS_PROC_DEV hDevice, char *AttrName, unsigned int AttrOffset, MS_PROC_ATTR_ENUM AttrType);

OMX_ERRORTYPE OMX_Procfs_SetOmxComp(OMX_COMPONENTTYPE *hOmxComp, OMX_STRING cComponentName);
OMX_ERRORTYPE OMX_Procfs_ClearOmxComp(OMX_COMPONENTTYPE *hOmxComp);
char * OMX_Procfs_GetDeviceName(OMX_COMPONENTTYPE *hOmxComp);
int OMX_Procfs_GetDeviceSize(OMX_COMPONENTTYPE *hOmxComp);

MS_PROC_DATA OMX_Procfs_Init(OMX_COMPONENTTYPE *hOmxComp, int DataSize, CreateSubDeviceAndAttribute CallbackFunc);
OMX_ERRORTYPE OMX_Procfs_Deinit(OMX_COMPONENTTYPE *hOmxComp, MS_PROC_DATA hData);

#endif
