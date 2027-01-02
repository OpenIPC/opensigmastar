#ifndef _ISP_BINFILE_H_
#define _ISP_BINFILE_H_

#include "mi_common.h"

typedef enum {
	IQSERVER_CAMERA_CMD_SET = 0,
	IQSERVER_CAMERA_CMD_GET = 1,
	IQSERVER_CAMERA_CMD_SET_MODE = 2,
	IQSERVER_CAMERA_CMD_GET_MODE = 3,
	IQSERVER_CAMERA_CMD_GET_PIC = 4,
	IQSERVER_CAMERA_CMD_SET_API = 5,
	IQSERVER_CAMERA_CMD_GET_API = 6,
} IQSERVER_CAMERA_EXT_CMD_TYPE;

typedef struct {
	U32 nFileID;
	U32 nISPVer;
	U32 nDataLen;
	U32 nChecksum;
	U32 nMagicKey;
	U32 nReserved[3];
} APIBinFile_hdr;

typedef struct {
	IQSERVER_CAMERA_EXT_CMD_TYPE CmdType;
	int CmdLen;
} IQSERVER_CMD_HEADER;

typedef struct {
	U32 nMagicKey;
	IQSERVER_CMD_HEADER cmdheader;
	U16 nAPIID;
	U16 nParamNum;
} Param_hdr;

typedef struct {
	U32 cmd_type;
	U16 nAPIID;
	U16 nParamNum;
	U32 nParamSize;
	int (*callback)(char **, int);
} excute_isp_cmd_ary;

S32 isp_load_bin_file(char *filepath, unsigned int user_key);

#endif
