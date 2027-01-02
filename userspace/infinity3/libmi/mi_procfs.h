#ifndef _MI_PROCFS_H_
#define _MI_PROCFS_H_

#include "mi_audio_type.h"
#include "mi_common.h"
#include "mi_vi_type.h"
#include "procfs.h"

typedef enum
{
    PROC_MODULE_VIDEV = 0,
    PROC_MODULE_VI = 1,
    PROC_MODULE_VENC = 2,
    PROC_MODULE_AIDEV = 3,
    PROC_MODULE_AI = 4,
    PROC_MODULE_AENC = 5,
    PROC_MODULE_ADEC = 6,
    PROC_MODULE_AO = 7,
    PROC_MODULE_AODEV = 8,
    PROC_MODULE_OSD = 9,
    PROC_MODULE_MAX = 10,
} ProcModule_e;

enum _ProcCmdType
{
    PROC_CMD_VIDEV = 4096,
    PROC_CMD_VI = 8192,
    PROC_CMD_VENC = 12288,
    PROC_CMD_AIDEV = 16384,
    PROC_CMD_AODEV = 20480,
    PROC_CMD_AI = 24576,
    PROC_CMD_AENC = 28672,
    PROC_CMD_ADEC = 32768,
    PROC_CMD_AO = 36864,
    PROC_CMD_OSD = 40960,
    PROC_CMD_TYPE = 61440,
};

typedef enum _ProcfsCmdId
{
    CMD_VIDEV_RESET = 4096,
    CMD_VIDEV_SET_DEVID = 4097,
    CMD_VIDEV_SET_SENSOR_FPS = 4098,
    CMD_VIDEV_SET_CROP = 4099,
    CMD_AIDEV_RESET = 16384,
    CMD_AIDEV_SET_DEVID = 16385,
    CMD_AIDEV_SET_oSampleRate = 16386,
    CMD_AIDEV_SET_oBitWidth = 16387,
    CMD_AIDEV_SET_oSoundMode = 16388,
    CMD_AIDEV_SET_BufferLen = 16389,
    CMD_AODEV_RESET = 20480,
    CMD_AODEV_SET_DEVID = 20481,
    CMD_AODEV_SET_iSampleRate = 20482,
    CMD_AODEV_SET_iBitWidth = 20483,
    CMD_AODEV_SET_iSoundMode = 20484,
    CMD_AODEV_SET_BufferLen = 20485,
    CMD_VI_RESET = 8192,
    CMD_VI_SET_ATTR = 8193,
    CMD_VI_SET_ENABLE = 8194,
    CMD_VI_SET_BIND = 8195,
    CMD_VI_SET_DEPTH = 8196,
    CMD_VI_SET_LEFTFRM = 8197,
    CMD_VI_SET_OMXRLS = 8198,
    CMD_VI_SET_OMXFILLED = 8199,
    CMD_VI_SET_USERCNT = 8200,
    CMD_VI_SET_USERGET = 8201,
    CMD_VI_SET_GETTIMES = 8202,
    CMD_VI_SET_USERRLS = 8203,
    CMD_VI_SET_TIMEINFO = 8204,
    CMD_VI_GET_FRAMERATE = 8205,
    CMD_VI_SET_RESOLUTION = 8206,
    CMD_VENC_RESET = 12288,
    CMD_VENC_SET_ATTR = 12289,
    CMD_VENC_SET_RESOLUTION = 12290,
    CMD_VENC_SET_FRAMERATE = 12291,
    CMD_VENC_SET_RC = 12292,
    CMD_VENC_SET_QFACTOR = 12293,
    CMD_VENC_SET_TIMEOUT = 12294,
    CMD_VENC_SET_TIMEREF = 12295,
    CMD_VENC_SET_BIND = 12296,
    CMD_VENC_SET_CREATE = 12297,
    CMD_VENC_SET_START = 12304,
    CMD_VENC_SET_DEPTH = 12305,
    CMD_VENC_SET_LEFTFRM = 12306,
    CMD_VENC_SET_OMXRLS = 12307,
    CMD_VENC_SET_OMXFILLED = 12308,
    CMD_VENC_SET_USERCNT = 12309,
    CMD_VENC_SET_USERGET = 12310,
    CMD_VENC_SET_GETTIMES = 12311,
    CMD_VENC_SET_USERRLS = 12312,
    CMD_VENC_SET_DISPOSE = 12313,
    CMD_VENC_SET_TIMEINFO = 12320,
    CMD_VENC_GET_FRAMERATE = 12321,
    CMD_AI_RESET = 24576,
    CMD_AI_SET_ATTR = 24577,
    CMD_AI_SET_ENABLE = 24578,
    CMD_AI_SET_Mode = 24579,
    CMD_AI_SET_IsUsed = 24580,
    CMD_AI_SET_BufferCount = 24581,
    CMD_AI_SET_SendOmx = 24582,
    CMD_AI_SET_UserGet = 24583,
    CMD_AI_SET_UserRls = 24584,
    CMD_AENC_RESET = 28672,
    CMD_AENC_SET_oSampleRate = 28673,
    CMD_AENC_SET_oBitWidth = 28674,
    CMD_AENC_SET_oSoundMode = 28675,
    CMD_AENC_SET_BufferLen = 28676,
    CMD_AENC_SET_ENABLE = 28677,
    CMD_AENC_SET_Mode = 28678,
    CMD_AENC_SET_IsUsed = 28679,
    CMD_AENC_SET_BufferCount = 28680,
    CMD_AENC_SET_SendOmx = 28681,
    CMD_AENC_SET_UserGet = 28688,
    CMD_AENC_SET_UserRls = 28689,
    CMD_ADEC_RESET = 32768,
    CMD_ADEC_SET_iSampleRate = 32769,
    CMD_ADEC_SET_iBitWidth = 32770,
    CMD_ADEC_SET_iSoundMode = 32771,
    CMD_ADEC_SET_BufferLen = 32772,
    CMD_ADEC_SET_ENABLE = 32773,
    CMD_ADEC_SET_Mode = 32774,
    CMD_ADEC_SET_IsUsed = 32775,
    CMD_ADEC_SET_BufferCount = 32776,
    CMD_ADEC_SET_SendOmx = 32777,
    CMD_ADEC_SET_UserGet = 32784,
    CMD_ADEC_SET_UserRls = 32785,
    CMD_AO_RESET = 36864,
    CMD_AO_SET_ATTR = 36865,
    CMD_AO_SET_ENABLE = 36866,
    CMD_AO_SET_Mode = 24579,
    CMD_AO_SET_IsUsed = 36868,
    CMD_AO_SET_BufferCount = 36869,
    CMD_AO_SET_SendOmx = 36870,
    CMD_AO_SET_UserGet = 36871,
    CMD_AO_SET_UserRls = 36872,
    CMD_OSD_RESET = 40960,
    CMD_OSD_STATE_INIT = 40961,
    CMD_OSD_STATE_STRETCH = 40962,
    CMD_OSD_STATE_HZ12 = 40963,
    CMD_OSD_STATE_HZ16 = 40964,
    CMD_OSD_SET_WIDTH = 40965,
    CMD_OSD_SET_HEIGHT = 40966,
} ProcfsCmdId;

typedef struct
{
    char name[20];
    unsigned long size;
    MS_PROC_DEV hDevice;
} MiDevice_t;

typedef struct _MiViSrcMmapData
{
    S32 devId;
    S32 sensorFr;
    Rect_t crop;
} MiViSrcMmapData;

typedef struct _MiAioSrcMmapData
{
    S32 devId;
    AudioSampleRate_e SampleRate;
    AudioBitWidth_e BitWidth;
    AudioSoundMode_e SoundMode;
    S32 BufferLen;
} MiAioSrcMmapData;

typedef struct _MiViSubDevMmapData
{
    BOOL enable;
    ViChnAttr_t attr;
    S32 bindMode;
    S32 bindChn;
    S32 depth;
    S32 leftFrm;
    S32 omxRls;
    S32 omxFilled;
    S32 userCnt;
    S32 userGet;
    S32 getTimes;
    S32 userRls;
    U32 timeOfGetFrame;
    U32 timeOfReleaseFrame;
    char frameRate[10];
} MiViSubDevMmapData;

typedef struct _MiAioSubDevMmapData
{
    BOOL enable;
    BOOL mode;
    BOOL IsUsed;
    S32 BufferCount;
    S32 SendOmx;
    S32 UserGet;
    S32 UserRls;
} MiAioSubDevMmapData;

typedef struct _MiViDevMmapData
{
    MiViSrcMmapData viSrc;
    MiViSubDevMmapData viSub[9];
} MiViDevMmapData;

typedef struct _MiAioDevMmapData
{
    MiAioSrcMmapData aioSrc;
    MiAioSubDevMmapData aioSub[4];
} MiAioDevMmapData;

typedef struct _MiVencRc
{
    S32 rcType;
    U32 rcCbrBitrate;
    U32 rcCbrMaxIQp;
    U32 rcCbrMinIQp;
    S32 rcCbrIPQPDelta;
    U32 rcVbrMaxBitrate;
    U32 rcVbrMaxIQp;
    U32 rcVbrMinIQp;
    U32 rcVbrMaxPQp;
    U32 rcVbrMinPQp;
    S32 rcVbrIPQPDelta;
    S32 rcVbrChangePos;
    S32 rcFixqpIqp;
    S32 rcFixqpPqp;
    U32 rcGop;
} MiVencRc_t;

typedef struct _MiVencAttr
{
    S32 enType;
    S32 sourceWidth;
    S32 sourceHeight;
    S32 srcPixFormat;
    S32 mode;
} MiVencAttr_t;

typedef struct _MiVencDevMmapData
{
    BOOL create;
    BOOL start;
    MiVencAttr_t attr;
    U32 srcFr;
    U32 dstFr;
    MiVencRc_t rc;
    S32 qfactor;
    S32 timeout;
    U64 timeref;
    S32 bindModule;
    S32 bindChn;
    S32 depth;
    S32 leftFrm;
    S32 omxRls;
    S32 omxFilled;
    S32 userCnt;
    S32 userGet;
    S32 getTimes;
    S32 userRls;
    S32 dispose;
    U32 timeOfGetStream;
    U32 timeOfReleaseStream;
    char frameRate[10];
    U32 bitRate;
} MiVencDevMmapData;

typedef struct _MiAencDevMmapData
{
    AudioSampleRate_e oSampleRate;
    AudioBitWidth_e oBitWidth;
    AudioSoundMode_e oSoundMode;
    S32 BufferLen;
    BOOL enable;
    BOOL mode;
    BOOL IsUsed;
    S32 BufferCount;
    S32 SendOmx;
    S32 UserGet;
    S32 UserRls;
} MiAencDevMmapData;

typedef struct _MiAdecDevMmapData
{
    AudioSampleRate_e iSampleRate;
    AudioBitWidth_e iBitWidth;
    AudioSoundMode_e iSoundMode;
    S32 BufferLen;
    BOOL enable;
    BOOL mode;
    BOOL IsUsed;
    S32 BufferCount;
    S32 SendOmx;
    S32 UserGet;
    S32 UserRls;
} MiAdecDevMmapData;

typedef struct _MiOsdDevMmapData
{
    U32 init;
    U32 stretch;
    U32 hz16;
    U32 hz12;
    U32 width;
    U32 height;
} MiOsdDevMmapData;

typedef struct _MiViCtxt_t
{
    MiDevice_t device;
    MiDevice_t subDevice[20];
    void *pData;
} MiDeviceCtxt_t;

typedef struct _MiDeviceCtxt_t
{
    BOOL bUseProcfs;
    MS_PROC_CLASS pMiClass;
    MiDeviceCtxt_t viDevice;
    MiDeviceCtxt_t vencDevice;
    MiDeviceCtxt_t aiDevice;
    MiDeviceCtxt_t paencDevice;
    MiDeviceCtxt_t padecDevice;
    MiDeviceCtxt_t aoDevice;
    MiDeviceCtxt_t osdDevice;
} MiProcfsCtxt_t;
extern enum
{
    MI_VI_FILL_BUFFER_DONE_TIME_STAMP = 0,
    MI_VI_GET_FRAME_TIME_STAMP = 1,
    MI_VI_RELEASE_FRAME_TIME_STAMP = 2,
} MiViTimeType;

extern enum
{
    MI_VENC_FILL_BUFFER_DONE_TIME_STAMP = 0,
    MI_VENC_GET_STREAM_TIME_STAMP = 1,
    MI_VENC_RELEASE_STREAM_TIME_STAMP = 2,
} MiVencTimeType;

void MI_Procfs_InitClassAndDeviceList();
void MI_Procfs_DeinitClassAndDeviceList();
MI_RET MI_Procfs_SendCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen);

#endif
