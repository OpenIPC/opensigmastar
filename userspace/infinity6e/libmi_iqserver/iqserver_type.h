#ifndef _IQSERVER_TYPE_H_
#define _IQSERVER_TYPE_H_

typedef enum
{
    E_MI_IQSERVER_RES_OK,
    E_MI_IQSERVER_RES_ERROR,
} MI_IQSERVER_ResCode_e;

typedef enum
{
    E_MI_IQSERVER_CMD_RESERVED,
    E_MI_IQSERVER_CMD_CUST_DEF,
    E_MI_IQSERVER_CMD_SET_MODE,
    E_MI_IQSERVER_CMD_GET_MODE,
    E_MI_IQSERVER_CMD_GET_PIC,
    E_MI_IQSERVER_CMD_SET_API,
    E_MI_IQSERVER_CMD_GET_API,
    E_MI_IQSERVER_CMD_UPLOAD_FILE,
    E_MI_IQSERVER_CMD_DOWNLOAD_FILE,
} MI_IQSERVER_CmdType_e;

typedef struct MI_IQSERVER_CmdResponse_s
{
    MI_IQSERVER_ResCode_e ResCode;
    MI_U32 DataLen;
} MI_IQSERVER_CmdResponse_t;

typedef struct MI_IQSERVER_SensorInfo_s
{
    MI_U32 width;
    MI_U32 height;
    MI_SYS_BayerId_e bayer_id;
    MI_SYS_DataPrecision_e precision;
} MI_IQSERVER_SensorInfo_t;

typedef struct MI_IQSERVER_CmdHeader_s
{
    MI_IQSERVER_CmdType_e CmdType;
    MI_U32 CmdLen;
} MI_IQSERVER_CmdHeader_t;

typedef struct MI_IQSERVER_Buff_s
{
    MI_U8 *pAddr;
    MI_U32 u32Size;
    MI_U32 u32ContentSize;
} MI_IQSERVER_Buff_t;

typedef struct MI_IQSERVER_BuffArray_s
{
    MI_IQSERVER_Buff_t buff;
    MI_S32 reserved;
    MI_S32 type;
    void *next;
    void *back;
} MI_IQSERVER_BuffArray_t;

#endif
