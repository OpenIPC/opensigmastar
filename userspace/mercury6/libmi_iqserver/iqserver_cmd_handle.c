#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "mi_scl_datatype.h"
#include "mi_vif_datatype.h"
#include "mi_venc_datatype.h"
#include "mi_sys.h"
#include "mi_isp_iq.h"
#include "mi_isp_cus3a_api.h"
#include "mi_venc.h"
#include "mi_vif.h"
#include "mi_scl.h"
#include "mi_isp.h"
#include "mi_isp_api_id.h"
#include "iqserver_type.h"
#include "iqserver_cmd_handle.h"
#include "iqserver_net_fun.h"
#include "iqserver_uart_func.h"
#include "iqserver_cali_func.h"

#define IQSERVER_ERR(line, fmt, args...) \
    do \
    { \
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, line); \
        printf(fmt, ##args); \
        printf("\033[0m"); \
    } while (0)

#define IQSERVER_WARN(line, fmt, args...) \
    do \
    { \
        printf("\033[1;33m[iqsvr warn]:%s[%d]: ", __FUNCTION__, line); \
        printf(fmt, ##args); \
        printf("\033[0m"); \
    } while (0)

#define IQSERVER_INFO(line, fmt, args...) \
    do \
    { \
        printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, line); \
        printf(fmt, ##args); \
        printf("\033[0m"); \
    } while (0)

#define ALIGN_UP(x, a) (((x) + ((a) - 1)) & ~((a) - 1))

#define RAW_DATA_FILE "/tmp/raw_data.raw"

#define IQSERVER_JPEG_DEV (8)
#define IQSERVER_JPEG_CHN (32)

#define IQSERVER_PIC_SCL_OUTPUT (0)
#define IQSERVER_PIC_RAW_STREAM (1)
#define IQSERVER_PIC_RAW_DATA (2)
#define IQSERVER_PIC_ISP_OUTPUT (3)
#define IQSERVER_PIC_JPEG (5)

#define IQSERVER_FILE_ISP_API_XML (2)
#define IQSERVER_FILE_RAW_DATA (3)

inline int MI_IQSERVER_CheckBuffSize(MI_IQSERVER_Buff_t *pbuff, MI_U32 data_size);
static inline void *MI_IQSERVER_pAllocDmaBuffer(const char *pName, MI_U32 nReqSize, MI_U32 *pPhysAddr, MI_U32 *pMiuAddr, MI_U8 bCache);
static inline int MI_IQSERVER_FreeDmaBuffer(const char *pName, MI_U32 u32MiuAddr, void *pVirtAddr, MI_U32 u32FreeSize);
static MI_S32 MI_IQSERVER_GetVifBySensorPadID(MI_U32 nSensorPad, MI_U32 *vifDevId, MI_U32 *vifGroupId);
static inline MI_U32 MI_IQSERVER_GetHdrMode();
static inline MI_S32 MI_IQSERVER_GetBayerIdAndPixPrecision(MI_U32 pixel_format, MI_U32 *bayerid, MI_U32 *data_precision);
static MI_S32 MI_IQSERVER_GetSclDeviceAndChannel(MI_U32 ispDevId, MI_U32 ispChnId, MI_U32 *SclDevId, MI_U32 *SclChnId, MI_U32 *SclPort);
static inline MI_S32 MI_IQSERVER_GetResolution(int type, MI_IQSERVER_ImageInfo_t *image_resolution);
static void MI_IQSERVER_EnableScl(MI_U32 sclDevId, MI_U32 sclChn, MI_U32 sclPort, MI_IQSERVER_PictureType_e type);
static inline MI_S32 MI_IQSERVER_GetSCLOutput(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pGetBuf);
static inline int MI_IQSERVER_GetIspOutput(MI_U32 ispDevId, MI_U32 ispChnId, MI_IQSERVER_Buff_t *pGetBuf);
static MI_S32 MI_IQSERVER_GetJpeg(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pGetBuf);
int MI_IQSERVER_GetCameraMode(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf);
static inline void Convert12BitsTo16Bits(unsigned char *pInbuf, short unsigned int *pOutbuf, long unsigned int *pu32InSize, long unsigned int *pu32OutSize);
static inline void Convert10BitsTo16Bits(unsigned char *pInbuf, short unsigned int *pOutbuf, long unsigned int *pu32InSize, long unsigned int *pu32OutSize);
static inline void Convert8BitsTo16Bits(unsigned char *pInbuf, short unsigned int *pOutbuf, long unsigned int *pu32InSize, long unsigned int *pu32OutSize);
static void ConvertOneLineTo16Bits(unsigned char *pbufin, short unsigned int *pbufout, long unsigned int ulinbufsize, long unsigned int uloutbufsize, short unsigned int usbitwidth);
static inline void ConvertRawImageTo16Bits(void *pBufin, void *pBufout, short unsigned int u16Width, short unsigned int u16Height, MI_SYS_DataPrecision_e eBitDepth, MI_BOOL bReverse);
static inline int MI_IQSERVER_GetSensorRawData_ByWDMA(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pGetBuf);
static inline int MI_IQSERVER_GetSensorRawData(MI_IQSERVER_Buff_t *pGetBuf);
static inline MI_S32 MI_IQSERVER_GetRawDataCommon(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pGetBuf);
static inline void MI_IQSERVER_GetDepth(MI_BOOL hdrMode, MI_U32 *pUserDepth, MI_U32 *pSysDepth);
static inline int MI_IQSERVER_GetSensorRawStream(MI_IQSERVER_Buff_t *pGetBuf);
static inline MI_S32 MI_IQSERVER_GetSensorRawStreamByWDMA(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pGetBuf);
static inline MI_S32 MI_IQSERVER_GetRawStreamCommon(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pGetBuf);
int MI_IQSERVER_GetPicture(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf);
int MI_IQSERVER_DownloadFile(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf);
static inline MI_S32 GetOneFrame(int srcFd, char *pData, int yuvSize);
int get_file_size(char *filename);
void *PutVpeRawDataThread(void *args);
static inline MI_S32 ProcessRawData();
int MI_IQSERVER_UploadFile(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf);
int MI_IQSERVER_GetApi(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf, MI_IQSERVER_Buff_t *pISPBuf);
MI_S32 findSubIndexOf(MI_U8 *source, MI_U8 prefix, MI_U8 match, MI_U32 len);
void strim_special_character(MI_U8 *str, MI_U8 match, MI_U32 *data_len);
int MI_IQSERVER_SetApi(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pISPBuf);
MI_S32 SendResponseHeader(int Sock, MI_IQSERVER_ResCode_e ResCode, MI_U32 DataLen, MI_IQSERVER_ProtocolType_e ProtocolType);
MI_S32 SendResponseData(int Sock, MI_U8 *SndBuf, MI_U32 SndLen, MI_IQSERVER_ProtocolType_e ProtocolType);
int SendResponseDataArray(int Sock, MI_IQSERVER_BuffArray_t *pBufArray, MI_U32 SndLen);
void ReleaseResponseDataArray(MI_IQSERVER_Buff_t *pGetBuf);

extern int FBD_Execute(void *pSrc, void *pDst, int width, int height);

extern MI_S32 g_ispChn;

extern MI_U32 g_ispDev;

MI_S32 g_vencChn;

MI_U32 g_sensorPad;

MI_IQSERVER_BuffArray_t iqsvr_buff_array;

MI_IQSERVER_Buff_t iqsvr_buff;

static MI_U16 sensor_height = 1920;

static MI_U16 sensor_width = 1080;

static MI_S32 sensor_bits;

static MI_U32 g_expMode;

static MI_U32 vencCaptureChn;

static const MI_BOOL iqserver_allocator_mem_mode = TRUE;

static RawDataInfo_t raw_info;

static MI_U32 oldDataCrc;

static pthread_t threadVpeInput;

static int RawInputThreadExist;

static MI_BOOL bExitRawInput;

extern MI_BOOL ISUartThreadRuning;

MI_U32 g_rawCount;

MI_S32 vifIdleDev = 8;

MI_S32 vifIdleChn = 8;

MI_U32 vifGroupId;

inline int MI_IQSERVER_CheckBuffSize(MI_IQSERVER_Buff_t *pbuff, MI_U32 data_size)
{
    if (NULL == pbuff)
        return -1;

    if ((pbuff->u32Size || pbuff->u32ContentSize) && NULL == pbuff->pAddr)
    {
        IQSERVER_ERR(103, "buff addr is null, reset size:(%d,%d) to 0\n", pbuff->u32ContentSize, pbuff->u32Size);
        memset(pbuff, 0, sizeof(MI_IQSERVER_Buff_t));
    }

    if (pbuff->u32Size < data_size)
    {
        if (pbuff->pAddr)
        {
            free(pbuff->pAddr);
            memset(pbuff, 0, sizeof(MI_IQSERVER_Buff_t));
        }
        pbuff->pAddr = malloc(data_size);
        if (pbuff->pAddr)
        {
            pbuff->u32Size = data_size;
        }
        else
        {
            IQSERVER_ERR(120, "malloc buff failed, size:%d\n", data_size);
            return -1;
        }
    }

    return 0;
}

static inline void *MI_IQSERVER_pAllocDmaBuffer(const char *pName, MI_U32 nReqSize, MI_U32 *pPhysAddr, MI_U32 *pMiuAddr, MI_U8 bCache)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U64 u64PhyAddr = 0;
    void *pVirtAddr = NULL;

    s32Ret = MI_SYS_MMA_Alloc(0, (MI_U8 *)pName, nReqSize, &u64PhyAddr);
    if (s32Ret != MI_SUCCESS)
    {
        IQSERVER_ERR(140, "MI_SYS_MMA_Alloc failed\n");
        return NULL;
    }

    *pMiuAddr = u64PhyAddr;
    *pPhysAddr = u64PhyAddr;

    s32Ret = MI_SYS_Mmap(u64PhyAddr, nReqSize, &pVirtAddr, bCache);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYS_MMA_Free(0, u64PhyAddr);
        IQSERVER_ERR(151, "MI_SYS_Mmap failed\n");
        return NULL;
    }

    IQSERVER_INFO(155, "size:%d, cached:%d, miu addr = 0x%X, vir addr=0x%p\n", nReqSize, bCache, *pMiuAddr, pVirtAddr);

    return pVirtAddr;
}

static inline int MI_IQSERVER_FreeDmaBuffer(const char *pName, MI_U32 u32MiuAddr, void *pVirtAddr, MI_U32 u32FreeSize)
{
    MI_SYS_Munmap(pVirtAddr, u32FreeSize);
    MI_SYS_MMA_Free(0, u32MiuAddr);
    IQSERVER_INFO(186, "size:%d, miu addr = 0x%X, vir addr=%p\n", u32FreeSize, u32MiuAddr, pVirtAddr);

    return 0;
}

static MI_S32 MI_IQSERVER_GetVifBySensorPadID(MI_U32 nSensorPad, MI_U32 *vifDevId, MI_U32 *vifGroupId)
{
    MI_U8 i = 0;
    MI_S32 ret = -1;
    MI_VIF_DevStatus_t stVifDev[16];

    memset(stVifDev, 0, sizeof(stVifDev));

    for (i = 0; i < 16; i++)
    {
        MI_VIF_GetDevStatus(i, &stVifDev[i]);
    }

    for (i = 0; i < 16; i++)
    {
        if (stVifDev[i].bDevEn == TRUE && stVifDev[i].eSensorPadID == nSensorPad)
        {
            ret = MI_SUCCESS;
            if (vifDevId != NULL)
            {
                *vifDevId = i;
            }

            if (vifGroupId != NULL)
            {
                *vifGroupId = stVifDev[i].GroupId;
            }

            IQSERVER_INFO(225, "vif dev is %d, enable is %d, sensorpad is %d, groupid is %d\n", i, stVifDev[i].bDevEn, stVifDev[i].eSensorPadID, stVifDev[i].GroupId);
            break;
        }
    }

    return ret;
}

static inline MI_U32 MI_IQSERVER_GetHdrMode()
{
    MI_U32 u32VifGroupId = 0;
    MI_U32 hdrType = 0;
    MI_VIF_GroupAttr_t stGroupAttr;

    memset(&stGroupAttr, 0, sizeof(MI_VIF_GroupAttr_t));

    if (MI_SUCCESS != MI_IQSERVER_GetVifBySensorPadID(g_sensorPad, NULL, &u32VifGroupId))
    {
        IQSERVER_ERR(243, "vif device not enable \n");
        return hdrType;
    }

    if (MI_SUCCESS != MI_VIF_GetDevGroupAttr(u32VifGroupId, &stGroupAttr))
    {
        IQSERVER_ERR(249, "vif group attr fail.\n");
        return hdrType;
    }

    hdrType = stGroupAttr.eHDRType;

    return hdrType;
}

static inline MI_S32 MI_IQSERVER_GetBayerIdAndPixPrecision(MI_U32 pixel_format, MI_U32 *bayerid, MI_U32 *data_precision)
{
    MI_S32 ret = -1;
    MI_U32 i = 0, j = 0;
    MI_U32 value = 0;

    for (i = 0; i < E_MI_SYS_DATA_PRECISION_MAX; i++)
    {
        for (j = 0; j < E_MI_SYS_PIXEL_BAYERID_MAX; j++)
        {
            value = RGB_BAYER_PIXEL(i, j);
            if (pixel_format == value)
            {
                ret = MI_SUCCESS;
                *bayerid = j;
                *data_precision = i;
                break;
            }
        }
    }

    return ret;
}

static MI_S32 MI_IQSERVER_GetSclPortBindType(MI_U32 u32SclDev, MI_U32 u32SclChn, MI_U32 u32SclPort, MI_SYS_ChnPort_t *pstVencPort)
{
    static const MI_U32 au32VencDev[] = {0, IQSERVER_JPEG_DEV};
    MI_SYS_ChnPort_t stDestChnPort, stSrcChnPort;
    MI_SYS_BindType_e bindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    MI_U32 i, u32Chn;

    for (i = 0; i < sizeof(au32VencDev) / sizeof(au32VencDev[0]); i++)
    {
        for (u32Chn = 0; u32Chn <= IQSERVER_JPEG_CHN; u32Chn++)
        {
            memset(&stDestChnPort, 0, sizeof(MI_SYS_ChnPort_t));
            memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));
            stDestChnPort.eModId = E_MI_MODULE_ID_VENC;
            stDestChnPort.u32DevId = au32VencDev[i];
            stDestChnPort.u32ChnId = u32Chn;

            if (MI_SYS_GetBindbyDest(0, &stDestChnPort, &stSrcChnPort, &bindType) != MI_SUCCESS)
                continue;

            if (stSrcChnPort.eModId == E_MI_MODULE_ID_SCL && stSrcChnPort.u32DevId == u32SclDev
                && stSrcChnPort.u32ChnId == u32SclChn && stSrcChnPort.u32PortId == u32SclPort)
            {
                if (pstVencPort)
                    *pstVencPort = stDestChnPort;
                return bindType;
            }
        }
    }

    return -1;
}

static MI_S32 MI_IQSERVER_GetSclDeviceAndChannel(MI_U32 ispDevId, MI_U32 ispChnId, MI_U32 *SclDevId, MI_U32 *SclChnId, MI_U32 *SclPort)
{
    MI_SYS_BindType_e bindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    MI_SYS_ChnPort_t stDestChnPort, stSrcChnPort, stFeedChnPort;
    MI_SCL_OutPortParam_t stSclOutputParam;
    MI_U32 nPort, nDev, nChn;
    MI_BOOL bFound = FALSE;

    memset(&stFeedChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    stFeedChnPort.eModId = E_MI_MODULE_ID_ISP;
    stFeedChnPort.u32DevId = ispDevId;
    stFeedChnPort.u32ChnId = ispChnId;

    for (nChn = 0; nChn < 16; nChn++)
    {
        memset(&stDestChnPort, 0, sizeof(MI_SYS_ChnPort_t));
        memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));
        stDestChnPort.eModId = E_MI_MODULE_ID_LDC;
        stDestChnPort.u32ChnId = nChn;

        if (MI_SYS_GetBindbyDest(0, &stDestChnPort, &stSrcChnPort, &bindType) == MI_SUCCESS
            && stSrcChnPort.eModId == E_MI_MODULE_ID_ISP && stSrcChnPort.u32DevId == ispDevId && stSrcChnPort.u32ChnId == ispChnId)
        {
            stFeedChnPort = stDestChnPort;
            break;
        }
    }

    for (nDev = 0; nDev < 4 && !bFound; nDev++)
    {
        for (nChn = 0; nChn < 16; nChn++)
        {
            memset(&stDestChnPort, 0, sizeof(MI_SYS_ChnPort_t));
            memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));
            stDestChnPort.eModId = E_MI_MODULE_ID_SCL;
            stDestChnPort.u32DevId = nDev;
            stDestChnPort.u32ChnId = nChn;

            if (MI_SYS_GetBindbyDest(0, &stDestChnPort, &stSrcChnPort, &bindType) == MI_SUCCESS
                && stSrcChnPort.eModId == stFeedChnPort.eModId && stSrcChnPort.u32DevId == stFeedChnPort.u32DevId
                && stSrcChnPort.u32ChnId == stFeedChnPort.u32ChnId)
            {
                *SclDevId = nDev;
                *SclChnId = nChn;
                bFound = TRUE;
                break;
            }
        }
    }

    *SclPort = 0;
    if (!bFound)
        return -1;

    for (nPort = 0; nPort < 6; nPort++)
    {
        memset(&stSclOutputParam, 0, sizeof(MI_SCL_OutPortParam_t));
        if (MI_SCL_GetOutputPortParam(*SclDevId, *SclChnId, nPort, &stSclOutputParam) == MI_SUCCESS
            && stSclOutputParam.stSCLOutputSize.u16Width && stSclOutputParam.stSCLOutputSize.u16Height)
        {
            *SclPort = nPort;
            break;
        }
    }

    IQSERVER_INFO(334, "scl device is %d, channel is %d, port is %d\n", *SclDevId, *SclChnId, *SclPort);

    return MI_SUCCESS;
}

static inline MI_S32 MI_IQSERVER_GetResolution(int type, MI_IQSERVER_ImageInfo_t *image_resolution)
{
    MI_S32 ret = -1;
    MI_U32 u32VifDevId = 0;
    MI_U32 sclDevId = 0, sclChnId = 0, sclPort = 0;
    MI_SCL_OutPortParam_t stSclOutputParam;
    MI_VIF_OutputPortAttr_t stVifOutputPortAttr;

    memset(&stSclOutputParam, 0, sizeof(MI_SCL_OutPortParam_t));
    memset(&stVifOutputPortAttr, 0, sizeof(MI_VIF_OutputPortAttr_t));

    switch (type)
    {
        case IQSERVER_PIC_RAW_STREAM:
        case IQSERVER_PIC_RAW_DATA:
        case IQSERVER_PIC_ISP_OUTPUT:
            if (MI_SUCCESS != MI_IQSERVER_GetVifBySensorPadID(g_sensorPad, &u32VifDevId, NULL))
                break;
            if (MI_SUCCESS != MI_VIF_GetOutputPortAttr(u32VifDevId, 0, &stVifOutputPortAttr))
                break;

            image_resolution->width = stVifOutputPortAttr.stDestSize.u16Width;
            image_resolution->height = stVifOutputPortAttr.stDestSize.u16Height;
            IQSERVER_INFO(367, "vif and isp resolution w is %d, h is %d\n", image_resolution->width, image_resolution->height);
            ret = MI_SUCCESS;
            break;
        case IQSERVER_PIC_SCL_OUTPUT:
        case IQSERVER_PIC_JPEG:
            if (MI_SUCCESS != MI_IQSERVER_GetSclDeviceAndChannel(g_ispDev, g_ispChn, &sclDevId, &sclChnId, &sclPort))
                break;
            if (MI_SUCCESS != MI_SCL_GetOutputPortParam(sclDevId, sclChnId, sclPort, &stSclOutputParam))
                break;

            image_resolution->width = stSclOutputParam.stSCLOutputSize.u16Width;
            image_resolution->height = stSclOutputParam.stSCLOutputSize.u16Height;
            IQSERVER_INFO(380, "scl and jpeg resolution w is %d, h is %d\n", image_resolution->width, image_resolution->height);
            ret = MI_SUCCESS;
            break;
        default:
            break;
    }

    return ret;
}

static void MI_IQSERVER_EnableScl(MI_U32 sclDevId, MI_U32 sclChn, MI_U32 sclPort, MI_IQSERVER_PictureType_e type)
{
    MI_U32 u32VifDevId = 0;
    MI_U32 u32Width = 0;
    MI_U32 u32Height = 0;
    MI_SCL_OutPortParam_t stSclOutputParam;
    MI_VIF_OutputPortAttr_t stVifOutputPortAttr;

    memset(&stSclOutputParam, 0, sizeof(MI_SCL_OutPortParam_t));
    memset(&stVifOutputPortAttr, 0, sizeof(MI_VIF_OutputPortAttr_t));

    MI_SCL_GetOutputPortParam(sclDevId, sclChn, sclPort, &stSclOutputParam);
    if (stSclOutputParam.stSCLOutputSize.u16Width == 0 || stSclOutputParam.stSCLOutputSize.u16Height == 0)
    {
        IQSERVER_INFO(405, "Scl Port %d is not enable!\n", sclPort);
        stSclOutputParam.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
        stSclOutputParam.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
        stSclOutputParam.bMirror = FALSE;
        stSclOutputParam.bFlip = FALSE;

        if (MI_SUCCESS != MI_IQSERVER_GetVifBySensorPadID(g_sensorPad, &u32VifDevId, NULL))
        {
            IQSERVER_ERR(414, "can't vif device by %d sensorpad.\n", g_sensorPad);
            return;
        }

        if (MI_SUCCESS == MI_VIF_GetOutputPortAttr(u32VifDevId, 0, &stVifOutputPortAttr))
        {
            u32Width = stVifOutputPortAttr.stDestSize.u16Width;
            u32Height = stVifOutputPortAttr.stDestSize.u16Height;
        }
        else
        {
            u32Width = 1920;
            u32Height = 1080;
        }

        if (type == E_MI_IQSERVER_PICTURE_JPEG)
        {
            u32Width = ALIGN_UP(u32Width, 16);
            u32Height = ALIGN_UP(u32Height, 2);
        }

        stSclOutputParam.stSCLOutputSize.u16Width = u32Width;
        stSclOutputParam.stSCLOutputSize.u16Height = u32Height;
        stSclOutputParam.stSCLOutCropRect.u16X = 0;
        stSclOutputParam.stSCLOutCropRect.u16Y = 0;
        stSclOutputParam.stSCLOutCropRect.u16Width = 0;
        stSclOutputParam.stSCLOutCropRect.u16Height = 0;

        MI_SCL_SetOutputPortParam(sclDevId, sclChn, sclPort, &stSclOutputParam);
    }

    MI_SCL_EnableOutputPort(sclDevId, sclChn, sclPort);
}

static inline MI_S32 MI_IQSERVER_GetSCLOutput(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE handle = 0;
    MI_S32 ret = 0;
    MI_U32 TryTimes = 70;
    MI_U32 nPortEnable = 0;
    MI_U32 sclDevId = 0;
    MI_U32 sclChnId = 0;
    MI_U32 sclPort = 0;
    MI_S32 s32BindType;

    ret = MI_IQSERVER_GetSclDeviceAndChannel(ispDevId, ispChn, &sclDevId, &sclChnId, &sclPort);
    if (ret != MI_SUCCESS)
    {
        IQSERVER_ERR(471, "can't get scl device and channel by isp.\n");
        return -1;
    }

    s32BindType = MI_IQSERVER_GetSclPortBindType(sclDevId, sclChnId, sclPort, NULL);
    if (s32BindType == E_MI_SYS_BIND_TYPE_REALTIME || s32BindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        IQSERVER_ERR(476, "scl %d-%d-%d feeds the encoder without a frame buffer.\n", sclDevId, sclChnId, sclPort);
        return -1;
    }

    MI_SCL_OutPortParam_t stSclOutputParam;
    memset(&stSclOutputParam, 0, sizeof(MI_SCL_OutPortParam_t));

    MI_SCL_GetOutputPortParam(sclDevId, sclChnId, sclPort, &stSclOutputParam);
    if (stSclOutputParam.stSCLOutputSize.u16Width && stSclOutputParam.stSCLOutputSize.u16Height)
        nPortEnable = 1;
    else
        nPortEnable = 0;

    MI_IQSERVER_EnableScl(sclDevId, sclChnId, sclPort, E_MI_IQSERVER_PICTURE_SCL);

    stChnPort.eModId = E_MI_MODULE_ID_SCL;
    stChnPort.u32DevId = sclDevId;
    stChnPort.u32ChnId = sclChnId;
    stChnPort.u32PortId = sclPort;
    MI_SYS_SetChnOutputPortDepth(0, &stChnPort, 2, 4);

    memset(&stBufInfo, 0, sizeof(MI_SYS_BufInfo_t));
    while (TryTimes--)
    {
        ret = MI_SYS_ChnOutputPortGetBuf(&stChnPort, &stBufInfo, &handle);

        if (MI_SUCCESS == ret)
        {
            if (!handle)
            {
                IQSERVER_ERR(503, "output port buffer handle NULL.\n");
                continue;
            }

            if (NULL == stBufInfo.stFrameData.pVirAddr[0])
            {
                IQSERVER_ERR(509, "unable to read buffer. Addr is NULL\n");
            }
            else if (0 == stBufInfo.stFrameData.u32BufSize)
            {
                IQSERVER_ERR(513, "unable to read buffer. buffer size is 0\n");
            }
            else
            {
                int size = stBufInfo.stFrameData.u32BufSize;

                ret = MI_IQSERVER_CheckBuffSize(pGetBuf, size);
                if (ret == 0)
                {
                    pGetBuf->u32ContentSize = size;
                    memcpy(pGetBuf->pAddr, stBufInfo.stFrameData.pVirAddr[0], size);
                    IQSERVER_INFO(524, "Scl Output width is %d, height is %d, size:%d\n", stBufInfo.stFrameData.u16Width, stBufInfo.stFrameData.u16Height, size);
                }
            }

            MI_SYS_ChnOutputPortPutBuf(handle);
            break;
        }
        else
        {
            usleep(10 * 1000);
        }
    }

    IQSERVER_INFO(535, "ret is %0x, TryTimes is %d\n", ret, TryTimes);
    if (!nPortEnable)
    {
        MI_SCL_DisableOutputPort(sclDevId, sclChnId, sclPort);
    }

    return ret;
}

static inline int MI_IQSERVER_GetIspOutput(MI_U32 ispDevId, MI_U32 ispChnId, MI_IQSERVER_Buff_t *pGetBuf)
{
    void *virt_addr = NULL;
    MI_U32 buffersize = 0;
    MI_U32 u32PhysAddr = 0;
    MI_U32 u32MiuAddr = 0;
    MI_U32 u32isp_out_image_count = 0, u32timeout = 0;
    CusImageResolution_t timage_resolution;
    CusISPOutImage_t tisp_out_image;
    CameraRawStoreNode_e eNode = eRawStoreNode_ISPOUT;
    int ret = -1;

    timage_resolution.u32Node = eNode;
    MI_ISP_CUS3A_GetImageResolution(ispDevId, ispChnId, &timage_resolution);
    IQSERVER_INFO(560, "Image width=%d, height=%d\n", timage_resolution.u32image_width, timage_resolution.u32image_height);

    buffersize = timage_resolution.u32image_width * timage_resolution.u32image_height * 2;

    if (buffersize == 0)
    {
        IQSERVER_ERR(565, "Error! Buffer size is 0.\n");
        return ret;
    }

    virt_addr = MI_IQSERVER_pAllocDmaBuffer(NULL, buffersize, &u32PhysAddr, &u32MiuAddr, FALSE);

    tisp_out_image.u32enable = 1;
    tisp_out_image.u32image_width = timage_resolution.u32image_width;
    tisp_out_image.u32image_height = timage_resolution.u32image_height;
    tisp_out_image.u32physical_address = u32MiuAddr;
    tisp_out_image.u32Node = eNode;
    MI_ISP_CUS3A_EnableISPOutImage(ispDevId, ispChnId, &tisp_out_image);

    u32timeout = 100;
    do
    {
        usleep(10 * 1000);
        MI_ISP_CUS3A_GetISPOutImageCount(ispDevId, ispChnId, &u32isp_out_image_count);
    } while ((u32isp_out_image_count < 2) && (--u32timeout > 0));
    IQSERVER_INFO(584, "ISP out image count:%d, time:%d ms.\n", u32isp_out_image_count, (100 - u32timeout) * 10);

    tisp_out_image.u32enable = 0;
    MI_ISP_CUS3A_EnableISPOutImage(ispDevId, ispChnId, &tisp_out_image);

    iqsvr_buff = *pGetBuf;
    pGetBuf->pAddr = (MI_U8 *)&iqsvr_buff_array;
    pGetBuf->u32Size = 0;
    pGetBuf->u32ContentSize = buffersize;
    iqsvr_buff_array.buff.pAddr = virt_addr;
    iqsvr_buff_array.buff.u32Size = buffersize;
    iqsvr_buff_array.buff.u32ContentSize = buffersize;
    iqsvr_buff_array.reserved = u32MiuAddr;
    iqsvr_buff_array.type = 1;
    IQSERVER_INFO(603, "isp out size:%d\n", buffersize);

    ret = 0;

    return ret;
}

static MI_S32 MI_IQSERVER_ReadStream(MI_VENC_DEV vencDevId, MI_VENC_CHN vencChn, MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 ret = -1;
    MI_U32 TryTimes;
    MI_VENC_Stream_t stStream;
    MI_VENC_Pack_t stPack[2];

    memset(&stStream, 0, sizeof(MI_VENC_Stream_t));

    for (TryTimes = 70; TryTimes > 0; TryTimes--)
    {
        MI_VENC_ChnStat_t stStat;

        memset(&stStat, 0, sizeof(MI_VENC_ChnStat_t));
        ret = MI_VENC_Query(vencDevId, vencChn, &stStat);
        if (ret != MI_SUCCESS || stStat.u32CurPacks == 0 || stStat.u32CurPacks > sizeof(stPack) / sizeof(stPack[0]))
        {
            usleep(10 * 1000);
            continue;
        }

        memset(stPack, 0, sizeof(stPack));
        stStream.pstPack = stPack;
        stStream.u32PackCount = stStat.u32CurPacks;
        ret = MI_VENC_GetStream(vencDevId, vencChn, &stStream, 40);

        if (MI_SUCCESS == ret)
        {
            int i, size = 0, offset = 0;

            for (i = 0; i < stStat.u32CurPacks; i++)
            {
                size += stStream.pstPack[i].u32Len;
            }

            ret = MI_IQSERVER_CheckBuffSize(pGetBuf, size);
            if (ret == 0)
            {
                pGetBuf->u32ContentSize = size;
                for (i = 0; i < stStat.u32CurPacks; i++)
                {
                    memcpy(pGetBuf->pAddr + offset, stStream.pstPack[i].pu8Addr, stStream.pstPack[i].u32Len);
                    offset += stStream.pstPack[i].u32Len;
                }
                IQSERVER_INFO(732, "JPEG size:%d\n", size);
            }

            ret = MI_VENC_ReleaseStream(vencDevId, vencChn, &stStream);
            break;
        }
    }

    return ret;
}

static MI_S32 MI_IQSERVER_GetJpeg(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 ret = MI_SUCCESS;
    MI_VENC_ChnAttr_t stChnAttr;
    MI_SYS_ChnPort_t stSclChnPort, stVencChnPort;
    MI_SCL_OutPortParam_t stSclOutputParam;
    MI_U32 nPortEnable = 0;
    MI_U32 sclDevId = 0;
    MI_U32 sclChnId = 0;
    MI_U32 sclPort = 0;
    MI_U32 vencDevId = IQSERVER_JPEG_DEV;
    MI_U32 vencChn = IQSERVER_JPEG_CHN;
    MI_S32 s32BindType;
    MI_U32 i;

    if (pGetBuf->pAddr == NULL)
    {
        return -1;
    }

    ret = MI_IQSERVER_GetSclDeviceAndChannel(ispDevId, ispChn, &sclDevId, &sclChnId, &sclPort);
    if (ret != MI_SUCCESS)
    {
        IQSERVER_ERR(637, "can't get scl device and channel by isp.\n");
        return -1;
    }

    for (i = 0; i < 6; i++)
    {
        if (MI_IQSERVER_GetSclPortBindType(sclDevId, sclChnId, i, &stVencChnPort) == E_MI_SYS_BIND_TYPE_REALTIME && stVencChnPort.u32DevId == IQSERVER_JPEG_DEV)
            return MI_IQSERVER_ReadStream(stVencChnPort.u32DevId, stVencChnPort.u32ChnId, pGetBuf);
    }

    s32BindType = MI_IQSERVER_GetSclPortBindType(sclDevId, sclChnId, sclPort, NULL);
    if (s32BindType == E_MI_SYS_BIND_TYPE_REALTIME || s32BindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        IQSERVER_ERR(642, "scl %d-%d-%d feeds the encoder without a frame buffer.\n", sclDevId, sclChnId, sclPort);
        return -1;
    }

    memset(&stSclOutputParam, 0, sizeof(MI_SCL_OutPortParam_t));
    MI_SCL_GetOutputPortParam(sclDevId, sclChnId, sclPort, &stSclOutputParam);
    if (stSclOutputParam.stSCLOutputSize.u16Width && stSclOutputParam.stSCLOutputSize.u16Height)
        nPortEnable = 1;
    else
        nPortEnable = 0;

    MI_IQSERVER_EnableScl(sclDevId, sclChnId, sclPort, E_MI_IQSERVER_PICTURE_JPEG);

    memset(&stSclOutputParam, 0, sizeof(MI_SCL_OutPortParam_t));
    MI_SCL_GetOutputPortParam(sclDevId, sclChnId, sclPort, &stSclOutputParam);

    memset(&stChnAttr, 0, sizeof(MI_VENC_ChnAttr_t));
    stChnAttr.stVeAttr.eType = E_MI_VENC_MODTYPE_JPEGE;
    stChnAttr.stVeAttr.stAttrJpeg.u32PicWidth = stSclOutputParam.stSCLOutputSize.u16Width;
    stChnAttr.stVeAttr.stAttrJpeg.u32PicHeight = stSclOutputParam.stSCLOutputSize.u16Height;
    stChnAttr.stVeAttr.stAttrJpeg.u32MaxPicWidth = stSclOutputParam.stSCLOutputSize.u16Width;
    stChnAttr.stVeAttr.stAttrJpeg.u32MaxPicHeight = stSclOutputParam.stSCLOutputSize.u16Height;
    stChnAttr.stVeAttr.stAttrJpeg.bByFrame = TRUE;

    stChnAttr.stRcAttr.eRcMode = E_MI_VENC_RC_MODE_MJPEGFIXQP;
    stChnAttr.stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateNum = 30;
    stChnAttr.stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateDen = 1;
    stChnAttr.stRcAttr.stAttrMjpegFixQp.u32Qfactor = 90;

    ret = MI_VENC_CreateChn(vencDevId, vencChn, &stChnAttr);
    if (ret != MI_SUCCESS)
    {
        IQSERVER_ERR(669, "jpeg failed:0x%x\n", ret);
        goto EXIT_UNBIND;
    }

    stSclChnPort.eModId = E_MI_MODULE_ID_SCL;
    stSclChnPort.u32ChnId = sclChnId;
    stSclChnPort.u32DevId = sclDevId;
    stSclChnPort.u32PortId = sclPort;

    stVencChnPort.eModId = E_MI_MODULE_ID_VENC;
    stVencChnPort.u32DevId = vencDevId;
    stVencChnPort.u32ChnId = vencChn;
    stVencChnPort.u32PortId = 0;

    ret = MI_SYS_BindChnPort2(0, &stSclChnPort, &stVencChnPort, 30, 30, E_MI_SYS_BIND_TYPE_FRAME_BASE, 0);
    if (ret != MI_SUCCESS)
    {
        IQSERVER_ERR(688, "bind scl port:%d to jpeg failed:0x%x\n", 1, ret);
        goto EXIT_DESTROY;
    }

    ret = MI_VENC_StartRecvPic(vencDevId, vencChn);
    if (ret != MI_SUCCESS)
    {
        IQSERVER_ERR(695, "start jpeg failed:0x%x\n", ret);
        goto EXIT_UNBIND;
    }

    ret = MI_IQSERVER_ReadStream(vencDevId, vencChn, pGetBuf);

    MI_VENC_StopRecvPic(vencDevId, vencChn);
EXIT_UNBIND:
    MI_SYS_UnBindChnPort(0, &stSclChnPort, &stVencChnPort);
EXIT_DESTROY:
    MI_VENC_DestroyChn(vencDevId, vencChn);
    if (!nPortEnable)
    {
        MI_SCL_DisableOutputPort(sclDevId, sclChnId, sclPort);
    }

    return ret;
}

int MI_IQSERVER_GetCameraMode(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf)
{
    int ret = 0;
    MI_BOOL hdrMode = FALSE;
    MI_U32 hdrType = 0;
    int *CmdData = (int *)pCmdBuf->pAddr;
    int *GetData = (int *)pGetBuf->pAddr;

    if (NULL == CmdData || NULL == GetData)
    {
        return ret;
    }

    if (CmdData[0] != 0)
    {
        IQSERVER_ERR(767, "Error parameter mode failed \n");
        return ret;
    }

    hdrType = MI_IQSERVER_GetHdrMode();
    hdrMode = hdrType ? TRUE : FALSE;

    IQSERVER_INFO(778, "hdrMode:%d\n", hdrMode);
    GetData[0] = hdrMode;
    pGetBuf->u32ContentSize = 1;
    g_expMode = 0;

    return ret;
}

static inline void Convert12BitsTo16Bits(unsigned char *pInbuf, short unsigned int *pOutbuf, long unsigned int *pu32InSize, long unsigned int *pu32OutSize)
{
    pOutbuf[0] = (pInbuf[1] << 12) + (pInbuf[0] << 4);
    pOutbuf[1] = (pInbuf[1] & 0xF0) + (pInbuf[2] << 8);
    pOutbuf[2] = (pInbuf[4] << 12) + (pInbuf[3] << 4);
    pOutbuf[3] = (pInbuf[4] & 0xF0) + (pInbuf[5] << 8);
    *pu32InSize = 6;
    *pu32OutSize = 4;
}

static inline void Convert10BitsTo16Bits(unsigned char *pInbuf, short unsigned int *pOutbuf, long unsigned int *pu32InSize, long unsigned int *pu32OutSize)
{
    pOutbuf[0] = (pInbuf[1] << 14) + (pInbuf[0] << 6);
    pOutbuf[1] = ((pInbuf[1] & 0xFC) << 4) + (pInbuf[2] << 12);
    pOutbuf[2] = ((pInbuf[2] & 0xF0) << 2) + (pInbuf[3] << 10);
    pOutbuf[3] = (pInbuf[3] & 0xC0) + (pInbuf[4] << 8);
    *pu32InSize = 5;
    *pu32OutSize = 4;
}

static inline void Convert8BitsTo16Bits(unsigned char *pInbuf, short unsigned int *pOutbuf, long unsigned int *pu32InSize, long unsigned int *pu32OutSize)
{
    pOutbuf[0] = pInbuf[0] << 8;
    pOutbuf[1] = pInbuf[1] << 8;
    pOutbuf[2] = pInbuf[2] << 8;
    pOutbuf[3] = pInbuf[3] << 8;
    *pu32InSize = 4;
    *pu32OutSize = 4;
}

static void ConvertOneLineTo16Bits(unsigned char *pbufin, short unsigned int *pbufout, long unsigned int ulinbufsize, long unsigned int uloutbufsize, short unsigned int usbitwidth)
{
    unsigned long u32InSize, u32OutSize;
    unsigned long InCnt = 0;
    unsigned long OutCnt = 0;

    memset(pbufout, 0, uloutbufsize);

    while ((InCnt < ulinbufsize) && (OutCnt < uloutbufsize))
    {
        if (usbitwidth == 12)
        {
            Convert12BitsTo16Bits(pbufin, pbufout, &u32InSize, &u32OutSize);
        }
        else if (usbitwidth == 10)
        {
            Convert10BitsTo16Bits(pbufin, pbufout, &u32InSize, &u32OutSize);
        }
        else if (usbitwidth == 8)
        {
            Convert8BitsTo16Bits(pbufin, pbufout, &u32InSize, &u32OutSize);
        }
        else
        {
            IQSERVER_ERR(847, "unsupport bit width:%d\n", usbitwidth);
            return;
        }

        pbufin += u32InSize;
        pbufout += u32OutSize;
        InCnt += u32InSize;
        OutCnt += u32OutSize;
    }
}

static inline void ConvertRawImageTo16Bits(void *pBufin, void *pBufout, short unsigned int u16Width, short unsigned int u16Height, MI_SYS_DataPrecision_e eBitDepth, MI_BOOL bReverse)
{
    unsigned char *pbufin = (unsigned char *)pBufin;
    unsigned short *pbufout = (unsigned short *)pBufout;
    unsigned long buf_size_in, buf_size_out;
    unsigned long linecnt;
    unsigned short bitwidth;
    unsigned int read_offset;
    unsigned int write_offset;

    if (eBitDepth == E_MI_SYS_DATA_PRECISION_8BPP)
    {
        buf_size_in = ((u16Width + 15) / 16) * 16;
        bitwidth = 8;
    }
    else if (eBitDepth == E_MI_SYS_DATA_PRECISION_10BPP)
    {
        buf_size_in = ((u16Width + 63) / 64) * 80;
        bitwidth = 10;
    }
    else if (eBitDepth == E_MI_SYS_DATA_PRECISION_12BPP)
    {
        buf_size_in = ((u16Width + 31) / 32) * 48;
        bitwidth = 12;
    }
    else
    {
        IQSERVER_ERR(884, "Error! Don't need to convert image!!!eBitDepth = %d\n", eBitDepth);
        return;
    }

    buf_size_out = ((u16Width + 7) / 8) * 8;
    if (bReverse)
    {
        pbufin = (unsigned char *)pBufin + buf_size_in * (u16Height - 1);
        pbufout = (unsigned short *)pBufout + buf_size_out * (u16Height - 1);
    }

    for (linecnt = 0; linecnt < u16Height; linecnt++)
    {
        ConvertOneLineTo16Bits(pbufin, pbufout, buf_size_in, buf_size_out, bitwidth);
        pbufin = bReverse ? (pbufin - buf_size_in) : (pbufin + buf_size_in);
        pbufout = bReverse ? (pbufout - buf_size_out) : (pbufout + buf_size_out);
    }
}

extern MI_S32 MI_ISP_CUS3A_CaptureHdrRawImage(MI_U32 DevId, MI_U32 Channel, CusHdrRawImage_t *data);
static inline int MI_IQSERVER_GetSensorRawData_ByWDMA(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pGetBuf)
{
    void *virt_addr = NULL;
    MI_U32 buffersize = 0;
    MI_U32 u32PhysAddr = 0;
    MI_U32 u32MiuAddr = 0;
    MI_U32 u32isp_out_image_count = 0, u32timeout = 0;
    CusImageResolution_t timage_resolution;
    CusISPOutImage_t tisp_out_image;
    CusHdrRawImage_t thdr_raw_image;
    CameraRawStoreNode_e eNode;
    MI_SYS_DataPrecision_e ePrecision = E_MI_SYS_DATA_PRECISION_16BPP;
    int ret = 0;

    if (pGetBuf->pAddr == NULL)
    {
        return 2;
    }

    MI_U32 hdrMode = MI_IQSERVER_GetHdrMode();

    if ((g_expMode == 0) && hdrMode)
    {
        eNode = eRawStoreNode_P0TAIL;
    }
    else if (hdrMode)
    {
        eNode = eRawStoreNode_P1HEAD;
    }
    else
    {
        eNode = eRawStoreNode_P0TAIL;
    }

    if (hdrMode)
    {
        g_expMode ^= 1;
    }

    timage_resolution.u32Node = eNode;
    MI_ISP_CUS3A_GetImageResolution(ispDevId, ispChn, &timage_resolution);
    timage_resolution.u32image_width = ALIGN_UP(timage_resolution.u32image_width, 4);

    IQSERVER_INFO(958, "Image width=%d, height=%d, depth=%u\n", timage_resolution.u32image_width, timage_resolution.u32image_height, timage_resolution.u32PixelDepth);

    buffersize = ALIGN_UP(timage_resolution.u32image_width, 8) * timage_resolution.u32image_height * 2;
    IQSERVER_INFO(962, "BUFFER SIZE %d \n", buffersize);

    if (buffersize == 0)
    {
        IQSERVER_ERR(965, "Error! Buffer size is 0.\n");
        return 1;
    }

    virt_addr = MI_IQSERVER_pAllocDmaBuffer(NULL, buffersize, &u32PhysAddr, &u32MiuAddr, FALSE);
    if (virt_addr == NULL)
    {
        IQSERVER_ERR(973, "Error! Allocate buffer Error!!!\n");
        return 3;
    }

    if (eNode == eRawStoreNode_P1HEAD)
    {
        thdr_raw_image.u32enable = 1;
        thdr_raw_image.u32image_width = timage_resolution.u32image_width;
        thdr_raw_image.u32image_height = timage_resolution.u32image_height;
        thdr_raw_image.u32physical_address = u32MiuAddr;
        thdr_raw_image.u32Node = eNode;
        thdr_raw_image.u32PixelDepth = timage_resolution.u32PixelDepth;
        MI_ISP_CUS3A_CaptureHdrRawImage(ispDevId, ispChn, &thdr_raw_image);

        u32timeout = 100;
        do
        {
            usleep(10 * 1000);
            MI_ISP_CUS3A_GetISPOutImageCount(ispDevId, ispChn, &u32isp_out_image_count);
        } while ((u32isp_out_image_count < 2) && (--u32timeout > 0));
        IQSERVER_INFO(995, "HDR raw image count:%d, time:%d ms.\n", u32isp_out_image_count, (100 - u32timeout) * 10);

        thdr_raw_image.u32enable = 0;
        MI_ISP_CUS3A_CaptureHdrRawImage(ispDevId, ispChn, &thdr_raw_image);

        if (thdr_raw_image.u32PixelDepth != 2)
        {
            if (thdr_raw_image.u32PixelDepth == 0)
            {
                ePrecision = E_MI_SYS_DATA_PRECISION_8BPP;
            }
            else if (thdr_raw_image.u32PixelDepth == 1)
            {
                ePrecision = E_MI_SYS_DATA_PRECISION_10BPP;
            }
            else if (thdr_raw_image.u32PixelDepth == 3)
            {
                ePrecision = E_MI_SYS_DATA_PRECISION_12BPP;
            }

            ConvertRawImageTo16Bits(virt_addr, virt_addr, thdr_raw_image.u32image_width, thdr_raw_image.u32image_height, ePrecision, TRUE);
        }
    }
    else
    {
        tisp_out_image.u32enable = 1;
        tisp_out_image.u32image_width = timage_resolution.u32image_width;
        tisp_out_image.u32image_height = timage_resolution.u32image_height;
        tisp_out_image.u32physical_address = u32PhysAddr;
        tisp_out_image.u32Node = eNode;
        MI_ISP_CUS3A_EnableISPOutImage(ispDevId, ispChn, &tisp_out_image);

        u32timeout = 100;
        do
        {
            usleep(10 * 1000);
            MI_ISP_CUS3A_GetISPOutImageCount(ispDevId, ispChn, &u32isp_out_image_count);
        } while ((u32isp_out_image_count < 2) && (--u32timeout > 0));
        IQSERVER_INFO(1043, "sensor raw image count:%d, time:%d ms.\n", u32isp_out_image_count, (100 - u32timeout) * 10);

        tisp_out_image.u32enable = 0;
        MI_ISP_CUS3A_EnableISPOutImage(ispDevId, ispChn, &tisp_out_image);
    }

    iqsvr_buff = *pGetBuf;
    pGetBuf->pAddr = (MI_U8 *)&iqsvr_buff_array;
    pGetBuf->u32Size = buffersize;
    pGetBuf->u32ContentSize = buffersize;
    iqsvr_buff_array.type = 2;
    iqsvr_buff_array.buff.pAddr = virt_addr;
    iqsvr_buff_array.buff.u32Size = buffersize;
    iqsvr_buff_array.buff.u32ContentSize = buffersize;
    iqsvr_buff_array.reserved = u32MiuAddr;

    return ret;
}

static inline int MI_IQSERVER_GetSensorRawData(MI_IQSERVER_Buff_t *pGetBuf)
{
    int ret = 0;
    int TryTimes = 70;
    MI_S32 errCode = 0;
    MI_U32 hdrMode = 0;
    MI_U32 pixelPrecision = 0;
    MI_U32 bayerId = 0;
    MI_U32 sensor_16bit_size = 0;
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE hHandle;
    MI_VIF_GroupAttr_t stGroupAttr;
    MI_VIF_OutputPortAttr_t stVifPortAttr;

    if (pGetBuf->pAddr == NULL)
    {
        return -1;
    }

    IQSERVER_INFO(1094, "get raw vif device is %d, channel is %d, sensor id is %d\n", vifIdleDev, vifIdleChn, g_sensorPad);

    memset(&stGroupAttr, 0, sizeof(MI_VIF_GroupAttr_t));
    memset(&stVifPortAttr, 0, sizeof(MI_VIF_OutputPortAttr_t));

    if (MI_SUCCESS != MI_VIF_GetOutputPortAttr(vifIdleDev, 0, &stVifPortAttr))
    {
        IQSERVER_ERR(1101, "raw get vif port attr fail.\n");
        return -1;
    }

    if (MI_SUCCESS != MI_VIF_GetDevGroupAttr(vifGroupId, &stGroupAttr))
    {
        IQSERVER_ERR(1107, "raw get vif group attr fail.\n");
        return -1;
    }

    if (MI_SUCCESS != MI_IQSERVER_GetBayerIdAndPixPrecision(stVifPortAttr.ePixFormat, &bayerId, &pixelPrecision))
    {
        IQSERVER_ERR(1113, "get vif pixel precision fail.\n");
        return -1;
    }

    hdrMode = stGroupAttr.eHDRType;
    IQSERVER_INFO(1117, "vif out pixel format is %d, pixelprecision is %d\n", stVifPortAttr.ePixFormat, pixelPrecision);

    memset(&stChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    stChnPort.eModId = E_MI_MODULE_ID_VIF;
    stChnPort.u32DevId = vifIdleDev;
    stChnPort.u32ChnId = vifIdleChn;
    MI_SYS_SetChnOutputPortDepth(0, &stChnPort, 2, 4);

    sensor_width = stVifPortAttr.stCapRect.u16Width;
    sensor_height = stVifPortAttr.stCapRect.u16Height;
    if (hdrMode)
    {
        sensor_height = sensor_height * 2;
    }

    sensor_16bit_size = sensor_height * sensor_width * 2;
    ret = MI_IQSERVER_CheckBuffSize(pGetBuf, sensor_16bit_size);
    if (ret != 0)
        return ret;

    while (TryTimes--)
    {
        if (MI_SUCCESS == (errCode = MI_SYS_ChnOutputPortGetBuf(&stChnPort, &stBufInfo, &hHandle)))
        {
            pGetBuf->u32ContentSize = sensor_16bit_size;
            IQSERVER_INFO(1145, "compress mode %d \n", stBufInfo.stFrameData.eCompressMode);
            if (stBufInfo.stFrameData.eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
            {
                FBD_Execute(stBufInfo.stFrameData.pVirAddr[0], pGetBuf->pAddr, sensor_width, sensor_height);
            }
            else
            {
                memcpy(pGetBuf->pAddr, stBufInfo.stFrameData.pVirAddr[0], stBufInfo.stFrameData.u32BufSize);
                if (pixelPrecision != E_MI_SYS_DATA_PRECISION_14BPP)
                {
                    ConvertRawImageTo16Bits(stBufInfo.stFrameData.pVirAddr[0], pGetBuf->pAddr, sensor_width, sensor_height, pixelPrecision, FALSE);
                }
            }

            IQSERVER_INFO(1161, "size:%d, width:%d, height:%d\n", sensor_16bit_size, stBufInfo.stFrameData.u16Width, stBufInfo.stFrameData.u16Height);
            MI_SYS_ChnOutputPortPutBuf(hHandle);
            break;
        }

        usleep(10 * 1000);
    }

    if (TryTimes <= 0)
    {
        IQSERVER_ERR(1171, "err:%x\n", errCode);
    }

    return ret;
}

static inline MI_S32 MI_IQSERVER_GetRawDataCommon(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 ret = MI_SUCCESS;
    MI_U32 u32VifDevId = 0;
    MI_U32 u32VifGroupId = 0;
    MI_SYS_BindType_e bindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    MI_SYS_ChnPort_t stDestChnPort;
    MI_SYS_ChnPort_t stSrcChnPort;

    memset(&stDestChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));

    stDestChnPort.eModId = E_MI_MODULE_ID_ISP;
    stDestChnPort.u32DevId = ispDevId;
    stDestChnPort.u32ChnId = ispChn;

    ret = MI_SYS_GetBindbyDest(0, &stDestChnPort, &stSrcChnPort, &bindType);
    if (ret != MI_SUCCESS)
    {
        IQSERVER_ERR(1199, "get isp module bind type error:%0x!\n", ret);
        return ret;
    }

    if (MI_SUCCESS != MI_IQSERVER_GetVifBySensorPadID(g_sensorPad, &u32VifDevId, &u32VifGroupId))
    {
        IQSERVER_ERR(1205, "vif device not enable \n");
        return ret;
    }

    if (stSrcChnPort.u32DevId != u32VifDevId)
    {
        IQSERVER_ERR(1211, "vif device not match \n");
        return ret;
    }

    vifIdleDev = stSrcChnPort.u32DevId;
    vifIdleChn = stSrcChnPort.u32ChnId;
    vifGroupId = u32VifGroupId;

    IQSERVER_INFO(1219, "isp input port bindType is %d, source mod is %d, dev is %d, channel is %d\n", bindType, stSrcChnPort.eModId, stSrcChnPort.u32DevId, stSrcChnPort.u32ChnId);

    if (bindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        ret = MI_IQSERVER_GetSensorRawData_ByWDMA(ispDevId, ispChn, pGetBuf);
    }
    else
    {
        ret = MI_IQSERVER_GetSensorRawData(pGetBuf);
    }

    return ret;
}

static inline void MI_IQSERVER_GetDepth(MI_BOOL hdrMode, MI_U32 *pUserDepth, MI_U32 *pSysDepth)
{
    MI_U32 nUserDepth = 0;
    MI_U32 nSysDepth = 0;

    if (g_rawCount)
    {
        if (hdrMode)
        {
            nUserDepth = g_rawCount / 2;
            if (g_rawCount % 2)
            {
                nUserDepth += 1;
            }
            nSysDepth = nUserDepth + 3;
        }
        else
        {
            nUserDepth = g_rawCount;
            nSysDepth = g_rawCount + 3;
        }
    }
    else
    {
        nUserDepth = 80;
        nSysDepth = 80;
    }

    *pUserDepth = nUserDepth;
    *pSysDepth = nSysDepth;
}

static inline int MI_IQSERVER_GetSensorRawStream(MI_IQSERVER_Buff_t *pGetBuf)
{
    int ret = 0;
    int TryTimes = 70;
    MI_U32 nFrameCount = 0;
    MI_S32 errCode = 0;
    MI_BOOL hdrMode = FALSE;
    MI_U32 sensor_16bit_size = 0;
    MI_U32 nUserDepth = 0;
    MI_U32 nSysDepth = 0;
    MI_U32 nMaxFrameCount = g_rawCount;
    MI_U32 pixelPrecision = 0;
    MI_U32 bayerId = 0;
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE hHandle;
    MI_VIF_GroupAttr_t stGroupAttr;
    MI_VIF_OutputPortAttr_t stVifPortAttr;
    MI_IQSERVER_BuffArray_t *ptail = NULL;

    IQSERVER_INFO(1286, "get raw vif device is %d, channel is %d, sensor id is %d\n", vifIdleDev, vifIdleChn, g_sensorPad);
    memset(&stGroupAttr, 0, sizeof(MI_VIF_GroupAttr_t));
    memset(&stVifPortAttr, 0, sizeof(MI_VIF_OutputPortAttr_t));

    if (MI_SUCCESS != MI_VIF_GetOutputPortAttr(vifIdleDev, 0, &stVifPortAttr))
    {
        IQSERVER_ERR(1292, "raw get vif port attr fail.\n");
        return -1;
    }

    if (MI_SUCCESS != MI_VIF_GetDevGroupAttr(vifGroupId, &stGroupAttr))
    {
        IQSERVER_ERR(1298, "raw get vif group attr fail.\n");
        return -1;
    }

    if (MI_SUCCESS != MI_IQSERVER_GetBayerIdAndPixPrecision(stVifPortAttr.ePixFormat, &bayerId, &pixelPrecision))
    {
        IQSERVER_ERR(1304, "get vif pixel precision fail.\n");
        return -1;
    }

    hdrMode = stGroupAttr.eHDRType;
    IQSERVER_INFO(1308, "vif out pixel format is %d, pixelprecision is %d\n", stVifPortAttr.ePixFormat, pixelPrecision);

    memset(&stChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    stChnPort.eModId = E_MI_MODULE_ID_VIF;
    stChnPort.u32DevId = vifIdleDev;
    stChnPort.u32ChnId = vifIdleChn;

    MI_IQSERVER_GetDepth(hdrMode, &nUserDepth, &nSysDepth);

    MI_SYS_SetChnOutputPortDepth(0, &stChnPort, nUserDepth, nSysDepth);
    IQSERVER_INFO(1318, "set vif depth to (%d,%d)\n", nUserDepth, nSysDepth);

    if (hdrMode)
    {
        nMaxFrameCount = g_rawCount / 2;
    }

    sensor_width = stVifPortAttr.stCapRect.u16Width;
    sensor_height = stVifPortAttr.stCapRect.u16Height;
    if (hdrMode)
    {
        sensor_height = sensor_height * 2;
    }

    sensor_16bit_size = sensor_width * sensor_height * 2;

    ret = MI_IQSERVER_CheckBuffSize(pGetBuf, sensor_16bit_size);
    if (ret != 0)
        return ret;

    iqsvr_buff = *pGetBuf;
    pGetBuf->pAddr = (MI_U8 *)&iqsvr_buff_array;
    pGetBuf->u32Size = 0;
    pGetBuf->u32ContentSize = 0;
    ptail = &iqsvr_buff_array;

    while (TryTimes--)
    {
        if (MI_SUCCESS == (errCode = MI_SYS_ChnOutputPortGetBuf(&stChnPort, &stBufInfo, &hHandle)))
        {
            pGetBuf->u32ContentSize += sensor_16bit_size;
            IQSERVER_INFO(1353, "get raw size:%d, decoded size:%d\n", stBufInfo.stFrameData.u32BufSize, sensor_16bit_size);

            if (iqsvr_buff_array.buff.pAddr == NULL)
            {
                iqsvr_buff_array.buff.pAddr = stBufInfo.stFrameData.pVirAddr[0];
                iqsvr_buff_array.buff.u32Size = stBufInfo.stFrameData.u32BufSize;
                iqsvr_buff_array.buff.u32ContentSize = stBufInfo.stFrameData.u32BufSize;
                iqsvr_buff_array.reserved = hHandle;
                iqsvr_buff_array.type = 0;
            }
            else
            {
                MI_IQSERVER_BuffArray_t *p = malloc(sizeof(MI_IQSERVER_BuffArray_t));
                if (p == NULL)
                {
                    IQSERVER_ERR(1368, "malloc size:%d buff failed\n", sizeof(MI_IQSERVER_BuffArray_t));
                    MI_SYS_ChnOutputPortPutBuf(hHandle);
                    break;
                }

                p->type = 0;
                p->next = NULL;
                p->next = NULL;
                p->back = NULL;
                p->buff.pAddr = stBufInfo.stFrameData.pVirAddr[0];
                p->buff.u32Size = stBufInfo.stFrameData.u32BufSize;
                p->buff.u32ContentSize = stBufInfo.stFrameData.u32BufSize;
                p->reserved = hHandle;
                ptail->next = p;
                p->back = ptail;
                ptail = p;
            }

            nFrameCount++;
            if (nMaxFrameCount)
            {
                if (nFrameCount >= nMaxFrameCount)
                {
                    return ret;
                }
            }

            TryTimes = 70;
        }

        usleep(10 * 1000);
    }

    if (TryTimes <= 0)
    {
        IQSERVER_ERR(1398, "err:%x\n", errCode);
    }

    return ret;
}

static inline MI_S32 MI_IQSERVER_GetSensorRawStreamByWDMA(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_U32 buffersize = 0;
    MI_U32 u32PhysAddr = 0;
    MI_U32 u32MiuAddr = 0;
    MI_U32 u32isp_out_image_count = 0, u32timeout = 0;
    CusImageResolution_t timage_resolution;
    CusISPOutImage_t tisp_out_image;
    CusHdrRawImage_t thdr_raw_image;
    CameraRawStoreNode_e eNode;
    MI_SYS_DataPrecision_e ePrecision = E_MI_SYS_DATA_PRECISION_16BPP;
    MI_U32 nMaxFrameCount = g_rawCount;
    MI_U32 nFrameCount = 0;
    MI_S32 ret = MI_SUCCESS;

    if (pGetBuf->pAddr == NULL)
    {
        return 2;
    }

    MI_U32 hdrMode = 0;
    hdrMode = MI_IQSERVER_GetHdrMode();

    MI_IQSERVER_BuffArray_t *ptail = NULL;
    iqsvr_buff = *pGetBuf;
    pGetBuf->pAddr = (MI_U8 *)&iqsvr_buff_array;
    pGetBuf->u32Size = 0;
    pGetBuf->u32ContentSize = 0;
    ptail = &iqsvr_buff_array;

    while (1)
    {
        u32PhysAddr = 0;
        u32MiuAddr = 0;
        u32isp_out_image_count = 0;

        if (g_expMode == 0)
        {
            eNode = eRawStoreNode_P0TAIL;
        }
        else
        {
            if (hdrMode)
            {
                eNode = eRawStoreNode_P1HEAD;
            }
            else
            {
                eNode = eRawStoreNode_P0TAIL;
            }
        }

        if (hdrMode)
        {
            g_expMode ^= 1;
        }

        timage_resolution.u32Node = eNode;
        MI_ISP_CUS3A_GetImageResolution(ispDevId, ispChn, &timage_resolution);
        timage_resolution.u32image_width = ALIGN_UP(timage_resolution.u32image_width, 4);

        IQSERVER_INFO(1469, "Image width=%d, height=%d, depth=%u\n", timage_resolution.u32image_width, timage_resolution.u32image_height, timage_resolution.u32PixelDepth);

        buffersize = ALIGN_UP(timage_resolution.u32image_width, 8) * timage_resolution.u32image_height * 2;
        IQSERVER_INFO(1473, "BUFFER SIZE %d \n", buffersize);

        if (buffersize == 0)
        {
            IQSERVER_ERR(1477, "Error! Buffer size is 0.\n");
            return 1;
        }

        void *virt_addr = MI_IQSERVER_pAllocDmaBuffer(NULL, buffersize, &u32PhysAddr, &u32MiuAddr, FALSE);
        if (virt_addr == NULL)
        {
            IQSERVER_ERR(1485, "Error! Allocate buffer Error!!!\n");
            return 3;
        }

        pGetBuf->u32ContentSize += buffersize;
        if (eNode == eRawStoreNode_P1HEAD)
        {
            thdr_raw_image.u32enable = 1;
            thdr_raw_image.u32image_width = timage_resolution.u32image_width;
            thdr_raw_image.u32image_height = timage_resolution.u32image_height;
            thdr_raw_image.u32physical_address = u32MiuAddr;
            thdr_raw_image.u32Node = eNode;
            thdr_raw_image.u32PixelDepth = timage_resolution.u32PixelDepth;
            MI_ISP_CUS3A_CaptureHdrRawImage(ispDevId, ispChn, &thdr_raw_image);

            u32timeout = 100;
            do
            {
                usleep(10 * 1000);
                MI_ISP_CUS3A_GetISPOutImageCount(ispDevId, ispChn, &u32isp_out_image_count);
            } while ((u32isp_out_image_count < 2) && (--u32timeout > 0));
            IQSERVER_INFO(1507, "HDR raw image count:%d, time:%d ms.\n", u32isp_out_image_count, (100 - u32timeout) * 10);

            thdr_raw_image.u32enable = 0;
            MI_ISP_CUS3A_CaptureHdrRawImage(ispDevId, ispChn, &thdr_raw_image);

            if (thdr_raw_image.u32PixelDepth != 2)
            {
                if (thdr_raw_image.u32PixelDepth == 0)
                {
                    ePrecision = E_MI_SYS_DATA_PRECISION_8BPP;
                }
                else if (thdr_raw_image.u32PixelDepth == 1)
                {
                    ePrecision = E_MI_SYS_DATA_PRECISION_10BPP;
                }
                else if (thdr_raw_image.u32PixelDepth == 3)
                {
                    ePrecision = E_MI_SYS_DATA_PRECISION_12BPP;
                }

                ConvertRawImageTo16Bits(virt_addr, virt_addr, thdr_raw_image.u32image_width, thdr_raw_image.u32image_height, ePrecision, TRUE);
            }
        }
        else
        {
            tisp_out_image.u32enable = 1;
            tisp_out_image.u32image_width = timage_resolution.u32image_width;
            tisp_out_image.u32image_height = timage_resolution.u32image_height;
            tisp_out_image.u32physical_address = u32MiuAddr;
            tisp_out_image.u32Node = eNode;
            MI_ISP_CUS3A_EnableISPOutImage(ispDevId, ispChn, &tisp_out_image);

            u32timeout = 100;
            do
            {
                usleep(10 * 1000);
                MI_ISP_CUS3A_GetISPOutImageCount(ispDevId, ispChn, &u32isp_out_image_count);
            } while ((u32isp_out_image_count < 2) && (--u32timeout > 0));
            IQSERVER_INFO(1545, "sensor raw image count:%d, time:%d ms.\n", u32isp_out_image_count, (100 - u32timeout) * 10);

            tisp_out_image.u32enable = 0;
            MI_ISP_CUS3A_EnableISPOutImage(ispDevId, ispChn, &tisp_out_image);
        }

        if (iqsvr_buff_array.buff.pAddr == NULL)
        {
            iqsvr_buff_array.buff.pAddr = virt_addr;
            iqsvr_buff_array.buff.u32Size = buffersize;
            iqsvr_buff_array.buff.u32ContentSize = buffersize;
            iqsvr_buff_array.reserved = u32MiuAddr;
            iqsvr_buff_array.type = 2;
        }
        else
        {
            MI_IQSERVER_BuffArray_t *p = malloc(sizeof(MI_IQSERVER_BuffArray_t));
            if (p == NULL)
            {
                IQSERVER_ERR(1564, "malloc size:%d buff failed\n", sizeof(MI_IQSERVER_BuffArray_t));
                MI_IQSERVER_FreeDmaBuffer(NULL, u32MiuAddr, virt_addr, buffersize);
                break;
            }

            p->next = NULL;
            p->back = NULL;
            p->buff.pAddr = virt_addr;
            p->buff.u32Size = buffersize;
            p->buff.u32ContentSize = buffersize;
            p->reserved = u32MiuAddr;
            p->type = 2;
            ptail->next = p;
            p->back = ptail;
            ptail = p;
        }

        nFrameCount++;
        if ((nMaxFrameCount != 0) && (nFrameCount >= nMaxFrameCount))
        {
            break;
        }
    }

    return ret;
}

static inline MI_S32 MI_IQSERVER_GetRawStreamCommon(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 ret = MI_SUCCESS;
    MI_U32 u32VifDevice = 0;
    MI_U32 u32VifGroupId = 0;
    MI_SYS_BindType_e bindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    MI_SYS_ChnPort_t stDestChnPort;
    MI_SYS_ChnPort_t stSrcChnPort;

    memset(&stDestChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));

    stDestChnPort.eModId = E_MI_MODULE_ID_ISP;
    stDestChnPort.u32DevId = ispDevId;
    stDestChnPort.u32ChnId = ispChn;

    ret = MI_SYS_GetBindbyDest(0, &stDestChnPort, &stSrcChnPort, &bindType);
    if (ret != MI_SUCCESS)
    {
        IQSERVER_ERR(1614, "get isp module bind type error:%0x!\n", ret);
        return ret;
    }

    if (MI_SUCCESS != MI_IQSERVER_GetVifBySensorPadID(g_sensorPad, &u32VifDevice, &u32VifGroupId))
    {
        IQSERVER_ERR(1620, "vif device not enable \n");
        return ret;
    }

    if (stSrcChnPort.u32DevId != u32VifDevice)
    {
        IQSERVER_ERR(1626, "vif device not match \n");
        return ret;
    }

    vifIdleDev = stSrcChnPort.u32DevId;
    vifIdleChn = stSrcChnPort.u32ChnId;
    vifGroupId = u32VifGroupId;

    IQSERVER_INFO(1634, "isp input port bindType is %d, source mod is %d, dev is %d, channel is %d\n", bindType, stSrcChnPort.eModId, stSrcChnPort.u32DevId, stSrcChnPort.u32ChnId);

    if (bindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        ret = MI_IQSERVER_GetSensorRawStreamByWDMA(ispDevId, ispChn, pGetBuf);
    }
    else
    {
        ret = MI_IQSERVER_GetSensorRawStream(pGetBuf);
    }

    return ret;
}

int MI_IQSERVER_GetPicture(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf)
{
    int ret = -1;
    int *CmdData = (int *)pCmdBuf->pAddr;
    int CmdLength = CmdLen;

    if (NULL == CmdData || CmdLength < 8 || NULL == pGetBuf->pAddr)
        return -1;

    if (CmdData[0] < IQSERVER_PIC_SCL_OUTPUT || CmdData[0] > IQSERVER_PIC_JPEG)
    {
        IQSERVER_ERR(1660, "Error parameter mode failed \n");
        return -1;
    }

    if (CmdData[0] == IQSERVER_PIC_RAW_DATA)
    {
        ret = MI_IQSERVER_GetRawDataCommon(ispDevId, ispChn, pGetBuf);
    }
    else if (CmdData[0] == IQSERVER_PIC_RAW_STREAM)
    {
        ret = MI_IQSERVER_GetRawStreamCommon(ispDevId, ispChn, pGetBuf);
    }
    else if (CmdData[0] == IQSERVER_PIC_JPEG)
    {
        ret = MI_IQSERVER_GetJpeg(ispDevId, ispChn, pGetBuf);
    }
    else if (CmdData[0] == IQSERVER_PIC_SCL_OUTPUT)
    {
        ret = MI_IQSERVER_GetSCLOutput(ispDevId, ispChn, pGetBuf);
    }
    else if (CmdData[0] == IQSERVER_PIC_ISP_OUTPUT)
    {
        ret = MI_IQSERVER_GetIspOutput(ispDevId, ispChn, pGetBuf);
    }

    return ret;
}

int MI_IQSERVER_DownloadFile(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf)
{
    int ret = -1;
    MI_U16 apiId = *(MI_U16 *)pCmdBuf->pAddr;
    MI_U16 paramNum;
    MI_U32 *paramOffset;
    MI_U8 *paramArray[6];
    int i;
    struct timeval start;
    struct timeval end;
    MI_U32 diff;
    double elapsed_time;

    gettimeofday(&start, NULL);

    if (apiId == IQSERVER_FILE_ISP_API_XML)
    {
        char *pData = NULL;
        MI_S32 data_size;

        ret = IQSERVER_load_xml_data(&pData, &data_size);
        if (ret != -1)
        {
            ret = MI_IQSERVER_CheckBuffSize(pGetBuf, data_size + 8);
            if (ret != -1)
            {
                pGetBuf->u32ContentSize = data_size + 8;
                *(MI_U32 *)(pCmdBuf->pAddr + 4) = 0;
                *(MI_U16 *)pGetBuf->pAddr = apiId;
                *(MI_U16 *)(pGetBuf->pAddr + 2) = 1;
                *(MI_U32 *)(pGetBuf->pAddr + 4) = *(MI_U32 *)(pCmdBuf->pAddr + 4);
                memcpy(pGetBuf->pAddr + 8, pData, data_size);
            }

            if (pData)
                free(pData);
        }
        else
        {
            IQSERVER_ERR(1760, "%s not found!\n", "isp_api.xml");
        }
    }

    gettimeofday(&end, NULL);
    diff = 1000000 * (end.tv_sec - start.tv_sec) + end.tv_usec - start.tv_usec;
    IQSERVER_INFO(1773, "ID = %5d, cost time(us) = %7d\n", apiId, diff);

    return ret;
}

static inline MI_S32 GetOneFrame(int srcFd, char *pData, int yuvSize)
{
    off_t current = lseek(srcFd, 0L, SEEK_CUR);
    off_t end = lseek(srcFd, 0L, SEEK_END);

    if ((end - current) == 0 || (end - current) < yuvSize)
    {
        lseek(srcFd, 0, SEEK_SET);
        current = lseek(srcFd, 0, SEEK_CUR);
    }

    lseek(srcFd, current, SEEK_SET);
    if (read(srcFd, pData, yuvSize) == yuvSize)
    {
        return 1;
    }

    return 0;
}

int get_file_size(char *filename)
{
    struct stat statbuf;
    int size = -1;

    if (stat(filename, &statbuf) == 0)
    {
        size = statbuf.st_size;
    }

    return size;
}

void *PutVpeRawDataThread(void *args)
{
    int ubindRet = 0;
    int src_fd;
    time_t stTime = 0;
    MI_U32 frame_size;
    MI_S32 raw_file_size;
    MI_U64 vifSideBandMsg;
    MI_SYS_ChnPort_t stVpeChnInput;
    MI_SYS_ChnPort_t stVifChnOutput;
    MI_SYS_BUF_HANDLE hHandle = 0;
    MI_SYS_BufConf_t stBufConf;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BufInfo_t stVifBufInfo;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stDstChnPort;

    RawInputThreadExist = 1;
    pthread_detach(pthread_self());

    memset(&stVpeChnInput, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stVifChnOutput, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stBufConf, 0, sizeof(MI_SYS_BufConf_t));
    memset(&stBufInfo, 0, sizeof(MI_SYS_BufInfo_t));
    memset(&stVifBufInfo, 0, sizeof(MI_SYS_BufInfo_t));
    memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stDstChnPort, 0, sizeof(MI_SYS_ChnPort_t));

    src_fd = open(RAW_DATA_FILE, O_RDONLY);
    if (src_fd < 0)
    {
        IQSERVER_ERR(1845, "open %s fail!\n", RAW_DATA_FILE);
        goto EXIT;
    }

    raw_file_size = get_file_size(RAW_DATA_FILE);
    if (raw_file_size < 0)
    {
        IQSERVER_ERR(1852, "get raw file size fail.\n");
        goto EXIT;
    }

    stVifChnOutput.eModId = E_MI_MODULE_ID_VIF;
    stVifChnOutput.u32DevId = 0;
    stVifChnOutput.u32ChnId = 0;
    stVifChnOutput.u32PortId = 0;

    stVpeChnInput.eModId = E_MI_MODULE_ID_ISP;
    stVpeChnInput.u32DevId = 0;
    stVpeChnInput.u32ChnId = g_ispChn;
    stVpeChnInput.u32PortId = 0;

    MI_ISP_ChnParam_t stChannelIspParam;
    memset(&stChannelIspParam, 0, sizeof(MI_ISP_ChnParam_t));
    MI_ISP_GetChnParam(0, g_ispChn, &stChannelIspParam);

    stBufConf.eBufType = E_MI_SYS_BUFDATA_FRAME;
    stBufConf.u64TargetPts = time(&stTime);
    stBufConf.stFrameCfg.eFormat = raw_info.u32PixelFormat;
    stBufConf.stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
    stBufConf.stFrameCfg.u16Width = raw_info.u32PicWidth;
    if (stChannelIspParam.eHDRType != E_MI_ISP_HDR_TYPE_OFF)
    {
        IQSERVER_INFO(1880, "hdr type is %d\n", stChannelIspParam.eHDRType);
        stBufConf.stFrameCfg.u16Height = raw_info.u32PicHeight * 2;
    }
    else
    {
        stBufConf.stFrameCfg.u16Height = raw_info.u32PicHeight;
    }

    stSrcChnPort.eModId = E_MI_MODULE_ID_VIF;
    stSrcChnPort.u32DevId = 0;
    stSrcChnPort.u32ChnId = 0;
    stSrcChnPort.u32PortId = 0;

    stDstChnPort.eModId = E_MI_MODULE_ID_ISP;
    stDstChnPort.u32DevId = 0;
    stDstChnPort.u32ChnId = g_ispChn;
    stDstChnPort.u32PortId = 0;

    ubindRet = MI_SYS_UnBindChnPort(0, &stSrcChnPort, &stDstChnPort);

    MI_SYS_SetChnOutputPortDepth(0, &stVifChnOutput, 1, 4);

    while (!bExitRawInput)
    {
        vifSideBandMsg = 0;

        if (MI_SUCCESS == MI_SYS_ChnOutputPortGetBuf(&stVifChnOutput, &stVifBufInfo, &hHandle))
        {
            MI_SYS_ChnOutputPortPutBuf(hHandle);
            vifSideBandMsg = stVifBufInfo.u64SidebandMsg;
        }

        if (MI_SUCCESS == MI_SYS_ChnInputPortGetBuf(&stVpeChnInput, &stBufConf, &stBufInfo, &hHandle, 0))
        {
            if (vifSideBandMsg)
            {
                stBufInfo.u64SidebandMsg = vifSideBandMsg;
            }

            frame_size = stBufInfo.stFrameData.u32BufSize;
            if (raw_file_size % frame_size != 0)
            {
                IQSERVER_ERR(1923, "raw data file size not match frame size.\n");
                MI_SYS_ChnInputPortPutBuf(hHandle, &stBufInfo, TRUE);
                break;
            }

            if (1 == GetOneFrame(src_fd, stBufInfo.stFrameData.pVirAddr[0], frame_size))
            {
                MI_SYS_ChnInputPortPutBuf(hHandle, &stBufInfo, FALSE);
            }
            else
            {
                IQSERVER_INFO(1933, "get frame fail, Drop \n");
                MI_SYS_ChnInputPortPutBuf(hHandle, &stBufInfo, TRUE);
            }
        }

        usleep(30 * 1000);
    }

EXIT:
    close(src_fd);
    remove(RAW_DATA_FILE);

    RawInputThreadExist = 0;

    if (ubindRet == MI_SUCCESS)
    {
        MI_SYS_BindChnPort(0, &stSrcChnPort, &stDstChnPort, 30, 30);
    }

    pthread_exit(NULL);
}

static inline MI_S32 ProcessRawData()
{
    if (RawInputThreadExist == 0)
    {
        pthread_create(&threadVpeInput, NULL, PutVpeRawDataThread, NULL);
    }

    return MI_SUCCESS;
}

int MI_IQSERVER_UploadFile(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf)
{
    int ret = -1;
    MI_U16 data_type = *(MI_U16 *)pCmdBuf->pAddr;
    MI_U32 length = *(MI_U32 *)(pCmdBuf->pAddr + 4);

    MI_U32 file_size = get_file_size(RAW_DATA_FILE);
    if (length != file_size)
    {
        IQSERVER_ERR(1974, "data length(%d) is not equal to buff content size(%d)\n", length, file_size);
        return -1;
    }

    if (data_type == IQSERVER_FILE_RAW_DATA)
    {
        ret = ProcessRawData();
    }

    return ret;
}

int MI_IQSERVER_GetApi(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf, MI_IQSERVER_Buff_t *pISPBuf)
{
    int ret = -1;
    MI_U16 apiId;
    MI_U16 paramNum;
    MI_U32 paramOffset[6];
    struct timeval start;
    struct timeval end;
    MI_U32 diff;
    double elapsed_time;

    if (NULL == pCmdBuf || NULL == pGetBuf || NULL == pISPBuf)
    {
        IQSERVER_ERR(2033, "null point, pCmdBuf = %p, pGetBuf = %p, pISPBuf = %p\n", pCmdBuf, pGetBuf, pISPBuf);
        return -1;
    }

    if (NULL == pCmdBuf->pAddr || CmdLen < 2 || NULL == pGetBuf->pAddr || NULL == pISPBuf->pAddr)
    {
        IQSERVER_ERR(2039, "param error cmdlen = %d CmdBuf = %p GetBuf = %p, ISPBuf = %p\n", CmdLen, pCmdBuf->pAddr, pGetBuf->pAddr, pISPBuf->pAddr);
        return -1;
    }

    apiId = *(MI_U16 *)pCmdBuf->pAddr;

    /* This "get" takes the address where the ISP writes the picture, and the buffer holds what the client sent before. */
    if (apiId == ID_API_CUS_ENABLE_ISP_OUT_IMAGE)
    {
        IQSERVER_ERR(2039, "APIID:%d is not for a client\n", apiId);
        return -1;
    }

    gettimeofday(&start, NULL);

    MI_U32 apiLen;
    ret = MI_ISP_GET_ALL(ispDevId, ispChn, apiId, &apiLen, pISPBuf->pAddr);

    if (ret == MI_SUCCESS)
    {
        pGetBuf->u32ContentSize = apiLen + 8;
        *(MI_U16 *)pGetBuf->pAddr = apiId;
        *(MI_U16 *)(pGetBuf->pAddr + 2) = 1;
        *(MI_U32 *)(pGetBuf->pAddr + 4) = 0;
        memcpy(pGetBuf->pAddr + 8, pISPBuf->pAddr, apiLen);
    }

    switch (apiId)
    {
        case ID_API_MAINTOOL_BYPASS:
        {
            if (CmdLen < 4)
            {
                IQSERVER_ERR(2076, "param error cmdlen = %d\n", CmdLen);
                ret = -1;
                break;
            }

            MI_ISP_API_BYPASS_TYPE_t *stParam = (MI_ISP_API_BYPASS_TYPE_t *)pISPBuf->pAddr;
            paramNum = *(MI_U16 *)(pCmdBuf->pAddr + 2);
            if (CmdLen < 8 + (MI_U32)paramNum * 4)
            {
                IQSERVER_ERR(2076, "param error cmdlen = %d\n", CmdLen);
                ret = -1;
                break;
            }
            stParam->bEnable = SS_BYPASS_OFF;
            stParam->eAPIIndex = *(MI_U32 *)(pCmdBuf->pAddr + 4 + paramNum * 4);
            ret = MI_ISP_IQ_GetAPIBypassMode(ispDevId, ispChn, stParam);

            pGetBuf->u32ContentSize = (paramNum + 2) * 4;
            *(MI_U16 *)pGetBuf->pAddr = apiId;
            *(MI_U16 *)(pGetBuf->pAddr + 2) = paramNum;
            *(MI_U32 *)(pGetBuf->pAddr + 4) = 0;
            *(MI_U32 *)(pGetBuf->pAddr + 8) = stParam->bEnable;
            break;
        }
        case ID_API_COMMON_I2C_ACCESS:
        case ID_API_PLUGIN_I2C_ACCESS:
        case ID_API_CUS_I2C_ACCESS:
        {
            CusSensorI2cParam_t *stParam = (CusSensorI2cParam_t *)pISPBuf->pAddr;

            paramNum = *(MI_U16 *)(pCmdBuf->pAddr + 2);
            if (CmdLen < 28 + (MI_U32)paramNum * 4)
            {
                IQSERVER_ERR(2039, "param error cmdlen = %d\n", CmdLen);
                ret = -1;
                break;
            }
            stParam->u32SlaveAddr = *(MI_U32 *)(pCmdBuf->pAddr + 4 + paramNum * 4);
            stParam->u32RegLen = *(MI_U32 *)(pCmdBuf->pAddr + 8 + paramNum * 4);
            stParam->u32DataLen = *(MI_U32 *)(pCmdBuf->pAddr + 12 + paramNum * 4);
            stParam->u32I2cSpeed = *(MI_U32 *)(pCmdBuf->pAddr + 16 + paramNum * 4);
            stParam->u32Reg = *(MI_U32 *)(pCmdBuf->pAddr + 20 + paramNum * 4);
            stParam->u32Data = *(MI_U32 *)(pCmdBuf->pAddr + 24 + paramNum * 4);

            ret = MI_ISP_ReadSensorData(ispDevId, ispChn, stParam);

            pGetBuf->u32ContentSize = 12;
            *(MI_U16 *)pGetBuf->pAddr = apiId;
            *(MI_U16 *)(pGetBuf->pAddr + 2) = 1;
            *(MI_U32 *)(pGetBuf->pAddr + 4) = 0;
            *(MI_U32 *)(pGetBuf->pAddr + 8) = stParam->u32Data;
            break;
        }
        case ID_API_COMMON_CHANNEL_ID:
        {
            MI_ISP_API_CHANNEL_ID_TYPE_t *stParam = (MI_ISP_API_CHANNEL_ID_TYPE_t *)pISPBuf->pAddr;

            stParam->u32ChannelID = ispChn;

            pGetBuf->u32ContentSize = 12;
            *(MI_U16 *)pGetBuf->pAddr = apiId;
            *(MI_U16 *)(pGetBuf->pAddr + 2) = 1;
            *(MI_U32 *)(pGetBuf->pAddr + 4) = 0;
            *(MI_U32 *)(pGetBuf->pAddr + 8) = stParam->u32ChannelID;
            ret = MI_SUCCESS;
            break;
        }
        case ID_API_COMMON_FileID:
        {
            FILE *fp = NULL;
            char buffer[1024] = {0};

            fp = fopen("/sys/devices/soc0/machine", "r");
            if (fp == NULL)
            {
                ret = -1;
                break;
            }

            size_t bytes_read = fread(buffer, 1, sizeof(buffer), fp);
            if (bytes_read == 0 || bytes_read == sizeof(buffer))
            {
                ret = -1;
            }
            else
            {
                MI_U32 file_id = 0;
                char *match = NULL;
                char platform[32] = {0};
                char chipname[32] = {0};

                buffer[bytes_read] = '\0';
                match = strstr(buffer, "INFINITY");
                if (match == NULL)
                {
                    match = strstr(buffer, "MERCURY");
                    if (match == NULL)
                    {
                        match = strstr(buffer, "PIONEER");
                    }
                }

                sscanf(match, "%s %s", chipname, platform);
                printf("%s %s\n", chipname, platform);

                if (0 == strcmp("INFINITY", chipname))
                    file_id = ID_CHIP_I1;

                if (0 == strcmp("INFINITY3", chipname))
                    file_id = ID_CHIP_I3;

                if (0 == strcmp("INFINITY2", chipname))
                    file_id = ID_CHIP_I2;

                if (0 == strcmp("INFINITY5", chipname))
                    file_id = ID_CHIP_I5;

                if (0 == strcmp("INFINITY6", chipname))
                    file_id = ID_CHIP_I6;

                if (0 == strcmp("INFINITY6E", chipname))
                    file_id = ID_CHIP_I6E;

                if (0 == strcmp("INFINITY6B0", chipname))
                    file_id = ID_CHIP_I6B0;

                if (0 == strcmp("MERCURY6", chipname))
                    file_id = ID_CHIP_M6;

                if (0 == strcmp("PIONEER3", chipname))
                    file_id = ID_CHIP_P3;

                pGetBuf->u32ContentSize = 12;
                *(MI_U16 *)pGetBuf->pAddr = apiId;
                *(MI_U16 *)(pGetBuf->pAddr + 2) = 1;
                *(MI_U32 *)(pGetBuf->pAddr + 4) = 0;
                *(MI_U32 *)(pGetBuf->pAddr + 8) = file_id;
                ret = MI_SUCCESS;
            }

            fclose(fp);
            break;
        }
        case ID_API_MAINTOOL_QUERY_SENSOR_INFO:
        {
            MI_U32 bayerId = 0;
            MI_U32 pixlPrecision = 0;
            MI_U32 u32VifDevId = 0;
            MI_IQSERVER_SensorInfo_t sensorinfo;
            MI_VIF_OutputPortAttr_t stVifOutputPortAttr;

            memset(&stVifOutputPortAttr, 0, sizeof(MI_VIF_OutputPortAttr_t));
            memset(&sensorinfo, 0, sizeof(MI_IQSERVER_SensorInfo_t));
            if (MI_SUCCESS != MI_IQSERVER_GetVifBySensorPadID(g_sensorPad, &u32VifDevId, NULL))
            {
                ret = -1;
                IQSERVER_ERR(2268, "can't vif device by %d sensorpad.\n", g_sensorPad);
                break;
            }

            if (MI_SUCCESS != MI_VIF_GetOutputPortAttr(u32VifDevId, 0, &stVifOutputPortAttr))
                break;

            if (MI_SUCCESS != MI_IQSERVER_GetBayerIdAndPixPrecision(stVifOutputPortAttr.ePixFormat, &bayerId, &pixlPrecision))
                break;

            ret = MI_SUCCESS;
            sensorinfo.width = stVifOutputPortAttr.stDestSize.u16Width;
            sensorinfo.height = stVifOutputPortAttr.stDestSize.u16Height;
            sensorinfo.bayer_id = bayerId;
            sensorinfo.precision = pixlPrecision;

            pGetBuf->u32ContentSize = 8 + sizeof(MI_IQSERVER_SensorInfo_t);
            *(MI_U16 *)pGetBuf->pAddr = apiId;
            *(MI_U16 *)(pGetBuf->pAddr + 2) = 1;
            *(MI_U32 *)(pGetBuf->pAddr + 4) = 0;
            memcpy(pGetBuf->pAddr + 8, &sensorinfo, sizeof(MI_IQSERVER_SensorInfo_t));
            IQSERVER_INFO(2288, "size:%3d, width:%4u, height:%4u, bayer_id:%2d, precision:%2d\n", sizeof(MI_IQSERVER_SensorInfo_t), sensorinfo.width, sensorinfo.height, sensorinfo.bayer_id, sensorinfo.precision);
            break;
        }
        case ID_API_MAINTOOL_IQ_INDEX:
            break;
        case ID_API_VIDEO_CHANNEL_ID:
        {
            MI_ISP_API_CHANNEL_ID_TYPE_t *stParam = (MI_ISP_API_CHANNEL_ID_TYPE_t *)pISPBuf->pAddr;

            stParam->u32ChannelID = g_vencChn;

            pGetBuf->u32ContentSize = 12;
            *(MI_U16 *)pGetBuf->pAddr = apiId;
            *(MI_U16 *)(pGetBuf->pAddr + 2) = 1;
            *(MI_U32 *)(pGetBuf->pAddr + 4) = 0;
            *(MI_U32 *)(pGetBuf->pAddr + 8) = stParam->u32ChannelID;
            ret = MI_SUCCESS;
            break;
        }
        case ID_API_COMMON_SENSOR_ID:
        {
            MI_U32 *stParam = (MI_U32 *)pISPBuf->pAddr;

            *stParam = g_sensorPad;

            pGetBuf->u32ContentSize = 12;
            *(MI_U16 *)pGetBuf->pAddr = apiId;
            *(MI_U16 *)(pGetBuf->pAddr + 2) = 1;
            *(MI_U32 *)(pGetBuf->pAddr + 4) = 0;
            *(MI_U32 *)(pGetBuf->pAddr + 8) = *stParam;
            ret = MI_SUCCESS;
            break;
        }
        case ID_API_VIDEO_RATE_CONTROL_ATTR:
        {
            MI_VENC_ChnAttr_t stVencChnAttr;

            memset(&stVencChnAttr, 0, sizeof(MI_VENC_ChnAttr_t));
            if (MI_SUCCESS == MI_VENC_GetChnAttr(0, g_vencChn, &stVencChnAttr))
            {
                pGetBuf->u32ContentSize = 8 + sizeof(MI_VENC_RcAttr_t);
                *(MI_U16 *)pGetBuf->pAddr = apiId;
                *(MI_U16 *)(pGetBuf->pAddr + 2) = 1;
                *(MI_U32 *)(pGetBuf->pAddr + 4) = 0;
                memcpy(pGetBuf->pAddr + 8, &stVencChnAttr.stRcAttr, sizeof(MI_VENC_RcAttr_t));
                ret = MI_SUCCESS;
            }
            break;
        }
        case ID_API_VIDEO_RATE_CONTROL_PARAM:
        {
            MI_VENC_RcParam_t stRcParam;

            memset(&stRcParam, 0, sizeof(MI_VENC_RcParam_t));
            if (MI_SUCCESS == MI_VENC_GetRcParam(0, g_vencChn, &stRcParam))
            {
                pGetBuf->u32ContentSize = 8 + sizeof(MI_VENC_RcParam_t);
                *(MI_U16 *)pGetBuf->pAddr = apiId;
                *(MI_U16 *)(pGetBuf->pAddr + 2) = 1;
                *(MI_U32 *)(pGetBuf->pAddr + 4) = 0;
                memcpy(pGetBuf->pAddr + 8, &stRcParam, sizeof(MI_VENC_RcParam_t));
                ret = MI_SUCCESS;
            }
            break;
        }
        case ID_API_COMMON_DEVICE_ID:
        {
            MI_ISP_API_DEVICE_ID_TYPE_t *stParam = (MI_ISP_API_DEVICE_ID_TYPE_t *)pISPBuf->pAddr;

            stParam->u32DeviceID = ispDevId;

            pGetBuf->u32ContentSize = 12;
            *(MI_U16 *)pGetBuf->pAddr = apiId;
            *(MI_U16 *)(pGetBuf->pAddr + 2) = 1;
            *(MI_U32 *)(pGetBuf->pAddr + 4) = 0;
            *(MI_U32 *)(pGetBuf->pAddr + 8) = stParam->u32DeviceID;
            ret = MI_SUCCESS;
            break;
        }
        case ID_API_COMMON_IMAGE_RESOLUTION_ID:
        {
            MI_IQSERVER_ImageInfo_t image_info;
            MI_U32 image_type;

            memset(&image_info, 0, sizeof(MI_IQSERVER_ImageInfo_t));
            paramNum = *(MI_U16 *)(pCmdBuf->pAddr + 2);
            image_type = *(MI_U32 *)(pCmdBuf->pAddr + 4 + paramNum * 4);

            ret = MI_IQSERVER_GetResolution(image_type, &image_info);
            if (ret == MI_SUCCESS)
            {
                pGetBuf->u32ContentSize = 8 + sizeof(MI_IQSERVER_ImageInfo_t);
                *(MI_U16 *)pGetBuf->pAddr = apiId;
                *(MI_U16 *)(pGetBuf->pAddr + 2) = 1;
                *(MI_U32 *)(pGetBuf->pAddr + 4) = 0;
                memcpy(pGetBuf->pAddr + 8, &image_info, sizeof(MI_IQSERVER_ImageInfo_t));
                IQSERVER_INFO(2423, "width:%4u, height:%4u\n", image_info.width, image_info.height);
            }
            break;
        }
        default:
            break;
    }

    gettimeofday(&end, NULL);
    diff = 1000000 * (end.tv_sec - start.tv_sec) + end.tv_usec - start.tv_usec;
    IQSERVER_INFO(2454, "ID = %5d, cost time(us) = %7d\n", apiId, diff);

    return ret;
}

MI_S32 findSubIndexOf(MI_U8 *source, MI_U8 prefix, MI_U8 match, MI_U32 len)
{
    MI_U32 i, j;
    MI_U8 found;

    if (source == NULL)
    {
        return -1;
    }

    MI_U32 search_limit = len - 10;
    for (i = 0; i < search_limit; i++)
    {
        found = 1;
        for (j = 0; j < 10; j += 2)
        {
            if (source[i + j] != prefix || source[i + j + 1] != match)
            {
                found = 0;
                break;
            }
        }

        if (found)
        {
            return i;
        }
    }

    return -1;
}

void strim_special_character(MI_U8 *str, MI_U8 match, MI_U32 *data_len)
{
    MI_U32 i, j;

    if (str == NULL)
    {
        return;
    }

    MI_U32 len = *data_len;
    for (i = 0, j = 0; i < len; i++, j++)
    {
        if (str[i] == '~' && str[i + 1] == match)
        {
            str[j] = match;
            i++;
        }
        else
        {
            str[j] = str[i];
        }
    }

    *data_len = j;
}

int MI_IQSERVER_SetApi(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pISPBuf)
{
    int ret = -1;
    MI_U16 apiId;
    MI_U16 paramNum;
    MI_U32 *paramOffset;
    MI_U8 *paramArray[6] = {NULL};
    int i;
    int bitSize = 0;
    int rcAttrSize = 0;
    struct timeval start;
    struct timeval end;
    MI_U32 diff;
    double elapsed_time;

    if (NULL == pCmdBuf->pAddr || CmdLen < 4 || NULL == pISPBuf->pAddr)
    {
        IQSERVER_ERR(2545, "param error cmdlen=%d\n", CmdLen);
        return -1;
    }

    if (ISUartThreadRuning)
    {
        if (-1 != findSubIndexOf(pCmdBuf->pAddr, '~', '2', CmdLen))
        {
            strim_special_character(pCmdBuf->pAddr, '2', &CmdLen);
        }

        if (-1 != findSubIndexOf(pCmdBuf->pAddr, '~', '1', CmdLen))
        {
            strim_special_character(pCmdBuf->pAddr, '1', &CmdLen);
        }
    }

    apiId = *(MI_U16 *)pCmdBuf->pAddr;
    paramNum = *(MI_U16 *)(pCmdBuf->pAddr + 2);
    paramOffset = (MI_U32 *)(pCmdBuf->pAddr + 4);

    if (paramNum > 6 || (paramNum + 1) * 4 > CmdLen)
    {
        IQSERVER_ERR(2545, "param error cmdlen=%d\n", CmdLen);
        return -1;
    }

    for (i = 0; i < paramNum; i++)
    {
        if (paramOffset[i] > pCmdBuf->u32ContentSize - (paramNum + 1) * 4)
        {
            IQSERVER_ERR(2545, "param error cmdlen=%d\n", CmdLen);
            return -1;
        }
        paramArray[i] = pCmdBuf->pAddr + (paramNum + 1) * 4 + paramOffset[i];
    }

    if (paramNum)
    {
        if (pCmdBuf->u32ContentSize - (paramArray[0] - pCmdBuf->pAddr) > pISPBuf->u32Size)
        {
            IQSERVER_ERR(2545, "param error cmdlen=%d\n", CmdLen);
            return -1;
        }
        memcpy(pISPBuf->pAddr, paramArray[0], pCmdBuf->u32ContentSize - (paramArray[0] - pCmdBuf->pAddr));
    }

    gettimeofday(&start, NULL);

    if (NULL == paramArray[0])
    {
        IQSERVER_ERR(2602, "error param \n");
        return -1;
    }

    MI_U32 apiLen = CmdLen - (paramNum + 1) * 4;
    ret = MI_ISP_SET_ALL(ispDevId, ispChn, apiId, apiLen, pISPBuf->pAddr);

    switch (apiId)
    {
        case ID_API_MAINTOOL_BYPASS:
            if (CmdLen == (paramNum + 1) * 4 + sizeof(MI_ISP_API_BYPASS_TYPE_t))
            {
                MI_ISP_API_BYPASS_TYPE_t *stParam = (MI_ISP_API_BYPASS_TYPE_t *)pISPBuf->pAddr;
                stParam->bEnable = *(MI_U32 *)(pCmdBuf->pAddr + (paramNum + 1) * 4 + 4);
                stParam->eAPIIndex = *(MI_U32 *)(pCmdBuf->pAddr + (paramNum + 1) * 4);
                ret = MI_ISP_IQ_SetAPIBypassMode(ispDevId, ispChn, stParam);
            }
            else
            {
                IQSERVER_ERR(2615, "APIID:%d error param \n", apiId);
                ret = -1;
            }
            break;
        case ID_API_COMMON_I2C_ACCESS:
        case ID_API_PLUGIN_I2C_ACCESS:
        case ID_API_CUS_I2C_ACCESS:
            if (paramArray[0] && paramArray[1] && paramArray[2] && paramArray[3]
                && paramArray[4] && paramArray[5] && (CmdLen == (paramNum + 1) * 4 + sizeof(CusSensorI2cParam_t)))
            {
                CusSensorI2cParam_t *stParam = (CusSensorI2cParam_t *)pISPBuf->pAddr;
                IQSERVER_INFO(2641, "------> ID_API_PLUGIN_I2C_ACCESS = 0x%08X, 0x%08X, 0x%08X, 0x%08X, 0x%08X, 0x%08X\n", stParam->u32SlaveAddr, stParam->u32RegLen, stParam->u32DataLen, stParam->u32I2cSpeed, stParam->u32Reg, stParam->u32Data);
                ret = MI_ISP_WriteSensorData(ispDevId, ispChn, stParam);
            }
            else
            {
                IQSERVER_ERR(2635, "APIID : %d error param \n", apiId);
                ret = -1;
            }
            break;
        case ID_API_COMMON_CHANNEL_ID:
            if (CmdLen == (paramNum + 1) * 4 + sizeof(MI_U32))
            {
                g_ispChn = *(MI_U32 *)(pCmdBuf->pAddr + (paramNum + 1) * 4);
                IQSERVER_INFO(2663, "APIID = %04d - Current Channel information = %d\n", apiId, g_ispChn);
                ret = MI_SUCCESS;
            }
            else
            {
                IQSERVER_ERR(2657, "APIID:%d error param \n", apiId);
                ret = -1;
            }
            break;
        case ID_API_VIDEO_CHANNEL_ID:
            if (CmdLen == (paramNum + 1) * 4 + sizeof(MI_U32))
            {
                g_vencChn = *(MI_S32 *)(pCmdBuf->pAddr + (paramNum + 1) * 4);
                IQSERVER_INFO(2678, "APIID = %04d - Current Venc Channel information = %d\n", apiId, g_vencChn);
                ret = MI_SUCCESS;
            }
            else
            {
                IQSERVER_ERR(2672, "APIID:%d error param \n", apiId);
                ret = -1;
            }
            break;
        case ID_API_RAW_DATA_INFO:
            if (CmdLen == (paramNum + 1) * 4 + sizeof(RawDataInfo_t))
            {
                MI_SYS_ChnPort_t stDestChnPort;
                MI_SYS_ChnPort_t stSrcChnPort;
                MI_SYS_BindType_e bindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;

                memset(&stDestChnPort, 0, sizeof(MI_SYS_ChnPort_t));
                memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));
                stDestChnPort.eModId = E_MI_MODULE_ID_ISP;
                stDestChnPort.u32DevId = ispDevId;
                stDestChnPort.u32ChnId = ispChn;

                ret = MI_SYS_GetBindbyDest(0, &stDestChnPort, &stSrcChnPort, &bindType);
                if (ret != MI_SUCCESS)
                {
                    IQSERVER_ERR(2706, "get isp module bind type error:%0x!\n", ret);
                    ret = -1;
                    break;
                }

                if (bindType == E_MI_SYS_BIND_TYPE_REALTIME)
                {
                    IQSERVER_WARN(2713, "realtime not support inject raw data!\n");
                    ret = -1;
                }
                else
                {
                    RawDataInfo_t *pRawData = (RawDataInfo_t *)pISPBuf->pAddr;
                    raw_info.u32PicWidth = pRawData->u32PicWidth;
                    raw_info.u32PicHeight = pRawData->u32PicHeight;
                    raw_info.u32PixelFormat = pRawData->u32PixelFormat;
                    IQSERVER_INFO(2723, "raw image width is %d, height is %d, format is %d\n", raw_info.u32PicWidth, raw_info.u32PicHeight, raw_info.u32PixelFormat);
                }
            }
            else
            {
                IQSERVER_ERR(2687, "APIID:%d param error!\n", apiId);
                ret = -1;
            }
            break;
        case ID_API_RAW_DATA_INJECT_SWITCH:
            if (CmdLen == (paramNum + 1) * 4 + sizeof(MI_U32))
            {
                MI_U32 on_off;

                on_off = *(MI_U32 *)(pCmdBuf->pAddr + (paramNum + 1) * 4);
                IQSERVER_INFO(2740, "raw data switch is %d\n", on_off);
                if (on_off)
                {
                    bExitRawInput = FALSE;
                }
                else
                {
                    bExitRawInput = TRUE;
                }
                ret = MI_SUCCESS;
            }
            else
            {
                IQSERVER_ERR(2733, "APIID:%d error param \n", apiId);
                ret = -1;
            }
            break;
        case ID_API_COMMON_DEVICE_ID:
            if (CmdLen == (paramNum + 1) * 4 + sizeof(MI_U32))
            {
                g_ispDev = *(MI_U32 *)(pCmdBuf->pAddr + (paramNum + 1) * 4);
                IQSERVER_INFO(2764, "APIID = %04d - Current Device information = %d\n", apiId, g_ispDev);
                ret = MI_SUCCESS;
            }
            else
            {
                IQSERVER_ERR(2758, "APIID:%d error param \n", apiId);
                ret = -1;
            }
            break;
        case ID_API_RAW_DATA_COUNT:
            if (CmdLen == (paramNum + 1) * 4 + sizeof(MI_U32))
            {
                MI_U32 nFrameCount;

                nFrameCount = *(MI_U32 *)(pCmdBuf->pAddr + (paramNum + 1) * 4);
                g_rawCount = nFrameCount;
                IQSERVER_INFO(2781, "frame count of raw is %d\n", g_rawCount);
                ret = MI_SUCCESS;
            }
            else
            {
                IQSERVER_ERR(2773, "APIID:%d error param \n", apiId);
                ret = -1;
            }
            break;
        case ID_API_COMMON_SENSOR_ID:
            if (CmdLen == (paramNum + 1) * 4 + sizeof(MI_U32))
            {
                g_sensorPad = *(MI_U32 *)(pCmdBuf->pAddr + (paramNum + 1) * 4);
                IQSERVER_INFO(2796, "SensorPad ID is %d\n", g_sensorPad);
                ret = MI_SUCCESS;
            }
            else
            {
                IQSERVER_ERR(2790, "APIID:%d error param \n", apiId);
                ret = -1;
            }
            break;
        case ID_API_VIDEO_RATE_CONTROL_ATTR:
        {
            MI_VENC_ChnAttr_t stVencChnAttr;
            MI_VENC_RcAttr_t *pRcAttr = (MI_VENC_RcAttr_t *)pISPBuf->pAddr;

            if (MI_SUCCESS == MI_VENC_GetChnAttr(0, g_vencChn, &stVencChnAttr))
            {
                stVencChnAttr.stRcAttr.eRcMode = pRcAttr->eRcMode;
                switch (stVencChnAttr.stRcAttr.eRcMode)
                {
                    case E_MI_VENC_RC_MODE_H264CBR:
                    case E_MI_VENC_RC_MODE_H265CBR:
                        bitSize = sizeof(MI_VENC_AttrH264Cbr_t);
                        break;
                    case E_MI_VENC_RC_MODE_H264VBR:
                    case E_MI_VENC_RC_MODE_H265VBR:
                        bitSize = sizeof(MI_VENC_AttrH264Vbr_t);
                        break;
                    case E_MI_VENC_RC_MODE_H264FIXQP:
                    case E_MI_VENC_RC_MODE_H265FIXQP:
                        bitSize = sizeof(MI_VENC_AttrH264FixQp_t);
                        break;
                    case E_MI_VENC_RC_MODE_H264AVBR:
                    case E_MI_VENC_RC_MODE_H265AVBR:
                        bitSize = sizeof(MI_VENC_AttrH264Avbr_t);
                        break;
                    default:
                        IQSERVER_INFO(2845, "not support %d type!\n", stVencChnAttr.stRcAttr.eRcMode);
                        bitSize = 0;
                        break;
                }

                if (CmdLen == (paramNum + 1) * 4 + 8 + bitSize)
                {
                    memcpy(&stVencChnAttr.stRcAttr, pRcAttr, sizeof(MI_VENC_RcAttr_t));
                    ret = MI_VENC_SetChnAttr(0, g_vencChn, &stVencChnAttr);
                }
                else
                {
                    IQSERVER_ERR(2856, "para len err, cmd len is %d, bit size is %d\n", CmdLen, bitSize);
                    ret = -1;
                }
            }
            else
            {
                IQSERVER_ERR(2862, "get venc attribute fail!\n");
                ret = -1;
            }
            break;
        }
        case ID_API_VIDEO_RATE_CONTROL_PARAM:
        {
            int RcExtendSize;
            MI_VENC_ChnAttr_t stVencChnAttr;
            MI_VENC_RcParam_t *pRcParam = (MI_VENC_RcParam_t *)pISPBuf->pAddr;

            if (MI_SUCCESS == MI_VENC_GetChnAttr(0, g_vencChn, &stVencChnAttr))
            {
                switch (stVencChnAttr.stRcAttr.eRcMode)
                {
                    case E_MI_VENC_RC_MODE_H264CBR:
                    case E_MI_VENC_RC_MODE_H265CBR:
                        bitSize = sizeof(MI_VENC_ParamH264Cbr_t);
                        break;
                    case E_MI_VENC_RC_MODE_H264VBR:
                    case E_MI_VENC_RC_MODE_H265VBR:
                        bitSize = sizeof(MI_VENC_ParamH264Vbr_t);
                        break;
                    case E_MI_VENC_RC_MODE_H264AVBR:
                    case E_MI_VENC_RC_MODE_H265AVBR:
                        bitSize = sizeof(MI_VENC_ParamH264Avbr_t);
                        break;
                    default:
                        IQSERVER_INFO(2898, "not support %d type!\n", stVencChnAttr.stRcAttr.eRcMode);
                        break;
                }

                if (CmdLen == (paramNum + 1) * 4 + 16 + bitSize)
                {
                    if (pRcParam != NULL)
                    {
                        MI_VENC_SetRcParam(0, g_vencChn, pRcParam);
                        ret = MI_SUCCESS;
                    }
                }
                else
                {
                    IQSERVER_ERR(2914, "para len err, cmd len is %d, bit size is %d\n", CmdLen, bitSize);
                    ret = -1;
                }
            }
            break;
        }
        default:
            break;
    }

    gettimeofday(&end, NULL);
    diff = 1000000 * (end.tv_sec - start.tv_sec) + end.tv_usec - start.tv_usec;
    IQSERVER_INFO(2927, "ID = %5d, cost time(us) = %7d\n", apiId, diff);

    return ret;
}

MI_S32 SendResponseHeader(int Sock, MI_IQSERVER_ResCode_e ResCode, MI_U32 DataLen, MI_IQSERVER_ProtocolType_e ProtocolType)
{
    MI_S32 ret = 0;
    MI_IQSERVER_CmdResponse_t CmdResponse;

    if (Sock <= 0)
        return -1;

    CmdResponse.ResCode = ResCode;
    CmdResponse.DataLen = DataLen;

    switch (ProtocolType)
    {
        case E_MI_IQSERVER_PROTOCOL_NETWORK:
        {
            ret = mst_NoBlock_Send(Sock, (char *)&CmdResponse, sizeof(MI_IQSERVER_CmdResponse_t));
            break;
        }
        case E_MI_IQSERVER_PROTOCOL_UART:
        {
            ret = mst_UartWrite(Sock, (char *)&CmdResponse, sizeof(MI_IQSERVER_CmdResponse_t));
            break;
        }
        default:
            IQSERVER_ERR(2957, "not support %d protocol.", ProtocolType);
            ret = -1;
            break;
    }

    if (ret != sizeof(MI_IQSERVER_CmdResponse_t))
    {
        return -1;
    }

    return 0;
}

MI_S32 SendResponseData(int Sock, MI_U8 *SndBuf, MI_U32 SndLen, MI_IQSERVER_ProtocolType_e ProtocolType)
{
    MI_S32 ret = 0;

    if (Sock <= 0 || SndBuf == NULL || SndLen == 0)
    {
        return -1;
    }

    switch (ProtocolType)
    {
        case E_MI_IQSERVER_PROTOCOL_NETWORK:
        {
            ret = mst_NoBlock_Send(Sock, (char *)SndBuf, SndLen);
            break;
        }
        case E_MI_IQSERVER_PROTOCOL_UART:
        {
            ret = mst_UartWrite(Sock, (char *)SndBuf, SndLen);
            break;
        }
        default:
            IQSERVER_ERR(2991, "not support %d protocol.", ProtocolType);
            ret = -1;
            break;
    }

    if (ret != SndLen)
    {
        printf("[%s][%s][%d][%d]\n", __FILE__, __func__, ret, SndLen);
        return -1;
    }

    return 0;
}

int SendResponseDataArray(int Sock, MI_IQSERVER_BuffArray_t *pBufArray, MI_U32 SndLen)
{
    int length = 0, ret = 0;
    MI_IQSERVER_BuffArray_t *p = NULL;

    if (Sock <= 0 || NULL == pBufArray->buff.pAddr || 0 == SndLen)
    {
        return -1;
    }

    p = pBufArray;
    while (1)
    {
        if (p->type == 0)
        {
            FBD_Execute(p->buff.pAddr, iqsvr_buff.pAddr, sensor_width, sensor_height);
            p->buff.u32ContentSize = sensor_width * sensor_height * 2;
            p->buff.pAddr = iqsvr_buff.pAddr;
        }

        ret = mst_NoBlock_Send(Sock, (char *)p->buff.pAddr, p->buff.u32ContentSize);
        length += ret;
        IQSERVER_INFO(3032, "send buff size:%d\n", ret);
        usleep(1000);

        if (p->next == NULL)
        {
            break;
        }
        p = p->next;
    }

    if (length != SndLen)
    {
        IQSERVER_ERR(3063, "already send length:[%d], total:[%d]\n", length, SndLen);
        return -1;
    }

    return 0;
}

/* Give back the pictures that a command left in iqsvr_buff_array, sent or not, and restore the heap buffer. */
void ReleaseResponseDataArray(MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_IQSERVER_BuffArray_t *pBufArray = &iqsvr_buff_array;
    MI_IQSERVER_BuffArray_t *p = NULL, *pnext = NULL;

    if (pGetBuf->pAddr != (MI_U8 *)pBufArray)
    {
        return;
    }

    for (p = pBufArray; p != NULL; p = pnext)
    {
        pnext = p->next;
        if (pBufArray->type == 0)
        {
            if (p->reserved)
            {
                MI_SYS_ChnOutputPortPutBuf(p->reserved);
            }
        }
        else if (p->buff.pAddr)
        {
            MI_IQSERVER_FreeDmaBuffer(NULL, p->reserved, p->buff.pAddr, p->buff.u32ContentSize);
        }

        if (p != pBufArray)
        {
            free(p);
        }
    }

    memset(pBufArray, 0, sizeof(MI_IQSERVER_BuffArray_t));
    *pGetBuf = iqsvr_buff;
}
