#include "mi_procfs.h"
#include "mi_os.h"
#include "mi_vi.h"
#include "mi_venc.h"
#include "mi_aio.h"
#include "mi_av_priv.h"
#include "mdrv_msys_io.h"
#include "mdrv_msys_io_st.h"

struct _ProcAttrElem_t
{
    S8 *name;
    S32 offset;
    MS_PROC_ATTR_ENUM type;
};

typedef struct _ProcAttrElem_t ProcAttrElem_t;

struct _ProcDevAttr_t
{
    S32 offset;
    U32 elemNum;
    ProcAttrElem_t elem[50];
};

typedef struct _ProcDevAttr_t ProcDevAttr_t;

struct _ProcSubDevict_t
{
    S8 *name;
    U32 size;
    S32 offset;
    ProcDevAttr_t *attr;
};

typedef struct _ProcSubDevict_t ProcSubDevict_t;

struct _ProcDevice_t
{
    S8 *name;
    U32 size;
    ProcDevAttr_t *attr;
    U32 subDevNum;
    ProcSubDevict_t subDev[20];
};

typedef struct _ProcDevice_t ProcDevice_t;

MiProcfsCtxt_t procfsCtxt;
__typeof__(MiViTimeType) MiViTimeType;
__typeof__(MiVencTimeType) MiVencTimeType;
ProcDevAttr_t g_ProcViSrcAttr = { .offset = 0, .elemNum = 6, .elem = {
    { .name = "DevId", .offset = 0, .type = MS_PROC_ATTR_INT },
    { .name = "SensorFr", .offset = 4, .type = MS_PROC_ATTR_INT },
    { .name = "CropX", .offset = 8, .type = MS_PROC_ATTR_INT },
    { .name = "CropY", .offset = 12, .type = MS_PROC_ATTR_INT },
    { .name = "CropW", .offset = 16, .type = MS_PROC_ATTR_UINT },
    { .name = "CropH", .offset = 20, .type = MS_PROC_ATTR_UINT },
} };

ProcDevAttr_t g_ProcViSubAttr = { .offset = 0, .elemNum = 18, .elem = {
    { .name = "Enable", .offset = 0, .type = MS_PROC_ATTR_INT },
    { .name = "Width", .offset = 4, .type = MS_PROC_ATTR_UINT },
    { .name = "Height", .offset = 8, .type = MS_PROC_ATTR_UINT },
    { .name = "PixFmt", .offset = 12, .type = MS_PROC_ATTR_INT },
    { .name = "Mode", .offset = 16, .type = MS_PROC_ATTR_INT },
    { .name = "BindModule", .offset = 28, .type = MS_PROC_ATTR_INT },
    { .name = "BindChn", .offset = 32, .type = MS_PROC_ATTR_INT },
    { .name = "Depth", .offset = 36, .type = MS_PROC_ATTR_INT },
    { .name = "LeftFrm", .offset = 40, .type = MS_PROC_ATTR_INT },
    { .name = "OmxRls", .offset = 44, .type = MS_PROC_ATTR_INT },
    { .name = "OmxFilled", .offset = 48, .type = MS_PROC_ATTR_INT },
    { .name = "UserCnt", .offset = 52, .type = MS_PROC_ATTR_INT },
    { .name = "UserGet", .offset = 56, .type = MS_PROC_ATTR_INT },
    { .name = "GetTimes", .offset = 60, .type = MS_PROC_ATTR_INT },
    { .name = "UserRls", .offset = 64, .type = MS_PROC_ATTR_INT },
    { .name = "TimeOfGetFrame", .offset = 68, .type = MS_PROC_ATTR_UINT },
    { .name = "TimeOfReleaseFrame", .offset = 72, .type = MS_PROC_ATTR_UINT },
    { .name = "FrameRate", .offset = 76, .type = MS_PROC_ATTR_STRING },
} };

ProcDevice_t g_ProcViDev = { .name = "VI", .size = 0x1000, .attr = NULL, .subDevNum = 10, .subDev = {
    { .name = "ViDev", .size = 0x1000, .offset = 0, .attr = &g_ProcViSrcAttr },
    { .name = "ViChn0", .size = 0x1000, .offset = 24, .attr = &g_ProcViSubAttr },
    { .name = "ViChn1", .size = 0x1000, .offset = 112, .attr = &g_ProcViSubAttr },
    { .name = "ViChn2", .size = 0x1000, .offset = 200, .attr = &g_ProcViSubAttr },
    { .name = "ViChn3", .size = 0x1000, .offset = 288, .attr = &g_ProcViSubAttr },
    { .name = "ViChn4", .size = 0x1000, .offset = 376, .attr = &g_ProcViSubAttr },
    { .name = "ViChn5", .size = 0x1000, .offset = 464, .attr = &g_ProcViSubAttr },
    { .name = "ViChn6", .size = 0x1000, .offset = 552, .attr = &g_ProcViSubAttr },
    { .name = "ViChn7", .size = 0x1000, .offset = 640, .attr = &g_ProcViSubAttr },
    { .name = "ViChn8", .size = 0x1000, .offset = 728, .attr = &g_ProcViSubAttr },
} };

ProcDevAttr_t g_ProcVencSubAttr = { .offset = 0, .elemNum = 42, .elem = {
    { .name = "Create", .offset = 0, .type = MS_PROC_ATTR_INT },
    { .name = "Start", .offset = 4, .type = MS_PROC_ATTR_INT },
    { .name = "Type", .offset = 8, .type = MS_PROC_ATTR_INT },
    { .name = "Width", .offset = 12, .type = MS_PROC_ATTR_INT },
    { .name = "Height", .offset = 16, .type = MS_PROC_ATTR_INT },
    { .name = "PixFmt", .offset = 20, .type = MS_PROC_ATTR_INT },
    { .name = "Mode", .offset = 24, .type = MS_PROC_ATTR_INT },
    { .name = "SrcFr", .offset = 28, .type = MS_PROC_ATTR_UINT },
    { .name = "DstFr", .offset = 32, .type = MS_PROC_ATTR_UINT },
    { .name = "RcType", .offset = 36, .type = MS_PROC_ATTR_INT },
    { .name = "RcCbrBitrate", .offset = 40, .type = MS_PROC_ATTR_UINT },
    { .name = "RcCbrMaxIQp", .offset = 44, .type = MS_PROC_ATTR_UINT },
    { .name = "RcCbrMinIQp", .offset = 48, .type = MS_PROC_ATTR_UINT },
    { .name = "RcCbrIPQPDelta", .offset = 52, .type = MS_PROC_ATTR_INT },
    { .name = "RcVbrMaxBitrate", .offset = 56, .type = MS_PROC_ATTR_UINT },
    { .name = "RcVbrMaxIQp", .offset = 60, .type = MS_PROC_ATTR_UINT },
    { .name = "RcVbrMinIQp", .offset = 64, .type = MS_PROC_ATTR_UINT },
    { .name = "RcVbrMaxPQp", .offset = 68, .type = MS_PROC_ATTR_UINT },
    { .name = "RcVbrMinPQp", .offset = 72, .type = MS_PROC_ATTR_UINT },
    { .name = "RcVbrIPQPDelta", .offset = 76, .type = MS_PROC_ATTR_INT },
    { .name = "RcVbrChangePos", .offset = 80, .type = MS_PROC_ATTR_INT },
    { .name = "RcFixqpIqp", .offset = 84, .type = MS_PROC_ATTR_INT },
    { .name = "RcFixqpPqp", .offset = 88, .type = MS_PROC_ATTR_INT },
    { .name = "RcGop", .offset = 92, .type = MS_PROC_ATTR_INT },
    { .name = "QFactor", .offset = 96, .type = MS_PROC_ATTR_INT },
    { .name = "Timeout", .offset = 100, .type = MS_PROC_ATTR_INT },
    { .name = "Timeref", .offset = 104, .type = MS_PROC_ATTR_ULLONG },
    { .name = "BindModule", .offset = 112, .type = MS_PROC_ATTR_INT },
    { .name = "BindChn", .offset = 116, .type = MS_PROC_ATTR_INT },
    { .name = "Depth", .offset = 120, .type = MS_PROC_ATTR_INT },
    { .name = "LeftFrm", .offset = 124, .type = MS_PROC_ATTR_INT },
    { .name = "OmxRls", .offset = 128, .type = MS_PROC_ATTR_INT },
    { .name = "OmxFilled", .offset = 132, .type = MS_PROC_ATTR_INT },
    { .name = "UserCnt", .offset = 136, .type = MS_PROC_ATTR_INT },
    { .name = "UserGet", .offset = 140, .type = MS_PROC_ATTR_INT },
    { .name = "GetTimes", .offset = 144, .type = MS_PROC_ATTR_INT },
    { .name = "UserRls", .offset = 148, .type = MS_PROC_ATTR_INT },
    { .name = "Dispose", .offset = 152, .type = MS_PROC_ATTR_INT },
    { .name = "TimeOfGetStream", .offset = 156, .type = MS_PROC_ATTR_UINT },
    { .name = "TimeOfReleaseStream", .offset = 160, .type = MS_PROC_ATTR_UINT },
    { .name = "FrameRate", .offset = 164, .type = MS_PROC_ATTR_STRING },
    { .name = "BitRate", .offset = 176, .type = MS_PROC_ATTR_UINT },
} };

ProcDevice_t g_ProcVencDev = { .name = "VENC", .size = 0x1000, .attr = NULL, .subDevNum = 10, .subDev = {
    { .name = "VeChn0", .size = 0x1000, .offset = 0, .attr = &g_ProcVencSubAttr },
    { .name = "VeChn1", .size = 0x1000, .offset = 184, .attr = &g_ProcVencSubAttr },
    { .name = "VeChn2", .size = 0x1000, .offset = 368, .attr = &g_ProcVencSubAttr },
    { .name = "VeChn3", .size = 0x1000, .offset = 552, .attr = &g_ProcVencSubAttr },
    { .name = "VeChn4", .size = 0x1000, .offset = 736, .attr = &g_ProcVencSubAttr },
    { .name = "VeChn5", .size = 0x1000, .offset = 920, .attr = &g_ProcVencSubAttr },
    { .name = "VeChn6", .size = 0x1000, .offset = 1104, .attr = &g_ProcVencSubAttr },
    { .name = "VeChn7", .size = 0x1000, .offset = 1288, .attr = &g_ProcVencSubAttr },
    { .name = "VeChn8", .size = 0x1000, .offset = 1472, .attr = &g_ProcVencSubAttr },
    { .name = "VeChn9", .size = 0x1000, .offset = 1656, .attr = &g_ProcVencSubAttr },
} };

ProcDevAttr_t g_ProcAiSrcAttr = { .offset = 0, .elemNum = 5, .elem = {
    { .name = "DevId", .offset = 0, .type = MS_PROC_ATTR_INT },
    { .name = "oSampleRate", .offset = 4, .type = MS_PROC_ATTR_INT },
    { .name = "oBitWidth", .offset = 8, .type = MS_PROC_ATTR_INT },
    { .name = "oSoundMode", .offset = 12, .type = MS_PROC_ATTR_INT },
    { .name = "bufferlen", .offset = 16, .type = MS_PROC_ATTR_INT },
} };

ProcDevAttr_t g_ProcAoSrcAttr = { .offset = 0, .elemNum = 5, .elem = {
    { .name = "DevId", .offset = 0, .type = MS_PROC_ATTR_INT },
    { .name = "iSampleRate", .offset = 4, .type = MS_PROC_ATTR_INT },
    { .name = "iBitWidth", .offset = 8, .type = MS_PROC_ATTR_INT },
    { .name = "iSoundMode", .offset = 12, .type = MS_PROC_ATTR_INT },
    { .name = "bufferlen", .offset = 16, .type = MS_PROC_ATTR_INT },
} };

ProcDevAttr_t g_ProcAiSubAttr = { .offset = 0, .elemNum = 7, .elem = {
    { .name = "Enable", .offset = 0, .type = MS_PROC_ATTR_INT },
    { .name = "Mode", .offset = 4, .type = MS_PROC_ATTR_INT },
    { .name = "Isused", .offset = 8, .type = MS_PROC_ATTR_INT },
    { .name = "BufferCount", .offset = 12, .type = MS_PROC_ATTR_INT },
    { .name = "SendOmx", .offset = 16, .type = MS_PROC_ATTR_INT },
    { .name = "UserGet", .offset = 20, .type = MS_PROC_ATTR_INT },
    { .name = "UserRls", .offset = 24, .type = MS_PROC_ATTR_INT },
} };

ProcDevAttr_t g_ProcAoSubAttr = { .offset = 0, .elemNum = 7, .elem = {
    { .name = "Enable", .offset = 0, .type = MS_PROC_ATTR_INT },
    { .name = "Mode", .offset = 4, .type = MS_PROC_ATTR_INT },
    { .name = "Isused", .offset = 8, .type = MS_PROC_ATTR_INT },
    { .name = "BufferCount", .offset = 12, .type = MS_PROC_ATTR_INT },
    { .name = "SendOmx", .offset = 16, .type = MS_PROC_ATTR_INT },
    { .name = "UserGet", .offset = 20, .type = MS_PROC_ATTR_INT },
    { .name = "UserRls", .offset = 24, .type = MS_PROC_ATTR_INT },
} };

ProcDevice_t g_ProcAiDev = { .name = "AI", .size = 0x1000, .attr = NULL, .subDevNum = 5, .subDev = {
    { .name = "AiDev", .size = 0x1000, .offset = 0, .attr = &g_ProcAiSrcAttr },
    { .name = "AiChn0", .size = 0x1000, .offset = 20, .attr = &g_ProcAiSubAttr },
    { .name = "AiChn1", .size = 0x1000, .offset = 48, .attr = &g_ProcAiSubAttr },
    { .name = "AiChn2", .size = 0x1000, .offset = 76, .attr = &g_ProcAiSubAttr },
    { .name = "AiChn3", .size = 0x1000, .offset = 104, .attr = &g_ProcAiSubAttr },
} };

ProcDevice_t g_ProcAoDev = { .name = "AO", .size = 0x1000, .attr = NULL, .subDevNum = 2, .subDev = {
    { .name = "AoDev", .size = 0x1000, .offset = 0, .attr = &g_ProcAoSrcAttr },
    { .name = "AoChn0", .size = 0x1000, .offset = 20, .attr = &g_ProcAoSubAttr },
} };

ProcDevAttr_t g_ProcAencSubAttr = { .offset = 0, .elemNum = 11, .elem = {
    { .name = "oSampleRate", .offset = 0, .type = MS_PROC_ATTR_INT },
    { .name = "oBitWidth", .offset = 4, .type = MS_PROC_ATTR_INT },
    { .name = "oSoundMode", .offset = 8, .type = MS_PROC_ATTR_INT },
    { .name = "bufferLen", .offset = 12, .type = MS_PROC_ATTR_INT },
    { .name = "Enable", .offset = 16, .type = MS_PROC_ATTR_INT },
    { .name = "Mode", .offset = 20, .type = MS_PROC_ATTR_INT },
    { .name = "IsUsed", .offset = 24, .type = MS_PROC_ATTR_INT },
    { .name = "BufferCount", .offset = 28, .type = MS_PROC_ATTR_INT },
    { .name = "SendOmx", .offset = 32, .type = MS_PROC_ATTR_INT },
    { .name = "UserGet", .offset = 36, .type = MS_PROC_ATTR_INT },
    { .name = "UserRls", .offset = 40, .type = MS_PROC_ATTR_INT },
} };

ProcDevAttr_t g_ProcAdecSubAttr = { .offset = 0, .elemNum = 11, .elem = {
    { .name = "iSampleRate", .offset = 0, .type = MS_PROC_ATTR_INT },
    { .name = "iBitWidth", .offset = 4, .type = MS_PROC_ATTR_INT },
    { .name = "iSoundMode", .offset = 8, .type = MS_PROC_ATTR_INT },
    { .name = "bufferLen", .offset = 12, .type = MS_PROC_ATTR_INT },
    { .name = "Enable", .offset = 16, .type = MS_PROC_ATTR_INT },
    { .name = "Mode", .offset = 20, .type = MS_PROC_ATTR_INT },
    { .name = "IsUsed", .offset = 24, .type = MS_PROC_ATTR_INT },
    { .name = "BufferCount", .offset = 28, .type = MS_PROC_ATTR_INT },
    { .name = "SendOmx", .offset = 32, .type = MS_PROC_ATTR_INT },
    { .name = "UserGet", .offset = 36, .type = MS_PROC_ATTR_INT },
    { .name = "UserRls", .offset = 40, .type = MS_PROC_ATTR_INT },
} };

ProcDevice_t g_ProcAencDev = { .name = "AENC", .size = 0x1000, .attr = NULL, .subDevNum = 4, .subDev = {
    { .name = "AeChn0", .size = 0x1000, .offset = 0, .attr = &g_ProcAencSubAttr },
    { .name = "AeChn1", .size = 0x1000, .offset = 44, .attr = &g_ProcAencSubAttr },
    { .name = "AeChn2", .size = 0x1000, .offset = 88, .attr = &g_ProcAencSubAttr },
    { .name = "AeChn3", .size = 0x1000, .offset = 132, .attr = &g_ProcAencSubAttr },
} };

ProcDevice_t g_ProcAdecDev = { .name = "ADEC", .size = 0x1000, .attr = NULL, .subDevNum = 1, .subDev = {
    { .name = "AdecChn0", .size = 0x1000, .offset = 0, .attr = &g_ProcAdecSubAttr },
} };

ProcDevAttr_t g_ProcOsdSubAttr = { .offset = 0, .elemNum = 6, .elem = {
    { .name = "init", .offset = 0, .type = MS_PROC_ATTR_INT },
    { .name = "stretch", .offset = 4, .type = MS_PROC_ATTR_INT },
    { .name = "hz16", .offset = 8, .type = MS_PROC_ATTR_INT },
    { .name = "hz12", .offset = 12, .type = MS_PROC_ATTR_INT },
    { .name = "width", .offset = 16, .type = MS_PROC_ATTR_INT },
    { .name = "height", .offset = 20, .type = MS_PROC_ATTR_INT },
} };

ProcDevice_t g_ProcOsdDev = { .name = "OSD", .size = 0x1000, .attr = NULL, .subDevNum = 1, .subDev = {
    { .name = "dev", .size = 0x1000, .offset = 0, .attr = &g_ProcOsdSubAttr },
} };

U32 g_ProcViFillBufferDoneStamp[9][10];
U32 g_ProcViGetFrameStamp[9][10];
U32 g_ProcViTimeOfGetFrame[9];
U32 g_ProcViTimeOfReleaseFrame[9];
U32 g_ProcViCalculateNumber[9];
U32 g_ProcVencFillBufferDoneStamp[10][10];
U32 g_ProcVencGetStreamStamp[10][10];
U32 g_ProcVencTimeOfGetStream[10];
U32 g_ProcVencTimeOfReleaseStream[10];
U32 g_ProcVencCalculateNumber[10];
U32 g_ProcVencFrameRateTimeStamp[10];
U32 g_ProcViFrameRateTimeStamp[9];

MS_PROC_CLASS MI_Procfs_CreateClass(char *name);
MS_PROC_DEV MI_Procfs_CreateDevice(char *name, ulong size, MS_PROC_CLASS pClass);
MS_PROC_DEV MI_Procfs_CreateSubDevice(char *name, MS_PROC_DEV device);
uint MI_Procfs_CreateAttribute(MS_PROC_DEV device, char *name, uint offset, MS_PROC_ATTR_ENUM type);
void *MI_Procfs_MmapDeviceByName(char *path, ulong size);
int MI_Procfs_MunmapDeviceByData(void *data, ulong size);
void *MI_Procfs_MmapDevice(void *handle);
int MI_Procfs_MunmapDevice(void *handle);
BOOL _MI_Procfs_SupportProc(void);
MiDeviceCtxt_t *_MI_Procfs_GetCtxt(ProcModule_e module);
MI_RET _MI_Procfs_COMMON_CreateDev(MiDeviceCtxt_t *pCtxt, ProcDevice_t *pDev, MS_PROC_CLASS pClass);
MI_RET _MI_Procfs_COMMON_CreateAttr(MS_PROC_DEV device, S32 offset, ProcDevAttr_t *pDevAttr);
void *_MI_Procfs_COMMON_MmapDev(MiDeviceCtxt_t *pCtxt);
void *_MI_Procfs_COMMON_MmapDevByName(MiDeviceCtxt_t *pCtxt, S8 *devName);
MI_RET _MI_Procfs_COMMON_MunmapDev(MiDeviceCtxt_t *pCtxt);
MI_RET _MI_Procfs_COMMON_MunmapDevByData(MiDeviceCtxt_t *pCtxt);
MI_RET _MI_Procfs_COMMON_DestroyDev(MiDeviceCtxt_t *pCtxt);
MI_RET _MI_Procfs_SetDeviceReady(S8 *DeviceName, BOOL isReady);
BOOL _MI_Procfs_isDeviceReady(S8 *DeviceName);
MI_RET MI_Procfs_VI_CreateAttr(MS_PROC_DEV device, S32 offset);
MI_RET MI_Procfs_VI_SetAttr(S32 ViChn, ViChnAttr_t *pAttr);
MI_RET _MI_Procfs_VIDEV_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen);
MI_RET _MI_Procfs_AIDEV_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen);
MI_RET _MI_Procfs_AODEV_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen);
MI_RET _MI_Procfs_VI_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen);
MI_RET _MI_Procfs_AI_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen);
MI_RET _MI_Procfs_AO_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen);
MI_RET _MI_Procfs_AENC_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen);
MI_RET _MI_Procfs_ADEC_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen);
MI_RET _MI_Procfs_OSD_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen);
MI_RET _MI_Procfs_VENC_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen);
MI_RET _MI_Procfs_SetS32(S32 *param, S32 mode, S32 value);
MI_RET _MI_Procfs_SetU32(U32 *param, S32 mode, S32 value);

#define MSYS_NAME "/dev/msys"
#define PROC_NAME_LEN 128
#define PROC_MMAP_SIZE 0x1000
#define PROP_PROC "mi.debug.proc"
#define SUB_DEVICE_COUNT 20

#define LOG_PROC(msg) LOG_ERROR(DBG_MODULE_OS, "%s:\t" msg "\n", __func__)

#define CHECK_SUPPORT(ret)                                                                                     \
    do                                                                                                         \
    {                                                                                                          \
        if (_MI_Procfs_SupportProc() == FALSE)                                                                 \
        {                                                                                                      \
            printf("[%s %d] %s\n", __func__, __LINE__, "not\tsupport");                                        \
            return ret;                                                                                        \
        }                                                                                                      \
    } while (0)

#define CHECK_VALID(ok, msg, ret)                                                                              \
    do                                                                                                         \
    {                                                                                                          \
        if (!(ok))                                                                                             \
        {                                                                                                      \
            printf("[%s %d] %s\n", __func__, __LINE__, msg);                                                   \
            return ret;                                                                                        \
        }                                                                                                      \
    } while (0)

/* the first word of the parameters is the channel */
#define GET_PARAM(chn)                                                                                         \
    do                                                                                                         \
    {                                                                                                          \
        if (param != NULL && paramLen > 0)                                                                     \
        {                                                                                                      \
            memcpy(procParam, param, paramLen);                                                                \
            chn = procParam[0];                                                                                \
        }                                                                                                      \
    } while (0)

static BOOL _IsNameValid(const char *name)
{
    return name != NULL && name[0] != 0 && strlen(name) < PROC_NAME_LEN;
}

static MSYS_PROC_DEVICE *_NewDevice(const char *name, ulong size, void *parentHandle)
{
    MSYS_PROC_DEVICE *pstProcDev = malloc(sizeof(*pstProcDev));

    if (pstProcDev == NULL)
        return NULL;
    memset(pstProcDev->name, 0, sizeof(pstProcDev->name));
    strcpy(pstProcDev->name, name);
    pstProcDev->size = size;
    pstProcDev->parentHandle = parentHandle;
    return pstProcDev;
}

MS_PROC_CLASS MI_Procfs_CreateClass(char *name)
{
    int fd;
    MSYS_PROC_DEVICE *pstProcDev;

    if (!_IsNameValid(name))
    {
        LOG_PROC("name argument\tis invalid");
        return NULL;
    }
    fd = open(MSYS_NAME, O_RDWR);
    if (fd <= 0)
    {
        LOG_PROC("/dev/msys\topen failed");
        return NULL;
    }
    pstProcDev = _NewDevice(name, 0, NULL);
    if (pstProcDev == NULL)
    {
        LOG_PROC("malloc failed");
        close(fd);
        return NULL;
    }
    ioctl(fd, IOCTL_MSYS_REQUEST_PROC_DEVICE, pstProcDev);
    close(fd);
    return pstProcDev;
}

MS_PROC_DEV MI_Procfs_CreateDevice(char *name, ulong size, MS_PROC_CLASS pClass)
{
    int fd;
    MSYS_PROC_DEVICE *pstProcDev;
    MSYS_PROC_DEVICE *pstPProcDev = pClass;

    if (!_IsNameValid(name))
    {
        LOG_PROC("name argument\tis invalid");
        return NULL;
    }
    if (size == 0)
    {
        LOG_PROC("size argument\tis invalid");
        return NULL;
    }
    if (pstPProcDev == NULL || pstPProcDev->size != 0 || pstPProcDev->parentHandle != NULL)
    {
        LOG_PROC("class\targument is\tinvalid");
        return NULL;
    }
    fd = open(MSYS_NAME, O_RDWR);
    if (fd <= 0)
    {
        LOG_PROC("open failed");
        return NULL;
    }
    pstProcDev = _NewDevice(name, size, pstPProcDev->handle);
    if (pstProcDev == NULL)
    {
        LOG_PROC("malloc failed");
        close(fd);
        return NULL;
    }
    ioctl(fd, IOCTL_MSYS_REQUEST_PROC_DEVICE, pstProcDev);
    close(fd);
    if (strlen(name) + strlen(pstPProcDev->name) >= PROC_NAME_LEN - 1)
    {
        LOG_PROC("class\tand\tdevice name\tlength is\ttoo\tbig");
        free(pstProcDev);
        return NULL;
    }
    memset(pstProcDev->name, 0, sizeof(pstProcDev->name));
    strcpy(pstProcDev->name, pstPProcDev->name);
    strcat(pstProcDev->name, "/");
    strcat(pstProcDev->name, name);
    return pstProcDev;
}

MS_PROC_DEV MI_Procfs_CreateSubDevice(char *name, MS_PROC_DEV device)
{
    int fd;
    MSYS_PROC_DEVICE *pstProcDev;
    MSYS_PROC_DEVICE *pstPProcDev = device;

    if (!_IsNameValid(name))
    {
        LOG_PROC("name argument\tis invalid");
        return NULL;
    }
    if (pstPProcDev == NULL || pstPProcDev->size == 0 || pstPProcDev->parentHandle == NULL)
    {
        LOG_PROC("device argument\tis invalid");
        return NULL;
    }
    fd = open(MSYS_NAME, O_RDWR);
    if (fd <= 0)
    {
        LOG_PROC("open failed");
        return NULL;
    }
    pstProcDev = _NewDevice(name, 0, pstPProcDev->handle);
    if (pstProcDev == NULL)
    {
        LOG_PROC("malloc failed");
        close(fd);
        return NULL;
    }
    ioctl(fd, IOCTL_MSYS_REQUEST_PROC_DEVICE, pstProcDev);
    close(fd);
    return pstProcDev;
}

uint MI_Procfs_CreateAttribute(MS_PROC_DEV device, char *name, uint offset, MS_PROC_ATTR_ENUM type)
{
    int fd;
    MSYS_PROC_ATTRIBUTE stProcAttr;
    MSYS_PROC_DEVICE *pstProcDev = device;

    if (!_IsNameValid(name))
    {
        LOG_PROC("name argument\tis invalid");
        return 0;
    }
    if (pstProcDev == NULL || pstProcDev->parentHandle == NULL)
    {
        LOG_PROC("device argument\tis invalid");
        return 0;
    }
    fd = open(MSYS_NAME, O_RDWR);
    if (fd <= 0)
    {
        LOG_PROC("open failed");
        return 0;
    }
    memset(stProcAttr.name, 0, sizeof(stProcAttr.name));
    strcpy(stProcAttr.name, name);
    stProcAttr.handle = pstProcDev->handle;
    stProcAttr.type = type;
    stProcAttr.offset = offset;
    ioctl(fd, IOCTL_MSYS_REQUEST_PROC_ATTRIBUTE, &stProcAttr);
    close(fd);
    return 0;
}

void *MI_Procfs_MmapDeviceByName(char *path, ulong size)
{
    int fd;
    void *ptr;

    fd = open(path, O_RDWR);
    if (fd <= 0)
    {
        LOG_ERROR(DBG_MODULE_OS, "%s:\topen failed\terrno\t=\t%d\n", __func__, errno);
        return NULL;
    }
    ptr = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (ptr == MAP_FAILED)
    {
        LOG_PROC("mmap failed");
        close(fd);
        return NULL;
    }
    memset(ptr, 0, size);
    close(fd);
    return ptr;
}

int MI_Procfs_MunmapDeviceByData(void *data, ulong size)
{
    int ret;

    ret = munmap(data, size);
    if (ret != 0)
    {
        LOG_ERROR(DBG_MODULE_OS, "%s:\tmunmap failed\n", __func__);
        return ret;
    }
    return ret;
}

void *MI_Procfs_MmapDevice(void *handle)
{
    MSYS_PROC_DEVICE *pstProcDev = handle;
    void *ptr;
    int fd;
    char path[256];

    if (pstProcDev == NULL || pstProcDev->parentHandle == NULL || pstProcDev->size == 0)
    {
        LOG_ERROR(DBG_MODULE_OS, "ms_proc_mmap_device: handle\targument is\tnot\ta\tdevice\n");
        return NULL;
    }
    sprintf(path, "/proc/mstar/%s/.mmap", pstProcDev->name);
    LOG_INFO(DBG_MODULE_OS, "MI_Procfs_MmapDevice: mmap\tpath = %s\n", path);
    fd = open(path, O_RDWR);
    if (fd <= 0)
    {
        LOG_ERROR(DBG_MODULE_OS, "MI_Procfs_MmapDevice open\tfailed,\terrno\t=\t%d\n", errno);
        return NULL;
    }
    ptr = mmap(NULL, pstProcDev->size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (ptr == MAP_FAILED)
    {
        LOG_ERROR(DBG_MODULE_OS, "MI_Procfs_MmapDevice mmap\tfailed\n");
        close(fd);
        return NULL;
    }
    pstProcDev->mmapPtr = ptr;
    close(fd);
    return ptr;
}

int MI_Procfs_MunmapDevice(void *handle)
{
    MSYS_PROC_DEVICE *pstProcDev = handle;
    int ret;

    if (pstProcDev == NULL || pstProcDev->parentHandle == NULL || pstProcDev->size == 0)
    {
        LOG_ERROR(DBG_MODULE_OS, "MI_Procfs_MunmapDevice:\thandle argument\tis not a device\n");
        return 0;
    }
    ret = munmap(pstProcDev->mmapPtr, pstProcDev->size);
    if (ret != 0)
        LOG_ERROR(DBG_MODULE_OS, "MI_Procfs_MunmapDevice munmap:\n");
    return ret;
}

static void _CreateAndMmap(ProcModule_e module, ProcDevice_t *pDev)
{
    _MI_Procfs_COMMON_CreateDev(_MI_Procfs_GetCtxt(module), pDev, procfsCtxt.pMiClass);
    _MI_Procfs_COMMON_MmapDevByName(_MI_Procfs_GetCtxt(module), pDev->name);
}

static void _DestroyAndMunmap(ProcModule_e module)
{
    _MI_Procfs_COMMON_MunmapDevByData(_MI_Procfs_GetCtxt(module));
    _MI_Procfs_COMMON_DestroyDev(_MI_Procfs_GetCtxt(module));
}

static void _ResetAllChannels(ProcfsCmdId cmdId)
{
    S32 procParam[1] = { -1 };

    MI_Procfs_SendCmd(cmdId, (S8 *)procParam, sizeof(procParam));
}

void MI_Procfs_InitClassAndDeviceList()
{
    memset(&procfsCtxt, 0, sizeof(MiDeviceCtxt_t));
    procfsCtxt.bUseProcfs = _MI_OS_GetProp_S32(PROP_PROC, 1);
    if (procfsCtxt.bUseProcfs != TRUE)
        return;
    if (_MI_Procfs_isDeviceReady("MI") == FALSE)
    {
        procfsCtxt.pMiClass = MI_Procfs_CreateClass("MI");
        _MI_Procfs_SetDeviceReady("MI", TRUE);
    }
    _CreateAndMmap(PROC_MODULE_VI, &g_ProcViDev);
    _ResetAllChannels(CMD_VIDEV_RESET);
    _ResetAllChannels(CMD_VI_RESET);
    _CreateAndMmap(PROC_MODULE_VENC, &g_ProcVencDev);
    _ResetAllChannels(CMD_VENC_RESET);
    _CreateAndMmap(PROC_MODULE_AI, &g_ProcAiDev);
    _ResetAllChannels(CMD_AIDEV_RESET);
    _ResetAllChannels(CMD_AI_RESET);
    _CreateAndMmap(PROC_MODULE_AENC, &g_ProcAencDev);
    _ResetAllChannels(CMD_AENC_RESET);
    _CreateAndMmap(PROC_MODULE_ADEC, &g_ProcAdecDev);
    _ResetAllChannels(CMD_ADEC_RESET);
    _CreateAndMmap(PROC_MODULE_AO, &g_ProcAoDev);
    _ResetAllChannels(CMD_AODEV_RESET);
    _ResetAllChannels(CMD_AO_RESET);
    _CreateAndMmap(PROC_MODULE_OSD, &g_ProcOsdDev);
    MI_Procfs_SendCmd(CMD_OSD_RESET, NULL, 0);
}

void MI_Procfs_DeinitClassAndDeviceList()
{
    if (procfsCtxt.bUseProcfs != TRUE)
        return;
    _DestroyAndMunmap(PROC_MODULE_VI);
    _DestroyAndMunmap(PROC_MODULE_VENC);
    _DestroyAndMunmap(PROC_MODULE_AI);
    _DestroyAndMunmap(PROC_MODULE_AENC);
    _DestroyAndMunmap(PROC_MODULE_ADEC);
    _DestroyAndMunmap(PROC_MODULE_AO);
    _DestroyAndMunmap(PROC_MODULE_OSD);
    if (procfsCtxt.pMiClass != NULL)
    {
        free(procfsCtxt.pMiClass);
        procfsCtxt.pMiClass = NULL;
    }
    procfsCtxt.bUseProcfs = FALSE;
}

MI_RET MI_Procfs_SendCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen)
{
    if (_MI_Procfs_SupportProc() == FALSE)
        return MI_RET_NOT_SUPPORT;
    switch ((U32)cmdId & PROC_CMD_TYPE)
    {
    case PROC_CMD_VIDEV:
        return _MI_Procfs_VIDEV_ProcessCmd(cmdId, param, paramLen);
    case PROC_CMD_VI:
        return _MI_Procfs_VI_ProcessCmd(cmdId, param, paramLen);
    case PROC_CMD_VENC:
        return _MI_Procfs_VENC_ProcessCmd(cmdId, param, paramLen);
    case PROC_CMD_AIDEV:
        return _MI_Procfs_AIDEV_ProcessCmd(cmdId, param, paramLen);
    case PROC_CMD_AODEV:
        return _MI_Procfs_AODEV_ProcessCmd(cmdId, param, paramLen);
    case PROC_CMD_AI:
        return _MI_Procfs_AI_ProcessCmd(cmdId, param, paramLen);
    case PROC_CMD_AENC:
        return _MI_Procfs_AENC_ProcessCmd(cmdId, param, paramLen);
    case PROC_CMD_ADEC:
        return _MI_Procfs_ADEC_ProcessCmd(cmdId, param, paramLen);
    case PROC_CMD_AO:
        return _MI_Procfs_AO_ProcessCmd(cmdId, param, paramLen);
    case PROC_CMD_OSD:
        return _MI_Procfs_OSD_ProcessCmd(cmdId, param, paramLen);
    default:
        return MI_RET_NOT_SUPPORT;
    }
}

BOOL _MI_Procfs_SupportProc(void)
{
    return procfsCtxt.bUseProcfs;
}

MiDeviceCtxt_t *_MI_Procfs_GetCtxt(ProcModule_e module)
{
    CHECK_SUPPORT(NULL);
    switch (module)
    {
    case PROC_MODULE_VI:
        return &procfsCtxt.viDevice;
    case PROC_MODULE_VENC:
        return &procfsCtxt.vencDevice;
    case PROC_MODULE_AI:
        return &procfsCtxt.aiDevice;
    case PROC_MODULE_AENC:
        return &procfsCtxt.paencDevice;
    case PROC_MODULE_ADEC:
        return &procfsCtxt.padecDevice;
    case PROC_MODULE_AO:
        return &procfsCtxt.aoDevice;
    case PROC_MODULE_OSD:
        return &procfsCtxt.osdDevice;
    default:
        return NULL;
    }
}

MI_RET _MI_Procfs_COMMON_CreateDev(MiDeviceCtxt_t *pCtxt, ProcDevice_t *pDev, MS_PROC_CLASS pClass)
{
    S32 i;

    CHECK_SUPPORT(MI_RET_NOT_SUPPORT);
    CHECK_VALID(pCtxt != NULL, "Invalid\tparam", MI_RET_BAD_PARAMETER);
    CHECK_VALID(pDev != NULL, "Invalid param", MI_RET_BAD_PARAMETER);
    if (_MI_Procfs_isDeviceReady(pDev->name) != FALSE)
        return MI_RET_SUCCESS;
    strcpy(pCtxt->device.name, pDev->name);
    pCtxt->device.size = pDev->size;
    pCtxt->device.hDevice = MI_Procfs_CreateDevice(pCtxt->device.name, pCtxt->device.size, pClass);
    CHECK_HANDLE(pCtxt->device.hDevice, MI_RET_FAIL);
    for (i = 0; i < pDev->subDevNum && pDev->subDev[i].name != NULL; i++)
    {
        const ProcSubDevict_t *pSub = &pDev->subDev[i];
        MiDevice_t *pSubDevice = &pCtxt->subDevice[i];

        strcpy(pSubDevice->name, pSub->name);
        pSubDevice->size = pSub->size;
        pSubDevice->hDevice = MI_Procfs_CreateSubDevice(pSubDevice->name, pCtxt->device.hDevice);
        CHECK_HANDLE(pSubDevice->hDevice, MI_RET_FAIL);
        _MI_Procfs_COMMON_CreateAttr(pSubDevice->hDevice, pSub->offset, pSub->attr);
    }
    _MI_Procfs_SetDeviceReady(pDev->name, TRUE);
    return MI_RET_SUCCESS;
}

MI_RET _MI_Procfs_COMMON_CreateAttr(MS_PROC_DEV device, S32 offset, ProcDevAttr_t *pDevAttr)
{
    S32 i;

    CHECK_SUPPORT(MI_RET_NOT_SUPPORT);
    CHECK_VALID(device != NULL, "Invalid param", MI_RET_BAD_PARAMETER);
    CHECK_VALID(pDevAttr != NULL, "Invalid param", MI_RET_BAD_PARAMETER);
    for (i = 0; i < pDevAttr->elemNum; i++)
        MI_Procfs_CreateAttribute(device, pDevAttr->elem[i].name, pDevAttr->offset + offset + pDevAttr->elem[i].offset, pDevAttr->elem[i].type);
    return MI_RET_SUCCESS;
}

void *_MI_Procfs_COMMON_MmapDev(MiDeviceCtxt_t *pCtxt)
{
    CHECK_SUPPORT(NULL);
    CHECK_VALID(pCtxt != NULL, "Invalid\tparam", NULL);
    CHECK_VALID(pCtxt->device.hDevice != NULL, "Invalid\tparam", NULL);
    pCtxt->pData = MI_Procfs_MmapDevice(pCtxt->device.hDevice);
    if (pCtxt->pData == NULL)
        LOG_PROC("mmap failed");
    return pCtxt->pData;
}

void *_MI_Procfs_COMMON_MmapDevByName(MiDeviceCtxt_t *pCtxt, S8 *devName)
{
    char path[256];

    CHECK_SUPPORT(NULL);
    CHECK_VALID(devName != NULL, "Invalid\tparam", NULL);
    sprintf(path, "/proc/mstar/MI/%s/.mmap", devName);
    pCtxt->pData = MI_Procfs_MmapDeviceByName(path, PROC_MMAP_SIZE);
    if (pCtxt->pData == NULL)
        LOG_PROC("mmap failed");
    return pCtxt->pData;
}

MI_RET _MI_Procfs_COMMON_MunmapDev(MiDeviceCtxt_t *pCtxt)
{
    void *handle;

    if (_MI_Procfs_SupportProc() == FALSE)
    {
        printf("[%s %d] %s\n", __func__, __LINE__, "not\tsupport");
        return MI_RET_NOT_SUPPORT;
    }
    if (pCtxt == NULL)
    {
        printf("[%s %d] %s\n", __func__, __LINE__, "Invalid\tparam");
        return MI_RET_BAD_PARAMETER;
    }
    handle = pCtxt->device.hDevice;
    if (handle != NULL)
    {
        MI_Procfs_MunmapDevice(handle);
        pCtxt->pData = NULL;
        return MI_RET_SUCCESS;
    }
    printf("[%s %d] %s\n", __func__, __LINE__, "Invalid\tparam");
    return MI_RET_BAD_PARAMETER;
}

MI_RET _MI_Procfs_COMMON_MunmapDevByData(MiDeviceCtxt_t *pCtxt)
{
    if (_MI_Procfs_SupportProc() == FALSE)
    {
        printf("[%s %d] %s\n", __func__, __LINE__, "not\tsupport");
        return MI_RET_NOT_SUPPORT;
    }
    if (pCtxt != NULL)
    {
        MI_Procfs_MunmapDeviceByData(pCtxt->pData, 0x1000);
        pCtxt->pData = NULL;
        return MI_RET_SUCCESS;
    }
    printf("[%s %d] %s\n", __func__, __LINE__, "Invalid\tparam");
    return MI_RET_BAD_PARAMETER;
}

MI_RET _MI_Procfs_COMMON_DestroyDev(MiDeviceCtxt_t *pCtxt)
{
    S32 i;

    CHECK_SUPPORT(MI_RET_NOT_SUPPORT);
    CHECK_HANDLE(pCtxt, MI_RET_NOT_SUPPORT);
    if (pCtxt->pData != NULL)
    {
        LOG_WARNING(DBG_MODULE_OS, "%s:\tplease munmap\tdata first\n", __func__);
        return MI_RET_BUSY;
    }
    if (pCtxt->device.hDevice == NULL)
        return MI_RET_SUCCESS;
    free(pCtxt->device.hDevice);
    pCtxt->device.hDevice = NULL;
    for (i = 0; i < SUB_DEVICE_COUNT; i++)
    {
        if (pCtxt->subDevice[i].hDevice != NULL)
        {
            free(pCtxt->subDevice[i].hDevice);
            pCtxt->subDevice[i].hDevice = NULL;
        }
    }
    memset(pCtxt, 0, sizeof(*pCtxt));
    return MI_RET_SUCCESS;
}

MI_RET _MI_Procfs_SetDeviceReady(S8 *DeviceName, BOOL isReady)
{
    char sDeviceKey[32] = { 0 };

    sprintf(sDeviceKey, "%s.%s.ready", PROP_PROC, DeviceName);
    LOG_DEBUG(DBG_MODULE_OS, "%s:\tSet\t[%s] = %d\n", __func__, sDeviceKey, isReady);
    if (isReady != FALSE)
        _MI_property_set(sDeviceKey, "1");
    else
        _MI_property_set(sDeviceKey, "0");
    return MI_RET_SUCCESS;
}

BOOL _MI_Procfs_isDeviceReady(S8 *DeviceName)
{
    char sDeviceKey[32] = { 0 };

    sprintf(sDeviceKey, "%s.%s.ready", PROP_PROC, DeviceName);
    return _MI_OS_GetProp_U32(sDeviceKey, 0);
}

MI_RET MI_Procfs_VI_CreateAttr(MS_PROC_DEV device, S32 offset)
{
    MI_Procfs_CreateAttribute(device, "Enable", offset, MS_PROC_ATTR_INT);
    MI_Procfs_CreateAttribute(device, "Width", offset + 4, MS_PROC_ATTR_UINT);
    MI_Procfs_CreateAttribute(device, "Height", offset + 8, MS_PROC_ATTR_UINT);
    MI_Procfs_CreateAttribute(device, "PixFmt", offset + 12, MS_PROC_ATTR_INT);
    MI_Procfs_CreateAttribute(device, "Mode", offset + 16, MS_PROC_ATTR_INT);
    MI_Procfs_CreateAttribute(device, "BindModule", offset + 28, MS_PROC_ATTR_INT);
    MI_Procfs_CreateAttribute(device, "BindChn", offset + 32, MS_PROC_ATTR_INT);
    MI_Procfs_CreateAttribute(device, "Depth", offset + 36, MS_PROC_ATTR_INT);
    MI_Procfs_CreateAttribute(device, "LeftFrm", offset + 40, MS_PROC_ATTR_INT);
    MI_Procfs_CreateAttribute(device, "OmxRls", offset + 44, MS_PROC_ATTR_INT);
    MI_Procfs_CreateAttribute(device, "OmxFilled", offset + 48, MS_PROC_ATTR_INT);
    MI_Procfs_CreateAttribute(device, "UserCnt", offset + 52, MS_PROC_ATTR_INT);
    MI_Procfs_CreateAttribute(device, "UserGet", offset + 56, MS_PROC_ATTR_INT);
    MI_Procfs_CreateAttribute(device, "GetTimes", offset + 60, MS_PROC_ATTR_INT);
    MI_Procfs_CreateAttribute(device, "UserRls", offset + 64, MS_PROC_ATTR_INT);
    return MI_RET_SUCCESS;
}

MI_RET MI_Procfs_VI_SetAttr(S32 ViChn, ViChnAttr_t *pAttr)
{
    MiViSubDevMmapData *pData;
    MiDeviceCtxt_t *pCtxt = _MI_Procfs_GetCtxt(PROC_MODULE_VI);

    CHECK_HANDLE(pCtxt, MI_RET_NOT_SUPPORT);
    CHECK_PARAM(ViChn, 0, 9, MI_RET_BAD_PARAMETER);
    pData = pCtxt->pData;
    if (pData == NULL)
    {
        LOG_PROC("data not mmap");
        return MI_RET_FAIL;
    }
    pData[ViChn].attr = *pAttr;
    return MI_RET_SUCCESS;
}

MI_RET _MI_Procfs_VIDEV_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen)
{
    S32 procParam[10];
    MiViSrcMmapData *pData;
    MiDeviceCtxt_t *pCtxt = _MI_Procfs_GetCtxt(PROC_MODULE_VI);

    CHECK_HANDLE(pCtxt, MI_RET_NOT_SUPPORT);
    pData = pCtxt->pData;
    CHECK_HANDLE(pData, MI_RET_INVALID_STATE);
    switch (cmdId)
    {
    case CMD_VIDEV_RESET:
        memset(pData, 0, sizeof(*pData));
        return MI_RET_SUCCESS;
    case CMD_VIDEV_SET_DEVID:
        memcpy(procParam, param, paramLen);
        pData->devId = procParam[0];
        return MI_RET_SUCCESS;
    case CMD_VIDEV_SET_SENSOR_FPS:
        memcpy(procParam, param, paramLen);
        pData->sensorFr = procParam[0];
        return MI_RET_SUCCESS;
    case CMD_VIDEV_SET_CROP:
        memcpy(procParam, param, paramLen);
        pData->crop.x = procParam[0];
        pData->crop.y = procParam[1];
        pData->crop.width = procParam[2];
        pData->crop.height = procParam[3];
        return MI_RET_SUCCESS;
    default:
        return MI_RET_NOT_SUPPORT;
    }
}

MI_RET _MI_Procfs_AIDEV_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen)
{
    S32 procParam[10];
    MiAioSrcMmapData *pData;
    MiDeviceCtxt_t *pCtxt = _MI_Procfs_GetCtxt(PROC_MODULE_AI);

    CHECK_HANDLE(pCtxt, MI_RET_NOT_SUPPORT);
    pData = pCtxt->pData;
    CHECK_HANDLE(pData, MI_RET_INVALID_STATE);
    switch (cmdId)
    {
    case CMD_AIDEV_RESET:
        memset(pData, 0, sizeof(*pData));
        return MI_RET_SUCCESS;
    case CMD_AIDEV_SET_DEVID:
        memcpy(procParam, param, paramLen);
        pData->devId = procParam[0];
        return MI_RET_SUCCESS;
    case CMD_AIDEV_SET_oSampleRate:
        memcpy(procParam, param, paramLen);
        pData->SampleRate = procParam[0];
        return MI_RET_SUCCESS;
    case CMD_AIDEV_SET_oBitWidth:
        memcpy(procParam, param, paramLen);
        pData->BitWidth = procParam[0];
        return MI_RET_SUCCESS;
    case CMD_AIDEV_SET_oSoundMode:
        memcpy(procParam, param, paramLen);
        pData->SoundMode = procParam[0];
        return MI_RET_SUCCESS;
    case CMD_AIDEV_SET_BufferLen:
        memcpy(procParam, param, paramLen);
        pData->BufferLen = procParam[0];
        return MI_RET_SUCCESS;
    default:
        return MI_RET_NOT_SUPPORT;
    }
}

MI_RET _MI_Procfs_AODEV_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen)
{
    S32 procParam[10];
    MiAioSrcMmapData *pData;
    MiDeviceCtxt_t *pCtxt = _MI_Procfs_GetCtxt(PROC_MODULE_AO);

    CHECK_HANDLE(pCtxt, MI_RET_NOT_SUPPORT);
    pData = pCtxt->pData;
    CHECK_HANDLE(pData, MI_RET_INVALID_STATE);
    switch (cmdId)
    {
    case CMD_AODEV_RESET:
        memset(pData, 0, sizeof(*pData));
        return MI_RET_SUCCESS;
    case CMD_AODEV_SET_DEVID:
        memcpy(procParam, param, paramLen);
        pData->devId = procParam[0];
        return MI_RET_SUCCESS;
    case CMD_AODEV_SET_iSampleRate:
        memcpy(procParam, param, paramLen);
        pData->SampleRate = procParam[0];
        return MI_RET_SUCCESS;
    case CMD_AODEV_SET_iBitWidth:
        memcpy(procParam, param, paramLen);
        pData->BitWidth = procParam[0];
        return MI_RET_SUCCESS;
    case CMD_AODEV_SET_iSoundMode:
        memcpy(procParam, param, paramLen);
        pData->SoundMode = procParam[0];
        return MI_RET_SUCCESS;
    case CMD_AODEV_SET_BufferLen:
        memcpy(procParam, param, paramLen);
        pData->BufferLen = procParam[0];
        return MI_RET_SUCCESS;
    default:
        return MI_RET_NOT_SUPPORT;
    }
}

MI_RET _MI_Procfs_VI_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen)
{
    S32 ViChn = 0;
    S32 procParam[10];
    MiViDevMmapData *pMmapData;
    MiViSubDevMmapData *pData;
    MiDeviceCtxt_t *pCtxt = _MI_Procfs_GetCtxt(PROC_MODULE_VI);
    U32 time;
    float frameRate;
    U8 calculateCount;

    CHECK_HANDLE(pCtxt, MI_RET_NOT_SUPPORT);
    pMmapData = pCtxt->pData;
    CHECK_HANDLE(pMmapData, MI_RET_INVALID_STATE);
    pData = pMmapData->viSub;
    GET_PARAM(ViChn);
    switch (cmdId)
    {
    case CMD_VI_SET_ATTR:
        CHECK_PARAM(ViChn, 0, 9, MI_RET_BAD_PARAMETER);
        pData[ViChn].attr = *(ViChnAttr_t *)procParam[1];
        return MI_RET_SUCCESS;
    case CMD_VI_SET_ENABLE:
        CHECK_PARAM(ViChn, 0, 9, MI_RET_BAD_PARAMETER);
        pData[ViChn].enable = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_VI_SET_BIND:
        CHECK_PARAM(ViChn, 0, 9, MI_RET_BAD_PARAMETER);
        pData[ViChn].bindMode = procParam[1];
        pData[ViChn].bindChn = procParam[2];
        return MI_RET_SUCCESS;
    case CMD_VI_SET_DEPTH:
        CHECK_PARAM(ViChn, 0, 9, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[ViChn].depth, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_VI_SET_LEFTFRM:
        CHECK_PARAM(ViChn, 0, 9, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[ViChn].leftFrm, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_VI_SET_OMXRLS:
        CHECK_PARAM(ViChn, 0, 9, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[ViChn].omxRls, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_VI_SET_OMXFILLED:
        CHECK_PARAM(ViChn, 0, 9, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[ViChn].omxFilled, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_VI_SET_USERCNT:
        CHECK_PARAM(ViChn, 0, 9, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[ViChn].userCnt, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_VI_SET_USERGET:
        CHECK_PARAM(ViChn, 0, 9, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[ViChn].userGet, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_VI_SET_GETTIMES:
        CHECK_PARAM(ViChn, 0, 9, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[ViChn].getTimes, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_VI_SET_USERRLS:
        CHECK_PARAM(ViChn, 0, 9, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[ViChn].userRls, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_VI_SET_TIMEINFO:
        CHECK_PARAM(ViChn, 0, 9, MI_RET_BAD_PARAMETER);
        switch (procParam[3])
        {
        case MI_VI_FILL_BUFFER_DONE_TIME_STAMP:
            g_ProcViFillBufferDoneStamp[ViChn][procParam[1]] = procParam[4];
            break;
        case MI_VI_GET_FRAME_TIME_STAMP:
            g_ProcViGetFrameStamp[ViChn][procParam[1]] = procParam[4];
            g_ProcViTimeOfGetFrame[ViChn] += procParam[4] - g_ProcViFillBufferDoneStamp[ViChn][procParam[1]];
            break;
        case MI_VI_RELEASE_FRAME_TIME_STAMP:
            g_ProcViTimeOfReleaseFrame[ViChn] += procParam[4] - g_ProcViGetFrameStamp[ViChn][procParam[1]];
            g_ProcViCalculateNumber[ViChn]++;
            calculateCount = _MI_OS_GetProp_S32("mi.vi.timeInfo.number", 20);
            if (calculateCount == g_ProcViCalculateNumber[ViChn])
            {
                pData[ViChn].timeOfGetFrame = g_ProcViTimeOfGetFrame[ViChn] / calculateCount;
                pData[ViChn].timeOfReleaseFrame = g_ProcViTimeOfReleaseFrame[ViChn] / calculateCount;
                g_ProcViTimeOfGetFrame[ViChn] = 0;
                g_ProcViTimeOfReleaseFrame[ViChn] = 0;
                g_ProcViCalculateNumber[ViChn] = 0;
            }
            break;
        }
        return MI_RET_SUCCESS;
    case CMD_VI_GET_FRAMERATE:
        CHECK_PARAM(ViChn, 0, 9, MI_RET_BAD_PARAMETER);
        time = procParam[2] - g_ProcViFrameRateTimeStamp[ViChn];
        g_ProcViFrameRateTimeStamp[ViChn] = procParam[2];
        frameRate = (double)(procParam[1] * 1000000) / (double)time;
        snprintf(pData[ViChn].frameRate, sizeof(pData[ViChn].frameRate), "%0.2f", frameRate);
        return MI_RET_SUCCESS;
    case CMD_VI_SET_RESOLUTION:
        pData[ViChn].attr.destSize.width = procParam[1];
        pData[ViChn].attr.destSize.height = procParam[2];
        return MI_RET_SUCCESS;
    default:
        return MI_RET_NOT_SUPPORT;
    }
}

MI_RET _MI_Procfs_AI_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen)
{
    S32 aiChn = 0;
    S32 procParam[3];
    MiAioDevMmapData *pMmapData;
    MiAioSubDevMmapData *pData;
    MiDeviceCtxt_t *pCtxt = _MI_Procfs_GetCtxt(PROC_MODULE_AI);

    CHECK_HANDLE(pCtxt, MI_RET_NOT_SUPPORT);
    pMmapData = pCtxt->pData;
    CHECK_HANDLE(pMmapData, MI_RET_INVALID_STATE);
    pData = pMmapData->aioSub;
    GET_PARAM(aiChn);
    switch (cmdId)
    {
    case CMD_AI_RESET:
        if (aiChn == -1)
        {
            memset(pData, 0, 4 * sizeof(*pData));
            return MI_RET_SUCCESS;
        }
        CHECK_PARAM(aiChn, 0, 4, MI_RET_BAD_PARAMETER);
        memset(&pData[aiChn], 0, sizeof(*pData));
        return MI_RET_SUCCESS;
    case CMD_AI_SET_ENABLE:
        CHECK_PARAM(aiChn, 0, 4, MI_RET_BAD_PARAMETER);
        pData[aiChn].enable = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_AI_SET_Mode:
        CHECK_PARAM(aiChn, 0, 4, MI_RET_BAD_PARAMETER);
        pData[aiChn].mode = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_AI_SET_IsUsed:
        CHECK_PARAM(aiChn, 0, 4, MI_RET_BAD_PARAMETER);
        pData[aiChn].IsUsed = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_AI_SET_BufferCount:
        CHECK_PARAM(aiChn, 0, 4, MI_RET_BAD_PARAMETER);
        pData[aiChn].BufferCount = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_AI_SET_SendOmx:
        CHECK_PARAM(aiChn, 0, 4, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[aiChn].SendOmx, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_AI_SET_UserGet:
        CHECK_PARAM(aiChn, 0, 4, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[aiChn].UserGet, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_AI_SET_UserRls:
        CHECK_PARAM(aiChn, 0, 4, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[aiChn].UserRls, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    default:
        return MI_RET_NOT_SUPPORT;
    }
}

MI_RET _MI_Procfs_AO_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen)
{
    S32 aoChn = 0;
    S32 procParam[3];
    MiAioDevMmapData *pMmapData;
    MiAioSubDevMmapData *pData;
    MiDeviceCtxt_t *pCtxt = _MI_Procfs_GetCtxt(PROC_MODULE_AO);

    CHECK_HANDLE(pCtxt, MI_RET_NOT_SUPPORT);
    pMmapData = pCtxt->pData;
    CHECK_HANDLE(pMmapData, MI_RET_INVALID_STATE);
    pData = pMmapData->aioSub;
    GET_PARAM(aoChn);
    switch (cmdId)
    {
    case CMD_AO_RESET:
        if (aoChn == -1)
        {
            memset(pData, 0, 1 * sizeof(*pData));
            return MI_RET_SUCCESS;
        }
        CHECK_PARAM(aoChn, 0, 1, MI_RET_BAD_PARAMETER);
        memset(&pData[aoChn], 0, sizeof(*pData));
        return MI_RET_SUCCESS;
    case CMD_AO_SET_ENABLE:
        CHECK_PARAM(aoChn, 0, 1, MI_RET_BAD_PARAMETER);
        pData[aoChn].enable = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_AO_SET_Mode:
        CHECK_PARAM(aoChn, 0, 1, MI_RET_BAD_PARAMETER);
        pData[aoChn].mode = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_AO_SET_IsUsed:
        CHECK_PARAM(aoChn, 0, 1, MI_RET_BAD_PARAMETER);
        pData[aoChn].IsUsed = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_AO_SET_BufferCount:
        CHECK_PARAM(aoChn, 0, 1, MI_RET_BAD_PARAMETER);
        pData[aoChn].BufferCount = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_AO_SET_SendOmx:
        CHECK_PARAM(aoChn, 0, 1, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[aoChn].SendOmx, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_AO_SET_UserGet:
        CHECK_PARAM(aoChn, 0, 1, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[aoChn].UserGet, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_AO_SET_UserRls:
        CHECK_PARAM(aoChn, 0, 1, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[aoChn].UserRls, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    default:
        return MI_RET_NOT_SUPPORT;
    }
}

MI_RET _MI_Procfs_AENC_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen)
{
    S32 AeChn = 0;
    S32 procParam[3];
    MiAencDevMmapData *pData;
    MiDeviceCtxt_t *pCtxt = _MI_Procfs_GetCtxt(PROC_MODULE_AENC);

    CHECK_HANDLE(pCtxt, MI_RET_NOT_SUPPORT);
    pData = pCtxt->pData;
    CHECK_HANDLE(pData, MI_RET_INVALID_STATE);
    GET_PARAM(AeChn);
    switch (cmdId)
    {
    case CMD_AENC_RESET:
        if (AeChn == -1)
        {
            memset(pData, 0, 4 * sizeof(*pData));
            return MI_RET_SUCCESS;
        }
        CHECK_PARAM(AeChn, 0, 4, MI_RET_BAD_PARAMETER);
        memset(&pData[AeChn], 0, sizeof(*pData));
        return MI_RET_SUCCESS;
    case CMD_AENC_SET_oSampleRate:
        CHECK_PARAM(AeChn, 0, 4, MI_RET_BAD_PARAMETER);
        pData[AeChn].oSampleRate = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_AENC_SET_oBitWidth:
        CHECK_PARAM(AeChn, 0, 4, MI_RET_BAD_PARAMETER);
        pData[AeChn].oBitWidth = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_AENC_SET_oSoundMode:
        CHECK_PARAM(AeChn, 0, 4, MI_RET_BAD_PARAMETER);
        pData[AeChn].oSoundMode = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_AENC_SET_BufferLen:
        CHECK_PARAM(AeChn, 0, 4, MI_RET_BAD_PARAMETER);
        pData[AeChn].BufferLen = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_AENC_SET_ENABLE:
        CHECK_PARAM(AeChn, 0, 4, MI_RET_BAD_PARAMETER);
        pData[AeChn].enable = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_AENC_SET_Mode:
        CHECK_PARAM(AeChn, 0, 4, MI_RET_BAD_PARAMETER);
        pData[AeChn].mode = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_AENC_SET_IsUsed:
        CHECK_PARAM(AeChn, 0, 4, MI_RET_BAD_PARAMETER);
        pData[AeChn].IsUsed = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_AENC_SET_BufferCount:
        CHECK_PARAM(AeChn, 0, 4, MI_RET_BAD_PARAMETER);
        pData[AeChn].BufferCount = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_AENC_SET_SendOmx:
        CHECK_PARAM(AeChn, 0, 4, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[AeChn].SendOmx, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_AENC_SET_UserGet:
        CHECK_PARAM(AeChn, 0, 4, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[AeChn].UserGet, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_AENC_SET_UserRls:
        CHECK_PARAM(AeChn, 0, 4, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[AeChn].UserRls, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    default:
        return MI_RET_NOT_SUPPORT;
    }
}

MI_RET _MI_Procfs_ADEC_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen)
{
    S32 AdChn = 0;
    S32 procParam[10];
    MiAdecDevMmapData *pData;
    MiDeviceCtxt_t *pCtxt = _MI_Procfs_GetCtxt(PROC_MODULE_ADEC);

    CHECK_HANDLE(pCtxt, MI_RET_NOT_SUPPORT);
    pData = pCtxt->pData;
    CHECK_HANDLE(pData, MI_RET_INVALID_STATE);
    GET_PARAM(AdChn);
    switch (cmdId)
    {
    case CMD_ADEC_RESET:
        if (AdChn == -1)
        {
            memset(pData, 0, 1 * sizeof(*pData));
            return MI_RET_SUCCESS;
        }
        CHECK_PARAM(AdChn, 0, 1, MI_RET_BAD_PARAMETER);
        memset(&pData[AdChn], 0, sizeof(*pData));
        return MI_RET_SUCCESS;
    case CMD_ADEC_SET_iSampleRate:
        CHECK_PARAM(AdChn, 0, 1, MI_RET_BAD_PARAMETER);
        pData[AdChn].iSampleRate = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_ADEC_SET_iBitWidth:
        CHECK_PARAM(AdChn, 0, 1, MI_RET_BAD_PARAMETER);
        pData[AdChn].iBitWidth = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_ADEC_SET_iSoundMode:
        CHECK_PARAM(AdChn, 0, 1, MI_RET_BAD_PARAMETER);
        pData[AdChn].iSoundMode = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_ADEC_SET_BufferLen:
        CHECK_PARAM(AdChn, 0, 1, MI_RET_BAD_PARAMETER);
        pData[AdChn].BufferLen = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_ADEC_SET_ENABLE:
        CHECK_PARAM(AdChn, 0, 1, MI_RET_BAD_PARAMETER);
        pData[AdChn].enable = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_ADEC_SET_Mode:
        CHECK_PARAM(AdChn, 0, 1, MI_RET_BAD_PARAMETER);
        pData[AdChn].mode = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_ADEC_SET_IsUsed:
        CHECK_PARAM(AdChn, 0, 1, MI_RET_BAD_PARAMETER);
        pData[AdChn].IsUsed = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_ADEC_SET_BufferCount:
        CHECK_PARAM(AdChn, 0, 1, MI_RET_BAD_PARAMETER);
        pData[AdChn].BufferCount = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_ADEC_SET_SendOmx:
        CHECK_PARAM(AdChn, 0, 1, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[AdChn].SendOmx, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_ADEC_SET_UserGet:
        CHECK_PARAM(AdChn, 0, 1, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[AdChn].UserGet, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_ADEC_SET_UserRls:
        CHECK_PARAM(AdChn, 0, 1, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[AdChn].UserRls, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    default:
        return MI_RET_NOT_SUPPORT;
    }
}

MI_RET _MI_Procfs_OSD_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen)
{
    S32 procParam[10];
    MiOsdDevMmapData *pData;
    MiDeviceCtxt_t *pCtxt = _MI_Procfs_GetCtxt(PROC_MODULE_OSD);

    CHECK_HANDLE(pCtxt, MI_RET_NOT_SUPPORT);
    pData = pCtxt->pData;
    CHECK_HANDLE(pData, MI_RET_INVALID_STATE);
    switch (cmdId)
    {
    case CMD_OSD_RESET:
        memset(pData, 0, sizeof(*pData));
        return MI_RET_SUCCESS;
    case CMD_OSD_STATE_INIT:
        memcpy(procParam, param, paramLen);
        pData->init = procParam[0];
        return MI_RET_SUCCESS;
    case CMD_OSD_STATE_STRETCH:
        memcpy(procParam, param, paramLen);
        pData->stretch = procParam[0];
        return MI_RET_SUCCESS;
    case CMD_OSD_STATE_HZ12:
        memcpy(procParam, param, paramLen);
        pData->hz12 = procParam[0];
        return MI_RET_SUCCESS;
    case CMD_OSD_STATE_HZ16:
        memcpy(procParam, param, paramLen);
        pData->hz16 = procParam[0];
        return MI_RET_SUCCESS;
    case CMD_OSD_SET_WIDTH:
        memcpy(procParam, param, paramLen);
        pData->width = procParam[0];
        return MI_RET_SUCCESS;
    case CMD_OSD_SET_HEIGHT:
        memcpy(procParam, param, paramLen);
        pData->height = procParam[0];
        return MI_RET_SUCCESS;
    default:
        return MI_RET_NOT_SUPPORT;
    }
}

MI_RET _MI_Procfs_VENC_ProcessCmd(ProcfsCmdId cmdId, S8 *param, S32 paramLen)
{
    S32 VeChn = 0;
    S32 procParam[16];
    MiVencDevMmapData *pData;
    MiDeviceCtxt_t *pCtxt = _MI_Procfs_GetCtxt(PROC_MODULE_VENC);
    VencAttr_t *pVeAttr;
    U32 time;
    float frameRate;
    U64 frameSize;
    U8 calculateCount;

    CHECK_HANDLE(pCtxt, MI_RET_NOT_SUPPORT);
    pData = pCtxt->pData;
    CHECK_HANDLE(pData, MI_RET_INVALID_STATE);
    GET_PARAM(VeChn);
    switch (cmdId)
    {
    case CMD_VENC_RESET:
        if (VeChn == -1)
        {
            memset(pData, 0, 10 * sizeof(*pData));
            return MI_RET_SUCCESS;
        }
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        memset(&pData[VeChn], 0, sizeof(*pData));
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_ATTR:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        pVeAttr = (VencAttr_t *)procParam[1];
        pData[VeChn].attr.enType = pVeAttr->enType;
        pData[VeChn].attr.sourceWidth = pVeAttr->sourceWidth;
        pData[VeChn].attr.sourceHeight = pVeAttr->sourceHeight;
        pData[VeChn].attr.srcPixFormat = pVeAttr->srcPixFormat;
        pData[VeChn].attr.mode = pVeAttr->mode;
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_RESOLUTION:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        pData[VeChn].attr.sourceWidth = procParam[1];
        pData[VeChn].attr.sourceHeight = procParam[2];
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_FRAMERATE:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        pData[VeChn].srcFr = procParam[1];
        pData[VeChn].dstFr = procParam[2];
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_RC:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        pData[VeChn].rc.rcType = procParam[1];
        pData[VeChn].rc.rcCbrBitrate = procParam[2];
        pData[VeChn].rc.rcCbrMaxIQp = procParam[3];
        pData[VeChn].rc.rcCbrMinIQp = procParam[4];
        pData[VeChn].rc.rcCbrIPQPDelta = procParam[5];
        pData[VeChn].rc.rcVbrMaxBitrate = procParam[6];
        pData[VeChn].rc.rcVbrMaxIQp = procParam[7];
        pData[VeChn].rc.rcVbrMinIQp = procParam[8];
        pData[VeChn].rc.rcVbrMaxPQp = procParam[9];
        pData[VeChn].rc.rcVbrMinPQp = procParam[10];
        pData[VeChn].rc.rcVbrIPQPDelta = procParam[11];
        pData[VeChn].rc.rcVbrChangePos = procParam[12];
        pData[VeChn].rc.rcFixqpIqp = procParam[13];
        pData[VeChn].rc.rcFixqpPqp = procParam[14];
        pData[VeChn].rc.rcGop = procParam[15];
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_QFACTOR:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        pData[VeChn].qfactor = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_TIMEOUT:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        pData[VeChn].timeout = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_TIMEREF:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        pData[VeChn].timeref = *(U64 *)procParam[1];
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_BIND:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        pData[VeChn].bindModule = procParam[1];
        pData[VeChn].bindChn = procParam[2];
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_CREATE:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        pData[VeChn].create = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_START:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        pData[VeChn].start = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_DEPTH:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        pData[VeChn].depth = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_LEFTFRM:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[VeChn].leftFrm, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_OMXRLS:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[VeChn].omxRls, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_OMXFILLED:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[VeChn].omxFilled, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_USERCNT:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[VeChn].userCnt, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_USERGET:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[VeChn].userGet, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_GETTIMES:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[VeChn].getTimes, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_USERRLS:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        _MI_Procfs_SetS32(&pData[VeChn].userRls, procParam[1], procParam[2]);
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_DISPOSE:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        pData[VeChn].dispose = procParam[1];
        return MI_RET_SUCCESS;
    case CMD_VENC_SET_TIMEINFO:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        switch (procParam[3])
        {
        case MI_VENC_FILL_BUFFER_DONE_TIME_STAMP:
            g_ProcVencFillBufferDoneStamp[VeChn][procParam[1]] = procParam[4];
            break;
        case MI_VENC_GET_STREAM_TIME_STAMP:
            g_ProcVencGetStreamStamp[VeChn][procParam[1]] = procParam[4];
            g_ProcVencTimeOfGetStream[VeChn] += procParam[4] - g_ProcVencFillBufferDoneStamp[VeChn][procParam[1]];
            break;
        case MI_VENC_RELEASE_STREAM_TIME_STAMP:
            g_ProcVencTimeOfReleaseStream[VeChn] += procParam[4] - g_ProcVencGetStreamStamp[VeChn][procParam[1]];
            g_ProcVencCalculateNumber[VeChn]++;
            calculateCount = _MI_OS_GetProp_S32("mi.venc.timeInfo.number", 20);
            if (calculateCount == g_ProcVencCalculateNumber[VeChn])
            {
                pData[VeChn].timeOfGetStream = g_ProcVencTimeOfGetStream[VeChn] / calculateCount;
                pData[VeChn].timeOfReleaseStream = g_ProcVencTimeOfReleaseStream[VeChn] / calculateCount;
                g_ProcVencTimeOfGetStream[VeChn] = 0;
                g_ProcVencTimeOfReleaseStream[VeChn] = 0;
                g_ProcVencCalculateNumber[VeChn] = 0;
            }
            break;
        }
        return MI_RET_SUCCESS;
    case CMD_VENC_GET_FRAMERATE:
        CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
        time = procParam[2] - g_ProcVencFrameRateTimeStamp[VeChn];
        g_ProcVencFrameRateTimeStamp[VeChn] = procParam[2];
        frameRate = (double)(procParam[1] * 1000000) / (double)time;
        frameSize = (U32)procParam[3];
        snprintf(pData[VeChn].frameRate, sizeof(pData[VeChn].frameRate), "%0.2f", frameRate);
        pData[VeChn].bitRate = time != 0 ? frameSize * 8000000 / time : 0;
        return MI_RET_SUCCESS;
    default:
        return MI_RET_NOT_SUPPORT;
    }
}

MI_RET _MI_Procfs_SetS32(S32 *param, S32 mode, S32 value)
{
    if (mode != 0)
    {
        if (mode == 1)
        {
            *param = value + *param;
            return MI_RET_SUCCESS;
        }
        value = *param - value;
    }
    *param = value;
    return MI_RET_SUCCESS;
}

MI_RET _MI_Procfs_SetU32(U32 *param, S32 mode, S32 value)
{
    if (mode != 0)
    {
        if (mode == 1)
        {
            *param = value + *param;
            return MI_RET_SUCCESS;
        }
        value = *param - value;
    }
    *param = value;
    return MI_RET_SUCCESS;
}
