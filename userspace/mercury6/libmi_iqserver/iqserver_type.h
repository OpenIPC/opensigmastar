#ifndef _IQSERVER_TYPE_H_
#define _IQSERVER_TYPE_H_

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

typedef enum
{
    E_MI_IQSERVER_RES_OK = 0,
    E_MI_IQSERVER_RES_ERROR = 1,
} MI_IQSERVER_ResCode_e;

typedef enum
{
    E_MI_IQSERVER_CMD_RESERVED = 0,
    E_MI_IQSERVER_CMD_CUST_DEF = 1,
    E_MI_IQSERVER_CMD_SET_MODE = 2,
    E_MI_IQSERVER_CMD_GET_MODE = 3,
    E_MI_IQSERVER_CMD_GET_PIC = 4,
    E_MI_IQSERVER_CMD_SET_API = 5,
    E_MI_IQSERVER_CMD_GET_API = 6,
    E_MI_IQSERVER_CMD_UPLOAD_FILE = 7,
    E_MI_IQSERVER_CMD_DOWNLOAD_FILE = 8,
} MI_IQSERVER_CmdType_e;

struct MI_IQSERVER_CmdResponse_s
{
    MI_IQSERVER_ResCode_e ResCode;
    MI_U32 DataLen;
};

typedef struct MI_IQSERVER_CmdResponse_s MI_IQSERVER_CmdResponse_t;

struct MI_IQSERVER_SensorInfo_s
{
    MI_U32 width;
    MI_U32 height;
    MI_SYS_BayerId_e bayer_id;
    MI_SYS_DataPrecision_e precision;
};

typedef struct MI_IQSERVER_SensorInfo_s MI_IQSERVER_SensorInfo_t;

struct MI_IQSERVER_ImageInfo_s
{
    MI_U32 width;
    MI_U32 height;
};

typedef struct MI_IQSERVER_ImageInfo_s MI_IQSERVER_ImageInfo_t;

struct MI_IQSERVER_CmdHeader_s
{
    MI_IQSERVER_CmdType_e CmdType;
    MI_U32 CmdLen;
};

typedef struct MI_IQSERVER_CmdHeader_s MI_IQSERVER_CmdHeader_t;

struct MI_IQSERVER_Buff_s
{
    MI_U8 *pAddr;
    MI_U32 u32Size;
    MI_U32 u32ContentSize;
};

typedef struct MI_IQSERVER_Buff_s MI_IQSERVER_Buff_t;

struct MI_IQSERVER_BuffArray_s
{
    MI_IQSERVER_Buff_t buff;
    MI_S32 reserved;
    MI_S32 type;
    void *next;
    void *back;
};

typedef struct MI_IQSERVER_BuffArray_s MI_IQSERVER_BuffArray_t;

#endif
