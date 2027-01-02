#define MI_MODULE_NAME "iqserver"

#include <netdb.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <termios.h>
#include <time.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_sensor_datatype.h"
#include "mi_venc_datatype.h"
#include "mi_vif_datatype.h"
#include "mi_vpe_datatype.h"
#include "iqserver_cmd_handle.h"
#include "iqserver_type.h"
#include "mi_iqserver.h"
#include "mi_isp.h"
#include "mi_isp_iq.h"
#include "mi_isp_api_id.h"
#include "mi_sensor.h"
#include "mi_sys.h"
#include "mi_venc.h"
#include "mi_vif.h"
#include "mi_vpe.h"
#include "mi_syscall.h"

extern void FBD_Execute(MI_U8 *pbufin, MI_U8 *pbufout, MI_U32 width, MI_U32 height) __attribute__((weak));

int IQSERVER_load_xml_data(char **pData, MI_S32 *data_size);
int mst_NoBlock_Send(int Sock, char *SndBuf, int Size);
MI_S32 mst_UartWrite(MI_S32 fd, char *SndBuf, MI_U32 Size);

extern MI_BOOL ISUartThreadRuning;
extern MI_S32 g_vpeChn;
MI_U32 g_sensorPad;
MI_IQSERVER_BuffArray_t iqsvr_buff_array;
MI_IQSERVER_Buff_t iqsvr_buff;
static MI_U16 sensor_height = 1920;
static MI_U16 sensor_width = 1080;
static MI_S32 sensor_bits;
static MI_U32 g_expMode;
static MI_U32 vencCaptureChn = 15;
static const MI_BOOL iqserver_allocator_mem_mode = 1;
MI_U32 g_rawCount;
MI_S32 vifIdleDev = 2;
MI_S32 vifIdleChn = 8;

MI_S32 MI_IQSERVER_GetPictureMemType(MI_U32 size)
{
    FILE *fd = NULL;
    char buf[256] = {0};
    MI_U32 nMemFree = 0;
    MI_U32 mem_type = 0;

    const char pMemFreeItem[9] = "MemFree:";
    fd = fopen("/proc/meminfo", "r");
    if (fd == NULL)
    {
        return -1;
    }
    while (fscanf(fd, "%s", buf) != -1)
    {
        if (strncmp(&buf[0], &pMemFreeItem[0], 9) == 0 && fscanf(fd, "%s", buf) != -1)
        {
            nMemFree = atoi(buf);
            nMemFree <<= 10;
            printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 95);
            printf("free memory[%d]\n", nMemFree);
            printf("\033[0m");
            break;
        }
    }
    fclose(fd);
    if (nMemFree < size)
    {
        mem_type = 1;
    }
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 106);
    printf("get picture use memory type is %d\n", mem_type);
    printf("\033[0m");
    return mem_type;
}

int MI_IQSERVER_CheckBuffSize(MI_IQSERVER_Buff_t *pbuff, MI_U32 data_size)
{
    if (pbuff == NULL)
    {
        return -1;
    }
    if (pbuff->u32Size != 0 || pbuff->u32ContentSize != 0)
    {
        if (pbuff->pAddr == NULL)
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 118);
            printf("buff addr is null, reset size:(%d,%d) to 0\n", pbuff->u32ContentSize, pbuff->u32Size);
            printf("\033[0m");
            memset(pbuff, 0, sizeof(MI_IQSERVER_Buff_t));
        }
    }
    if (data_size > pbuff->u32Size)
    {
        if (pbuff->pAddr != NULL)
        {
            free(pbuff->pAddr);
            memset(pbuff, 0, sizeof(MI_IQSERVER_Buff_t));
        }
        pbuff->pAddr = malloc(data_size);
        if (pbuff->pAddr != NULL)
        {
            pbuff->u32Size = data_size;
        }
        else
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 133);
            printf("malloc buff failed, size:%d\n", data_size);
            printf("\033[0m");
            return -1;
        }
    }
    return 0;
}

static void *MI_IQSERVER_pAllocDmaBuffer(const char *pName, MI_U32 nReqSize, MI_U32 *pPhysAddr, MI_U32 *pMiuAddr, MI_U8 bCache)
{
    int s32Ret = 0;
    MI_U64 u64PhyAddr = 0;
    void *pVirtAddr = NULL;

    if (1 != 0)
    {
        s32Ret = MI_SYS_MMA_Alloc(0, nReqSize, &u64PhyAddr);
        if (s32Ret != MI_SUCCESS)
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 153);
            puts("MI_SYS_MMA_Alloc failed");
            printf("\033[0m");
            return NULL;
        }
        *pMiuAddr = u64PhyAddr;
        *pPhysAddr = *pMiuAddr;
        s32Ret = MI_SYS_Mmap(u64PhyAddr, nReqSize, &pVirtAddr, bCache);
        if (s32Ret != MI_SUCCESS)
        {
            MI_SYS_MMA_Free(u64PhyAddr);
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 164);
            puts("MI_SYS_Mmap failed");
            printf("\033[0m");
            return NULL;
        }
        printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 168);
        printf("size:%d, cached:%d, miu addr = 0x%X, vir addr=0x%p\n", nReqSize, bCache, *pMiuAddr, pVirtAddr);
        printf("\033[0m");
    }
    return pVirtAddr;
}

static int MI_IQSERVER_FreeDmaBuffer(const char *pName, MI_U32 u32MiuAddr, void *pVirtAddr, MI_U32 u32FreeSize)
{
    if (1 != 0)
    {
        MI_SYS_Munmap(pVirtAddr, u32FreeSize);
        MI_SYS_MMA_Free(u32MiuAddr);
        printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 199);
        printf("size:%d, miu addr = 0x%X, vir addr=%p\n", u32FreeSize, u32MiuAddr, pVirtAddr);
        printf("\033[0m");
    }
    return 0;
}

static MI_S32 MI_IQSERVER_GetVifChannelByDeviceID(MI_S32 nDeviceID)
{
    MI_S32 nChannelID = 0;

    nChannelID = nDeviceID * 4;
    return nChannelID;
}

static MI_S32 MI_IQSERVER_GetVifBySensorPadID(MI_U32 nSensorPad)
{
    MI_U8 i = 0;
    MI_S32 nVifDevice = -1;
    MI_VIF_DevStatus_t stVifDev[3];

    memset(stVifDev, 0, 36);
    for (i = 0; i <= 2; i++)
    {
        MI_VIF_GetDevStatus(i, &stVifDev[i]);
    }
    for (i = 0; i <= 2; i++)
    {
        printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 235);
        printf("vif dev is %d, enable is %d, sensorpad is %d\n", i, stVifDev[i].bDevEn, stVifDev[i].stDev2SensrPad.eSensorPadID);
        printf("\033[0m");
        if (stVifDev[i].bDevEn == 1 && nSensorPad == stVifDev[i].stDev2SensrPad.eSensorPadID)
        {
            nVifDevice = i;
            break;
        }
    }
    return nVifDevice;
}

static MI_S32 MI_IQSERVER_EnableVpe(MI_U32 u32VpeChn, MI_IQSERVER_PictureType_e type)
{
    MI_SYS_Rotate_e pType;
    MI_VPE_PortMode_t stVpeMode;
    MI_SYS_WindowRect_t stPortCrop;
    MI_VIF_ChnPortAttr_t stVifChnPortAttr;

    memset(&stVpeMode, 0, sizeof(MI_VPE_PortMode_t));
    memset(&stVifChnPortAttr, 0, sizeof(MI_VIF_ChnPortAttr_t));
    if (MI_VPE_GetPortMode(u32VpeChn, 1, &stVpeMode) != MI_SUCCESS)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 250);
        printf("no vpe channel %d\n", u32VpeChn);
        printf("\033[0m");
        return -1;
    }
    vifIdleDev = MI_IQSERVER_GetVifBySensorPadID(g_sensorPad);
    vifIdleChn = MI_IQSERVER_GetVifChannelByDeviceID(vifIdleDev);
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 260);
    printf("sensorpad is %d, vif channel is %d\n", g_sensorPad, vifIdleChn);
    printf("\033[0m");
    MI_VIF_GetChnPortAttr(vifIdleChn, 0, &stVifChnPortAttr);
    MI_VPE_GetChannelRotation(u32VpeChn, &pType);
    stVpeMode.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
    stVpeMode.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV;
    if (pType == E_MI_SYS_ROTATE_90 || pType == E_MI_SYS_ROTATE_270)
    {
        if (type == E_MI_IQSERVER_PICTURE_JPEG)
        {
            stVpeMode.u16Width = ((MI_U16)(((stVifChnPortAttr.stDestSize.u16Height + 15)) / 16)) * 16;
            stVpeMode.u16Height = ((MI_U16)(((stVifChnPortAttr.stDestSize.u16Width + 15)) / 16)) * 16;
        }
        else
        {
            stVpeMode.u16Width = stVifChnPortAttr.stDestSize.u16Height;
            stVpeMode.u16Height = stVifChnPortAttr.stDestSize.u16Width;
        }
    }
    else
    {
        stVpeMode.u16Width = stVifChnPortAttr.stDestSize.u16Width;
        stVpeMode.u16Height = stVifChnPortAttr.stDestSize.u16Height;
    }
    MI_VPE_SetPortMode(u32VpeChn, 1, &stVpeMode);
    stPortCrop.u16X = 0;
    stPortCrop.u16Y = 0;
    if (pType == E_MI_SYS_ROTATE_90 || pType == E_MI_SYS_ROTATE_270)
    {
        stPortCrop.u16Width = stVifChnPortAttr.stDestSize.u16Height;
        stPortCrop.u16Height = stVifChnPortAttr.stDestSize.u16Width;
    }
    else
    {
        stPortCrop.u16Width = stVifChnPortAttr.stDestSize.u16Width;
        stPortCrop.u16Height = stVifChnPortAttr.stDestSize.u16Height;
    }
    MI_VPE_SetPortCrop(u32VpeChn, 1, &stPortCrop);
    MI_VPE_EnablePort(u32VpeChn, 1);
    return MI_SUCCESS;
}

static int MI_IQSERVER_GetSCLOutput(MI_U32 vpeChn, MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE handle = 0;
    int ret = -1;
    int TryTimes = 40;

    if (pGetBuf == NULL)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 322);
        puts("null point");
        printf("\033[0m");
        return ret;
    }
    if (pGetBuf->pAddr == NULL)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 328);
        puts("param error");
        printf("\033[0m");
        return ret;
    }
    ret = MI_IQSERVER_EnableVpe(vpeChn, E_MI_IQSERVER_PICTURE_SCL);
    if (ret != MI_SUCCESS)
    {
        return ret;
    }
    memset(&stChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    stChnPort.eModId = E_MI_MODULE_ID_VPE;
    stChnPort.u32ChnId = vpeChn;
    stChnPort.u32DevId = 0;
    stChnPort.u32PortId = 1;
    MI_SYS_SetChnOutputPortDepth(&stChnPort, 1, 4);
    memset(&stBufInfo, 0, sizeof(MI_SYS_BufInfo_t));
    while (TryTimes-- != 0)
    {
        ret = MI_SYS_ChnOutputPortGetBuf(&stChnPort, &stBufInfo, &handle);
        if (ret == MI_SUCCESS)
        {
            int size;
            if (handle == 0)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 350);
                puts("output port buffer handle NULL.");
                printf("\033[0m");
                continue;
            }
            if (stBufInfo.stFrameData.pVirAddr[0] == NULL)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 356);
                puts("unable to read buffer. Addr is NULL");
                printf("\033[0m");
            }
            else if (stBufInfo.stFrameData.u32BufSize == 0)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 360);
                puts("unable to read buffer. buffer size is 0");
                printf("\033[0m");
            }
            else
            {
                size = stBufInfo.stFrameData.u32BufSize;
                ret = MI_IQSERVER_CheckBuffSize(pGetBuf, size);
                if (ret == MI_SUCCESS)
                {
                    pGetBuf->u32ContentSize = size;
                    memcpy(pGetBuf->pAddr, stBufInfo.stFrameData.pVirAddr[0], size);
                    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 371);
                    printf("Scl Output size:%d\n", size);
                    printf("\033[0m");
                }
            }
            MI_SYS_ChnOutputPortPutBuf(handle);
            break;
        }
        usleep(10000);
    }
    MI_VPE_DisablePort(vpeChn, 1);
    return ret;
}

static int MI_IQSERVER_GetIspOutput(MI_U32 vpeChn, MI_IQSERVER_Buff_t *pGetBuf)
{
    void *virt_addr;
    MI_U32 buffersize;
    MI_U32 u32PhysAddr = 0;
    MI_U32 u32MiuAddr = 0;
    MI_U32 u32isp_out_image_count = 0;
    MI_U32 u32timeout = 0;
    CusImageResolution_t timage_resolution;
    CusISPOutImage_t tisp_out_image;
    CameraRawStoreNode_e eNode;
    int ret = -1;

    eNode = eRawStoreNode_ISPOUT;
    timage_resolution.u32Node = eNode;
    MI_ISP_CUS3A_GetImageResolution(vpeChn, &timage_resolution);
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 403);
    printf("Image width=%d, height=%d\n", timage_resolution.u32image_width, timage_resolution.u32image_height);
    printf("\033[0m");
    buffersize = (timage_resolution.u32image_width * timage_resolution.u32image_height) * 2;
    if (buffersize == 0)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 408);
        puts("Error! Buffer size is 0.");
        printf("\033[0m");
    }
    else
    {
        virt_addr = MI_IQSERVER_pAllocDmaBuffer("iqsvr_isp_out", buffersize, &u32PhysAddr, &u32MiuAddr, 0);
        if (virt_addr == NULL)
        {
            return ret;
        }
        tisp_out_image.u32enable = 1;
        tisp_out_image.u32image_width = timage_resolution.u32image_width;
        tisp_out_image.u32image_height = timage_resolution.u32image_height;
        tisp_out_image.u32physical_address = u32MiuAddr;
        tisp_out_image.u32Node = eNode;
        MI_ISP_CUS3A_EnableISPOutImage(vpeChn, &tisp_out_image);
        u32timeout = 100;
        do
        {
            usleep(10000);
            MI_ISP_CUS3A_GetISPOutImageCount(vpeChn, &u32isp_out_image_count);
        } while (u32isp_out_image_count <= 1 && --u32timeout != 0);
        printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 427);
        printf("ISP out image count:%d, time:%d ms.\n", u32isp_out_image_count, (100 - u32timeout) * 10);
        printf("\033[0m");
        tisp_out_image.u32enable = 0;
        MI_ISP_CUS3A_EnableISPOutImage(vpeChn, &tisp_out_image);
        iqsvr_buff = *pGetBuf;
        pGetBuf->pAddr = (MI_U8 *)&iqsvr_buff_array;
        pGetBuf->u32ContentSize = 0;
        pGetBuf->u32Size = 0;
        if (pGetBuf->pAddr != NULL)
        {
            pGetBuf->u32ContentSize = buffersize;
            iqsvr_buff_array.buff.pAddr = virt_addr;
            iqsvr_buff_array.buff.u32Size = buffersize;
            iqsvr_buff_array.buff.u32ContentSize = buffersize;
            iqsvr_buff_array.reserved = u32MiuAddr;
            iqsvr_buff_array.type = 1;
            printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 446);
            printf("isp out size:%d\n", buffersize);
            printf("\033[0m");
            ret = 0;
        }
    }
    return ret;
}

static int MI_IQSERVER_GetJpeg(MI_U32 vpeChn, MI_IQSERVER_Buff_t *pGetBuf)
{
    int ret = -1;
    int TryTimes = 20;
    MI_VENC_Stream_t stStream;
    MI_VENC_Pack_t stPack[2];
    MI_VENC_ChnAttr_t stChnAttr;
    MI_U32 u32DevId = 0;
    MI_VPE_PortMode_t stVpePortMode;
    MI_SYS_ChnPort_t stVpeChnPort;
    MI_SYS_ChnPort_t stVencChnPort;

    if (pGetBuf->pAddr == NULL)
    {
        return ret;
    }
    ret = MI_IQSERVER_EnableVpe(vpeChn, E_MI_IQSERVER_PICTURE_JPEG);
    if (ret != MI_SUCCESS)
    {
        return ret;
    }
    memset(&stVpePortMode, 0, sizeof(MI_VPE_PortMode_t));
    MI_VPE_GetPortMode(vpeChn, 1, &stVpePortMode);
    memset(&stStream, 0, sizeof(MI_VENC_Stream_t));
    memset(&stChnAttr, 0, sizeof(MI_VENC_ChnAttr_t));
    stChnAttr.stVeAttr.eType = E_MI_VENC_MODTYPE_JPEGE;
    stChnAttr.stVeAttr.stAttrJpeg.u32PicWidth = stVpePortMode.u16Width;
    stChnAttr.stVeAttr.stAttrH264e.u32PicWidth = stVpePortMode.u16Height;
    stChnAttr.stVeAttr.stAttrH264e.u32MaxPicWidth = stVpePortMode.u16Width;
    stChnAttr.stVeAttr.stAttrH264e.u32MaxPicHeight = stVpePortMode.u16Height;
    stChnAttr.stVeAttr.stAttrJpeg.bByFrame = 1;
    stChnAttr.stRcAttr.eRcMode = E_MI_VENC_RC_MODE_MJPEGFIXQP;
    stChnAttr.stRcAttr.stAttrH264Cbr.u32SrcFrmRateNum = 90;
    stChnAttr.stRcAttr.stAttrH264Cbr.u32Gop = 30;
    stChnAttr.stRcAttr.stAttrH264Cbr.u32StatTime = 1;
    MI_VENC_CreateChn(vencCaptureChn, &stChnAttr);
    MI_VENC_GetChnDevid(vencCaptureChn, &u32DevId);
    memset(&stVpeChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    stVpeChnPort.eModId = E_MI_MODULE_ID_VPE;
    stVpeChnPort.u32ChnId = vpeChn;
    stVpeChnPort.u32DevId = 0;
    stVpeChnPort.u32PortId = 1;
    memset(&stVencChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    stVencChnPort.eModId = E_MI_MODULE_ID_VENC;
    stVencChnPort.u32ChnId = vencCaptureChn;
    stVencChnPort.u32DevId = u32DevId;
    stVencChnPort.u32PortId = 0;
    ret = MI_SYS_BindChnPort2(&stVpeChnPort, &stVencChnPort, 30, 30, 1, 0);
    if (ret != MI_SUCCESS)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 507);
        printf("bind vpe port:%d to jpeg failed:0x%x\n", 1, ret);
        printf("\033[0m");
    }
    else
    {
        ret = MI_VENC_StartRecvPic(vencCaptureChn);
        if (ret != MI_SUCCESS)
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 514);
            printf("start jpeg failed:0x%x\n", ret);
            printf("\033[0m");
        }
        else
        {
            while (TryTimes-- != 0)
            {
                MI_VENC_ChnStat_t stStat;
                memset(&stStat, 0, sizeof(MI_VENC_ChnStat_t));
                ret = MI_VENC_Query(vencCaptureChn, &stStat);
                if (ret != MI_SUCCESS || stStat.u32CurPacks == 0)
                {
                    usleep(10000);
                }
                else
                {
                    memset(stPack, 0, 336);
                    stStream.pstPack = &stPack[0];
                    if (stStat.u32CurPacks > sizeof(stPack) / sizeof(stPack[0]))
                        stStat.u32CurPacks = sizeof(stPack) / sizeof(stPack[0]);
                    stStream.u32PackCount = stStat.u32CurPacks;
                    ret = MI_VENC_GetStream(vencCaptureChn, &stStream, 40);
                    if (ret == MI_SUCCESS)
                    {
                        int i;
                        int size = 0;
                        int offset = 0;
                        for (i = 0; stStat.u32CurPacks > i; i++)
                        {
                            size = stStream.pstPack[i].u32Len + size;
                        }
                        ret = MI_IQSERVER_CheckBuffSize(pGetBuf, size);
                        if (ret == MI_SUCCESS)
                        {
                            pGetBuf->u32ContentSize = size;
                            for (i = 0; stStat.u32CurPacks > i; i++)
                            {
                                memcpy(&pGetBuf->pAddr[offset], stStream.pstPack[i].pu8Addr, stStream.pstPack[i].u32Len);
                                offset = stStream.pstPack[i].u32Len + offset;
                            }
                            printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 550);
                            printf("JPEG size:%d\n", size);
                            printf("\033[0m");
                        }
                        ret = MI_VENC_ReleaseStream(vencCaptureChn, &stStream);
                        break;
                    }
                }
            }
            MI_VENC_StopRecvPic(vencCaptureChn);
        }
        MI_SYS_UnBindChnPort(&stVpeChnPort, &stVencChnPort);
    }
    MI_VENC_DestroyChn(vencCaptureChn);
    MI_VPE_DisablePort(vpeChn, 1);
    return ret;
}

int MI_IQSERVER_GetCameraMode(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf)
{
    int ret = 0;
    MI_BOOL hdrMode;
    int *CmdData = (int *)pCmdBuf->pAddr;
    int *GetData = (int *)pGetBuf->pAddr;

    if (pCmdBuf->pAddr == NULL || pGetBuf->pAddr == NULL)
    {
        return ret;
    }
    if ((*CmdData) < 0 || (*CmdData) > 0)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 579);
        puts("Error parameter mode failed ");
        printf("\033[0m");
        return ret;
    }
    if ((*CmdData) == 0)
    {
        MI_SNR_GetPlaneMode(g_sensorPad, &hdrMode);
        printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 586);
        printf("hdrMode:%d\n", hdrMode);
        printf("\033[0m");
        *GetData = hdrMode;
        pGetBuf->u32ContentSize = 1;
        g_expMode = 0;
    }
    return ret;
}

static void Convert12BitsTo16Bits(unsigned char *pInbuf, short unsigned int *pOutbuf, long unsigned int *pu32InSize, long unsigned int *pu32OutSize)
{
    *pOutbuf = (((((*pInbuf) * 16)) & 4080)) + ((pInbuf[1] << 12));
    pOutbuf[1] = ((pInbuf[1] & 240)) + ((pInbuf[2] << 8));
    pOutbuf[2] = ((((pInbuf[3] * 16)) & 4080)) + ((pInbuf[4] << 12));
    pOutbuf[3] = ((pInbuf[4] & 240)) + ((pInbuf[5] << 8));
    *pu32InSize = 6;
    *pu32OutSize = 4;
}

static void Convert10BitsTo16Bits(unsigned char *pInbuf, short unsigned int *pOutbuf, long unsigned int *pu32InSize, long unsigned int *pu32OutSize)
{
    *pOutbuf = (((((*pInbuf) * 64)) & 16320)) + ((pInbuf[1] << 14));
    pOutbuf[1] = ((((pInbuf[1] * 16)) & 4032)) + ((pInbuf[2] << 12));
    pOutbuf[2] = ((((pInbuf[2] * 4)) & 960)) + ((pInbuf[3] << 10));
    pOutbuf[3] = ((pInbuf[3] & 192)) + ((pInbuf[4] << 8));
    *pu32InSize = 5;
    *pu32OutSize = 4;
}

static void Convert8BitsTo16Bits(unsigned char *pInbuf, short unsigned int *pOutbuf, long unsigned int *pu32InSize, long unsigned int *pu32OutSize)
{
    *pOutbuf = (*pInbuf) << 8;
    pOutbuf[1] = pInbuf[1] << 8;
    pOutbuf[2] = pInbuf[2] << 8;
    pOutbuf[3] = pInbuf[3] << 8;
    *pu32InSize = 4;
    *pu32OutSize = 4;
}

static void ConvertOneLineTo16Bits(unsigned char *pbufin, short unsigned int *pbufout, long unsigned int ulinbufsize, long unsigned int uloutbufsize, short unsigned int usbitwidth)
{
    long unsigned int u32InSize;
    long unsigned int u32OutSize;
    long unsigned int InCnt = 0;
    long unsigned int OutCnt = 0;

    memset(pbufout, 0, uloutbufsize);
    u32InSize = 0;
    for (u32OutSize = 0; u32InSize < ulinbufsize && u32OutSize < uloutbufsize; u32OutSize = OutCnt + u32OutSize)
    {
        if (usbitwidth == 12)
        {
            Convert12BitsTo16Bits(pbufin, pbufout, &InCnt, &OutCnt);
        }
        else if (usbitwidth == 10)
        {
            Convert10BitsTo16Bits(pbufin, pbufout, &InCnt, &OutCnt);
        }
        else if (usbitwidth == 8)
        {
            Convert8BitsTo16Bits(pbufin, pbufout, &InCnt, &OutCnt);
        }
        else
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 776);
            printf("unsupport bit width:%d\n", usbitwidth);
            printf("\033[0m");
            return;
        }
        pbufin = &pbufin[InCnt];
        pbufout = &pbufout[OutCnt];
        u32InSize = InCnt + u32InSize;
    }
}

static void ConvertRawImageTo16Bits(void *pBufin, void *pBufout, short unsigned int u16Width, short unsigned int u16Height, MI_SYS_DataPrecision_e eBitDepth, MI_BOOL bReverse)
{
    unsigned char *pbufin;
    short unsigned int *pbufout;
    long unsigned int buf_size_in;
    long unsigned int buf_size_out;
    long unsigned int linecnt = 0;
    short unsigned int bitwidth = 0;
    unsigned int read_offset = 0;
    unsigned int write_offset = 0;

    if (eBitDepth == E_MI_SYS_DATA_PRECISION_8BPP)
    {
        buf_size_in = (((u16Width + 15)) / 16) * 16;
        bitwidth = 8;
    }
    else if (eBitDepth == E_MI_SYS_DATA_PRECISION_10BPP)
    {
        buf_size_in = (((u16Width + 63)) / 64) * 80;
        bitwidth = 10;
    }
    else if (eBitDepth == E_MI_SYS_DATA_PRECISION_12BPP)
    {
        buf_size_in = (((u16Width + 31)) / 32) * 48;
        bitwidth = 12;
    }
    else
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 813);
        printf("Error! Don't need to convert image!!!eBitDepth = %d\n", eBitDepth);
        printf("\033[0m");
        return;
    }
    buf_size_out = ((((u16Width + 7)) / 8) * 16) >> 1;
    read_offset = bReverse != 0 ? ((u16Height - 1) * buf_size_in) : 0;
    write_offset = bReverse != 0 ? ((u16Height - 1) * buf_size_out) : 0;
    linecnt = 0;
    pbufin = pBufin + read_offset;
    pbufout = (write_offset * 2) + pBufout;
    while (linecnt < u16Height)
    {
        ConvertOneLineTo16Bits(pbufin, pbufout, buf_size_in, buf_size_out, bitwidth);
        linecnt++;
        pbufin = &pbufin[bReverse != 0 ? -buf_size_in : buf_size_in];
        pbufout += bReverse != 0 ? -buf_size_out : buf_size_out;
    }
}

static int MI_IQSERVER_GetSensorRawData_ByWDMA(MI_U32 vpeChn, MI_IQSERVER_Buff_t *pGetBuf)
{
    void *virt_addr = NULL;
    MI_U32 buffersize = 0;
    MI_U32 u32PhysAddr = 0;
    MI_U32 u32MiuAddr = 0;
    MI_U32 u32isp_out_image_count = 0;
    MI_U32 u32timeout = 0;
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
    MI_BOOL hdrMode = 0;
    MI_SNR_GetPlaneMode(g_sensorPad, &hdrMode);
    if (g_expMode == 0)
    {
        eNode = eRawStoreNode_P0TAIL;
    }
    else if (hdrMode != 0)
    {
        eNode = eRawStoreNode_P1HEAD;
    }
    else
    {
        eNode = eRawStoreNode_P0TAIL;
    }
    if (hdrMode != 0)
    {
        g_expMode = g_expMode ^ 1;
    }
    timage_resolution.u32Node = eNode;
    MI_ISP_CUS3A_GetImageResolution(vpeChn, &timage_resolution);
    timage_resolution.u32image_width = (timage_resolution.u32image_width + 3) & ~ 3;
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 889);
    printf("Image width=%d, height=%d, depth=%u\n", timage_resolution.u32image_width, timage_resolution.u32image_height, timage_resolution.u32PixelDepth);
    printf("\033[0m");
    buffersize = (((timage_resolution.u32image_width + 7) & ~ 7) * timage_resolution.u32image_height) * 2;
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 893);
    printf("BUFFER SIZE %d \n", buffersize);
    printf("\033[0m");
    if (buffersize == 0)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 896);
        puts("Error! Buffer size is 0.");
        printf("\033[0m");
        ret = 1;
    }
    else
    {
        virt_addr = MI_IQSERVER_pAllocDmaBuffer("iqsvr_sensor_out", buffersize, &u32PhysAddr, &u32MiuAddr, 0);
        if (virt_addr == NULL)
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 904);
            puts("Error! Allocate buffer Error!!!");
            printf("\033[0m");
            ret = 3;
        }
        else
        {
            if (eNode == eRawStoreNode_P1HEAD)
            {
                thdr_raw_image.u32enable = 1;
                thdr_raw_image.u32image_width = timage_resolution.u32image_width;
                thdr_raw_image.u32image_height = timage_resolution.u32image_height;
                thdr_raw_image.u32physical_address = u32MiuAddr;
                thdr_raw_image.u32Node = eNode;
                thdr_raw_image.u32PixelDepth = timage_resolution.u32PixelDepth;
                MI_ISP_CUS3A_CaptureHdrRawImage(vpeChn, &thdr_raw_image);
                u32timeout = 100;
                do
                {
                    usleep(10000);
                    MI_ISP_CUS3A_GetISPOutImageCount(vpeChn, &u32isp_out_image_count);
                } while (u32isp_out_image_count <= 1 && --u32timeout != 0);
                printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 926);
                printf("HDR raw image count:%d, time:%d ms.\n", u32isp_out_image_count, (100 - u32timeout) * 10);
                printf("\033[0m");
                thdr_raw_image.u32enable = 0;
                MI_ISP_CUS3A_CaptureHdrRawImage(vpeChn, &thdr_raw_image);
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
                    ConvertRawImageTo16Bits(virt_addr, virt_addr, thdr_raw_image.u32image_width, thdr_raw_image.u32image_height, ePrecision, 1);
                }
            }
            else
            {
                tisp_out_image.u32enable = 1;
                tisp_out_image.u32image_width = timage_resolution.u32image_width;
                tisp_out_image.u32image_height = timage_resolution.u32image_height;
                tisp_out_image.u32physical_address = u32PhysAddr;
                tisp_out_image.u32Node = eNode;
                MI_ISP_CUS3A_EnableISPOutImage(vpeChn, &tisp_out_image);
                u32timeout = 100;
                do
                {
                    usleep(10000);
                    MI_ISP_CUS3A_GetISPOutImageCount(vpeChn, &u32isp_out_image_count);
                } while (u32isp_out_image_count <= 1 && --u32timeout != 0);
                printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 974);
                printf("sensor raw image count:%d, time:%d ms.\n", u32isp_out_image_count, (100 - u32timeout) * 10);
                printf("\033[0m");
                tisp_out_image.u32enable = 0;
                MI_ISP_CUS3A_EnableISPOutImage(vpeChn, &tisp_out_image);
            }
            iqsvr_buff = *pGetBuf;
            pGetBuf->pAddr = (MI_U8 *)&iqsvr_buff_array;
            pGetBuf->u32ContentSize = buffersize;
            pGetBuf->u32Size = buffersize;
            iqsvr_buff_array.type = 2;
            iqsvr_buff_array.buff.pAddr = virt_addr;
            iqsvr_buff_array.buff.u32Size = buffersize;
            iqsvr_buff_array.buff.u32ContentSize = buffersize;
            iqsvr_buff_array.reserved = u32MiuAddr;
        }
    }
    return ret;
}

static int MI_IQSERVER_GetSensorRawData(MI_IQSERVER_Buff_t *pGetBuf)
{
    int ret = -1;
    int TryTimes = 30;
    MI_S32 errCode = 0;
    MI_BOOL hdrMode = 0;
    MI_U32 sensor_16bit_size = 0;
    MI_U32 u32AllocSize = 0;
    MI_U32 u32CopySize = 0;
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE hHandle;
    MI_SNR_PlaneInfo_t stSnrPlane0Info;
    void *virt_addr;
    MI_U32 u32PhysAddr = 0;
    MI_U32 u32MiuAddr = 0;
    MI_U32 mem_type = 0;

    if (pGetBuf->pAddr == NULL)
    {
        return ret;
    }
    if (MI_SNR_GetPlaneInfo(g_sensorPad, 0, &stSnrPlane0Info) != MI_SUCCESS)
    {
        printf("\033[1;31m[iqsvr err]:%s: no sensor on pad %d\n\033[0m", __FUNCTION__, g_sensorPad);
        return -1;
    }
    MI_SNR_GetPlaneMode(g_sensorPad, &hdrMode);
    vifIdleDev = MI_IQSERVER_GetVifBySensorPadID(g_sensorPad);
    vifIdleChn = MI_IQSERVER_GetVifChannelByDeviceID(vifIdleDev);
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1032);
    printf("get raw vif is %d, sensor id is %d\n", vifIdleDev, g_sensorPad);
    printf("\033[0m");
    memset(&stChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    stChnPort.eModId = E_MI_MODULE_ID_VIF;
    stChnPort.u32DevId = vifIdleDev;
    stChnPort.u32ChnId = vifIdleChn;
    stChnPort.u32PortId = 0;
    MI_SYS_SetChnOutputPortDepth(&stChnPort, 2, 4);
    sensor_width = stSnrPlane0Info.stCapRect.u16Width;
    sensor_height = stSnrPlane0Info.stCapRect.u16Height;
    if (hdrMode != 0)
    {
        sensor_height *= 2;
    }
    sensor_16bit_size = (sensor_width * sensor_height) * 2;
    /* ConvertRawImageTo16Bits() writes rows of a multiple of 8 pixels. */
    u32AllocSize = (((sensor_width + 7) / 8) * 8 * sensor_height) * 2;
    mem_type = MI_IQSERVER_GetPictureMemType(u32AllocSize);
    if (mem_type == 0)
    {
        ret = MI_IQSERVER_CheckBuffSize(pGetBuf, u32AllocSize);
        if (ret != 0)
        {
            goto out;
        }
    }
    else if (mem_type == 1)
    {
        virt_addr = MI_IQSERVER_pAllocDmaBuffer("iqsvr_sensor_out", u32AllocSize, &u32PhysAddr, &u32MiuAddr, 0);
        if (virt_addr == NULL)
        {
            goto out;
        }
    }
    while (TryTimes-- != 0)
    {
        errCode = MI_SYS_ChnOutputPortGetBuf(&stChnPort, &stBufInfo, &hHandle);
        if (errCode == 0)
        {
            pGetBuf->u32ContentSize = sensor_16bit_size;
            printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1073);
            printf("compress mode %d \n", stBufInfo.stFrameData.eCompressMode);
            printf("\033[0m");
            u32CopySize = stBufInfo.stFrameData.u32BufSize < u32AllocSize ? stBufInfo.stFrameData.u32BufSize : u32AllocSize;
            if (stBufInfo.stFrameData.eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
            {
                if (FBD_Execute == NULL)
                {
                    printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1073);
                    puts("compressed picture, but the program has no libfbc_decode");
                    printf("\033[0m");
                    MI_SYS_ChnOutputPortPutBuf(hHandle);
                    pGetBuf->u32ContentSize = 0;
                    ret = -1;
                    break;
                }
                if (mem_type == 0)
                {
                    FBD_Execute(stBufInfo.stFrameData.pVirAddr[0], pGetBuf->pAddr, sensor_width, sensor_height);
                }
                else
                {
                    FBD_Execute(stBufInfo.stFrameData.pVirAddr[0], virt_addr, sensor_width, sensor_height);
                }
            }
            else if (mem_type == 0)
            {
                memcpy(pGetBuf->pAddr, stBufInfo.stFrameData.pVirAddr[0], u32CopySize);
                if (stSnrPlane0Info.ePixPrecision != E_MI_SYS_DATA_PRECISION_14BPP)
                {
                    ConvertRawImageTo16Bits(stBufInfo.stFrameData.pVirAddr[0], pGetBuf->pAddr, sensor_width, sensor_height, stSnrPlane0Info.ePixPrecision, 0);
                }
            }
            else
            {
                memcpy(virt_addr, stBufInfo.stFrameData.pVirAddr[0], u32CopySize);
                if (stSnrPlane0Info.ePixPrecision != E_MI_SYS_DATA_PRECISION_14BPP)
                {
                    ConvertRawImageTo16Bits(stBufInfo.stFrameData.pVirAddr[0], virt_addr, sensor_width, sensor_height, stSnrPlane0Info.ePixPrecision, 0);
                }
            }
            if (mem_type == 1)
            {
                iqsvr_buff = *pGetBuf;
                pGetBuf->pAddr = (MI_U8 *)&iqsvr_buff_array;
                pGetBuf->u32ContentSize = sensor_16bit_size;
                pGetBuf->u32Size = sensor_16bit_size;
                iqsvr_buff_array.type = 2;
                iqsvr_buff_array.buff.pAddr = virt_addr;
                iqsvr_buff_array.buff.u32Size = u32AllocSize;
                iqsvr_buff_array.buff.u32ContentSize = sensor_16bit_size;
                iqsvr_buff_array.reserved = u32MiuAddr;
            }
            printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1121);
            printf("size:%d, width:%d, height:%d\n", sensor_16bit_size, stBufInfo.stFrameData.u16Width, stBufInfo.stFrameData.u16Height);
            printf("\033[0m");
            MI_SYS_ChnOutputPortPutBuf(hHandle);
            ret = 0;
            break;
        }
        usleep(10000);
    }
    if (TryTimes <= 0)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1132);
        printf("err:%x\n", errCode);
        printf("\033[0m");
    }
    if (mem_type == 1 && iqsvr_buff_array.buff.pAddr != virt_addr)
    {
        MI_IQSERVER_FreeDmaBuffer("iqsvr_sensor_out", u32MiuAddr, virt_addr, u32AllocSize);
    }
out:
    return ret;
}

static MI_S32 MI_IQSERVER_GetRawDataCommon(MI_U32 channel, MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 ret = -1;
    MI_S32 nVifDevice = -1;
    MI_VIF_DevAttr_t stVifDeviceAttr;

    memset(&stVifDeviceAttr, 0, sizeof(MI_VIF_DevAttr_t));
    nVifDevice = MI_IQSERVER_GetVifBySensorPadID(g_sensorPad);
    if (nVifDevice < 0)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1150);
        puts("vif device not enable ");
        printf("\033[0m");
        return ret;
    }
    if (MI_VIF_GetDevAttr(nVifDevice, &stVifDeviceAttr) != 0)
    {
        return ret;
    }
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1159);
    printf("vif work mode is %d\n", stVifDeviceAttr.eWorkMode);
    printf("\033[0m");
    if (stVifDeviceAttr.eWorkMode == E_MI_VIF_WORK_MODE_RGB_REALTIME)
    {
        ret = MI_IQSERVER_GetSensorRawData_ByWDMA(channel, pGetBuf);
    }
    else
    {
        ret = MI_IQSERVER_GetSensorRawData(pGetBuf);
    }
    return ret;
}

static void MI_IQSERVER_GetDepth(MI_BOOL hdrMode, MI_U32 *pUserDepth, MI_U32 *pSysDepth)
{
    MI_U32 nUserDepth = 0;
    MI_U32 nSysDepth = 0;

    if (g_rawCount != 0)
    {
        if (hdrMode != 0)
        {
            nUserDepth = g_rawCount >> 1;
            if ((g_rawCount & 1) != 0)
            {
                nUserDepth++;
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

static int MI_IQSERVER_GetSensorRawStream(MI_IQSERVER_Buff_t *pGetBuf)
{
    int ret = -1;
    int TryTimes = 30;
    MI_U32 nFrameCount = 0;
    MI_S32 errCode = 0;
    MI_BOOL hdrMode = 0;
    MI_U32 sensor_16bit_size = 0;
    MI_U32 nUserDepth = g_rawCount;
    MI_U32 nSysDepth = g_rawCount + 3;
    MI_U32 nMaxFrameCount = g_rawCount;
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE hHandle;
    MI_SNR_PlaneInfo_t stSnrPlane0Info;
    MI_IQSERVER_BuffArray_t *ptail;

    if (FBD_Execute == NULL)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1229);
        puts("a raw stream needs libfbc_decode in the program");
        printf("\033[0m");
        return ret;
    }
    if (MI_SNR_GetPlaneInfo(g_sensorPad, 0, &stSnrPlane0Info) != MI_SUCCESS)
    {
        printf("\033[1;31m[iqsvr err]:%s: no sensor on pad %d\n\033[0m", __FUNCTION__, g_sensorPad);
        return -1;
    }
    MI_SNR_GetPlaneMode(g_sensorPad, &hdrMode);
    vifIdleDev = MI_IQSERVER_GetVifBySensorPadID(g_sensorPad);
    vifIdleChn = MI_IQSERVER_GetVifChannelByDeviceID(vifIdleDev);
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1229);
    printf("get raw vif is %d, sensor id is %d\n", vifIdleDev, g_sensorPad);
    printf("\033[0m");
    memset(&stChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    stChnPort.eModId = E_MI_MODULE_ID_VIF;
    stChnPort.u32DevId = vifIdleDev;
    stChnPort.u32ChnId = vifIdleChn;
    stChnPort.u32PortId = 0;
    MI_IQSERVER_GetDepth(hdrMode, &nUserDepth, &nSysDepth);
    MI_SYS_SetChnOutputPortDepth(&stChnPort, nUserDepth, nSysDepth);
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1239);
    printf("set vif depth to (%d,%d)\n", nUserDepth, nSysDepth);
    printf("\033[0m");
    if (hdrMode != 0)
    {
        nMaxFrameCount = g_rawCount >> 1;
    }
    sensor_bits = stSnrPlane0Info.ePixPrecision;
    sensor_width = stSnrPlane0Info.stCapRect.u16Width;
    sensor_height = stSnrPlane0Info.stCapRect.u16Height;
    if (hdrMode != 0)
    {
        sensor_height *= 2;
    }
    sensor_16bit_size = (sensor_width * sensor_height) * 2;
    ret = MI_IQSERVER_CheckBuffSize(pGetBuf, sensor_16bit_size);
    if (ret != MI_SUCCESS)
    {
        return ret;
    }
    iqsvr_buff = *pGetBuf;
    pGetBuf->pAddr = (MI_U8 *)&iqsvr_buff_array;
    pGetBuf->u32ContentSize = 0;
    pGetBuf->u32Size = 0;
    ptail = &iqsvr_buff_array;
    while (TryTimes-- != 0)
    {
        errCode = MI_SYS_ChnOutputPortGetBuf(&stChnPort, &stBufInfo, &hHandle);
        if (errCode == 0)
        {
            pGetBuf->u32ContentSize += sensor_16bit_size;
            printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1274);
            printf("get raw size:%d, decoded size:%d\n", stBufInfo.stFrameData.u32BufSize, sensor_16bit_size);
            printf("\033[0m");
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
                MI_IQSERVER_BuffArray_t *p = malloc(28);
                if (p == NULL)
                {
                    printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1289);
                    printf("malloc size:%d buff failed\n", 28);
                    printf("\033[0m");
                    MI_SYS_ChnOutputPortPutBuf(hHandle);
                    break;
                }
                memset(p, 0, sizeof(MI_IQSERVER_BuffArray_t));
                p->buff.pAddr = stBufInfo.stFrameData.pVirAddr[0];
                p->buff.u32Size = stBufInfo.stFrameData.u32BufSize;
                p->buff.u32ContentSize = stBufInfo.stFrameData.u32BufSize;
                p->reserved = hHandle;
                ptail->next = p;
                p->back = ptail;
                ptail = p;
            }
            ret = 0;
            TryTimes = 30;
            nFrameCount++;
            if (nMaxFrameCount != 0)
            {
                if (nFrameCount >= nMaxFrameCount)
                {
                    break;
                }
            }
        }
        usleep(10000);
    }
    if (TryTimes <= 0)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1318);
        printf("err:%x\n", errCode);
        printf("\033[0m");
    }
    return ret;
}

static MI_S32 MI_IQSERVER_GetSensorRawStreamByWDMA(MI_U32 vpeChn, MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_U32 buffersize;
    MI_U32 u32PhysAddr = 0;
    MI_U32 u32MiuAddr = 0;
    MI_U32 u32isp_out_image_count = 0;
    MI_U32 u32timeout = 0;
    CusImageResolution_t timage_resolution;
    CusISPOutImage_t tisp_out_image;
    CusHdrRawImage_t thdr_raw_image;
    CameraRawStoreNode_e eNode;
    MI_SYS_DataPrecision_e ePrecision = E_MI_SYS_DATA_PRECISION_16BPP;
    MI_U32 nMaxFrameCount = g_rawCount;
    MI_U32 nFrameCount = 0;
    MI_S32 ret = MI_SUCCESS;
    MI_IQSERVER_BuffArray_t *ptail;

    if (pGetBuf->pAddr == NULL)
    {
        return 2;
    }
    MI_BOOL hdrMode = 0;
    MI_SNR_GetPlaneMode(g_sensorPad, &hdrMode);
    iqsvr_buff = *pGetBuf;
    pGetBuf->pAddr = (MI_U8 *)&iqsvr_buff_array;
    pGetBuf->u32ContentSize = 0;
    pGetBuf->u32Size = 0;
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
        else if (hdrMode != 0)
        {
            eNode = eRawStoreNode_P1HEAD;
        }
        else
        {
            eNode = eRawStoreNode_P0TAIL;
        }
        if (hdrMode != 0)
        {
            g_expMode = g_expMode ^ 1;
        }
        timage_resolution.u32Node = eNode;
        MI_ISP_CUS3A_GetImageResolution(vpeChn, &timage_resolution);
        timage_resolution.u32image_width = (timage_resolution.u32image_width + 3) & ~ 3;
        printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1389);
        printf("Image width=%d, height=%d, depth=%u\n", timage_resolution.u32image_width, timage_resolution.u32image_height, timage_resolution.u32PixelDepth);
        printf("\033[0m");
        buffersize = (((timage_resolution.u32image_width + 7) & ~ 7) * timage_resolution.u32image_height) * 2;
        printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1393);
        printf("BUFFER SIZE %d \n", buffersize);
        printf("\033[0m");
        if (buffersize == 0)
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1397);
            puts("Error! Buffer size is 0.");
            printf("\033[0m");
            ret = 1;
            return ret;
        }
        void *virt_addr = MI_IQSERVER_pAllocDmaBuffer("iqsvr_sensor_out", buffersize, &u32PhysAddr, &u32MiuAddr, 0);
        if (virt_addr == NULL)
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1405);
            puts("Error! Allocate buffer Error!!!");
            printf("\033[0m");
            ret = 3;
            break;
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
            MI_ISP_CUS3A_CaptureHdrRawImage(vpeChn, &thdr_raw_image);
            u32timeout = 100;
            do
            {
                usleep(10000);
                MI_ISP_CUS3A_GetISPOutImageCount(vpeChn, &u32isp_out_image_count);
            } while (u32isp_out_image_count <= 1 && --u32timeout != 0);
            printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1427);
            printf("HDR raw image count:%d, time:%d ms.\n", u32isp_out_image_count, (100 - u32timeout) * 10);
            printf("\033[0m");
            thdr_raw_image.u32enable = 0;
            MI_ISP_CUS3A_CaptureHdrRawImage(vpeChn, &thdr_raw_image);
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
                ConvertRawImageTo16Bits(virt_addr, virt_addr, thdr_raw_image.u32image_width, thdr_raw_image.u32image_height, ePrecision, 1);
            }
        }
        else
        {
            tisp_out_image.u32enable = 1;
            tisp_out_image.u32image_width = timage_resolution.u32image_width;
            tisp_out_image.u32image_height = timage_resolution.u32image_height;
            tisp_out_image.u32physical_address = u32MiuAddr;
            tisp_out_image.u32Node = eNode;
            MI_ISP_CUS3A_EnableISPOutImage(vpeChn, &tisp_out_image);
            u32timeout = 100;
            do
            {
                usleep(10000);
                MI_ISP_CUS3A_GetISPOutImageCount(vpeChn, &u32isp_out_image_count);
            } while (u32isp_out_image_count <= 1 && --u32timeout != 0);
            printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1465);
            printf("sensor raw image count:%d, time:%d ms.\n", u32isp_out_image_count, (100 - u32timeout) * 10);
            printf("\033[0m");
            tisp_out_image.u32enable = 0;
            MI_ISP_CUS3A_EnableISPOutImage(vpeChn, &tisp_out_image);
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
            MI_IQSERVER_BuffArray_t *p = malloc(28);
            if (p == NULL)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1484);
                printf("malloc size:%d buff failed\n", 28);
                printf("\033[0m");
                MI_IQSERVER_FreeDmaBuffer("iqsvr_sensor_out", u32MiuAddr, virt_addr, buffersize);
                break;
            }
            memset(p, 0, sizeof(MI_IQSERVER_BuffArray_t));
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
        if (nMaxFrameCount != 0)
        {
            if (nFrameCount >= nMaxFrameCount)
            {
                break;
            }
        }
    }
    return ret;
}

static MI_S32 MI_IQSERVER_GetRawStreamCommon(MI_U32 channel, MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 ret = -1;
    MI_S32 nVifDevice = -1;
    MI_VIF_DevAttr_t stVifDeviceAttr;

    memset(&stVifDeviceAttr, 0, sizeof(MI_VIF_DevAttr_t));
    nVifDevice = MI_IQSERVER_GetVifBySensorPadID(g_sensorPad);
    if (nVifDevice < 0)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1523);
        puts("vif device not enable ");
        printf("\033[0m");
        return ret;
    }
    if (MI_VIF_GetDevAttr(nVifDevice, &stVifDeviceAttr) != 0)
    {
        return ret;
    }
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1532);
    printf("vif work mode is %d\n", stVifDeviceAttr.eWorkMode);
    printf("\033[0m");
    if (stVifDeviceAttr.eWorkMode == E_MI_VIF_WORK_MODE_RGB_REALTIME)
    {
        ret = MI_IQSERVER_GetSensorRawStreamByWDMA(channel, pGetBuf);
    }
    else
    {
        ret = MI_IQSERVER_GetSensorRawStream(pGetBuf);
    }
    return ret;
}

int MI_IQSERVER_GetPicture(int channel, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf)
{
    int ret = -1;
    int *CmdData = (int *)pCmdBuf->pAddr;
    int CmdLength = CmdLen >> 2;

    if (pCmdBuf->pAddr == NULL || CmdLength <= 1 || pGetBuf->pAddr == NULL)
    {
        return ret;
    }
    if ((*CmdData) < 0 || (*CmdData) > 5)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1558);
        puts("Error parameter mode failed ");
        printf("\033[0m");
        return ret;
    }
    if ((*CmdData) == 2)
    {
        ret = MI_IQSERVER_GetRawDataCommon(channel, pGetBuf);
    }
    else if ((*CmdData) == 1)
    {
        ret = MI_IQSERVER_GetRawStreamCommon(channel, pGetBuf);
    }
    else if ((*CmdData) == 5)
    {
        ret = MI_IQSERVER_GetJpeg(channel, pGetBuf);
    }
    else if ((*CmdData) == 0)
    {
        ret = MI_IQSERVER_GetSCLOutput(channel, pGetBuf);
    }
    else if ((*CmdData) == 3)
    {
        ret = MI_IQSERVER_GetIspOutput(channel, pGetBuf);
    }
    return ret;
}

int MI_IQSERVER_DownloadFile(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf)
{
    int ret = -1;
    MI_U16 apiId = *(MI_U16 *)(pCmdBuf->pAddr);
    MI_U16 paramNum = *(MI_U16 *)(pCmdBuf->pAddr + 2);
    MI_U32 *paramOffset = (MI_U32 *)(pCmdBuf->pAddr + 4);
    struct timeval start;
    struct timeval end;
    MI_U32 diff;
    double elapsed_time;

    gettimeofday(&start, 0);
    if (apiId == 2)
    {
        char *pData = NULL;
        MI_S32 data_size;
        ret = IQSERVER_load_xml_data(&pData, &data_size);
        if (ret != -1)
        {
            paramNum = 1;
            ret = MI_IQSERVER_CheckBuffSize(pGetBuf, data_size + 8);
            if (ret != -1)
            {
                pGetBuf->u32ContentSize = ((paramNum + 1) * 4) + data_size;
                *paramOffset = 0;
                *(MI_U16 *)(pGetBuf->pAddr) = apiId;
                *(MI_U16 *)(pGetBuf->pAddr + 2) = paramNum;
                *(MI_U32 *)(pGetBuf->pAddr + 4) = *paramOffset;
                memcpy((pGetBuf->pAddr + 8), pData, data_size);
            }
            if (pData != NULL)
            {
                free(pData);
            }
        }
        else
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1658);
            printf("%s not found!\n", "isp_api.xml");
            printf("\033[0m");
        }
    }
    gettimeofday(&end, 0);
    diff = (((end.tv_sec - start.tv_sec) * 1000000) + end.tv_usec) - start.tv_usec;
    elapsed_time = (((double)(end.tv_sec - start.tv_sec)) * 1000.0) + (((double)(end.tv_usec - start.tv_usec)) / 1000.0);
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1671);
    printf("ID = %5d, cost time(us) = %7d\n", apiId, diff);
    printf("\033[0m");
    return ret;
}

int MI_IQSERVER_UploadFile(char *CmdBuf, int CmdLen, char *GetBuf, int *GetLen, MI_IQSERVER_ResCode_e *ResCode)
{
    return -1;
}

/* There are up to 6 parameters; the table of their offsets and at least
   "size" bytes after it were received. */
static int _MI_IQSERVER_HasParams(const MI_U8 *pCmd, MI_U32 CmdLen, MI_U32 size)
{
    MI_U32 header = 4;

    if (CmdLen < header || *(const MI_U16 *)(pCmd + 2) > 6)
        return 0;
    header += *(const MI_U16 *)(pCmd + 2) * 4;
    return CmdLen >= header && CmdLen - header >= size;
}

/* The client may ask only for a channel that the program has created. */
static MI_BOOL _MI_IQSERVER_IsVpeChn(MI_S32 channel)
{
    MI_VPE_ChannelAttr_t stAttr = {0};

    return channel >= 0 && channel <= 15 && MI_VPE_GetChannelAttr(channel, &stAttr) == MI_SUCCESS;
}

int MI_IQSERVER_GetApi(int channel, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf, MI_IQSERVER_Buff_t *pISPBuf)
{
    int ret = -1;
    struct timeval start;
    struct timeval end;
    MI_U32 diff;
    double elapsed_time;
    MI_U32 apiLen;

    if (pCmdBuf == NULL || pGetBuf == NULL || pISPBuf == NULL)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1744);
        printf("null point, pCmdBuf = %p, pGetBuf = %p, pISPBuf = %p\n", pCmdBuf, pGetBuf, pISPBuf);
        printf("\033[0m");
        return ret;
    }
    if (pCmdBuf->pAddr == NULL || CmdLen <= 1 || pGetBuf->pAddr == NULL || pISPBuf->pAddr == NULL)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1750);
        printf("param error cmdlen = %d CmdBuf = %p GetBuf = %p, ISPBuf = %p\n", CmdLen, pCmdBuf->pAddr, pGetBuf->pAddr, pISPBuf->pAddr);
        printf("\033[0m");
        return ret;
    }
    MI_U16 apiId = *(MI_U16 *)(pCmdBuf->pAddr);
    MI_U16 paramNum = 1;
    MI_U32 paramOffset[6] = {0};
    gettimeofday(&start, 0);
    /* This "get" takes a physical address to write pictures to from the buffer, which holds the client's data. */
    if (apiId != ID_API_CUS_ENABLE_ISP_OUT_IMAGE)
        ret = MI_ISP_GET_ALL(channel, apiId, &apiLen, pISPBuf->pAddr);
    if (ret == MI_SUCCESS)
    {
        paramNum = paramNum;
        pGetBuf->u32ContentSize = ((paramNum + 1) * 4) + apiLen;
        paramOffset[0] = 0;
        *(MI_U16 *)(pGetBuf->pAddr) = apiId;
        *(MI_U16 *)(pGetBuf->pAddr + 2) = paramNum;
        *(MI_U32 *)(pGetBuf->pAddr + 4) = paramOffset[0];
        memcpy((pGetBuf->pAddr + 8), pISPBuf->pAddr, apiLen);
    }
    switch (apiId)
    {
        case 10243:
        {
            if (!_MI_IQSERVER_HasParams(pCmdBuf->pAddr, CmdLen, 4))
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1787);
                printf("param error cmdlen = %d\n", CmdLen);
                printf("\033[0m");
                ret = -1;
                break;
            }
            MI_ISP_API_BYPASS_TYPE_t *stParam = (MI_ISP_API_BYPASS_TYPE_t *)pISPBuf->pAddr;
            paramNum = *(MI_U16 *)(pCmdBuf->pAddr + 2);
            stParam->bEnable = SS_BYPASS_OFF;
            stParam->eAPIIndex = *(MI_U32 *)(&pCmdBuf->pAddr[paramNum * 4 + 4]);
            ret = MI_ISP_IQ_GetAPIBypassMode(channel, stParam);
            pGetBuf->u32ContentSize = (paramNum + 2) * 4;
            paramOffset[0] = 0;
            *(MI_U16 *)(pGetBuf->pAddr) = apiId;
            *(MI_U16 *)(pGetBuf->pAddr + 2) = paramNum;
            *(MI_U32 *)(pGetBuf->pAddr + 4) = paramOffset[0];
            *(MI_U32 *)(pGetBuf->pAddr + 8) = stParam->bEnable;
        }
            break;
        case 11800:
        case 11265:
        case 32:
        {
            if (!_MI_IQSERVER_HasParams(pCmdBuf->pAddr, CmdLen, 5 * 4))
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1787);
                printf("param error cmdlen = %d\n", CmdLen);
                printf("\033[0m");
                ret = -1;
                break;
            }
            CusSensorI2cParam_t *stParam = (CusSensorI2cParam_t *)pISPBuf->pAddr;
            paramNum = *(MI_U16 *)(pCmdBuf->pAddr + 2);
            paramOffset[0] = *(MI_U32 *)(pCmdBuf->pAddr + 4);
            stParam->u32SlaveAddr = *(MI_U32 *)(&pCmdBuf->pAddr[paramNum * 4 + 4]);
            stParam->u32RegLen = *(MI_U32 *)(&pCmdBuf->pAddr[paramNum * 4 + 8]);
            stParam->u32DataLen = *(MI_U32 *)(&pCmdBuf->pAddr[paramNum * 4 + 12]);
            stParam->u32I2cSpeed = *(MI_U32 *)(&pCmdBuf->pAddr[paramNum * 4 + 16]);
            stParam->u32Reg = *(MI_U32 *)(&pCmdBuf->pAddr[paramNum * 4 + 20]);
            stParam->u32Data = *(MI_U32 *)(&pCmdBuf->pAddr[paramNum * 4 + 24]);
            ret = MI_ISP_ReadSensorData(channel, stParam);
            paramNum = 1;
            pGetBuf->u32ContentSize = (paramNum + 2) * 4;
            paramOffset[0] = 0;
            *(MI_U16 *)(pGetBuf->pAddr) = apiId;
            *(MI_U16 *)(pGetBuf->pAddr + 2) = paramNum;
            *(MI_U32 *)(pGetBuf->pAddr + 4) = paramOffset[0];
            *(MI_U32 *)(pGetBuf->pAddr + 8) = stParam->u32Data;
        }
            break;
        case 101:
        {
            if (CmdLen <= 1)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1850);
                printf("param error cmdlen = %d\n", CmdLen);
                printf("\033[0m");
                ret = -1;
                break;
            }
            MI_ISP_API_CHANNEL_ID_TYPE_t *stParam = (MI_ISP_API_CHANNEL_ID_TYPE_t *)pISPBuf->pAddr;
            paramNum = 1;
            stParam->u32ChannelID = channel;
            pGetBuf->u32ContentSize = (paramNum + 2) * 4;
            paramOffset[0] = 0;
            *(MI_U16 *)(pGetBuf->pAddr) = apiId;
            *(MI_U16 *)(pGetBuf->pAddr + 2) = paramNum;
            *(MI_U32 *)(pGetBuf->pAddr + 4) = paramOffset[0];
            *(MI_U32 *)(pGetBuf->pAddr + 8) = stParam->u32ChannelID;
            ret = 0;
        }
            break;
        case 100:
        {
            FILE *fp = NULL;
            char buffer[1024] = {0};
            fp = fopen("/sys/devices/soc0/machine", "r");
            if (fp != NULL)
            {
                size_t bytes_read = fread(buffer, 1, 1024, fp);
                if (bytes_read == 0 || bytes_read == 1024)
                {
                    ret = -1;
                }
                else
                {
                    MI_U32 file_id = 0;
                    char *match = NULL;
                    char platform[32] = {0};
                    char chipname[32] = {0};
                    buffer[bytes_read] = 0;
                    match = strstr(&buffer[0], "INFINITY");
                    if (match != NULL)
                        sscanf(match, "%31s %31s", chipname, platform);
                    printf("%s %s\n", chipname, platform);
                    if (strcmp("INFINITY", &chipname[0]) == 0)
                    {
                        file_id = 0x6d65031b;
                    }
                    if (strcmp("INFINITY3", &chipname[0]) == 0)
                    {
                        file_id = 0x6d65031c;
                    }
                    if (strcmp("INFINITY2", &chipname[0]) == 0)
                    {
                        file_id = 0x6d65031d;
                    }
                    if (strcmp("INFINITY5", &chipname[0]) == 0)
                    {
                        file_id = 0x6d65031e;
                    }
                    if (strcmp("INFINITY6", &chipname[0]) == 0)
                    {
                        file_id = 0x6d650320;
                    }
                    if (strcmp("INFINITY6E", &chipname[0]) == 0)
                    {
                        file_id = 0x6d650321;
                    }
                    if (strcmp("INFINITY6B0", &chipname[0]) == 0)
                    {
                        file_id = 0x6d650322;
                    }
                    paramNum = 1;
                    pGetBuf->u32ContentSize = (paramNum + 2) * 4;
                    paramOffset[0] = 0;
                    *(MI_U16 *)(pGetBuf->pAddr) = apiId;
                    *(MI_U16 *)(pGetBuf->pAddr + 2) = paramNum;
                    *(MI_U32 *)(pGetBuf->pAddr + 4) = paramOffset[0];
                    *(MI_U32 *)(pGetBuf->pAddr + 8) = file_id;
                    ret = 0;
                }
            }
            else
            {
                ret = -1;
            }
            if (fp == NULL)
            {
                break;
            }
            fclose(fp);
            fp = NULL;
        }
            break;
        case 10241:
        {
            MI_SNR_PlaneInfo_t stSnrPlane0Info;
            MI_IQSERVER_SensorInfo_t sensorinfo;
            ret = MI_SNR_GetPlaneInfo(g_sensorPad, 0, &stSnrPlane0Info);
            memset(&sensorinfo, 0, sizeof(MI_IQSERVER_SensorInfo_t));
            sensorinfo.width = stSnrPlane0Info.stCapRect.u16Width;
            sensorinfo.height = stSnrPlane0Info.stCapRect.u16Height;
            sensorinfo.bayer_id = stSnrPlane0Info.eBayerId;
            sensorinfo.precision = stSnrPlane0Info.ePixPrecision;
            paramNum = 1;
            pGetBuf->u32ContentSize = (paramNum + 5) * 4;
            paramOffset[0] = 0;
            *(MI_U16 *)(pGetBuf->pAddr) = apiId;
            *(MI_U16 *)(pGetBuf->pAddr + 2) = paramNum;
            *(MI_U32 *)(pGetBuf->pAddr + 4) = paramOffset[0];
            memcpy((pGetBuf->pAddr + 8), &sensorinfo, sizeof(MI_IQSERVER_SensorInfo_t));
            printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1966);
            printf("size:%3d, width:%4u, height:%4u, bayer_id:%2d, precision:%2d\n", 16, sensorinfo.width, sensorinfo.height, sensorinfo.bayer_id, sensorinfo.precision);
            printf("\033[0m");
        }
            break;
        case 36:
        {
            if (CmdLen <= 1)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1974);
                printf("param error cmdlen = %d\n", CmdLen);
                printf("\033[0m");
                ret = -1;
                break;
            }
            MI_U32 *stParam = (MI_U32 *)pISPBuf->pAddr;
            paramNum = 1;
            *stParam = g_sensorPad;
            pGetBuf->u32ContentSize = (paramNum + 2) * 4;
            paramOffset[0] = 0;
            *(MI_U16 *)(pGetBuf->pAddr) = apiId;
            *(MI_U16 *)(pGetBuf->pAddr + 2) = paramNum;
            *(MI_U32 *)(pGetBuf->pAddr + 4) = paramOffset[0];
            *(MI_U32 *)(pGetBuf->pAddr + 8) = *stParam;
            ret = 0;
        }
            break;
        default:
            if (apiId == 106 || apiId == 104 || apiId == 12804)
            {
                ret = -2;
                break;
                break;
            }
    }
    gettimeofday(&end, 0);
    diff = (((end.tv_sec - start.tv_sec) * 1000000) + end.tv_usec) - start.tv_usec;
    elapsed_time = (((double)(end.tv_sec - start.tv_sec)) * 1000.0) + (((double)(end.tv_usec - start.tv_usec)) / 1000.0);
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 2029);
    printf("ID = %5d, cost time(us) = %7d\n", apiId, diff);
    printf("\033[0m");
    return ret;
}

MI_S32 findSubIndexOf(MI_U8 *source, MI_U8 prefix, MI_U8 match, MI_U32 len)
{
    MI_U32 i = 0;
    MI_U32 j = 1;
    MI_U8 found = 0;

    if (source == NULL || len < 10)
    {
        return -1;
    }
    MI_U32 search_limit = len - 10;
    for (i = 0; i < search_limit; i++)
    {
        if (prefix == source[i])
        {
            found = 1;
            for (j = 1; j <= 9; j++)
            {
                if ((j & 1) == 0)
                {
                    if (prefix == (source[i + j]))
                    {
                        continue;
                    }
                    found = 0;
                    break;
                }
                if (match != (source[i + j]))
                {
                    found = 0;
                    break;
                }
            }
            if (found != 0)
            {
                return i;
            }
        }
    }
    return -1;
}

void strim_special_character(MI_U8 *str, MI_U8 match, MI_U32 *data_len)
{
    MI_U32 i = 0;
    MI_U32 j = 0;
    MI_U32 len = *data_len;

    if (str != NULL && data_len != NULL)
    {
        for (i = 0; i < len; i++)
        {
            if (str[i] == 126 && i + 1 < len && match == (str[i + 1]))
            {
                str[j] = str[i + 1];
                i++;
                j++;
            }
            else
            {
                str[j] = str[i];
                j++;
            }
        }
        *data_len = j;
        return;
    }
}

int MI_IQSERVER_SetApi(int channel, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pISPBuf)
{
    int ret = -1;
    struct timeval start;
    struct timeval end;
    MI_U32 diff;
    double elapsed_time;

    if (pCmdBuf->pAddr == NULL || CmdLen <= 3)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 2120);
        printf("param error cmdlen=%d\n", CmdLen);
        printf("\033[0m");
        return ret;
    }
    if (ISUartThreadRuning != 0)
    {
        if (findSubIndexOf(pCmdBuf->pAddr, 126, 50, CmdLen) != -1)
        {
            strim_special_character(pCmdBuf->pAddr, 50, &CmdLen);
        }
        if (findSubIndexOf(pCmdBuf->pAddr, 126, 49, CmdLen) != -1)
        {
            strim_special_character(pCmdBuf->pAddr, 49, &CmdLen);
        }
    }
    MI_U16 apiId = *(MI_U16 *)(pCmdBuf->pAddr);
    MI_U16 paramNum = *(MI_U16 *)(pCmdBuf->pAddr + 2);
    MI_U32 *paramOffset = (MI_U32 *)(pCmdBuf->pAddr + 4);
    MI_U8 *paramArray[6] = {0};
    MI_U32 dataLen;
    int i = 0;

    if (!_MI_IQSERVER_HasParams(pCmdBuf->pAddr, CmdLen, 0))
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 2175);
        printf("error param \n");
        printf("\033[0m");
        return ret;
    }
    dataLen = CmdLen - (paramNum + 1) * 4;
    for (i = 0; i < paramNum; i++)
    {
        if (paramOffset[i] > dataLen || dataLen > pISPBuf->u32Size)
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 2175);
            printf("error param \n");
            printf("\033[0m");
            return ret;
        }
        paramArray[i] = &pCmdBuf->pAddr[paramNum * 4 + paramOffset[i] + 4];
    }
    if (paramNum != 0)
        memcpy(pISPBuf->pAddr, paramArray[0], dataLen - paramOffset[0]);
    gettimeofday(&start, 0);
    if (paramArray[0] == NULL)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 2175);
        puts("error param ");
        printf("\033[0m");
        return ret;
    }
    MI_U32 apiLen = CmdLen - ((paramNum + 1) * 4);
    ret = MI_ISP_SET_ALL(channel, apiId, apiLen, pISPBuf->pAddr);
    switch (apiId)
    {
        case 10243:
        {
            if (paramArray[0] == NULL || ((paramNum + 3) * 4) != CmdLen)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 2188);
                printf("APIID:%d error param \n", apiId);
                printf("\033[0m");
                ret = -1;
                break;
            }
            MI_ISP_API_BYPASS_TYPE_t *stParam = (MI_ISP_API_BYPASS_TYPE_t *)pISPBuf->pAddr;
            stParam->bEnable = *(MI_U32 *)(&pCmdBuf->pAddr[paramNum * 4 + 8]);
            stParam->eAPIIndex = *(MI_U32 *)(&pCmdBuf->pAddr[paramNum * 4 + 4]);
            ret = MI_ISP_IQ_SetAPIBypassMode(channel, stParam);
        }
            break;
        case 11800:
        case 11265:
        case 32:
        {
            if (paramArray[0] == NULL || paramArray[1] == NULL || paramArray[2] == NULL || paramArray[3] == NULL || paramArray[4] == NULL || paramArray[5] == NULL || ((paramNum + 7) * 4) != CmdLen)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 2208);
                printf("APIID : %d error param \n", apiId);
                printf("\033[0m");
                ret = -1;
                break;
            }
            CusSensorI2cParam_t *stParam = (CusSensorI2cParam_t *)pISPBuf->pAddr;
            printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 2214);
            printf("------> ID_API_PLUGIN_I2C_ACCESS = 0x%08X, 0x%08X, 0x%08X, 0x%08X, 0x%08X, 0x%08X\n", stParam->u32SlaveAddr, stParam->u32RegLen, stParam->u32DataLen, stParam->u32I2cSpeed, stParam->u32Reg, stParam->u32Data);
            printf("\033[0m");
            ret = MI_ISP_WriteSensorData(channel, stParam);
        }
            break;
        case 101:
            if (paramArray[0] == NULL || ((paramNum + 2) * 4) != CmdLen)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 2230);
                printf("APIID:%d error param \n", apiId);
                printf("\033[0m");
                ret = -1;
                break;
            }
            if (!_MI_IQSERVER_IsVpeChn(*(MI_S32 *)(&pCmdBuf->pAddr[paramNum * 4 + 4])))
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 2230);
                printf("no vpe channel %d\n", *(MI_S32 *)(&pCmdBuf->pAddr[paramNum * 4 + 4]));
                printf("\033[0m");
                ret = -1;
                break;
            }
            g_vpeChn = *(MI_U32 *)(&pCmdBuf->pAddr[paramNum * 4 + 4]);
            printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 2236);
            printf("APIID = %04d - Current Channel information = %d\n", 101, g_vpeChn);
            printf("\033[0m");
            ret = 0;
            break;
        case 12803:
        {
            if (paramArray[0] == NULL || ((paramNum + 2) * 4) != CmdLen)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 2245);
                printf("APIID:%d error param \n", apiId);
                printf("\033[0m");
                ret = -1;
                break;
            }
            MI_U32 nFrameCount = 0;
            nFrameCount = *(MI_U32 *)(&pCmdBuf->pAddr[paramNum * 4 + 4]);
            g_rawCount = nFrameCount;
            printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 2253);
            printf("frame count of raw is %d\n", g_rawCount);
            printf("\033[0m");
            ret = 0;
        }
            break;
        case 36:
            if (paramArray[0] == NULL || ((paramNum + 2) * 4) != CmdLen)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 2262);
                printf("APIID:%d error param \n", apiId);
                printf("\033[0m");
                ret = -1;
                break;
            }
            if (*(MI_U32 *)(&pCmdBuf->pAddr[paramNum * 4 + 4]) >= E_MI_SNR_PAD_ID_MAX)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 2262);
                printf("no sensor pad %u\n", *(MI_U32 *)(&pCmdBuf->pAddr[paramNum * 4 + 4]));
                printf("\033[0m");
                ret = -1;
                break;
            }
            g_sensorPad = *(MI_U32 *)(&pCmdBuf->pAddr[paramNum * 4 + 4]);
            printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 2268);
            printf("SensorPad ID is %d\n", g_sensorPad);
            printf("\033[0m");
            ret = 0;
            break;
        default:
            if (apiId == 104)
            {
                ret = -2;
            }
    }
    gettimeofday(&end, 0);
    diff = (((end.tv_sec - start.tv_sec) * 1000000) + end.tv_usec) - start.tv_usec;
    elapsed_time = (((double)(end.tv_sec - start.tv_sec)) * 1000.0) + (((double)(end.tv_usec - start.tv_usec)) / 1000.0);
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 2288);
    printf("ID = %5d, cost time(us) = %7d\n", apiId, diff);
    printf("\033[0m");
    return ret;
}

MI_S32 SendResponseHeader(int Sock, MI_IQSERVER_ResCode_e ResCode, MI_U32 DataLen, MI_IQSERVER_ProtocolType_e ProtocolType)
{
    MI_S32 ret = -1;
    MI_IQSERVER_CmdResponse_t CmdResponse;

    if (Sock <= 0)
    {
        return ret;
    }
    CmdResponse.ResCode = ResCode;
    CmdResponse.DataLen = DataLen;
    switch (ProtocolType)
    {
        case E_MI_IQSERVER_PROTOCOL_NETWORK:
            ret = mst_NoBlock_Send(Sock, (char *)&CmdResponse.ResCode, 8);
            break;
        case E_MI_IQSERVER_PROTOCOL_UART:
            ret = mst_UartWrite(Sock, (char *)&CmdResponse.ResCode, 8);
            break;
        default:
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 2318);
            printf("not support %d protocol.", ProtocolType);
            printf("\033[0m");
    }
    if (ret != 8)
    {
        return -1;
    }
    return 0;
}

MI_S32 SendResponseData(int Sock, MI_U8 *SndBuf, MI_U32 SndLen, MI_IQSERVER_ProtocolType_e ProtocolType)
{
    MI_S32 ret = -1;

    if (Sock <= 0 || SndBuf == NULL || SndLen == 0)
    {
        return ret;
    }
    switch (ProtocolType)
    {
        case E_MI_IQSERVER_PROTOCOL_NETWORK:
            ret = mst_NoBlock_Send(Sock, SndBuf, SndLen);
            break;
        case E_MI_IQSERVER_PROTOCOL_UART:
            ret = mst_UartWrite(Sock, SndBuf, SndLen);
            break;
        default:
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 2352);
            printf("not support %d protocol.", ProtocolType);
            printf("\033[0m");
    }
    if (SndLen != ret)
    {
        printf("[%s][%s][%d][%d]\n", "iqserver_cmd_handle.c", __FUNCTION__, ret, SndLen);
        return -1;
    }
    return 0;
}

int SendResponseDataArray(int Sock, MI_IQSERVER_BuffArray_t *pBufArray, MI_U32 SndLen, MI_IQSERVER_ProtocolType_e ProtocolType)
{
    int length = 0;
    int ret = 0;
    MI_IQSERVER_BuffArray_t *p = NULL;
    MI_IQSERVER_BuffArray_t *pnext = NULL;

    if (Sock <= 0 || pBufArray->buff.pAddr == NULL || SndLen == 0)
    {
        return -1;
    }
    for (pnext = pBufArray; pnext != NULL; pnext = p->next)
    {
        p = pnext;
        if (p->type == 0)
        {
            FBD_Execute(p->buff.pAddr, iqsvr_buff.pAddr, sensor_width, sensor_height);
            p->buff.u32ContentSize = (sensor_width * sensor_height) * 2;
            p->buff.pAddr = iqsvr_buff.pAddr;
        }
        switch (ProtocolType)
        {
            case E_MI_IQSERVER_PROTOCOL_NETWORK:
                ret = mst_NoBlock_Send(Sock, p->buff.pAddr, p->buff.u32ContentSize);
                usleep(1000);
                break;
            case E_MI_IQSERVER_PROTOCOL_UART:
                ret = mst_UartWrite(Sock, p->buff.pAddr, p->buff.u32ContentSize);
                break;
            default:
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 2405);
                printf("not support %d protocol.", ProtocolType);
                printf("\033[0m");
        }
        length += ret;
        printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 2409);
        printf("send buff size:%d\n", ret);
        printf("\033[0m");
    }
    if (SndLen != length)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 2439);
        printf("already send length:[%d], total:[%d]\n", length, SndLen);
        printf("\033[0m");
        return -1;
    }
    return 0;
}

/* Give back the pictures that a command left in iqsvr_buff_array, sent or not, and restore the heap buffer. */
void ReleaseResponseDataArray(MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_IQSERVER_BuffArray_t *pBufArray = &iqsvr_buff_array;
    MI_IQSERVER_BuffArray_t *p = NULL;
    MI_IQSERVER_BuffArray_t *pnext = NULL;

    if (pGetBuf->pAddr != (MI_U8 *)pBufArray)
    {
        return;
    }
    for (p = pBufArray; p != NULL; p = pnext)
    {
        pnext = p->next;
        if (pBufArray->type == 0)
        {
            if (p->reserved != 0)
            {
                MI_SYS_ChnOutputPortPutBuf(p->reserved);
            }
        }
        else if (p->buff.pAddr != NULL)
        {
            MI_IQSERVER_FreeDmaBuffer(pBufArray->type == 1 ? "iqsvr_isp_out" : "iqsvr_sensor_out", p->reserved, p->buff.pAddr, p->buff.u32Size);
        }
        if (p != pBufArray)
        {
            free(p);
        }
    }
    memset(pBufArray, 0, sizeof(MI_IQSERVER_BuffArray_t));
    *pGetBuf = iqsvr_buff;
}
