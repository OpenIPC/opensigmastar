#ifndef _CHIP_COMMON_ISPMID_PUB_MI_ISP_IQ_H_
#define _CHIP_COMMON_ISPMID_PUB_MI_ISP_IQ_H_

#include "../../ispalgo/hal/mercury6/inc/camalgo/iq_apiset.h"

struct MI_ISP_EXCUTE_CMD_ARRAY_s
{
    MI_U32 u32CmdType;
    MI_U16 u16APIID;
    MI_S32 (*callback)(MI_U32, MI_U32, MI_U8 **, MI_U8);
};

typedef struct MI_ISP_EXCUTE_CMD_ARRAY_s MI_ISP_EXCUTE_CMD_ARRAY_t;

typedef enum
{
    MI_ISP_CAMERA_CMD_SET = 0,
    MI_ISP_CAMERA_CMD_GET = 1,
    MI_ISP_CAMERA_CMD_SET_MODE = 2,
    MI_ISP_CAMERA_CMD_GET_MODE = 3,
    MI_ISP_CAMERA_CMD_GET_PIC = 4,
    MI_ISP_CAMERA_CMD_SET_API = 5,
    MI_ISP_CAMERA_CMD_GET_API = 6,
    MI_ISP_CAMERA_CMD_UPLOAD_FILE = 7,
    MI_ISP_CAMERA_CMD_DOWNLOAD_FILE = 8,
} MI_ISP_CAMERA_EXT_CMD_TYPE_e;

struct MI_ISP_CMD_HEADER_s
{
    MI_ISP_CAMERA_EXT_CMD_TYPE_e CmdType;
    MI_S32 CmdLen;
};

typedef struct MI_ISP_CMD_HEADER_s MI_ISP_CMD_HEADER_t;

struct MI_ISP_API_PARAM_s
{
    MI_U32 u32MagicKey;
    MI_ISP_CMD_HEADER_t sCmdheader;
    MI_U16 u16APIID;
    MI_U16 u16ParamNum;
};

typedef struct MI_ISP_API_PARAM_s MI_ISP_API_PARAM_t;

struct MI_ISP_API_BIN_FILE_s
{
    MI_U32 u32FileID;
    MI_U32 u32ISPVer;
    MI_U32 u32DataLen;
    MI_U32 u32Checksum;
    MI_U32 u32MagicKey;
    MI_U32 u32Reserved[3];
};

typedef struct MI_ISP_API_BIN_FILE_s MI_ISP_API_BIN_FILE_t;

struct MI_ISP_API_CALI_FILE_s
{
    MI_U32 u32CaliVer;
    MI_U32 u32DataSize;
    MI_U32 u32Checksum;
    MI_U32 u32Reserved[2];
};

typedef struct MI_ISP_API_CALI_FILE_s MI_ISP_API_CALI_FILE_t;

#endif
