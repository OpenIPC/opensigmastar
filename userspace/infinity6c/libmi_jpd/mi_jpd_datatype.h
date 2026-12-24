#ifndef _MI_JPD_DATATYPE_H_
#define _MI_JPD_DATATYPE_H_

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

#define MI_ERR_JPD_INVALID_DEVID MI_DEF_ERR(E_MI_MODULE_ID_JPD, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_INVALID_DEVID)
#define MI_ERR_JPD_INVALID_CHNID MI_DEF_ERR(E_MI_MODULE_ID_JPD, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_INVALID_CHNID)
#define MI_ERR_JPD_NULL_PTR MI_DEF_ERR(E_MI_MODULE_ID_JPD, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NULL_PTR)
#define MI_ERR_JPD_NOT_SUPPORT MI_DEF_ERR(E_MI_MODULE_ID_JPD, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_SUPPORT)
#define MI_ERR_JPD_CHN_EXIST MI_DEF_ERR(E_MI_MODULE_ID_JPD, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_EXIST)
#define MI_ERR_JPD_BUF_FULL MI_DEF_ERR(E_MI_MODULE_ID_JPD, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_BUF_FULL)
#define MI_ERR_JPD_FAILED MI_DEF_ERR(E_MI_MODULE_ID_JPD, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_FAILED)

typedef enum
{
    E_MI_JPD_ERR_CODE_UNKNOW,
    E_MI_JPD_ERR_CODE_ILLEGAL_ACCESS,
    E_MI_JPD_ERR_CODE_DEC_TIMEOUT,
    E_MI_JPD_ERR_CODE_OUT_OF_MEMORY,
    E_MI_JPD_ERR_CODE_MAX,
} MI_JPD_ErrCode_e;

typedef struct MI_JPD_InitParam_s
{
    MI_U32 u32Reserved;
} MI_JPD_InitParam_t;

typedef struct MI_JPD_ChnCreatConf_s
{
    MI_U32 u32StreamBufSize;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_U32 u32MaxPicWidth;
    MI_U32 u32MaxPicHeight;
} MI_JPD_ChnCreatConf_t;

typedef struct MI_JPD_StreamInfo_s
{
    MI_U32 u32CurPicWidth;
    MI_U32 u32CurPicHeight;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_U32 u32BufWidth;
    MI_U32 u32BufHeight;
} MI_JPD_StreamInfo_t;

typedef struct MI_JPD_ChnAttr_s
{
    MI_U32 u32StreamBufSize;
    MI_JPD_StreamInfo_t stStreamInfo;
} MI_JPD_ChnAttr_t;

typedef struct MI_JPD_ChnStatus_s
{
    MI_U32 u32LeftStreamBytes;
    MI_U32 u32LeftStreamFrames;
    MI_U32 u32LeftPics;
    MI_U32 u32RecvStreamFrames;
    MI_U32 u32DecodeStreamFrames;
    MI_BOOL bChnStart;
    MI_JPD_ErrCode_e eErrCode;
} MI_JPD_ChnStatus_t;

typedef struct MI_JPD_StreamBuf_s
{
    MI_U8 *pu8HeadVirtAddr;
    MI_PHY u64HeadPhyAddr;
    MI_U32 u32HeadLength;
    MI_U8 *pu8TailVirtAddr;
    MI_PHY u64TailPhyAddr;
    MI_U32 u32TailLength;
    MI_U32 u32ContentLength;
} MI_JPD_StreamBuf_t;

typedef struct MI_JPD_DirectInputBuf_s
{
    MI_U8 *pu8InputJPGRawFrameDataVirtAddr;
    MI_PHY phyAddr;
    MI_U32 u32Length;
} MI_JPD_DirectInputBuf_t;

typedef struct MI_JPD_DirectOutputBuf_s
{
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_U32 u32Stride[2];
    MI_PHY phyAddr[2];
} MI_JPD_DirectOutputBuf_t;

#endif
