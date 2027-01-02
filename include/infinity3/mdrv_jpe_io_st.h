#ifndef _MDRV_JPE_IO_ST_H_
#define _MDRV_JPE_IO_ST_H_

#include <linux/types.h>

typedef enum
{
    JPE_IBUF_ROW_MODE = 0,
    JPE_IBUF_FRAME_MODE = 1,
} JpeInBufMode_e;

typedef enum
{
    JPE_RAW_YUYV = 0,
    JPE_RAW_YVYU = 1,
    JPE_RAW_NV12 = 3,
    JPE_RAW_NV21 = 4,
} JpeRawFormat_e;

typedef enum
{
    JPE_CODEC_JPEG = 1,
    JPE_CODEC_H263I = 2,
    JPE_CODEC_ENCODE_DCT = 4,
} JpeCodecFormat_e;

typedef enum
{
    JPE_IDLE_STATE = 0,
    JPE_BUSY_STATE = 1,
    JPE_FRAME_DONE_STATE = 2,
    JPE_OUTBUF_FULL_STATE = 3,
    JPE_INBUF_FULL_STATE = 4,
} JpeState_e;

typedef enum
{
    JPE_IOC_RET_SUCCESS = 0,
    JPE_IOC_RET_BAD_QTABLE = 1,
    JPE_IOC_RET_BAD_QP = 2,
    JPE_IOC_RET_BAD_BITSOFFSET = 3,
    JPE_IOC_RET_BAD_BANKNUM = 4,
    JPE_IOC_RET_BAD_INBUF = 5,
    JPE_IOC_RET_BAD_OUTBUF = 6,
    JPE_IOC_RET_BAD_NULLPTR = 7,
    JPE_IOC_RET_BAD_BANKCNT = 8,
    JPE_IOC_RET_BAD_LASTZZ = 9,
    JPE_IOC_RET_UNKOWN_COMMAND = 10,
    JPE_IOC_RET_BAD_VIRTUAL_MEM = 11,
    JPE_IOC_RET_NEED_DRIVER_INIT = 12,
    JPE_IOC_RET_FMT_NOT_SUPPORT = 13,
    JPE_IOC_RET_HW_IS_RUNNING = 14,
    JPE_IOC_RET_FAIL = 15,
} JPE_IOC_RET_STATUS_e;

typedef struct
{
    unsigned long nAddr;
    unsigned long nOrigSize;
    unsigned long nOutputSize;
    JpeState_e eState;
} JpeBitstreamInfo_t;

typedef struct
{
    unsigned long nAddr;
    unsigned long nSize;
} JpeBufInfo_t;

typedef struct
{
    JpeInBufMode_e eInBufMode;
    JpeRawFormat_e eRawFormat;
    JpeCodecFormat_e eCodecFormat;
    __u32 nWidth;
    __u32 nHeight;
    __u16 YQTable[64];
    __u16 CQTable[64];
    __u16 nQScale;
    JpeBufInfo_t InBuf[2];
    JpeBufInfo_t OutBuf;
    __u32 nJpeOutBitOffset;
} JpeCfg_t;

#endif
