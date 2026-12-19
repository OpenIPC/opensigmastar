#ifndef _CHIP_COMMON_JPD_DRV_INC_MDRV_JPD_ST_H_
#define _CHIP_COMMON_JPD_DRV_INC_MDRV_JPD_ST_H_

#include "../../../../include/common/mhal_common.h"
#include "../../hal/common/inc/njpeg_def.h"
#include "cam_os_wrapper.h"
#include "int-ll64.h"

typedef enum
{
    E_JPEG_NO_ERROR = 0,
    E_JPEG_BAD_DHT_COUNTS = -200,
    E_JPEG_BAD_DHT_INDEX = -201,
    E_JPEG_BAD_DHT_MARKER = -202,
    E_JPEG_BAD_DQT_MARKER = -203,
    E_JPEG_BAD_DQT_TABLE = -204,
    E_JPEG_BAD_PRECISION = -205,
    E_JPEG_BAD_HEIGHT = -206,
    E_JPEG_BAD_WIDTH = -207,
    E_JPEG_TOO_MANY_COMPONENTS = -208,
    E_JPEG_BAD_SOF_LENGTH = -209,
    E_JPEG_BAD_VARIABLE_MARKER = -210,
    E_JPEG_BAD_DRI_LENGTH = -211,
    E_JPEG_BAD_SOS_LENGTH = -212,
    E_JPEG_BAD_SOS_COMP_ID = -213,
    E_JPEG_W_EXTRA_BYTES_BEFORE_MARKER = -214,
    E_JPEG_NO_ARITHMETIC_SUPPORT = -215,
    E_JPEG_UNEXPECTED_MARKER = -216,
    E_JPEG_NOT_JPEG = -217,
    E_JPEG_UNSUPPORTED_MARKER = -218,
    E_JPEG_BAD_DQT_LENGTH = -219,
    E_JPEG_TOO_MANY_BLOCKS = -221,
    E_JPEG_UNDEFINED_QUANT_TABLE = -222,
    E_JPEG_UNDEFINED_HUFF_TABLE = -223,
    E_JPEG_NOT_SINGLE_SCAN = -224,
    E_JPEG_UNSUPPORTED_COLORSPACE = -225,
    E_JPEG_UNSUPPORTED_SAMP_FACTORS = -226,
    E_JPEG_DECODE_ERROR = -227,
    E_JPEG_BAD_RESTART_MARKER = -228,
    E_JPEG_ASSERTION_ERROR = -229,
    E_JPEG_BAD_SOS_SPECTRAL = -230,
    E_JPEG_BAD_SOS_SUCCESSIVE = -231,
    E_JPEG_STREAM_READ = -232,
    E_JPEG_NOTENOUGHMEM = -233,
    E_JPEG_STOP_DECODE = -234,
    E_JPEG_BAD_APP1_MARKER = -235,
    E_JPEG_NO_THUMBNAIL = -236,
    E_JPEG_UNSUPPORTED_HUFF_DECODE = -237,
    E_JPEG_READBUFFER_TOOSMALL = -238,
    E_JPEG_NOT_ENOUGH_HEADER_INFO = -240,
    E_JPEG_RE_INIT = -241,
    E_JPEG_NOT_INIT = -242,
    E_JPEG_BAD_APP0_MARKER = -243,
    E_JPEG_JPD_DECODE_ERROR = 21862,
} JPEG_ErrCode;

typedef enum
{
    E_JPD_OUTPUT_YUV420 = 0,
    E_JPD_OUTPUT_YUV422 = 1,
} JPD_Output_Fmt_e;

typedef enum
{
    E_JPD_FRAME_MODE = 0,
    E_JPD_HANDSHAKE = 1,
    E_JPD_HWRING_MODE = 2,
    E_JPD_IMI = 3,
    E_JPD_EMI = 4,
    E_JPD_FRAME_MAX = 5,
} JPD_OUTBUF_MODE_e;

typedef enum
{
    E_JPEG_TYPE_MAIN = 0,
    E_JPEG_TYPE_THUMBNAIL = 1,
    E_JPEG_TYPE_MJPEG = 2,
} JPEG_DecType;

typedef enum
{
    E_JPEG_EXIF_ORIENT_NOT_FOUND = 0,
    E_JPEG_EXIF_ORIENT_ROTATE_0 = 1,
    E_JPEG_EXIF_ORIENT_MIRROR_LR = 2,
    E_JPEG_EXIF_ORIENT_ROTATE_180 = 3,
    E_JPEG_EXIF_ORIENT_MIRROR_TB = 4,
    E_JPEG_EXIF_ORIENT_ROTATE_90_MIRROR_LR = 5,
    E_JPEG_EXIF_ORIENT_ROTATE_90 = 6,
    E_JPEG_EXIF_ORIENT_ROTATE_90_MIRROR_TB = 7,
    E_JPEG_EXIF_ORIENT_ROTATE_270 = 8,
    E_JPEG_EXIF_ORIENT_RESERVED = 9,
} JPEG_EXIF_Orientation;

typedef enum
{
    E_JPD_DECODE_STATUS_FAIL = 0,
    E_JPD_DECODE_STATUS_DONE = 1,
    E_JPD_DECODE_STATUS_ERROR = 2,
    E_JPD_DECODE_STATUS_ING = 3,
} JPD_Status_e;

typedef void (*JPEG_FillHdrFunc)(void *, JPD_Status_e);

typedef struct
{
    MS_U16 u16Xdensity;
    MS_U16 u16Ydensity;
    MS_U8 u8Unit;
} APP0_Unit;

typedef struct
{
    union
    {
        struct
        {
            MS_U32 numerator;
            MS_U32 denominator;
        };
        struct
        {
            MS_S32 s_numerator;
            MS_S32 s_denominator;
        };
    };
} JPEG_RATIONAL;

typedef union
{
    struct
    {
        MS_U8 DQT : 1;
        MS_U8 DHT : 1;
    };
    MS_U8 result;
} JPEG_HdrChk;

typedef struct
{
    MS_U8 *pu8Data;
    MS_U16 u16Block_num_x;
    MS_U16 u16Block_num_y;
    MS_U16 u16Block_size;
    MS_U8 u8Block_len_x;
    MS_U8 u8Block_len_y;
} *PJPEG_CoeffBuf;

struct JPEG_ThumbnailInfo_s
{
    MS_BOOL bThumbnailFound;
    MS_BOOL bThumbnailAccessMode;
    MS_U32 u32ThumbnailOffset;
    MS_U16 u16ThumbnailSize;
    MS_BOOL bTiffBigEndian;
    MS_U32 u32ThumbnailBufferOffset;
    MS_U32 u16ThumbnailBufferSize;
};

typedef struct JPEG_ThumbnailInfo_s JPEG_ThumbnailInfo_t;

typedef enum
{
    E_JPEG_BUFFER_NONE = 0,
    E_JPEG_BUFFER_HIGH = 1,
    E_JPEG_BUFFER_LOW = 2,
} JPEG_BuffLoadType;

struct JPEG_Deal_Info_s
{
    MS_U8 u8ScaleDownFactor;
    MS_U8 u8DownScaleRatio;
    MS_U8 u8Scan_type;
    MS_BOOL bFirstRLE;
    JPEG_HdrChk HeadCheck;
    MS_S16 s16dc_predicotr[3];
    MS_U16 u16NonAlignImg_x_size;
    MS_U16 u16NonAlignImg_y_size;
    MS_U16 u16AlignedImgWidth;
    MS_U16 u16AlignedImgPitch;
    MS_U16 u16AlignedImgHeight;
    MS_U16 u16AlignedImgPitch_H;
    MS_U8 u8LumaCi;
    MS_U8 u8ChromaCi;
    MS_U8 u8Chroma2Ci;
    MS_U16 u16Comp_h_blocks[4];
    MS_U16 u16Comp_v_blocks[4];
    MS_U8 u8Blocks_per_mcu;
    MS_U32 u32Max_blocks_per_row;
    MS_U16 u16Mcus_per_row;
    MS_U16 u16Mcus_per_col;
    MS_U8 u8Mcu_org[10];
    MS_U8 gu8Max_mcu_x_size;
    MS_U8 gu8Max_mcu_y_size;
    MS_U16 gu16Max_mcus_per_row;
    MS_U16 u16Max_blocks_per_mcu;
    MS_U16 u16Max_mcus_per_col;
    MS_U16 u16Restarts_left;
    MS_U16 u16Next_restart_num;
    MS_BOOL Progressive_ROI_flag;
    MS_U16 ROI_width;
    JPEG_BuffLoadType u8PreLHFlag;
    MS_U32 u32MRCheckCount;
    MS_U32 u32RealMjpegBase;
    MS_U32 u32TrickyMjpegBase;
    MS_U32 u32DataOffset;
    MS_U32 u32SOFOffset;
    MS_BOOL bIs3HuffTbl;
    MS_BOOL bDifferentHL;
};

typedef struct JPEG_Deal_Info_s JPEG_Deal_Info_t;

struct JPEG_Header_Info_s
{
    MS_U16 u16Image_x_size;
    MS_U16 u16Image_y_size;
    MS_U16 u16OriImg_x_size;
    MS_U16 u16OriImg_y_size;
    JPEG_HuffInfo stHuff_info[8];
    JPEG_QuantTbl stQuantTables[4];
    MS_U8 u8Comps_in_frame;
    MS_U8 u8Comp_h_samp[4];
    MS_U8 u8Comp_v_samp[4];
    MS_U8 u8Comp_quant[4];
    MS_U8 u8Comp_ident[4];
    MS_U8 u8Comps_in_scan;
    MS_U8 u8Comp_list[4];
    MS_U8 u8Comp_dc_tab[4];
    MS_U8 u8Comp_ac_tab[4];
    MS_U8 u8Spectral_start;
    MS_U8 u8Spectral_end;
    MS_U8 u8Successive_low;
    MS_U8 u8Successive_high;
    MS_BOOL bProgressive_flag;
    MS_S16 s16Bits_left;
    MS_U32 u32Bit_buf;
    MS_U16 u16Restart_interval;
    void *pBlocks[50];
};

typedef struct JPEG_Header_Info_s JPEG_Header_Info_t;

struct JPEG_EXIF_DateTime_s
{
    MS_U32 u32Year;
    MS_U32 u32Month;
    MS_U32 u32Day;
    MS_U32 u32Hour;
    MS_U32 u32Minute;
    MS_U32 u32Second;
    MS_BOOL bHasDataTime;
};

typedef struct JPEG_EXIF_DateTime_s JPEG_EXIF_DateTime;

struct JPEG_EXIF_Info_s
{
    JPEG_EXIF_DateTime stEXIF_DateTime;
    JPEG_EXIF_Orientation eEXIF_Orientation;
    MS_U8 u8EXIF_Manufacturer[32];
    MS_U8 u8EXIF_Model[128];
    MS_U16 u16EXIF_Exposureprogram;
    MS_U16 u16EXIF_Flash;
    MS_U32 u32EXIF_ISOSpeedRatings;
    JPEG_RATIONAL stEXIF_ExposureTime;
    JPEG_RATIONAL stEXIF_FNumber;
    JPEG_RATIONAL stEXIF_ShutterSpeedValue;
    JPEG_RATIONAL stEXIF_ApertureValue;
    JPEG_RATIONAL stEXIF_ExposureBiasValue;
    JPEG_RATIONAL stEXIF_FocalLength;
    MS_U32 u32EXIF_ImageWidth;
    MS_U32 u32EXIF_ImageHeight;
};

typedef struct JPEG_EXIF_Info_s JPEG_EXIF_Info_t;

struct JPEG_Res_Info_s
{
    MS_U16 jpeg_max_width;
    MS_U16 jpeg_max_height;
    MS_U16 jpeg_pro_max_width;
    MS_U16 jpeg_pro_max_height;
    MS_U16 jpeg_max_width_hd;
    MS_U16 jpeg_max_height_hd;
};

typedef struct JPEG_Res_Info_s JPEG_Res_Info_t;

struct JPEG_Progressive_Info_s
{
    MS_U32 u32RLEOffset;
    MS_U32 u32Block_y_mcu[4];
    JPEG_HuffTbl Huff_tbls[8];
    PJPEG_CoeffBuf DC_Coeffs[4];
    PJPEG_CoeffBuf AC_Coeffs[4];
    MS_U32 u32Last_dc_val[4];
    MS_U32 u32EOB_run;
};

typedef struct JPEG_Progressive_Info_s JPEG_Progressive_Info_t;

struct JPEG_InputBuf_s
{
    void *pInputBufVA1;
    MS_PHY phyBufAddr1;
    MS_U32 u32InputBufSize1;
    void *pInputBufVA2;
    MS_PHY phyBufAddr2;
    MS_U32 u32InputBufSize2;
};

typedef struct JPEG_InputBuf_s JPEG_InputBuf_t;

struct JPEG_InternalBuffer_s
{
    MS_U32 u32InternalBufSize;
    MS_PHY phyInternalBufAddr;
    void *pInternalBufVA;
};

typedef struct JPEG_InternalBuffer_s JPEG_InternalBuffer_t;

struct JPEG_OutputBuf_s
{
    void *pOutputBufVA[3];
    MS_PHY phyOutputBufAddr[3];
    MS_U32 u32Stride[3];
    MS_U32 outputBufWidth;
    MS_U32 outputBufHeight;
    MS_U32 outputRingBufHeight;
    MS_U32 outputRingTagId;
    MS_U32 OutputBufSize;
};

typedef struct JPEG_OutputBuf_s JPEG_OutputBuf_t;

typedef struct
{
    CamOsTimespec_t rc_calc_start;
    MS_U64 total_byte;
    MS_U64 total_frame;
    MS_U32 kbps;
    MS_U32 fps_x100;
    MS_U64 total_time;
    MS_U32 av_time_ms;
    MS_U64 total_extra_time;
    MS_U32 av_extra_time_ms;
    MS_U64 total_isr_time;
    MS_U32 av_isr_time_ms;
    MS_U64 total_isr_done_time;
    MS_U32 av_isr_done_time_ms;
    MS_U64 total_oneframe_time;
    MS_U32 av_oneframe_time_ms;
    MS_U32 av_done_start_time_ms;
} JpdCtxRC_t;

typedef struct JpdDev_s JPD_Dev_t;

struct JPD_Ctx_s
{
    MS_S32 s32Index;
    MS_BOOL bIsMjpeg;
    MS_BOOL bMHEG5;
    MS_BOOL bEOF_flag;
    MS_U8 u8Tem_flag;
    MS_U8 u8FrameRdy;
    JPEG_ErrCode Error_code;
    MS_U8 JPD_DbgLevel;
    MS_U8 JPD_Hw_Line;
    MS_U8 JPD_Debug;
    NJPD_VerificationMode JPD_MODE;
    MS_U32 total_frame;
    MS_U8 *pu8In_buf_offset1;
    MS_U8 *pu8In_buf_offset2;
    MS_U32 u32In_buf1_bytes;
    MS_U32 u32In_buf2_bytes;
    MS_U32 u32In_buf_left_bytes;
    MS_U32 u32Total_bytes_read;
    MS_U16 u16Total_lines_left;
    JPEG_DecType u8DecodeType;
    JPEG_FillHdrFunc pFillHdrFunc;
    CamOsTsem_t m_Sem;
    CamOsMutex_t m_Mutex;
    JPD_Dev_t *pDev;
    void *p_handle;
    APP0_Unit App0_Unit_Data;
    JPD_Output_Fmt_e eOutputFmt;
    JPD_OUTBUF_MODE_e eOutputMode;
    JPEG_InputBuf_t stInBufInfo;
    JPEG_InternalBuffer_t stInternalBuf;
    JPEG_OutputBuf_t stOutputBuf;
    JPEG_Res_Info_t stResInfo;
    JPEG_ThumbnailInfo_t stThumbnailInfo;
    JPEG_Header_Info_t stHeadInfo;
    JPEG_Deal_Info_t stDealInfo;
    JPEG_EXIF_Info_t stExifInfo;
    JPEG_Progressive_Info_t stProgressiveInfo;
    int i_state;
    int i_index;
    void (*CtxRelease)(void *);
    JpdCtxRC_t tRCStates[5];
};

typedef struct JPD_Ctx_s JPD_Ctx_t;

struct JpdDevUser_t
{
    JPD_Ctx_t *pCtx;
};

typedef struct JpdDevUser_t JpdDevUser_t;

enum codec_clk
{
    JPD_CLKGEN_432MHZ = 432000000,
    JPD_CLKGEN_384MHZ = 384000000,
    JPD_CLKGEN_320MHZ = 320000000,
    JPD_CLKGEN_288MHZ = 288000000,
    JPD_CLKGEN_172P8MHZ = 172800000,
    JPD_CLKGEN_240MHZ = 240000000,
    JPD_CLKGEN_INVALID = -1,
};

struct JpdDev_s
{
    CamOsTsem_t m_Sem;
    CamOsMutex_t m_Mutex;
    struct clk *pClock[2];
    unsigned int nClkSelect;
    int nRefCount;
    unsigned int irq;
    unsigned int uClkEnabled;
    unsigned int EOI;
    JpdDevUser_t user[16];
    MS_BOOL bInit;
    u32 u_done_isrCnt;
    int u32DevId;
    long unsigned int BaseDevReg;
    void *p_asicip;
    u32 u_isrcnt;
    CamOsTimespec_t utilization_calc_start;
    CamOsTimespec_t utilization_calc_end;
    CamOsTimespec_t decode_start_time;
    CamOsTimespec_t isr_set_time;
    CamOsTimespec_t isr_trg_time;
    CamOsTimespec_t isr_end_time;
    CamOsAtomic_t tPendingFrmCnt;
    u64 Trg_isr_ns;
    u64 End_isr_ns;
};

#endif
