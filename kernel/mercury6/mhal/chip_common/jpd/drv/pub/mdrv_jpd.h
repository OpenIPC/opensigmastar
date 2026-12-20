#ifndef _CHIP_COMMON_JPD_DRV_PUB_MDRV_JPD_H_
#define _CHIP_COMMON_JPD_DRV_PUB_MDRV_JPD_H_

#include "../../../../include/common/mhal_common.h"

typedef enum
{
    E_MHAL_NJPD00_NONE = 0,
    E_MHAL_NJPD01_TABLE_READ_WRITE = 1,
    E_MHAL_NJPD13_ROI = 2,
    E_MHAL_NJPD17_OBUF_OUTPUT_FORMAT_YC_SWAP = 3,
    E_MHAL_NJPD17_OBUF_OUTPUT_FORMAT_UV_SWAP = 4,
    E_MHAL_NJPD17_OBUF_OUTPUT_FORMAT_UV_7BIT = 5,
    E_MHAL_NJPD17_OBUF_OUTPUT_FORMAT_UV_MSB = 6,
    E_MHAL_NJPD18_IBUF_BURST_LENGTH = 7,
    E_MHAL_NJPD21_NO_RESET_TABLE = 8,
    E_MHAL_NJPD23_WRITE_PROTECT = 9,
    E_MHAL_NJPD25_DOWNSCALE_1_2 = 10,
    E_MHAL_NJPD25_DOWNSCALE_1_4 = 11,
    E_MHAL_NJPD25_DOWNSCALE_1_8 = 12,
    E_MHAL_NJPD26_IMI_RING = 13,
    E_MHAL_NJPD27_EMI_RING = 14,
} MHAL_VerificationMode;

typedef enum
{
    E_MHAL_JPD_FRAME_MODE = 0,
    E_MHAL_JPD_HANDSHAKE = 1,
    E_MHAL_JPD_HWRING_MODE = 2,
    E_MHAL_JPD_IMI = 3,
    E_MHAL_JPD_EMI = 4,
    E_MHAL_JPD_FRAME_MAX = 5,
} MHAL_JPD_OUTBUF_MODE_e;

typedef enum
{
    E_JPD_DECODE_FAIL = 0,
    E_JPD_DECODE_DONE = 1,
    E_JPD_DECODE_ERROR = 2,
    E_JPD_DECODING = 3,
} MHAL_JPD_Status_Flag_e;

typedef enum
{
    E_MHAL_JPD_OUTPUT_YUV420 = 0,
    E_MHAL_JPD_OUTPUT_YUV422 = 1,
} MHAL_JPD_Output_Fmt_e;

typedef enum
{
    E_JPD_DECODE_MAIN = 0,
    E_JPD_DECODE_THHUMBNAIL = 1,
    E_JPD_DECODE_MJPEG = 2,
} MHAL_JPD_DecodeMode_e;

typedef enum
{
    E_JPD_PARAM_MAX_DEC_RES = 0,
    E_JPD_PARAM_PRO_MAX_DEC_RES = 1,
    E_JPD_PARAM_IMG_INFO = 2,
    E_JPD_PARAM_ORIIMG_INFO = 3,
    E_JPD_PARAM_OUTPUT_FMT = 4,
    E_JPD_PARAM_OUTPUT_MODE = 5,
    E_JPD_PARAM_INPUT_INFO = 6,
    E_JPD_PARAM_OUTPUT_INFO = 7,
    E_JPD_PARAM_FPGA_VERIFY_INFO = 8,
    E_JPD_PARAM_FPGA_LINE_INFO = 9,
    E_JPD_PARAM_FPGA_STOP_DECODE = 10,
    E_JPD_PARAM_MMA_CB = 11,
} MHAL_JPD_PARAM_CMD_e;

typedef VOID *MHAL_JPD_DEV_HANDLE;

typedef VOID *MHAL_JPD_INST_HANDLE;

typedef void MHAL_JPD_Param_t;

typedef void MHAL_JPD_InitParam_t;

struct MHAL_JPD_InputBuf_s
{
    void *pInputBufVA1;
    MS_PHY phyBufAddr1;
    MS_U32 u32InputBufSize1;
    void *pInputBufVA2;
    MS_PHY phyBufAddr2;
    MS_U32 u32InputBufSize2;
};

typedef struct MHAL_JPD_InputBuf_s MHAL_JPD_InputBuf_t;

struct MHAL_JPD_OutputBuf_s
{
    void *pVirAddr[3];
    MS_PHY phyOutputBufAddr[3];
    MS_U32 u32Stride[3];
    MS_U32 outputBufWidth;
    MS_U32 outputBufHeight;
    MS_U32 outputRingBufHeight;
    MS_U32 outputRingTagId;
    MS_U32 outputBufSize;
    MHAL_JPD_Output_Fmt_e eOutputFmt;
    MHAL_JPD_OUTBUF_MODE_e eOutBuf_Mode;
};

typedef struct MHAL_JPD_OutputBuf_s MHAL_JPD_OutputBuf_t;

struct MHAL_JPD_InternalBuffer_s
{
    void *pInternalBufVA;
    MS_PHY phyInternalBufAddr;
    MS_U32 u32InternalBufSize;
};

typedef struct MHAL_JPD_InternalBuffer_s MHAL_JPD_DevParam_t;

struct MHAL_JPD_JpgFrame_s
{
    MHAL_JPD_DecodeMode_e decodeMode;
    MHAL_JPD_InputBuf_t stInputBuf;
    MHAL_JPD_OutputBuf_t stOutputBuf;
};

typedef struct MHAL_JPD_JpgFrame_s MHAL_JPD_JpgFrame_t;

struct MHAL_JPD_MaxDecRes_s
{
    MS_U16 u16MaxWidth;
    MS_U16 u16MaxHeight;
};

typedef struct MHAL_JPD_MaxDecRes_s MHAL_JPD_MaxDecRes_t;

struct MHAL_JPD_MaxProDecRes_s
{
    MS_U16 u16ProMaxDecWidth;
    MS_U16 u16ProMaxDecHeight;
};

typedef struct MHAL_JPD_MaxProDecRes_s MHAL_JPD_MaxProDecRes_t;

struct MHAL_JPD_JpgInfo_s
{
    MS_U16 u16JpgWidth;
    MS_U16 u16JpgHeight;
};

typedef struct MHAL_JPD_JpgInfo_s MHAL_JPD_JpgInfo_t;

struct MDrv_JPD_MMA_CB_s
{
    MS_S32 (*AllocMma)(MHAL_JPD_DEV_HANDLE, MS_U8 *, MS_U8 *, MS_U32, MS_PHYADDR *);
    MS_S32 (*FreeMma)(MHAL_JPD_DEV_HANDLE, MS_PHYADDR);
    void *(*Map)(MS_PHYADDR, MS_U32, MS_BOOL);
    void (*Unmap)(void *);
    MS_S32 (*Flush)(void *, MS_U32);
};

typedef struct MDrv_JPD_MMA_CB_s MDrv_JPD_MMA_CB_t;

typedef void (*JPD_IsrFuncCallBack)(void *, MHAL_JPD_Status_Flag_e);

#endif
