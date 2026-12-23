#ifndef _MI_ISP_IQ_H_
#define _MI_ISP_IQ_H_

#include "../../ispalgo/hal/infinity6c/inc/camalgo/iq_apiset.h"

struct MI_ISP_IQ_ExcuteCmdArray_s
{
    MI_U32 u32CmdType;
    MI_U16 u16APIID;
    MI_S32 (*callback)(MI_U32, MI_U32, MI_U8 **, MI_U8);
};

typedef struct MI_ISP_IQ_ExcuteCmdArray_s MI_ISP_IQ_ExcuteCmdArray_t;

typedef enum
{
    E_MI_ISP_CAMERA_CMD_SET = 0,
    E_MI_ISP_CAMERA_CMD_GET = 1,
    E_MI_ISP_CAMERA_CMD_SET_MODE = 2,
    E_MI_ISP_CAMERA_CMD_GET_MODE = 3,
    E_MI_ISP_CAMERA_CMD_GET_PIC = 4,
    E_MI_ISP_CAMERA_CMD_SET_API = 5,
    E_MI_ISP_CAMERA_CMD_GET_API = 6,
    E_MI_ISP_CAMERA_CMD_UPLOAD_FILE = 7,
    E_MI_ISP_CAMERA_CMD_DOWNLOAD_FILE = 8,
} MI_ISP_IQ_CameraExtCmdType_e;

struct MI_ISP_IQ_CmdHeader_s
{
    MI_ISP_IQ_CameraExtCmdType_e CmdType;
    MI_S32 CmdLen;
};

typedef struct MI_ISP_IQ_CmdHeader_s MI_ISP_IQ_CmdHeader_t;

struct MI_ISP_IQ_ApiParam_s
{
    MI_U32 u32MagicKey;
    MI_ISP_IQ_CmdHeader_t sCmdheader;
    MI_U16 u16APIID;
    MI_U16 u16ParamNum;
};

typedef struct MI_ISP_IQ_ApiParam_s MI_ISP_IQ_ApiParam_t;

struct MI_ISP_IQ_ApiBinFile_s
{
    MI_U32 u32FileID;
    MI_U32 u32ISPVer;
    MI_U32 u32DataLen;
    MI_U32 u32Checksum;
    MI_U32 u32MagicKey;
    MI_U32 u32Reserved[3];
};

typedef struct MI_ISP_IQ_ApiBinFile_s MI_ISP_IQ_ApiBinFile_t;

struct MI_ISP_IQ_ApiCaliFile_s
{
    MI_U32 u32CaliVer;
    MI_U32 u32DataSize;
    MI_U32 u32Checksum;
    MI_U32 u32Reserved[2];
};

typedef struct MI_ISP_IQ_ApiCaliFile_s MI_ISP_IQ_ApiCaliFile_t;

#endif
