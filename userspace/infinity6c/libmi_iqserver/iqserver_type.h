#ifndef _IQSERVER_TYPE_H_
#define _IQSERVER_TYPE_H_

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#ifdef IQSERVER_ISP_TYPES
#include "mi_isp_hw_dep_datatype.h"
#endif

typedef enum
{
    CAMERA_MODE_SCL_OUT = 0,
    CAMERA_MODE_ISP_RAW_STRM = 1,
    CAMERA_MODE_ISP_RAW = 2,
    CAMERA_MODE_ISP_OUT = 3,
    CAMERA_MODE_ENC_JPEG = 5,
} MI_IQSERVER_CameraMode_e;

typedef enum
{
    E_MI_IQSERVER_MODE_HDR,
    E_MI_IQSERVER_MODE_MAX,
} MI_IQSERVER_Mode_e;

typedef enum
{
    E_CALIBRATION_DATA = 1,
    E_ISP_XML_DATA,
    E_RAW_DATA,
    E_NIR_XML_DATA,
} FILE_TRANSFER_Type_e;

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
    E_MI_IQSERVER_CMD_SET_NIR_API,
    E_MI_IQSERVER_CMD_GET_NIR_API,
} MI_IQSERVER_CmdType_e;

typedef enum
{
    E_MI_IQSERVER_PICTURE_SCL,
    E_MI_IQSERVER_PICTURE_JPEG,
} MI_IQSERVER_PictureType_e;

typedef enum
{
    E_MI_IQSERVER_IDLE_SCL_PORT,
    E_MI_IQSERVER_EXIST_JPEG,
} MI_IQSERVER_JpegOption_e;

typedef enum
{
    E_MI_IQSERVER_MEM_SYS,
    E_MI_IQSERVER_MEM_MMA,
} MI_IQSERVER_MemType_e;

typedef enum
{
    E_MI_IQSERVER_COMPRESS_NONE,
    E_MI_IQSERVER_COMPRESS_FBC,
    E_MI_IQSERVER_COMPRESS_VFC,
    E_MI_IQSERVER_TRANSFER_TO_16BIT,
    E_MI_IQSERVER_COMPRESS_MAX,
} MI_IQSERVER_CompressType_e;

typedef enum
{
    E_MI_IQSERVER_BUFF_IQ,
    E_MI_IQSERVER_BUFF_RAW,
    E_MI_IQSERVER_BUFF_ISP_OUT,
    E_MI_IQSERVER_BUFF_SCL_OUT,
    E_MI_IQSERVER_BUFF_JPEG_OUT,
    E_MI_IQSERVER_BUFF_RAW_STREAM,
} MI_IQSERVER_BuffType_e;

typedef enum
{
    E_MI_IQSERVER_PROTOCOL_NETWORK,
    E_MI_IQSERVER_PROTOCOL_UVC,
    E_MI_IQSERVER_PROTOCOL_UART,
} MI_IQSERVER_ProtocolType_e;

#ifndef IQSERVER_ISP_TYPES
typedef enum
{
    eRawStoreNode_P0HEAD,
    eRawStoreNode_P1HEAD,
    eRawStoreNode_P0TAIL,
    eRawStoreNode_P1TAIL,
    eRawStoreNode_ISPOUT,
    eRawStoreNode_VDOS,
    eRawStoreNode_ISPOUT_BEFORE_YEE,
    eRawStoreNode_RGBIR_IR_ONLY,
} CameraRawStoreNode_e;
#endif

typedef struct MI_IQSERVER_CmdResponse_s
{
    MI_IQSERVER_ResCode_e ResCode;
    MI_U32 DataLen;
} MI_IQSERVER_CmdResponse_t;

typedef struct MI_IQSERVER_ImageInfo_s
{
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_U32 u32Count;
    MI_U32 u32HdrMode;
    MI_U32 u32CompressType;
    MI_U32 u32ImageType;
    MI_U32 u32BindType;
    MI_U32 u32PixelPrecision;
} MI_IQSERVER_ImageInfo_t;

typedef struct
{
    MI_U32 u32PicWidth;
    MI_U32 u32PicHeight;
    MI_U32 u32PixelFormat;
} MI_IQSERVER_RawDataInfo_t;

typedef struct MI_IQSERVER_ModInfo_s
{
    MI_U32 u32Dev;
    MI_U32 u32Chn;
    MI_U32 u32Port;
} MI_IQSERVER_ModInfo_t;

typedef struct MI_IQSERVER_CmdHeader_s
{
    MI_IQSERVER_CmdType_e CmdType;
    MI_U32 CmdLen;
} MI_IQSERVER_CmdHeader_t;

typedef struct MI_IQSERVER_PictureInfo_s
{
    MI_U32 u32Type;
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_U32 u32SensorBit;
} MI_IQSERVER_PictureInfo_t;

typedef struct MI_IQSERVER_BuffArray_s
{
    MI_U64 u64Handle;
    MI_U32 u32MemType;
    MI_U32 u32BuffSize;
    MI_U32 u32ContentSize;
    MI_IQSERVER_PictureInfo_t stPictureInfo;
    void *pBufAddr;
    void *pVirAddr;
    void *next;
    void *back;
} MI_IQSERVER_BuffArray_t;

typedef struct MI_IQSERVER_Buff_s
{
    MI_U32 u32Type;
    MI_U32 u32Size;
    MI_IQSERVER_BuffArray_t stBuffArray;
} MI_IQSERVER_Buff_t;

typedef struct MI_IQSERVER_SensorInfo_s
{
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_SYS_BayerId_e bayer_id;
    MI_SYS_DataPrecision_e precision;
} MI_IQSERVER_SensorInfo_t;

#ifndef IQSERVER_ISP_TYPES
typedef struct MI_ISP_API_CHANNEL_ID_TYPE_s
{
    MI_U32 u32ChannelID;
} MI_ISP_API_CHANNEL_ID_TYPE_t;

typedef struct MI_ISP_API_DEVICE_ID_TYPE_s
{
    MI_U32 u32DeviceID;
} MI_ISP_API_DEVICE_ID_TYPE_t;
#endif

typedef struct MI_IQSERVER_VifInfo_s
{
    MI_U32 u32SnrPad;
    MI_U32 u32VifDev;
    MI_U32 u32VifGroupId;
} MI_IQSERVER_VifInfo_t;

typedef struct MI_IQSERVER_VifDevStatus_s
{
    MI_U32 u32Num;
    MI_IQSERVER_VifInfo_t stVifInfo[4];
} MI_IQSERVER_VifDevStatus_t;

#endif
