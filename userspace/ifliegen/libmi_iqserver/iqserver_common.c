#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "mi_sys.h"
#include "mi_vif.h"
#include "mi_isp.h"

#include "iqserver_type.h"
#include "iqserver_common.h"

#define ISP_UART_CFG_FILE "/tmp/isp_uart"
#define RAW_DATA_FILE "/tmp/raw_data.raw"
#define RAW_FILE_EXT ".raw"
#define RAW_FILE_NAME_LEN 512
#define RAW_FILE_MAX_NUM 1000
#define RAW_INPUT_FPS 30
#define VIF_DEV_MAX_NUM 8

MI_U32 g_ispDev = 0;
MI_U32 g_ispChn = 0;
MI_U32 g_vencDev = 0;
MI_U32 g_vencChn = 0;
MI_U32 g_sensorPad = 0;
MI_U32 g_expMode = 0;
MI_U32 g_rawCount = 0;
MI_U32 g_rawCompress = 0;
MI_U32 g_protocolType = E_MI_IQSERVER_PROTOCOL_NETWORK;
MI_U8 g_uartIqDebug = 0;
MI_U8 g_rawPutExit = 0;
char g_rawPath[128];
char **gp_rawFileNames = NULL;
MI_U32 g_fileCount = 0;
MI_IQSERVER_ModInfo_t g_sclInfo;
MI_IQSERVER_RawDataInfo_t g_rawInfo;
MI_IQSERVER_ImageInfo_t g_capturePictureInfo;
MI_IQSERVER_RawLocation_e g_rawLocation = E_RAW_LOCATION_PC;
MI_IQSERVER_VifInfo_t g_stVifInfo[IQSERVER_VIF_INFO_NUM];
char g_iqserverDataPath[32] = "/config/iqfile/";

static pthread_t g_threadVpeInput;
static MI_S32 g_rawInputThreadExist = 0;

MI_U8 MI_IQSERVER_GetUartDebugEnable(void)
{
    MI_U8 ret = 0;
    FILE *fd = NULL;
    char buf[256] = {0};
    char section[128] = {0};
    char value[64] = {0};

    fd = fopen(ISP_UART_CFG_FILE, "r");
    if (fd == NULL)
        return 0;

    if (fgets(buf, sizeof(buf), fd))
    {
        ret = sscanf(buf, "%127[^=]=%63s\n", section, value);
        if (ret == 2)
        {
            if (!strcmp(section, "nIspUartEnable") && !strcmp(value, "1"))
                ret = 1;
        }
        else
        {
            ret = 0;
        }
    }
    if (fclose(fd) != 0)
    {
        IQSERVER_ERR("close file fail\n");
        return 0;
    }

    return ret;
}

MI_S32 MI_IQSERVER_GetFileSize(char *filename)
{
    struct stat statbuf;
    MI_S32 size = 0;

    if (filename == NULL)
        return -1;

    if (stat(filename, &statbuf) != 0)
        return -1;

    size = statbuf.st_size;

    return size;
}

MI_S32 MI_IQSERVER_GetOneFrame(MI_S32 fd, char *pData, MI_U32 u32Size)
{
    off_t current = lseek(fd, 0, SEEK_CUR);
    off_t end = 0;

    if (current == -1)
        return 0;

    end = lseek(fd, 0, SEEK_END);
    if (end == -1)
        return 0;

    if (current == end || end - current < u32Size)
    {
        if (lseek(fd, 0, SEEK_SET) == -1)
            return 0;

        current = lseek(fd, 0, SEEK_CUR);
        if (current == -1)
            return 0;
    }

    if (lseek(fd, current, SEEK_SET) == -1)
        return 0;

    if (read(fd, pData, u32Size) == u32Size)
        return 1;

    return 0;
}

MI_S32 MI_IQSERVER_GetOneFrameFromFile(char *file, char *pData, MI_U32 u32Size)
{
    MI_S32 ret = -1;
    MI_S32 fd = -1;

    if (file == NULL)
        return -1;

    fd = open(file, O_RDONLY);
    if (fd < 0)
    {
        IQSERVER_ERR("open %s fail!\n", file);
        IQSERVER_ERR("err:%s\n", strerror(errno));
        return -1;
    }

    if (read(fd, pData, u32Size) == u32Size)
        ret = 0;

    close(fd);

    return ret;
}

void MI_IQSERVER_SetUartDebugEnable(MI_U8 u8Enable)
{
    g_uartIqDebug = u8Enable;
}

char *MI_IQSERVER_GetIQDataPath(void)
{
    return g_iqserverDataPath;
}

MI_S32 MI_IQSERVER_SetIQDataPath(char *path)
{
    if (path == NULL)
        return MI_ERR_IQSERVER_NULL_PTR;

    if (snprintf(g_iqserverDataPath, sizeof(g_iqserverDataPath), "%s/", path) >= sizeof(g_iqserverDataPath))
        IQSERVER_ERR("iqserver data path  was truncated\n");

    if (access(g_iqserverDataPath, R_OK) != 0)
    {
        IQSERVER_ERR("setDataPath failed, path:%s\n", g_iqserverDataPath);
        return MI_ERR_IQSERVER_INVALID_IQPATH;
    }

    return MI_IQSERVER_OK;
}

MI_U32 MI_IQSERVER_GetIspDevice(void)
{
    return g_ispDev;
}

MI_U32 MI_IQSERVER_GetIspChannel(void)
{
    return g_ispChn;
}

void MI_IQSERVER_SetIspDevice(MI_U32 u32Dev)
{
    g_ispDev = u32Dev;
}

void MI_IQSERVER_SetIspChannel(MI_U32 u32Chn)
{
    g_ispChn = u32Chn;
}

MI_U32 MI_IQSERVER_GetSensorPad(void)
{
    return g_sensorPad;
}

void MI_IQSERVER_SetSensorPad(MI_U32 u32SensorPad)
{
    g_sensorPad = u32SensorPad;
}

MI_U32 MI_IQSERVER_GetVencChannel(void)
{
    return g_vencChn;
}

void MI_IQSERVER_SetVencChannel(MI_U32 u32VencChn)
{
    g_vencChn = u32VencChn;
}

MI_U32 MI_IQSERVER_GetExposureMode(void)
{
    return g_expMode;
}

void MI_IQSERVER_SetExposureMode(MI_U32 u32Mode)
{
    g_expMode = u32Mode;
}

MI_U32 MI_IQSERVER_GetProtocolType(void)
{
    return g_protocolType;
}

void MI_IQSERVER_SetProtocolType(MI_U32 u32Type)
{
    g_protocolType = u32Type;
}

MI_U32 MI_IQSERVER_GetRawCount(void)
{
    return g_rawCount;
}

void MI_IQSERVER_SetRawCount(MI_U32 u32Count)
{
    g_rawCount = u32Count;
}

MI_U32 MI_IQSERVER_GetRawComprocess(void)
{
    return g_rawCompress;
}

void MI_IQSERVER_SetRawComprocess(MI_U32 u32Compress)
{
    g_rawCompress = u32Compress;
}

MI_U8 MI_IQSERVER_GetRawInputExitFlag(void)
{
    return g_rawPutExit;
}

void MI_IQSERVER_SetRawInputExitFlag(MI_U8 u8ExitFlag)
{
    g_rawPutExit = u8ExitFlag;
}

MI_IQSERVER_RawLocation_e MI_IQSERVER_GetRawLocation(void)
{
    return g_rawLocation;
}

void MI_IQSERVER_SetRawLocation(MI_IQSERVER_RawLocation_e type, char *path)
{
    g_rawLocation = type;
    if (snprintf(g_rawPath, sizeof(g_rawPath), "%s", path) >= sizeof(g_rawPath))
        IQSERVER_ERR("raw path was truncated\n");
}

void MI_IQSERVER_GetRawInfo(MI_IQSERVER_RawDataInfo_t *pRawInfo)
{
    if (pRawInfo)
    {
        pRawInfo->u32PicWidth = g_rawInfo.u32PicWidth;
        pRawInfo->u32PicHeight = g_rawInfo.u32PicHeight;
        pRawInfo->u32PixelFormat = g_rawInfo.u32PixelFormat;
    }
}

void MI_IQSERVER_GetSclModInfo(MI_IQSERVER_ModInfo_t *pModInfo)
{
    if (pModInfo)
    {
        pModInfo->u32Dev = g_sclInfo.u32Dev;
        pModInfo->u32Chn = g_sclInfo.u32Chn;
        pModInfo->u32Port = g_sclInfo.u32Port;
    }
}

void MI_IQSERVER_GetCapturePictureInfo(MI_IQSERVER_ImageInfo_t *pImageInfo)
{
    if (pImageInfo)
    {
        pImageInfo->u32Width = g_capturePictureInfo.u32Width;
        pImageInfo->u32Height = g_capturePictureInfo.u32Height;
        pImageInfo->u32Count = g_capturePictureInfo.u32Count;
        pImageInfo->u32HdrMode = g_capturePictureInfo.u32HdrMode;
        pImageInfo->u32CompressType = g_capturePictureInfo.u32CompressType;
        pImageInfo->u32ImageType = g_capturePictureInfo.u32ImageType;
        pImageInfo->u32BindType = g_capturePictureInfo.u32BindType;
        pImageInfo->u32PixelPrecision = g_capturePictureInfo.u32PixelPrecision;
        pImageInfo->u32HDRExposureMask = g_capturePictureInfo.u32HDRExposureMask;
    }
}

void MI_IQSERVER_SetRawInfo(MI_U32 u32Width, MI_U32 u32Height, MI_U32 u32PixelFormat)
{
    g_rawInfo.u32PicWidth = u32Width;
    g_rawInfo.u32PicHeight = u32Height;
    g_rawInfo.u32PixelFormat = u32PixelFormat;
}

void MI_IQSERVER_SetSclModInfo(MI_U32 u32Dev, MI_U32 u32Chn, MI_U32 u32Port)
{
    g_sclInfo.u32Dev = u32Dev;
    g_sclInfo.u32Chn = u32Chn;
    g_sclInfo.u32Port = u32Port;
}

void MI_IQSERVER_SetCapturePictureInfo(MI_IQSERVER_ImageInfo_t *pImageInfo)
{
    if (pImageInfo)
    {
        g_capturePictureInfo.u32Width = pImageInfo->u32Width;
        g_capturePictureInfo.u32Height = pImageInfo->u32Height;
        g_capturePictureInfo.u32Count = pImageInfo->u32Count;
        g_capturePictureInfo.u32HdrMode = pImageInfo->u32HdrMode;
        g_capturePictureInfo.u32CompressType = pImageInfo->u32CompressType;
        g_capturePictureInfo.u32ImageType = pImageInfo->u32ImageType;
        g_capturePictureInfo.u32BindType = pImageInfo->u32BindType;
        g_capturePictureInfo.u32PixelPrecision = pImageInfo->u32PixelPrecision;
        g_capturePictureInfo.u32HDRExposureMask = pImageInfo->u32HDRExposureMask;
    }
}

void MI_IQSERVER_GetDepth(MI_BOOL hdrMode, MI_U32 *pUserDepth, MI_U32 *pSysDepth)
{
    MI_U32 nUserDepth = 10;
    MI_U32 nSysDepth = 10;

    if (g_rawCount)
    {
        if (hdrMode)
        {
            nUserDepth = g_rawCount / 2;
            if (g_rawCount % 2)
                nUserDepth++;
            nSysDepth = nUserDepth + 3;
        }
        else
        {
            nUserDepth = g_rawCount;
            nSysDepth = nUserDepth + 3;
        }
    }

    *pUserDepth = nUserDepth;
    *pSysDepth = nSysDepth;
}

MI_S32 MI_IQSERVER_GetVifBySensorPadID(MI_U32 nSensorPad, MI_U32 *vifDevId, MI_U32 *vifGroupId)
{
    MI_U32 i = 0;
    MI_U32 j = 0;

    for (i = 0; i < IQSERVER_VIF_INFO_NUM; i++)
    {
        for (j = 0; j < g_stVifInfo[i].u32PadCount; j++)
        {
            if (g_stVifInfo[i].stPadID[j] != nSensorPad)
                continue;

            if (vifDevId)
            {
                *vifDevId = g_stVifInfo[i].u32VifDev;
                IQSERVER_INFO("sensorpad %u, vif device %u\n", nSensorPad, *vifDevId);
            }
            if (vifGroupId)
            {
                *vifGroupId = g_stVifInfo[i].u32VifGroup;
                IQSERVER_INFO("sensorpad %u, vif group %u\n", nSensorPad, *vifGroupId);
            }
            return 0;
        }
    }

    return -1;
}

void MI_IQSERVER_GetVifInfo(void)
{
    MI_U32 i = 0;
    MI_U32 j = 0;
    MI_U32 u32Count = 0;
    MI_IQSERVER_VifInfo_t *pstVifInfo = NULL;
    MI_VIF_DevStatus_t stVifDev[VIF_DEV_MAX_NUM];
    MI_VIF_GroupAttr_t stGroupAttr;

    memset(stVifDev, 0, sizeof(stVifDev));
    memset(g_stVifInfo, 0, sizeof(g_stVifInfo));

    for (i = 0; i < VIF_DEV_MAX_NUM; i++)
        MI_VIF_GetDevStatus(i, &stVifDev[i]);

    for (i = 0; i < VIF_DEV_MAX_NUM && u32Count < IQSERVER_VIF_INFO_NUM; i++)
    {
        if (stVifDev[i].bDevEn != TRUE)
            continue;

        memset(&stGroupAttr, 0, sizeof(stGroupAttr));
        if (MI_VIF_GetDevGroupAttr(stVifDev[i].GroupId, &stGroupAttr) != 0)
            continue;

        IQSERVER_INFO("vif %u, group %d, sensorpad %d, mask %d\n", i, stVifDev[i].GroupId, stVifDev[i].eSensorPadID,
                      stGroupAttr.u32GroupStitchMask);

        pstVifInfo = &g_stVifInfo[u32Count++];
        pstVifInfo->u32VifDev = i;
        pstVifInfo->u32VifGroup = stVifDev[i].GroupId;
        if (stGroupAttr.u32GroupStitchMask == 0)
        {
            pstVifInfo->stPadID[pstVifInfo->u32PadCount++] = stVifDev[i].eSensorPadID;
            IQSERVER_INFO("vif dev %u, group %d, sensor pad %d\n", i, stVifDev[i].GroupId, pstVifInfo->stPadID[0]);
            continue;
        }

        for (j = 0; j < 3; j++)
        {
            if ((stGroupAttr.u32GroupStitchMask & (1 << j)) == 0)
                continue;

            pstVifInfo->stPadID[pstVifInfo->u32PadCount] = (j == 1) ? 2 : (j == 2) ? 1 : j;
            IQSERVER_INFO("vif dev %u, group %d, sensor pad %d\n", i, stVifDev[i].GroupId,
                          pstVifInfo->stPadID[pstVifInfo->u32PadCount]);
            pstVifInfo->u32PadCount++;
        }
    }
}

MI_U32 MI_IQSERVER_GetHdrMode(MI_U8 *u8HDRExposureMask, MI_U8 *u8HDRFusionTpye)
{
    MI_U32 u32VifGroupId = 0;
    MI_VIF_GroupAttr_t stGroupAttr;

    memset(&stGroupAttr, 0, sizeof(stGroupAttr));

    MI_IQSERVER_GetVifInfo();
    if (MI_IQSERVER_GetVifBySensorPadID(g_sensorPad, NULL, &u32VifGroupId) != 0)
    {
        IQSERVER_ERR("vif device not enable \n");
        return 0;
    }

    if (MI_VIF_GetDevGroupAttr(u32VifGroupId, &stGroupAttr) != 0)
    {
        IQSERVER_ERR("vif group attr fail.\n");
        return 0;
    }

    *u8HDRFusionTpye = stGroupAttr.eHDRFusionTpye;
    *u8HDRExposureMask = stGroupAttr.u8HDRExposureMask;

    return stGroupAttr.eHDRType;
}

MI_S32 MI_IQSERVER_GetBayerIdAndPixPrecision(MI_U32 pixel_format, MI_U32 *pBayerid, MI_U32 *pDataPrecision)
{
    MI_U32 i = 0;
    MI_U32 j = 0;
    MI_S32 ret = -1;
    MI_U32 value = 0;

    if (pBayerid == NULL || pDataPrecision == NULL)
        return -1;

    if (pixel_format < E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE || pixel_format > E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM)
    {
        *pDataPrecision = E_MI_SYS_DATA_PRECISION_16BPP;
        return 0;
    }

    for (i = 0; i < E_MI_SYS_DATA_PRECISION_MAX; i++)
    {
        for (j = 0; j < E_MI_SYS_PIXEL_BAYERID_MAX; j++)
        {
            value = RGB_BAYER_PIXEL(i, j);
            if (value == pixel_format)
            {
                *pBayerid = j;
                *pDataPrecision = i;
                ret = 0;
                break;
            }
        }
    }

    return ret;
}

MI_S32 MI_IQSERVER_GetPictureMemType(MI_U32 size)
{
    FILE *fd = NULL;
    char buf[256] = {0};
    MI_U64 nMemFree = 0;
    MI_U32 mem_type = E_MI_IQSERVER_MEM_SYS;
    const char pMemFreeItem[] = "MemFree:";

    fd = fopen("/proc/meminfo", "r");
    if (fd == NULL)
        return -1;

    while (fscanf(fd, "%255s", buf) != EOF)
    {
        if (!strncmp(buf, pMemFreeItem, sizeof(pMemFreeItem)))
        {
            if (fscanf(fd, "%255s", buf) != EOF)
            {
                nMemFree = atoi(buf);
                nMemFree = nMemFree * 1024;
                IQSERVER_INFO("free memory[%llu]\n", nMemFree);
                break;
            }
        }
    }
    if (fclose(fd) != 0)
    {
        IQSERVER_ERR("close file fail\n");
        return -1;
    }

    if (nMemFree < size)
        mem_type = E_MI_IQSERVER_MEM_MMA;

    IQSERVER_INFO("get picture use memory type is %u\n", mem_type);

    return mem_type;
}

MI_S32 MI_IQSERVER_CheckBuffSize(MI_IQSERVER_BuffArray_t *pbuff, MI_U32 data_size)
{
    if (pbuff == NULL)
        return -1;

    if ((pbuff->u32BuffSize != 0 || pbuff->u32ContentSize != 0) && pbuff->pBufAddr == NULL)
    {
        IQSERVER_ERR("buff addr is null, reset size:(%d,%d) to 0\n", pbuff->u32ContentSize, pbuff->u32BuffSize);
        memset(pbuff, 0, sizeof(MI_IQSERVER_BuffArray_t));
    }

    if (pbuff->u32BuffSize < data_size)
    {
        if (pbuff->pBufAddr)
        {
            free(pbuff->pBufAddr);
            pbuff->pBufAddr = NULL;
        }

        pbuff->pBufAddr = malloc(data_size);
        if (pbuff->pBufAddr == NULL)
        {
            IQSERVER_ERR("malloc buff failed, size:%u\n", data_size);
            return -1;
        }
        pbuff->u32BuffSize = data_size;
        g_usbBufSize = data_size;
    }

    return 0;
}

MI_S32 MI_IQSERVER_FreeDmaBuffer(MI_PHY u64MiuAddr, void *pVirtAddr, MI_U32 u32FreeSize)
{
    MI_SYS_Munmap(pVirtAddr, u32FreeSize);
    MI_SYS_MMA_Free(0, u64MiuAddr);
    IQSERVER_INFO("size:%d, miu addr = 0x%llx, vir addr=%p\n", u32FreeSize, u64MiuAddr, pVirtAddr);

    return 0;
}

void *MI_IQSERVER_pAllocDmaBuffer(MI_U32 nReqSize, MI_PHY *pPhysAddr, MI_PHY *pMiuAddr, MI_U8 bCache)
{
    MI_U64 u64PhyAddr = 0;
    void *pVirtAddr = NULL;

    if (MI_SYS_MMA_Alloc(0, NULL, nReqSize, &u64PhyAddr) != 0)
    {
        IQSERVER_ERR("MI_SYS_MMA_Alloc failed\n");
        return NULL;
    }

    *pMiuAddr = u64PhyAddr;
    *pPhysAddr = u64PhyAddr;

    if (MI_SYS_Mmap(u64PhyAddr, nReqSize, &pVirtAddr, bCache) != 0)
    {
        MI_SYS_MMA_Free(0, u64PhyAddr);
        IQSERVER_ERR("MI_SYS_Mmap failed\n");
        return NULL;
    }

    IQSERVER_INFO("size:%d, cached:%d, miu addr = 0x%llX, vir addr=0x%p\n", nReqSize, bCache, *pMiuAddr, pVirtAddr);

    return pVirtAddr;
}

static MI_S32 _MI_IQSERVER_RawSort(const void *file1, const void *file2)
{
    char *pName1 = NULL;
    char *pName2 = NULL;

    if (file1 == NULL || file2 == NULL)
        return 0;

    pName1 = *(char **)file1;
    pName2 = *(char **)file2;
    if (pName1 == NULL || pName2 == NULL)
        return 0;

    pName1 = strrchr(pName1, '_');
    if (pName1 == NULL)
        return 0;

    pName2 = strrchr(pName2, '_');
    if (pName2 == NULL)
        return 0;

    return atoi(pName1 + 1) < atoi(pName2 + 1) ? -1 : 1;
}

static MI_S32 _MI_IQSERVER_GetRawFiles(void)
{
    MI_S32 ret = 0;
    MI_U32 i = 0;
    DIR *dir = NULL;
    char *pName = NULL;
    struct dirent *ent = NULL;

    g_fileCount = 0;
    dir = opendir(g_rawPath);
    if (dir == NULL)
    {
        IQSERVER_ERR("open %s fail.\n", g_rawPath);
        return -1;
    }

    gp_rawFileNames = (char **)malloc(RAW_FILE_MAX_NUM * sizeof(char *));
    if (gp_rawFileNames == NULL)
    {
        IQSERVER_ERR("malloc raw files buf fail.\n");
        closedir(dir);
        return -1;
    }

    while ((ent = readdir(dir)) != NULL)
    {
        if (ent->d_type != DT_REG || strstr(ent->d_name, RAW_FILE_EXT) == NULL)
            continue;

        pName = (char *)malloc(RAW_FILE_NAME_LEN);
        if (pName == NULL)
        {
            IQSERVER_ERR("malloc raw files buf fail.\n");
            ret = -1;
            break;
        }

        if (snprintf(pName, RAW_FILE_NAME_LEN, "%s/%s", g_rawPath, ent->d_name) >= RAW_FILE_NAME_LEN)
        {
            IQSERVER_ERR("raw file name was truncated\n");
            free(pName);
            ret = -1;
            break;
        }

        gp_rawFileNames[g_fileCount++] = pName;
        if (g_fileCount >= RAW_FILE_MAX_NUM)
        {
            IQSERVER_WARN("raw file count exceeded, skip.\n");
            break;
        }
    }
    closedir(dir);

    if (ret != 0)
        return ret;

    qsort(gp_rawFileNames, g_fileCount, sizeof(char *), _MI_IQSERVER_RawSort);
    for (i = 0; i < g_fileCount; i++)
        IQSERVER_INFO("%s\n", gp_rawFileNames[i]);

    return 0;
}

static void _MI_IQSERVER_FreeRawFiles(void)
{
    MI_U32 i = 0;

    if (gp_rawFileNames == NULL)
        return;

    for (i = 0; i < g_fileCount; i++)
    {
        free(gp_rawFileNames[i]);
        gp_rawFileNames[i] = NULL;
    }
    free(gp_rawFileNames);
    gp_rawFileNames = NULL;
}

void *MI_IQSERVER_PutIspRawDataThread(void *args)
{
    MI_S32 ret = -1;
    MI_S32 src_fd = -1;
    time_t stTime = 0;
    MI_S32 s32RawSize = 0;
    MI_U32 u32FrameSize = 0;
    MI_U32 u32FileIndex = 0;
    MI_U64 u64vifSideBandMsg = 0;
    MI_SYS_BUF_HANDLE hHandle = 0;
    MI_IQSERVER_RawDataInfo_t stRawInfo;
    MI_SYS_BindType_e bindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    MI_U32 u32IspDev = 0;
    MI_U32 u32IspChn = 0;
    MI_SYS_BufConf_t stBufConf;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BufInfo_t stVifBufInfo;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stDstChnPort;
    MI_SYS_ChnPort_t stIspChnInput;
    MI_SYS_ChnPort_t stVifChnOutput;
    MI_ISP_ChnParam_t stChannelIspParam;

    g_rawInputThreadExist = 1;
    if (pthread_detach(pthread_self()) != 0)
    {
        IQSERVER_ERR("thread detach fail.\n");
        goto Thread_Exit;
    }

    memset(&stBufConf, 0, sizeof(MI_SYS_BufConf_t));
    memset(&stBufInfo, 0, sizeof(MI_SYS_BufInfo_t));
    memset(&stIspChnInput, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stVifChnOutput, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stVifBufInfo, 0, sizeof(MI_SYS_BufInfo_t));
    memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stDstChnPort, 0, sizeof(MI_SYS_ChnPort_t));

    if (g_rawLocation == E_RAW_LOCATION_PC)
    {
        src_fd = open(RAW_DATA_FILE, O_RDONLY);
        if (src_fd < 0)
        {
            IQSERVER_ERR("open %s fail!\n", RAW_DATA_FILE);
            goto Thread_Exit;
        }

        s32RawSize = MI_IQSERVER_GetFileSize(RAW_DATA_FILE);
        if (s32RawSize < 0)
        {
            IQSERVER_ERR("get raw file size fail.\n");
            goto Thread_Exit;
        }
    }
    else
    {
        if (_MI_IQSERVER_GetRawFiles() != 0)
            goto Thread_Exit;

        if (g_fileCount == 0)
        {
            IQSERVER_ERR("raw file count is 0.\n");
            goto Thread_Exit;
        }
    }

    MI_IQSERVER_GetRawInfo(&stRawInfo);
    u32IspDev = MI_IQSERVER_GetIspDevice();
    u32IspChn = MI_IQSERVER_GetIspChannel();

    stDstChnPort.eModId = E_MI_MODULE_ID_ISP;
    stDstChnPort.u32DevId = u32IspDev;
    stDstChnPort.u32ChnId = u32IspChn;
    stDstChnPort.u32PortId = 0;
    ret = MI_SYS_GetBindbyDest(0, &stDstChnPort, &stSrcChnPort, &bindType);
    if (ret != 0)
    {
        IQSERVER_ERR("get isp bind vif fail\n");
        goto Thread_Exit;
    }

    if (stSrcChnPort.eModId != E_MI_MODULE_ID_VIF)
        goto Thread_Exit;

    IQSERVER_INFO("isp bind mod is %d, dev is %d, chn is %d\n", stSrcChnPort.eModId, stSrcChnPort.u32DevId,
                  stSrcChnPort.u32ChnId);

    stVifChnOutput.eModId = E_MI_MODULE_ID_VIF;
    stVifChnOutput.u32DevId = stSrcChnPort.u32DevId;
    stVifChnOutput.u32ChnId = stSrcChnPort.u32ChnId;
    stVifChnOutput.u32PortId = stSrcChnPort.u32PortId;

    stIspChnInput.eModId = E_MI_MODULE_ID_ISP;
    stIspChnInput.u32DevId = u32IspDev;
    stIspChnInput.u32ChnId = u32IspChn;
    stIspChnInput.u32PortId = 0;

    memset(&stChannelIspParam, 0, sizeof(MI_ISP_ChnParam_t));
    MI_ISP_GetChnParam(0, u32IspChn, &stChannelIspParam);

    stBufConf.eBufType = E_MI_SYS_BUFDATA_FRAME;
    stBufConf.u64TargetPts = time(&stTime);
    stBufConf.stFrameCfg.eFormat = stRawInfo.u32PixelFormat;
    stBufConf.stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
    stBufConf.stFrameCfg.u16Width = stRawInfo.u32PicWidth;
    if (stChannelIspParam.eHDRType != E_MI_ISP_HDR_TYPE_OFF)
    {
        IQSERVER_INFO("hdr type is %d\n", stChannelIspParam.eHDRType);
        stBufConf.stFrameCfg.u16Height = stRawInfo.u32PicHeight * 2;
    }
    else
    {
        stBufConf.stFrameCfg.u16Height = stRawInfo.u32PicHeight;
    }

    ret = MI_SYS_UnBindChnPort(0, &stSrcChnPort, &stDstChnPort);
    MI_SYS_SetChnOutputPortDepth(0, &stVifChnOutput, 1, 4);

    while (!MI_IQSERVER_GetRawInputExitFlag())
    {
        if (MI_SYS_ChnOutputPortGetBuf(&stVifChnOutput, &stVifBufInfo, &hHandle) == 0)
        {
            MI_SYS_ChnOutputPortPutBuf(hHandle);
            u64vifSideBandMsg = stVifBufInfo.u64SidebandMsg;

            if (MI_SYS_ChnInputPortGetBuf(&stIspChnInput, &stBufConf, &stBufInfo, &hHandle, 0) == 0)
            {
                u32FrameSize = stBufInfo.stFrameData.u32BufSize;
                stBufInfo.u64SidebandMsg = u64vifSideBandMsg;

                if (g_rawLocation == E_RAW_LOCATION_PC)
                {
                    if (u32FrameSize == 0 || s32RawSize % u32FrameSize != 0)
                    {
                        IQSERVER_ERR("raw data file size not match frame size.\n");
                        MI_SYS_ChnInputPortPutBuf(hHandle, &stBufInfo, TRUE);
                        break;
                    }

                    if (MI_IQSERVER_GetOneFrame(src_fd, stBufInfo.stFrameData.pVirAddr[0], u32FrameSize) == 1)
                    {
                        MI_SYS_ChnInputPortPutBuf(hHandle, &stBufInfo, FALSE);
                    }
                    else
                    {
                        IQSERVER_INFO("get frame fail, Drop \n");
                        MI_SYS_ChnInputPortPutBuf(hHandle, &stBufInfo, TRUE);
                    }
                }
                else
                {
                    if (u32FileIndex >= g_fileCount)
                    {
                        IQSERVER_INFO("raw files inject done and restart.\n");
                        u32FileIndex = 0;
                    }

                    if (MI_IQSERVER_GetOneFrameFromFile(gp_rawFileNames[u32FileIndex],
                                                        stBufInfo.stFrameData.pVirAddr[0], u32FrameSize)
                        == 0)
                    {
                        u32FileIndex++;
                        MI_SYS_ChnInputPortPutBuf(hHandle, &stBufInfo, FALSE);
                    }
                    else
                    {
                        IQSERVER_INFO("get frame fail, Drop \n");
                        MI_SYS_ChnInputPortPutBuf(hHandle, &stBufInfo, TRUE);
                    }
                }
            }
        }
        usleep(30 * 1000);
    }

Thread_Exit:
    if (g_rawLocation == E_RAW_LOCATION_PC)
    {
        if (src_fd >= 0)
            close(src_fd);
        if (remove(RAW_DATA_FILE) != 0)
            printf("remove %s fail.\n", RAW_DATA_FILE);
    }
    else
    {
        _MI_IQSERVER_FreeRawFiles();
    }
    g_rawInputThreadExist = 0;
    if (ret == 0)
        MI_SYS_BindChnPort(0, &stSrcChnPort, &stDstChnPort, RAW_INPUT_FPS, RAW_INPUT_FPS,
                            E_MI_SYS_BIND_TYPE_FRAME_BASE, 0);
    pthread_exit(NULL);
}

MI_S32 MI_IQSERVER_PutRawData(void)
{
    if (g_rawInputThreadExist)
        return 0;

    g_rawInputThreadExist = 1;
    if (pthread_create(&g_threadVpeInput, NULL, MI_IQSERVER_PutIspRawDataThread, NULL) != 0)
    {
        g_rawInputThreadExist = 0;
        IQSERVER_ERR("put isp raw data thread create fail.\n");
        return -1;
    }

    return 0;
}
