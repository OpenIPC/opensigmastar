/*
 * Types, prototypes and globals of libmi_sys.so. Names and types are from a later
 * SigmaStar build of the library with debug information, corrected to this one.
 */
#ifndef LIBMI_SYS_H
#define LIBMI_SYS_H
#define HIDDEN __attribute__((visibility("hidden")))
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <dlfcn.h>
#include <stdbool.h>
#include <stdarg.h>
#include <sys/ioctl.h>
#include <sys/select.h>

struct MI_SYS_ChnPort_s;
struct MI_SYS_FrameData_s;
struct MI_SYS_WindowRect_s;
struct MI_SYS_BufConf_s;
struct MI_SYS_BufInfo_s;
struct MI_VB_PoolListConf_s;
struct MI_VB_PoolConf_s;
struct MI_SYS_GlobalPrivPoolConfig_s;
struct MI_SYS_Version_s;
struct MI_SYS_FrameIspInfo_s;
struct MI_SYS_ConfDevPubPools_s;
struct MI_SYS_ConfGloPubPools_s;
struct MI_SYS_ChnPortArg_s;
struct MI_SYS_BufBlitPaPara_s;
struct MI_SYS_BufFillPaPara_s;
struct MI_SYS_ChnInputPortGetBuf_s;
struct MI_SYS_BufFrameConfig_s;
struct MI_SYS_FrameBufExtraConfig_s;
struct MI_SYS_BufRawConfig_s;
struct MI_SYS_MetaDataConfig_s;
struct MI_SYS_RawData_s;
struct MI_SYS_MetaData_s;
struct MI_SYS_ChnInputPortPutBuf_s;
struct MI_SYS_ChnOutputPortGetBuf_s;
struct MI_SYS_ChnPortInjectBuf_s;
struct MI_SYS_ConfigPrivateHeap_s;
struct MI_SYS_FlushInvCache_s;
struct MI_SYS_GetChnPortMMAConf_s;
struct MI_SYS_GetChnOutputPortDepth_s;
struct MI_SYS_ChnPort_Fd_s;
struct MI_SYS_GetPollData_s;
struct MI_SYS_GetReg_s;
struct MI_SYS_Mma_Alloc_s;
struct MI_SYS_Mma_Free_s;
struct MI_SYS_MemcpyPaPara_s;
struct MI_SYS_MemsetPaPara_s;
struct MI_SYS_Mmap_s;
struct MI_SYS_Munmap_s;
struct MI_SYS_RelDevPubPools_t;
struct MI_SYS_SetChnPortMMAConf_s;
struct MI_SYS_SetChnOutputPortDepth_s;
struct MI_SYS_SetReg_s;
struct MI_PerChnPrivHeapConf_s;
struct MI_PerDevPrivHeapConf_s;
struct MI_SYS_PerVpe2VencRingPoolConf_s;
struct MI_SYS_PerChnPortOutputPool_s;

typedef struct MI_SYS_ChnPort_s MI_SYS_ChnPort_t;
typedef unsigned int MI_U32;
typedef int MI_S32;
typedef enum {
	E_MI_SYS_BIND_TYPE_FRAME_BASE = 1,
	E_MI_SYS_BIND_TYPE_SW_LOW_LATENCY = 2,
	E_MI_SYS_BIND_TYPE_REALTIME = 4,
	E_MI_SYS_BIND_TYPE_HW_AUTOSYNC = 8,
	E_MI_SYS_BIND_TYPE_HW_RING = 16,
} MI_SYS_BindType_e;
typedef struct MI_SYS_FrameData_s MI_SYS_FrameData_t;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;
typedef struct MI_SYS_BufConf_s MI_SYS_BufConf_t;
typedef struct MI_SYS_BufInfo_s MI_SYS_BufInfo_t;
typedef MI_S32 MI_SYS_BUF_HANDLE;
typedef unsigned char MI_BOOL;
typedef enum {
	E_MI_MODULE_ID_IVE = 0,
	E_MI_MODULE_ID_VDF = 1,
	E_MI_MODULE_ID_VENC = 2,
	E_MI_MODULE_ID_RGN = 3,
	E_MI_MODULE_ID_AI = 4,
	E_MI_MODULE_ID_AO = 5,
	E_MI_MODULE_ID_VIF = 6,
	E_MI_MODULE_ID_VPE = 7,
	E_MI_MODULE_ID_VDEC = 8,
	E_MI_MODULE_ID_SYS = 9,
	E_MI_MODULE_ID_FB = 10,
	E_MI_MODULE_ID_HDMI = 11,
	E_MI_MODULE_ID_DIVP = 12,
	E_MI_MODULE_ID_GFX = 13,
	E_MI_MODULE_ID_VDISP = 14,
	E_MI_MODULE_ID_DISP = 15,
	E_MI_MODULE_ID_OS = 16,
	E_MI_MODULE_ID_IAE = 17,
	E_MI_MODULE_ID_MD = 18,
	E_MI_MODULE_ID_OD = 19,
	E_MI_MODULE_ID_SHADOW = 20,
	E_MI_MODULE_ID_WARP = 21,
	E_MI_MODULE_ID_UAC = 22,
	E_MI_MODULE_ID_LDC = 23,
	E_MI_MODULE_ID_SD = 24,
	E_MI_MODULE_ID_PANEL = 25,
	E_MI_MODULE_ID_CIPHER = 26,
	E_MI_MODULE_ID_SNR = 27,
	E_MI_MODULE_ID_WLAN = 28,
	E_MI_MODULE_ID_IPU = 29,
	E_MI_MODULE_ID_MIPITX = 30,
	E_MI_MODULE_ID_GYRO = 31,
	E_MI_MODULE_ID_MAX = 32,
} MI_ModuleId_e;
typedef struct MI_VB_PoolListConf_s MI_VB_PoolListConf_t;
typedef struct MI_VB_PoolConf_s MI_VB_PoolConf_t;
typedef unsigned char MI_U8;
struct MI_VB_PoolConf_s {
	MI_U32 u32BlkSize;
	MI_U32 u32BlkCnt;
	MI_U8 u8MMAHeapName[32];
};
struct MI_VB_PoolListConf_s {
	MI_U32 u32PoolListCnt;
	MI_VB_PoolConf_t stPoolConf[8];
};
typedef struct MI_SYS_GlobalPrivPoolConfig_s MI_SYS_GlobalPrivPoolConfig_t;
typedef unsigned long long MI_U64;
typedef unsigned short MI_U16;
typedef struct MI_SYS_Version_s MI_SYS_Version_t;
typedef unsigned long long MI_PHY;
typedef enum {
	MI_DBG_NONE = 0,
	MI_DBG_ERR = 1,
	MI_DBG_WRN = 2,
	MI_DBG_API = 3,
	MI_DBG_KMSG = 4,
	MI_DBG_INFO = 5,
	MI_DBG_DEBUG = 6,
	MI_DBG_TRACE = 7,
	MI_DBG_ALL = 8,
} MI_DBG_LEVEL_e;
typedef FILE *FILE_HANDLE;
typedef enum {
	E_MI_SYS_FRAME_TILE_MODE_NONE = 0,
	E_MI_SYS_FRAME_TILE_MODE_16x16 = 1,
	E_MI_SYS_FRAME_TILE_MODE_16x32 = 2,
	E_MI_SYS_FRAME_TILE_MODE_32x16 = 3,
	E_MI_SYS_FRAME_TILE_MODE_32x32 = 4,
	E_MI_SYS_FRAME_TILE_MODE_MAX = 5,
} MI_SYS_FrameTileMode_e;
typedef enum {
	E_MI_SYS_PIXEL_FRAME_YUV422_YUYV = 0,
	E_MI_SYS_PIXEL_FRAME_ARGB8888 = 1,
	E_MI_SYS_PIXEL_FRAME_ABGR8888 = 2,
	E_MI_SYS_PIXEL_FRAME_BGRA8888 = 3,
	E_MI_SYS_PIXEL_FRAME_RGB565 = 4,
	E_MI_SYS_PIXEL_FRAME_ARGB1555 = 5,
	E_MI_SYS_PIXEL_FRAME_ARGB4444 = 6,
	E_MI_SYS_PIXEL_FRAME_I2 = 7,
	E_MI_SYS_PIXEL_FRAME_I4 = 8,
	E_MI_SYS_PIXEL_FRAME_I8 = 9,
	E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 = 10,
	E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 = 11,
	E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 = 12,
	E_MI_SYS_PIXEL_FRAME_YUV_MST_420 = 13,
	E_MI_SYS_PIXEL_FRAME_YUV422_UYVY = 14,
	E_MI_SYS_PIXEL_FRAME_YUV422_YVYU = 15,
	E_MI_SYS_PIXEL_FRAME_YUV422_VYUY = 16,
	E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE1_H264 = 17,
	E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE2_H265 = 18,
	E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE3_H265 = 19,
	E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE = 20,
	E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM = 79,
	E_MI_SYS_PIXEL_FRAME_RGB888 = 80,
	E_MI_SYS_PIXEL_FRAME_BGR888 = 81,
	E_MI_SYS_PIXEL_FRAME_FORMAT_MAX = 82,
} MI_SYS_PixelFormat_e;
typedef enum {
	E_MI_SYS_COMPRESS_MODE_NONE = 0,
	E_MI_SYS_COMPRESS_MODE_SEG = 1,
	E_MI_SYS_COMPRESS_MODE_LINE = 2,
	E_MI_SYS_COMPRESS_MODE_FRAME = 3,
	E_MI_SYS_COMPRESS_MODE_BUTT = 4,
} MI_SYS_CompressMode_e;
typedef enum {
	E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE = 0,
	E_MI_SYS_FRAME_SCAN_MODE_INTERLACE = 1,
	E_MI_SYS_FRAME_SCAN_MODE_MAX = 2,
} MI_SYS_FrameScanMode_e;
typedef enum {
	E_MI_SYS_FIELDTYPE_NONE = 0,
	E_MI_SYS_FIELDTYPE_TOP = 1,
	E_MI_SYS_FIELDTYPE_BOTTOM = 2,
	E_MI_SYS_FIELDTYPE_BOTH = 3,
	E_MI_SYS_FIELDTYPE_NUM = 4,
} MI_SYS_FieldType_e;
typedef enum {
	REALTIME_FRAME_DATA = 0,
	RINGBUF_FRAME_DATA = 1,
	NORMAL_FRAME_DATA = 2,
} MI_SYS_FrameData_PhySignalType;
typedef struct MI_SYS_FrameIspInfo_s MI_SYS_FrameIspInfo_t;
typedef enum {
	E_MI_SYS_FRAME_ISP_INFO_TYPE_NONE = 0,
	E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT = 1,
} MI_SYS_FrameIspInfoType_e;
struct MI_SYS_FrameIspInfo_s {
	MI_SYS_FrameIspInfoType_e eType;
	union {
		MI_U32 u32GlobalGradient;
	} uIspInfo;
};
struct MI_SYS_WindowRect_s {
	MI_U16 u16X;
	MI_U16 u16Y;
	MI_U16 u16Width;
	MI_U16 u16Height;
};
struct MI_SYS_FrameData_s {
	MI_SYS_FrameTileMode_e eTileMode;
	MI_SYS_PixelFormat_e ePixelFormat;
	MI_SYS_CompressMode_e eCompressMode;
	MI_SYS_FrameScanMode_e eFrameScanMode;
	MI_SYS_FieldType_e eFieldType;
	MI_SYS_FrameData_PhySignalType ePhylayoutType;
	MI_U16 u16Width;
	MI_U16 u16Height;
	void *pVirAddr[3];
	MI_PHY phyAddr[3];
	MI_U32 u32Stride[3];
	MI_U32 u32BufSize;
	MI_U16 u16RingBufStartLine;
	MI_U16 u16RingBufRealTotalHeight;
	MI_SYS_FrameIspInfo_t stFrameIspInfo;
};
typedef struct MI_SYS_ConfDevPubPools_s MI_SYS_ConfDevPubPools_t;
struct MI_SYS_ConfDevPubPools_s {
	MI_ModuleId_e eModule;
	MI_U32 u32DevId;
	MI_VB_PoolListConf_t stPoolListConf;
};
typedef struct MI_SYS_ConfGloPubPools_s MI_SYS_ConfGloPubPools_t;
struct MI_SYS_ConfGloPubPools_s {
	MI_VB_PoolListConf_t stPoolListConf;
};
typedef struct MI_SYS_ChnPortArg_s MI_SYS_ChnPortArg_t;
struct MI_SYS_ChnPort_s {
	MI_ModuleId_e eModId;
	MI_U32 u32DevId;
	MI_U32 u32ChnId;
	MI_U32 u32PortId;
};
struct MI_SYS_ChnPortArg_s {
	MI_SYS_ChnPort_t stSrcChnPort;
	MI_SYS_ChnPort_t stDstChnPort;
	MI_U32 u32SrcFrmrate;
	MI_U32 u32DstFrmrate;
	MI_SYS_BindType_e eBindType;
	MI_U32 u32BindParam;
};
typedef struct MI_SYS_BufBlitPaPara_s MI_SYS_BufBlitPaPara_t;
struct MI_SYS_BufBlitPaPara_s {
	MI_SYS_FrameData_t stDstBuf;
	MI_SYS_WindowRect_t stDstRect;
	MI_SYS_FrameData_t stSrcBuf;
	MI_SYS_WindowRect_t stSrcRect;
};
typedef struct MI_SYS_BufFillPaPara_s MI_SYS_BufFillPaPara_t;
struct MI_SYS_BufFillPaPara_s {
	MI_SYS_FrameData_t stBuf;
	MI_U32 u32Val;
	MI_SYS_WindowRect_t stRect;
};
typedef struct MI_SYS_ChnInputPortGetBuf_s MI_SYS_ChnInputPortGetBuf_t;
typedef enum {
	E_MI_SYS_BUFDATA_RAW = 0,
	E_MI_SYS_BUFDATA_FRAME = 1,
	E_MI_SYS_BUFDATA_META = 2,
} MI_SYS_BufDataType_e;
typedef struct MI_SYS_BufFrameConfig_s MI_SYS_BufFrameConfig_t;
typedef struct MI_SYS_FrameBufExtraConfig_s MI_SYS_FrameBufExtraConfig_t;
struct MI_SYS_FrameBufExtraConfig_s {
	MI_U16 u16BufHAlignment;
	MI_U16 u16BufVAlignment;
	MI_U16 u16BufChromaAlignment;
	MI_BOOL bClearPadding;
};
struct MI_SYS_BufFrameConfig_s {
	MI_U16 u16Width;
	MI_U16 u16Height;
	MI_SYS_FrameScanMode_e eFrameScanMode;
	MI_SYS_PixelFormat_e eFormat;
	MI_SYS_FrameBufExtraConfig_t stFrameBufExtraConf;
};
typedef struct MI_SYS_BufRawConfig_s MI_SYS_BufRawConfig_t;
struct MI_SYS_BufRawConfig_s {
	MI_U32 u32Size;
};
typedef struct MI_SYS_MetaDataConfig_s MI_SYS_MetaDataConfig_t;
struct MI_SYS_MetaDataConfig_s {
	MI_U32 u32Size;
};
struct MI_SYS_BufConf_s {
	MI_SYS_BufDataType_e eBufType;
	MI_U32 u32Flags;
	MI_U64 u64TargetPts;
	union {
		MI_SYS_BufFrameConfig_t stFrameCfg;
		MI_SYS_BufRawConfig_t stRawCfg;
		MI_SYS_MetaDataConfig_t stMetaCfg;
	};
};
typedef struct MI_SYS_RawData_s MI_SYS_RawData_t;
struct MI_SYS_RawData_s {
	void *pVirAddr;
	MI_PHY phyAddr;
	MI_U32 u32BufSize;
	MI_U32 u32ContentSize;
	MI_BOOL bEndOfFrame;
	MI_U64 u64SeqNum;
};
typedef struct MI_SYS_MetaData_s MI_SYS_MetaData_t;
struct MI_SYS_MetaData_s {
	void *pVirAddr;
	MI_PHY phyAddr;
	MI_U32 u32Size;
	MI_U32 u32ExtraData;
	MI_ModuleId_e eDataFromModule;
};
struct MI_SYS_BufInfo_s {
	MI_U64 u64Pts;
	MI_U64 u64SidebandMsg;
	MI_SYS_BufDataType_e eBufType;
	MI_BOOL bEndOfStream;
	MI_BOOL bUsrBuf;
	MI_U32 u32SequenceNumber;
	MI_BOOL bDrop;
	union {
		MI_SYS_FrameData_t stFrameData;
		MI_SYS_RawData_t stRawData;
		MI_SYS_MetaData_t stMetaData;
	};
};
struct MI_SYS_ChnInputPortGetBuf_s {
	MI_SYS_ChnPort_t stChnPort;
	MI_SYS_BufConf_t stBufConf;
	MI_SYS_BufInfo_t stBufInfo;
	MI_SYS_BUF_HANDLE BufHandle;
	MI_S32 s32TimeOutMs;
	MI_U32 u32ExtraFlags;
};
typedef struct MI_SYS_ChnInputPortPutBuf_s MI_SYS_ChnInputPortPutBuf_t;
struct MI_SYS_ChnInputPortPutBuf_s {
	MI_SYS_BUF_HANDLE BufHandle;
	MI_SYS_BufInfo_t stBufInfo;
	MI_BOOL bDropBuf;
};
typedef struct MI_SYS_ChnOutputPortGetBuf_s MI_SYS_ChnOutputPortGetBuf_t;
struct MI_SYS_ChnOutputPortGetBuf_s {
	MI_SYS_ChnPort_t stChnPort;
	MI_SYS_BufInfo_t stBufInfo;
	MI_SYS_BUF_HANDLE BufHandle;
	MI_U32 u32TimeoutMs;
	MI_U32 u32ExtraFlags;
};
typedef struct MI_SYS_ChnPortInjectBuf_s MI_SYS_ChnPortInjectBuf_t;
struct MI_SYS_ChnPortInjectBuf_s {
	MI_SYS_BUF_HANDLE BufHandle;
	MI_SYS_ChnPort_t stChnPort;
};
typedef struct MI_SYS_ConfigPrivateHeap_s MI_SYS_ConfigPrivateHeap_t;
typedef enum {
	E_MI_SYS_VPE_TO_VENC_PRIVATE_RING_POOL = 0,
	E_MI_SYS_PER_CHN_PRIVATE_POOL = 1,
	E_MI_SYS_PER_DEV_PRIVATE_POOL = 2,
	E_MI_SYS_PER_CHN_PORT_OUTPUT_POOL = 3,
} MI_SYS_InsidePrivatePoolType_e;
struct MI_SYS_ConfigPrivateHeap_s {
	MI_SYS_InsidePrivatePoolType_e eInsidePrivatePoolType;
	MI_ModuleId_e eModule;
	MI_BOOL bCreate;
	MI_U32 u32DevId;
	MI_U32 u32ChnId;
	MI_U32 u32Port;
	MI_U32 u32PrivateHeapSize;
	MI_U8 u8MMAHeapName[32];
};
typedef struct MI_SYS_FlushInvCache_s MI_SYS_FlushInvCache_t;
struct MI_SYS_FlushInvCache_s {
	void *pVirtualAddress;
	unsigned long length;
};
typedef struct MI_SYS_GetChnPortMMAConf_s MI_SYS_GetChnPortMMAConf_t;
struct MI_SYS_GetChnPortMMAConf_s {
	MI_ModuleId_e eModId;
	MI_U32 u32DevId;
	MI_U32 u32ChnId;
	MI_U8 u8Data[64];
	MI_U32 u32Length;
};
typedef struct MI_SYS_GetChnOutputPortDepth_s MI_SYS_GetChnOutputPortDepth_t;
struct MI_SYS_GetChnOutputPortDepth_s {
	MI_SYS_ChnPort_t stChnPort;
	MI_U32 u32UserFrameDepth;
	MI_U32 u32BufQueueDepth;
};
typedef struct MI_SYS_ChnPort_Fd_s MI_SYS_ChnPort_Fd_t;
struct MI_SYS_ChnPort_Fd_s {
	MI_SYS_ChnPort_t stChnPort;
	MI_S32 s32Fd;
};
typedef struct MI_SYS_GetPollData_s MI_SYS_GetPollData_t;
struct MI_SYS_GetPollData_s {
	MI_SYS_ChnPort_t stChnPort;
	void *pPrivateData;
};
typedef struct MI_SYS_GetReg_s MI_SYS_GetReg_t;
struct MI_SYS_GetReg_s {
	MI_U32 u32RegAddr;
	MI_U16 u16Value;
};
typedef struct MI_SYS_Mma_Alloc_s MI_SYS_Mma_Alloc_t;
struct MI_SYS_Mma_Alloc_s {
	char szMMAHeapName[32];
	char *szBufName;
	unsigned int blkSize;
	unsigned long long pu64PhyAddr;
};
typedef struct MI_SYS_Mma_Free_s MI_SYS_Mma_Free_t;
struct MI_SYS_Mma_Free_s {
	MI_PHY phyAddr;
};
typedef struct MI_SYS_MemcpyPaPara_s MI_SYS_MemcpyPaPara_t;
struct MI_SYS_MemcpyPaPara_s {
	MI_PHY phyDst;
	MI_PHY phySrc;
	MI_U32 u32Lenth;
};
typedef struct MI_SYS_MemsetPaPara_s MI_SYS_MemsetPaPara_t;
struct MI_SYS_MemsetPaPara_s {
	MI_PHY phyPa;
	MI_U32 u32Val;
	MI_U32 u32Lenth;
};
typedef struct MI_SYS_Mmap_s MI_SYS_Mmap_t;
struct MI_SYS_Mmap_s {
	MI_BOOL bCache;
	MI_U32 u32Size;
	void *pVirtualAddress;
	MI_PHY phyAddr;
};
typedef struct MI_SYS_Munmap_s MI_SYS_Munmap_t;
struct MI_SYS_Munmap_s {
	void *pVirtualAddress;
	MI_U32 u32Size;
};
typedef struct MI_SYS_RelDevPubPools_t MI_SYS_RelDevPubPools_t;
struct MI_SYS_RelDevPubPools_t {
	MI_ModuleId_e eModule;
	MI_U32 u32DevId;
};
typedef struct MI_SYS_SetChnPortMMAConf_s MI_SYS_SetChnPortMMAConf_t;
struct MI_SYS_SetChnPortMMAConf_s {
	MI_ModuleId_e eModId;
	MI_U32 u32DevId;
	MI_U32 u32ChnId;
	MI_U8 u8MMAHeapName[64];
};
typedef struct MI_SYS_SetChnOutputPortDepth_s MI_SYS_SetChnOutputPortDepth_t;
struct MI_SYS_SetChnOutputPortDepth_s {
	MI_SYS_ChnPort_t stChnPort;
	MI_U32 u32UserFrameDepth;
	MI_U32 u32BufQueueDepth;
};
typedef struct MI_SYS_SetReg_s MI_SYS_SetReg_t;
struct MI_SYS_SetReg_s {
	MI_U32 u32RegAddr;
	MI_U16 u16Value;
	MI_U16 u16Mask;
};
struct MI_SYS_Version_s {
	MI_U8 u8Version[128];
};
typedef struct MI_PerChnPrivHeapConf_s MI_SYS_PerChnPrivHeapConf_t;
struct MI_PerChnPrivHeapConf_s {
	MI_ModuleId_e eModule;
	MI_U32 u32Devid;
	MI_U32 u32Channel;
	MI_U8 u8MMAHeapName[32];
	MI_U32 u32PrivateHeapSize;
};
typedef struct MI_PerDevPrivHeapConf_s MI_SYS_PerDevPrivHeapConf_t;
struct MI_PerDevPrivHeapConf_s {
	MI_ModuleId_e eModule;
	MI_U32 u32Devid;
	MI_U32 u32Reserve;
	MI_U8 u8MMAHeapName[32];
	MI_U32 u32PrivateHeapSize;
};
typedef struct MI_SYS_PerVpe2VencRingPoolConf_s MI_SYS_PerVpe2VencRingPoolConf_t;
struct MI_SYS_PerVpe2VencRingPoolConf_s {
	MI_U32 u32VencInputRingPoolStaticSize;
	MI_U8 u8MMAHeapName[32];
};
typedef struct MI_SYS_PerChnPortOutputPool_s MI_SYS_PerChnPortOutputPool_t;
struct MI_SYS_PerChnPortOutputPool_s {
	MI_ModuleId_e eModule;
	MI_U32 u32Devid;
	MI_U32 u32Channel;
	MI_U32 u32Port;
	MI_U8 u8MMAHeapName[32];
	MI_U32 u32PrivateHeapSize;
};
struct MI_SYS_GlobalPrivPoolConfig_s {
	MI_SYS_InsidePrivatePoolType_e eConfigType;
	MI_BOOL bCreate;
	union {
		MI_SYS_PerChnPrivHeapConf_t stPreChnPrivPoolConfig;
		MI_SYS_PerDevPrivHeapConf_t stPreDevPrivPoolConfig;
		MI_SYS_PerVpe2VencRingPoolConf_t stPreVpe2VencRingPrivPoolConfig;
		MI_SYS_PerChnPortOutputPool_t stPreChnPortOutputPrivPool;
	} uConfig;
};

extern MI_S32 MI_SYS_BindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate);
extern MI_S32 MI_SYS_BindChnPort2(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate, MI_SYS_BindType_e eBindType, MI_U32 u32BindParam);
extern MI_S32 MI_SYS_BufBlitPa(MI_SYS_FrameData_t *pstDstBuf, MI_SYS_WindowRect_t *pstDstRect, MI_SYS_FrameData_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcRect);
extern MI_S32 MI_SYS_BufFillPa(MI_SYS_FrameData_t *pstBuf, MI_U32 u32Val, MI_SYS_WindowRect_t *pstRect);
extern MI_S32 MI_SYS_ChnInputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConf, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *pBufHandle, MI_S32 s32TimeOutMs);
extern MI_S32 MI_SYS_ChnInputPortPutBuf(MI_SYS_BUF_HANDLE bufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bDropBuf);
extern MI_S32 MI_SYS_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *pBufHandle);
extern MI_S32 MI_SYS_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE bufHandle);
extern MI_S32 MI_SYS_ChnPortInjectBuf(MI_SYS_BUF_HANDLE hBufHandle, MI_SYS_ChnPort_t *pstChnPort);
extern MI_S32 MI_SYS_CloseFd(MI_S32 s32ChnPortFd);
extern MI_S32 MI_SYS_ConfDevPubPools(MI_ModuleId_e eModule, MI_U32 u32DevId, MI_VB_PoolListConf_t stPoolListConf);
extern MI_S32 MI_SYS_ConfGloPubPools(MI_VB_PoolListConf_t stPoolListConf);
extern MI_S32 MI_SYS_ConfigPrivateMMAPool(MI_SYS_GlobalPrivPoolConfig_t *pstGlobalPrivPoolConf);
extern MI_S32 MI_SYS_Exit(void);
extern MI_S32 MI_SYS_FlushInvCache(void *pVirtualAddress, MI_U32 u32Length);
extern MI_S32 MI_SYS_GetBindbyDest(MI_SYS_ChnPort_t *pstDstChnPort, MI_SYS_ChnPort_t *pstSrcChnPort);
extern MI_S32 MI_SYS_GetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, void *pu8MMAHeapName, MI_U32 u32Length);
extern MI_S32 MI_SYS_GetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 *pu32UserFrameDepth, MI_U32 *pu32BufQueueDepth);
extern MI_S32 MI_SYS_GetCurPts(MI_U64 *pu64Pts);
extern MI_S32 MI_SYS_GetFd(MI_SYS_ChnPort_t *pstChnPort, MI_S32 *ps32Fd);
extern MI_S32 MI_SYS_GetReg(MI_U32 u32RegAddr, MI_U16 *pu16Value);
extern MI_S32 MI_SYS_GetVersion(MI_SYS_Version_t *pstVersion);
extern MI_S32 MI_SYS_Init(void);
extern MI_S32 MI_SYS_InitPtsBase(MI_U64 u64PtsBase);
extern MI_S32 MI_SYS_MMA_Alloc(MI_U8 *szMMAHeapName, MI_U32 blkSize, MI_PHY *pu64PhyAddr);
extern MI_S32 MI_SYS_MMA_Free(MI_PHY phyAddr);
extern MI_S32 MI_SYS_MemcpyPa(MI_PHY phyDst, MI_PHY phySrc, MI_U32 u32Lenth);
extern MI_S32 MI_SYS_MemsetPa(MI_PHY phyPa, MI_U32 u32Val, MI_U32 u32Lenth);
extern MI_S32 MI_SYS_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCache);
extern MI_S32 MI_SYS_Munmap(void *pVirtualAddress, MI_U32 u32Size);
extern MI_S32 MI_SYS_ReadUuid(MI_U64 *u64Uuid);
extern MI_S32 MI_SYS_ReleaseDevPubPools(MI_ModuleId_e eModule, MI_U32 u32DevId);
extern MI_S32 MI_SYS_ReleaseGloPubPools(void);
extern MI_S32 MI_SYS_SetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U8 *pu8MMAHeapName);
extern MI_S32 MI_SYS_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth, MI_U32 u32BufQueueDepth);
extern MI_S32 MI_SYS_SetReg(MI_U32 u32RegAddr, MI_U16 u16Value, MI_U16 u16Mask);
extern MI_S32 MI_SYS_Set_Vdec_UseVbPool_Flag(MI_U32 u32Value);
extern MI_S32 MI_SYS_SyncPts(MI_U64 u64Pts);
extern MI_S32 MI_SYS_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort);
extern MI_DBG_LEVEL_e _MI_PRINT_GetDebugLevel(const char *name);
extern void close_yuv_file(FILE_HANDLE filehandle);
extern int is_in_yuv_file_end(FILE_HANDLE filehandle);
extern FILE_HANDLE open_yuv_file(const char *pathname, int open_for_write);
extern int read_yuv_file(FILE_HANDLE filehandle, MI_SYS_FrameData_t framedata);
extern int reset_yuv_file(FILE_HANDLE filehandle);
extern int write_yuv_file(FILE_HANDLE filehandle, MI_SYS_FrameData_t framedata);
__attribute__((visibility("hidden"))) int _MI_WRAPPER_DEVICE_Open(void);

extern __attribute__((visibility("hidden"))) int midev_fd;
#endif
