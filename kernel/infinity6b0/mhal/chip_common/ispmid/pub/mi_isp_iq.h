#ifndef _MI_ISP_IQ_H_
#define _MI_ISP_IQ_H_


struct MI_ISP_EXCUTE_CMD_ARRAY_s
{
    unsigned int u32CmdType;
    short unsigned int u16APIID;
    int (*callback)(unsigned int, unsigned char **, unsigned char);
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
    int CmdLen;
};

typedef struct MI_ISP_CMD_HEADER_s MI_ISP_CMD_HEADER_t;

struct MI_ISP_API_PARAM_s
{
    unsigned int u32MagicKey;
    MI_ISP_CMD_HEADER_t sCmdheader;
    short unsigned int u16APIID;
    short unsigned int u16ParamNum;
};

typedef struct MI_ISP_API_PARAM_s MI_ISP_API_PARAM_t;

struct MI_ISP_API_BIN_FILE_s
{
    unsigned int u32FileID;
    unsigned int u32ISPVer;
    unsigned int u32DataLen;
    unsigned int u32Checksum;
    unsigned int u32MagicKey;
    unsigned int u32Reserved[3];
};

typedef struct MI_ISP_API_BIN_FILE_s MI_ISP_API_BIN_FILE_t;

struct MI_ISP_API_CALI_FILE_s
{
    unsigned int u32CaliVer;
    unsigned int u32DataSize;
    unsigned int u32Checksum;
    unsigned int u32Reserved[2];
};

typedef struct MI_ISP_API_CALI_FILE_s MI_ISP_API_CALI_FILE_t;

#endif
