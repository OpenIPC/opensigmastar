#define MI_MODULE_NAME "iqserver"

#include <netdb.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_sensor_datatype.h"
#include "mi_venc_datatype.h"
#include "mi_vif_datatype.h"
#include "mi_vpe_datatype.h"
#include "iqserver_type.h"
#include "mi_iqserver.h"
#include "mi_isp.h"
#include "mi_isp_api_id.h"
#include "mi_isp_iq.h"
#include "mi_sensor.h"
#include "mi_sys.h"
#include "mi_venc.h"
#include "mi_vif.h"
#include "mi_vpe.h"
#include "mi_syscall.h"

extern void FBD_Execute(MI_U8 *pbufin, MI_U8 *pbufout, MI_U32 width, MI_U32 height) __attribute__((weak));

int IQSERVER_load_xml_data(char **pData, MI_S32 *data_size);
int mst_NoBlock_Send(int Sock, char *SndBuf, int Size);

extern MI_S32 g_vpeChn;
MI_IQSERVER_BuffArray_t iqsvr_buff_array;
MI_IQSERVER_Buff_t iqsvr_buff;
static MI_U16 sensor_height = 1920;
static MI_U16 sensor_width = 1080;
static MI_S32 sensor_bits;
static MI_U32 g_expMode;
static MI_U32 vencCaptureChn = 15;
static const MI_BOOL iqserver_allocator_mem_mode = 1;

#define IQSERVER_MAX_CHANNEL_NUM 8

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
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 68);
            printf("buff addr is null, reset size:(%d,%d) to 0\n", pbuff->u32ContentSize, pbuff->u32Size);
            printf("\033[0m");
            memset(pbuff, 0, sizeof(MI_IQSERVER_Buff_t));
        }
    }
    if (pbuff->u32Size < data_size)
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
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 83);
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
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 103);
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
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 114);
            puts("MI_SYS_Mmap failed");
            printf("\033[0m");
            return NULL;
        }
        printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 118);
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
        printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 149);
        printf("size:%d, miu addr = 0x%X, vir addr=%p\n", u32FreeSize, u32MiuAddr, pVirtAddr);
        printf("\033[0m");
    }
    return 0;
}

static int MI_IQSERVER_GetSCLOutput(MI_U32 vpeChn, MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE handle;
    int ret;
    int TryTimes;
    MI_VIF_ChnPortAttr_t stVifChnPortAttr;
    MI_VPE_PortMode_t stVpeMode;
    MI_SYS_WindowRect_t stPortCrop;

    {
        handle = 0;
        ret = -1;
        TryTimes = 40;
        if (pGetBuf == NULL)
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 176);
            printf("null point\n");
            printf("\033[0m");
            return ret;
        }
        if (pGetBuf->pAddr == NULL)
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 182);
            printf("param error\n");
            printf("\033[0m");
            return ret;
        }
        memset(&stVpeMode, 0, sizeof(MI_VPE_PortMode_t));
        memset(&stVifChnPortAttr, 0, sizeof(MI_VIF_ChnPortAttr_t));
        MI_VPE_GetPortMode(0, 0, &stVpeMode);
        if (stVpeMode.u16Width == 0 && stVpeMode.u16Height == 0)
        {
            MI_VIF_GetChnPortAttr(0, 0, &stVifChnPortAttr);
            stVpeMode.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
            stVpeMode.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV;
            stVpeMode.u16Width = stVifChnPortAttr.stDestSize.u16Width;
            stVpeMode.u16Height = stVifChnPortAttr.stDestSize.u16Height;
            MI_VPE_SetPortMode(0, 0, &stVpeMode);
            stPortCrop.u16X = 0;
            stPortCrop.u16Y = 0;
            stPortCrop.u16Width = stVifChnPortAttr.stDestSize.u16Width;
            stPortCrop.u16Height = stVifChnPortAttr.stDestSize.u16Height;
            MI_VPE_SetPortCrop(0, 0, &stPortCrop);
        }
        MI_VPE_EnablePort(0, 0);
        memset(&stChnPort, 0, sizeof(MI_SYS_ChnPort_t));
        stChnPort.eModId = E_MI_MODULE_ID_VPE;
        stChnPort.u32ChnId = vpeChn;
        stChnPort.u32DevId = 0;
        stChnPort.u32PortId = 0;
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
                    printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 224);
                    printf("output port buffer handle NULL.\n");
                    printf("\033[0m");
                    continue;
                }
                if (stBufInfo.stFrameData.pVirAddr[0] == NULL)
                {
                    printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 230);
                    printf("unable to read buffer. Addr is NULL\n");
                    printf("\033[0m");
                }
                else if (stBufInfo.stFrameData.u32BufSize == 0)
                {
                    printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 234);
                    printf("unable to read buffer. buffer size is 0\n");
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
                        printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 245);
                        printf("Scl Output size:%d\n", size);
                        printf("\033[0m");
                    }
                }
                MI_SYS_ChnOutputPortPutBuf(handle);
                break;
            }
            usleep(10000);
        }
    }
    MI_VPE_DisablePort(0, 0);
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
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 277);
    printf("Image width=%d, height=%d\n", timage_resolution.u32image_width, timage_resolution.u32image_height);
    printf("\033[0m");
    buffersize = (timage_resolution.u32image_width * timage_resolution.u32image_height) * 4;
    if (buffersize == 0)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 282);
        printf("Error! Buffer size is 0.\n");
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
        printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 301);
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
            printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 320);
            printf("isp out size:%d\n", buffersize);
            printf("\033[0m");
            ret = 0;
        }
    }
    return ret;
}

static int MI_IQSERVER_GetJpeg(MI_U32 vpeChn, MI_IQSERVER_Buff_t *pGetBuf)
{
    int ret;
    int TryTimes;
    MI_VENC_Stream_t stStream;
    MI_VENC_Pack_t stPack[2];
    MI_VENC_ChnAttr_t stChnAttr;
    MI_U32 u32DevId;
    MI_VPE_PortMode_t stVpePortMode;
    MI_SYS_ChnPort_t stVpeChnPort;
    MI_SYS_ChnPort_t stVencChnPort;
    MI_SYS_Rotate_e pType;
    MI_VIF_ChnPortAttr_t stVifChnPortAttr;
    MI_VPE_PortMode_t stVpeMode;
    MI_SYS_WindowRect_t stPortCrop;

    {
        ret = -1;
        TryTimes = 20;
        u32DevId = 0;
        if (pGetBuf->pAddr == NULL)
        {
            return ret;
        }
        memset(&stVpeMode, 0, sizeof(MI_VPE_PortMode_t));
        memset(&stVifChnPortAttr, 0, sizeof(MI_VIF_ChnPortAttr_t));
        MI_VPE_GetPortMode(0, 0, &stVpeMode);
        if (stVpeMode.u16Width == 0 && stVpeMode.u16Height == 0)
        {
            MI_VIF_GetChnPortAttr(0, 0, &stVifChnPortAttr);
            MI_VPE_GetChannelRotation(0, &pType);
            stVpeMode.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
            stVpeMode.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV;
            if (pType == E_MI_SYS_ROTATE_90 || pType == E_MI_SYS_ROTATE_270)
            {
                stVpeMode.u16Width = stVifChnPortAttr.stDestSize.u16Height;
                stVpeMode.u16Height = stVifChnPortAttr.stDestSize.u16Width;
            }
            else
            {
                stVpeMode.u16Width = stVifChnPortAttr.stDestSize.u16Width;
                stVpeMode.u16Height = stVifChnPortAttr.stDestSize.u16Height;
            }
            MI_VPE_SetPortMode(0, 0, &stVpeMode);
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
            MI_VPE_SetPortCrop(0, 0, &stPortCrop);
        }
        memset(&stVpePortMode, 0, sizeof(MI_VPE_PortMode_t));
        MI_VPE_GetPortMode(vpeChn, 0, &stVpePortMode);
        MI_VPE_EnablePort(0, 0);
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
        stVpeChnPort.u32PortId = 0;
        memset(&stVencChnPort, 0, sizeof(MI_SYS_ChnPort_t));
        stVencChnPort.eModId = E_MI_MODULE_ID_VENC;
        stVencChnPort.u32ChnId = vencCaptureChn;
        stVencChnPort.u32DevId = u32DevId;
        stVencChnPort.u32PortId = 0;
        ret = MI_SYS_BindChnPort2(&stVpeChnPort, &stVencChnPort, 30, 30, 1, 0);
        if (ret != MI_SUCCESS)
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 424);
            printf("bind vpe port:%d to jpeg failed:0x%x\n", 0, ret);
            printf("\033[0m");
        }
        else
        {
            ret = MI_VENC_StartRecvPic(vencCaptureChn);
            if (ret != MI_SUCCESS)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 431);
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
                        stStream.u32PackCount = stStat.u32CurPacks;
                        ret = MI_VENC_GetStream(vencCaptureChn, &stStream, 40);
                        if (ret == MI_SUCCESS)
                        {
                            int i;
                            int size = 0;
                            int offset = 0;
                            for (i = 0; i < stStat.u32CurPacks; i++)
                            {
                                size = stStream.pstPack[i].u32Len + size;
                            }
                            ret = MI_IQSERVER_CheckBuffSize(pGetBuf, size);
                            if (ret == MI_SUCCESS)
                            {
                                pGetBuf->u32ContentSize = size;
                                for (i = 0; i < stStat.u32CurPacks; i++)
                                {
                                    memcpy(&pGetBuf->pAddr[offset], stStream.pstPack[i].pu8Addr, stStream.pstPack[i].u32Len);
                                    offset = stStream.pstPack[i].u32Len + offset;
                                }
                                printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 467);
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
    }
    MI_VENC_DestroyChn(vencCaptureChn);
    MI_VPE_DisablePort(0, 0);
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
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 496);
        printf("Error parameter mode failed \n");
        printf("\033[0m");
        return ret;
    }
    if ((*CmdData) == 0)
    {
        MI_SNR_GetPlaneMode(0, &hdrMode);
        printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 503);
        printf("hdrMode:%d\n", hdrMode);
        printf("\033[0m");
        *GetData = hdrMode;
        pGetBuf->u32ContentSize = 1;
        g_expMode = 0;
    }
    return ret;
}

static void MI_IQSERVER_EnableVif(MI_BOOL hdrMode, MI_U8 depth)
{
    MI_SNR_PADInfo_t stPad0Info;
    MI_SNR_PlaneInfo_t stSnrPlane0Info;
    MI_U32 u32CapWidth = 0;
    MI_U32 u32CapHeight = 0;
    MI_U32 u32CapX = 0;
    MI_U32 u32CapY = 0;
    MI_VIF_FrameRate_e eFrameRate = E_MI_VIF_FRAMERATE_FULL;
    MI_SYS_PixelFormat_e ePixFormat;
    MI_VIF_DEV vifDev = 1;
    MI_VIF_CHN vifChn = 4;
    MI_VIF_Dev2SnrPadMuxCfg_t stVifDevMap[4];
    MI_VIF_DevAttr_t stDevAttr;
    MI_VIF_ChnPortAttr_t stChnPortAttr;
    MI_SYS_ChnPort_t stChnPort;

    MI_SNR_GetPadInfo(0, &stPad0Info);
    MI_SNR_GetPlaneInfo(0, 0, &stSnrPlane0Info);
    u32CapX = stSnrPlane0Info.stCapRect.u16X;
    u32CapY = stSnrPlane0Info.stCapRect.u16Y;
    u32CapWidth = stSnrPlane0Info.stCapRect.u16Width;
    u32CapHeight = stSnrPlane0Info.stCapRect.u16Height;
    eFrameRate = E_MI_VIF_FRAMERATE_FULL;
    ePixFormat = ((stSnrPlane0Info.ePixPrecision * 12) + stSnrPlane0Info.eBayerId) + 20;
    memset(stVifDevMap, 255, 32);
    if (hdrMode != 0)
    {
        stVifDevMap[0].eSensorPadID = E_MI_VIF_SNRPAD_ID_0;
        stVifDevMap[0].u32PlaneID = 1;
        stVifDevMap[1].eSensorPadID = E_MI_VIF_SNRPAD_ID_0;
        stVifDevMap[1].u32PlaneID = 0;
        stVifDevMap[2].eSensorPadID = E_MI_VIF_SNRPAD_ID_0;
        stVifDevMap[2].u32PlaneID = g_expMode;
        g_expMode = g_expMode ^ 1;
    }
    else
    {
        stVifDevMap[0].eSensorPadID = E_MI_VIF_SNRPAD_ID_0;
        stVifDevMap[0].u32PlaneID = 255;
        stVifDevMap[1].eSensorPadID = E_MI_VIF_SNRPAD_ID_0;
        stVifDevMap[1].u32PlaneID = 255;
    }
    MI_VIF_SetDev2SnrPadMux(&stVifDevMap[0], 2);
    memset(&stDevAttr, 0, sizeof(MI_VIF_DevAttr_t));
    stDevAttr.eIntfMode = stPad0Info.eIntfMode;
    stDevAttr.eWorkMode = E_MI_VIF_WORK_MODE_RGB_FRAMEMODE;
    stDevAttr.eHDRType = E_MI_VIF_HDR_TYPE_OFF;
    if (stDevAttr.eIntfMode == E_MI_VIF_MODE_BT656)
    {
        stDevAttr.eClkEdge = stPad0Info.unIntfAttr.stMipiAttr.u32Long_packet_type[0];
    }
    else
    {
        stDevAttr.eClkEdge = E_MI_VIF_CLK_EDGE_DOUBLE;
    }
    if (stDevAttr.eIntfMode == E_MI_VIF_MODE_MIPI)
    {
        stDevAttr.eDataSeq = stPad0Info.unIntfAttr.stParallelAttr.stSyncAttr.ePclkPolarity;
    }
    else
    {
        stDevAttr.eDataSeq = E_MI_VIF_INPUT_DATA_YUYV;
    }
    if (stDevAttr.eIntfMode == E_MI_VIF_MODE_BT656)
    {
        stDevAttr.stSyncAttr = stPad0Info.unIntfAttr.stBt656Attr.stSyncAttr;
    }
    stDevAttr.eBitOrder = E_MI_VIF_BITORDER_NORMAL;
    MI_VIF_SetDevAttr(vifDev, &stDevAttr);
    MI_VIF_EnableDev(vifDev);
    memset(&stChnPortAttr, 0, sizeof(MI_VIF_ChnPortAttr_t));
    stChnPortAttr.stCapRect.u16X = u32CapX;
    stChnPortAttr.stCapRect.u16Y = u32CapY;
    stChnPortAttr.stCapRect.u16Width = u32CapWidth;
    stChnPortAttr.stCapRect.u16Height = u32CapHeight;
    stChnPortAttr.stDestSize.u16Width = u32CapWidth;
    stChnPortAttr.stDestSize.u16Height = u32CapHeight;
    stChnPortAttr.eCapSel = E_MI_SYS_FIELDTYPE_BOTH;
    stChnPortAttr.eScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
    stChnPortAttr.ePixFormat = ePixFormat;
    stChnPortAttr.eFrameRate = eFrameRate;
    MI_VIF_SetChnPortAttr(vifChn, 0, &stChnPortAttr);
    memset(&stChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    stChnPort.eModId = E_MI_MODULE_ID_VIF;
    stChnPort.u32DevId = 1;
    stChnPort.u32ChnId = 4;
    stChnPort.u32PortId = 0;
    if (depth <= 1)
    {
        depth = 2;
    }
    MI_SYS_SetChnOutputPortDepth(&stChnPort, depth, depth);
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 617);
    printf("set vif depth to (%d,%d)\n", depth, depth);
    printf("\033[0m");
    MI_VIF_EnableChnPort(vifChn, 0);
}

static void MI_IQSERVER_DisableVif(void)
{
    MI_VIF_DEV vifDev = 1;
    MI_VIF_CHN vifChn = 4;

    MI_VIF_DisableChnPort(vifChn, 0);
    MI_VIF_DisableDev(vifDev);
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
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 691);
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
        buf_size_in = (((((u16Width + 63)) / 64) * 640)) / 8;
        bitwidth = 10;
    }
    else if (eBitDepth == E_MI_SYS_DATA_PRECISION_12BPP)
    {
        buf_size_in = (((((u16Width + 31)) / 32) * 384)) / 8;
        bitwidth = 12;
    }
    else
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 728);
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
    while (u16Height > linecnt)
    {
        ConvertOneLineTo16Bits(pbufin, pbufout, buf_size_in, buf_size_out, bitwidth);
        linecnt++;
        pbufin = &pbufin[bReverse != 0 ? -buf_size_in : buf_size_in];
        pbufout = (short unsigned int *)((char *)pbufout + (bReverse != 0 ? -(buf_size_out * 2) : (buf_size_out * 2)));
    }
}

static int MI_IQSERVER_GetSensorRawData_ByWDMA(MI_U32 vpeChn, MI_IQSERVER_Buff_t *pGetBuf)
{
    void *virt_addr;
    MI_U32 buffersize;
    MI_U32 u32PhysAddr = 0;
    MI_U32 u32PhysAddrDst = 0;
    MI_U32 u32MiuAddr = 0;
    MI_U32 u32MiuAddrDst = 0;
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
    if (g_expMode == 0)
    {
        eNode = eRawStoreNode_P0TAIL;
    }
    else
    {
        eNode = eRawStoreNode_P1HEAD;
    }
    g_expMode = g_expMode ^ 1;
    timage_resolution.u32Node = eNode;
    MI_ISP_CUS3A_GetImageResolution(vpeChn, &timage_resolution);
    timage_resolution.u32image_width = ((timage_resolution.u32image_width + 3) >> 2) * 4;
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 781);
    printf("Image width=%d, height=%d, depth=%u\n", timage_resolution.u32image_width, timage_resolution.u32image_height, timage_resolution.u32PixelDepth);
    printf("\033[0m");
    buffersize = (((timage_resolution.u32image_width + 7) >> 3) * timage_resolution.u32image_height) * 32;
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 784);
    printf("BUFFER SIZE %d \n", buffersize);
    printf("\033[0m");
    if (buffersize == 0)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 787);
        printf("Error! Buffer size is 0.\n");
        printf("\033[0m");
        ret = 1;
    }
    else
    {
        virt_addr = MI_IQSERVER_pAllocDmaBuffer("iqsvr_sensor_out", buffersize, &u32PhysAddr, &u32MiuAddr, 0);
        if (virt_addr == NULL)
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 795);
            printf("Error! Allocate buffer Error!!!\n");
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
                printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 816);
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
                printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 858);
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

static int MI_IQSERVER_GetSensorRawStream(MI_IQSERVER_Buff_t *pGetBuf)
{
    int ret = -1;
    int TryTimes = 30;
    MI_S32 errCode = 0;
    MI_BOOL hdrMode = 0;
    MI_U32 sensor_16bit_size = 0;
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE hHandle;
    MI_SNR_PlaneInfo_t stSnrPlane0Info;
    MI_IQSERVER_BuffArray_t *ptail;

    if (MI_SNR_GetPlaneInfo(0, 0, &stSnrPlane0Info) != MI_SUCCESS)
    {
        printf("\033[1;31m[iqsvr err]:%s: no sensor\n\033[0m", __FUNCTION__);
        return -1;
    }
    MI_SNR_GetPlaneMode(0, &hdrMode);
    MI_IQSERVER_EnableVif(hdrMode, 80);
    memset(&stChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    stChnPort.eModId = E_MI_MODULE_ID_VIF;
    stChnPort.u32DevId = 1;
    stChnPort.u32ChnId = 4;
    stChnPort.u32PortId = 0;
    sensor_bits = stSnrPlane0Info.ePixPrecision;
    sensor_width = stSnrPlane0Info.stCapRect.u16Width;
    sensor_height = stSnrPlane0Info.stCapRect.u16Height;
    sensor_16bit_size = (stSnrPlane0Info.stCapRect.u16Width * stSnrPlane0Info.stCapRect.u16Height) * 2;
    ret = MI_IQSERVER_CheckBuffSize(pGetBuf, sensor_16bit_size);
    if (ret != MI_SUCCESS)
    {
        MI_IQSERVER_DisableVif();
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
            printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1005);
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
                    printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1020);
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
        }
        usleep(10000);
    }
    if (TryTimes <= 0)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1041);
        printf("err:%x\n", errCode);
        printf("\033[0m");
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
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1058);
        printf("Error parameter mode failed \n");
        printf("\033[0m");
        return ret;
    }
    if ((*CmdData) == 2)
    {
        ret = MI_IQSERVER_GetSensorRawData_ByWDMA(channel, pGetBuf);
    }
    else if ((*CmdData) == 1)
    {
        ret = MI_IQSERVER_GetSensorRawStream(pGetBuf);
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
    if (apiId != 2)
    {
    }
    else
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
                memcpy(pGetBuf->pAddr, &apiId, 2);
                memcpy((pGetBuf->pAddr + 2), &paramNum, 2);
                memcpy((pGetBuf->pAddr + 4), paramOffset, 4);
                memcpy((pGetBuf->pAddr + 8), pData, data_size);
            }
            if (pData != NULL)
            {
                free(pData);
            }
        }
        else
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1162);
            printf("%s not found!\n", "isp_api.xml");
            printf("\033[0m");
        }
    }
    gettimeofday(&end, 0);
    diff = (((end.tv_sec - start.tv_sec) * 1000000) + end.tv_usec) - start.tv_usec;
    elapsed_time = (((double)(end.tv_sec - start.tv_sec)) * 1000.0) + (((double)(end.tv_usec - start.tv_usec)) / 1000.0);
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1175);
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

int MI_IQSERVER_GetApi(int channel, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf, MI_IQSERVER_Buff_t *pISPBuf)
{
    int ret;
    MI_U16 apiId;
    MI_U16 paramNum;
    struct timeval start;
    struct timeval end;
    MI_U32 diff;
    double elapsed_time;
    MI_U32 apiLen;

    {
        ret = -1;
        if (pCmdBuf == NULL || pGetBuf == NULL || pISPBuf == NULL)
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1248);
            printf("null point, pCmdBuf = %p, pGetBuf = %p, pISPBuf = %p\n", pCmdBuf, pGetBuf, pISPBuf);
            printf("\033[0m");
            return ret;
        }
        if (pCmdBuf->pAddr == NULL || CmdLen <= 1 || pGetBuf->pAddr == NULL || pISPBuf->pAddr == NULL)
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1254);
            printf("param error cmdlen = %d CmdBuf = %p GetBuf = %p, ISPBuf = %p\n", CmdLen, pCmdBuf->pAddr, pGetBuf->pAddr, pISPBuf->pAddr);
            printf("\033[0m");
            return ret;
        }
        apiId = *(MI_U16 *)(pCmdBuf->pAddr);
        paramNum = 1;
        if (apiId == ID_API_CUS_ENABLE_ISP_OUT_IMAGE)
        {
            /* it makes the hardware write to an address, only the picture commands may use it */
            return ret;
        }
        MI_U32 paramOffset[6] = {0};
        gettimeofday(&start, 0);
        ret = MI_ISP_GET_ALL(channel, apiId, &apiLen, pISPBuf->pAddr);
        if (ret == MI_SUCCESS)
        {
            paramNum = paramNum;
            pGetBuf->u32ContentSize = ((paramNum + 1) * 4) + apiLen;
            paramOffset[0] = 0;
            memcpy(pGetBuf->pAddr, &apiId, 2);
            memcpy((pGetBuf->pAddr + 2), &paramNum, 2);
            memcpy((pGetBuf->pAddr + 4), paramOffset, 4);
            memcpy((pGetBuf->pAddr + 8), pISPBuf->pAddr, apiLen);
        }
        switch (apiId)
        {
            case 10243:
                if (!_MI_IQSERVER_HasParams(pCmdBuf->pAddr, CmdLen, 4))
                {
                    printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1291);
                    printf("param error cmdlen = %d\n", CmdLen);
                    printf("\033[0m");
                    ret = -1;
                    break;
                }
                {
                    MI_ISP_API_BYPASS_TYPE_t *stParam = (MI_ISP_API_BYPASS_TYPE_t *)pISPBuf->pAddr;
                    paramNum = *(MI_U16 *)(pCmdBuf->pAddr + 2);
                    stParam->bEnable = SS_BYPASS_OFF;
                    stParam->eAPIIndex = *(MI_U32 *)(&pCmdBuf->pAddr[paramNum * 4 + 4]);
                    ret = MI_ISP_IQ_GetAPIBypassMode(channel, stParam);
                    pGetBuf->u32ContentSize = (paramNum + 2) * 4;
                    paramOffset[0] = 0;
                    memcpy(pGetBuf->pAddr, &apiId, 2);
                    memcpy((pGetBuf->pAddr + 2), &paramNum, 2);
                    memcpy((pGetBuf->pAddr + 4), paramOffset, 4);
                    memcpy((pGetBuf->pAddr + 8), stParam, 4);
                }
                break;
            case 32:
            case 11265:
            case 11800:
                if (!_MI_IQSERVER_HasParams(pCmdBuf->pAddr, CmdLen, 5 * 4))
                {
                    printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1291);
                    printf("param error cmdlen = %d\n", CmdLen);
                    printf("\033[0m");
                    ret = -1;
                    break;
                }
                {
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
                    memcpy(pGetBuf->pAddr, &apiId, 2);
                    memcpy((pGetBuf->pAddr + 2), &paramNum, 2);
                    memcpy((pGetBuf->pAddr + 4), paramOffset, 4);
                    memcpy((pGetBuf->pAddr + 8), &stParam->u32Data, 4);
                }
                break;
            case 101:
                if (CmdLen <= 1)
                {
                    printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1354);
                    printf("param error cmdlen = %d\n", CmdLen);
                    printf("\033[0m");
                    ret = -1;
                    break;
                }
                {
                    MI_ISP_API_CHANNEL_ID_TYPE_t *stParam = (MI_ISP_API_CHANNEL_ID_TYPE_t *)pISPBuf->pAddr;
                    paramNum = 1;
                    stParam->u32ChannelID = channel;
                    pGetBuf->u32ContentSize = (paramNum + 2) * 4;
                    paramOffset[0] = 0;
                    memcpy(pGetBuf->pAddr, &apiId, 2);
                    memcpy((pGetBuf->pAddr + 2), &paramNum, 2);
                    memcpy((pGetBuf->pAddr + 4), paramOffset, 4);
                    memcpy((pGetBuf->pAddr + 8), stParam, sizeof(MI_ISP_API_CHANNEL_ID_TYPE_t));
                }
                ret = 0;
                break;
            case 100:
            {
                FILE *fp = NULL;
                char buffer[1024];
                memset(buffer, 0, 1024);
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
                        {
                            MI_U32 file_id = 0;
                            char *match = NULL;
                            char platform[32] = {0};
                            char chipname[32] = {0};
                            buffer[bytes_read] = 0;
                            match = strstr(&buffer[0], "INFINITY");
                            sscanf(match, "%s %s", chipname, platform);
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
                            memcpy(pGetBuf->pAddr, &apiId, 2);
                            memcpy((pGetBuf->pAddr + 2), &paramNum, 2);
                            memcpy((pGetBuf->pAddr + 4), paramOffset, 4);
                            memcpy((pGetBuf->pAddr + 8), &file_id, 4);
                        }
                        ret = 0;
                    }
                }
                else
                {
                    ret = -1;
                }
                if (fp != NULL)
                {
                    fclose(fp);
                    fp = NULL;
                }
            }
                break;
            case 10241:
            {
                MI_SNR_PlaneInfo_t stSnrPlane0Info;
                MI_IQSERVER_SensorInfo_t sensorinfo;
                ret = MI_SNR_GetPlaneInfo(0, 0, &stSnrPlane0Info);
                memset(&sensorinfo, 0, sizeof(MI_IQSERVER_SensorInfo_t));
                sensorinfo.width = stSnrPlane0Info.stCapRect.u16Width;
                sensorinfo.height = stSnrPlane0Info.stCapRect.u16Height;
                sensorinfo.bayer_id = stSnrPlane0Info.eBayerId;
                sensorinfo.precision = stSnrPlane0Info.ePixPrecision;
                paramNum = 1;
                pGetBuf->u32ContentSize = (paramNum + 5) * 4;
                paramOffset[0] = 0;
                memcpy(pGetBuf->pAddr, &apiId, 2);
                memcpy((pGetBuf->pAddr + 2), &paramNum, 2);
                memcpy((pGetBuf->pAddr + 4), paramOffset, 4);
                memcpy((pGetBuf->pAddr + 8), &sensorinfo, sizeof(MI_IQSERVER_SensorInfo_t));
                printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1471);
                printf("size:%3d, width:%4u, height:%4u, bayer_id:%2d, precision:%2d\n", 16, sensorinfo.width, sensorinfo.height, sensorinfo.bayer_id, sensorinfo.precision);
                printf("\033[0m");
            }
            default:
                break;
        }
    }
    gettimeofday(&end, 0);
    diff = (((end.tv_sec - start.tv_sec) * 1000000) + end.tv_usec) - start.tv_usec;
    elapsed_time = (((double)(end.tv_sec - start.tv_sec)) * 1000.0) + (((double)(end.tv_usec - start.tv_usec)) / 1000.0);
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1501);
    printf("ID = %5d, cost time(us) = %7d\n", apiId, diff);
    printf("\033[0m");
    return ret;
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
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1515);
        printf("param error cmdlen=%d\n", CmdLen);
        printf("\033[0m");
        return ret;
    }
    MI_U16 apiId = *(MI_U16 *)(pCmdBuf->pAddr);
    MI_U16 paramNum = *(MI_U16 *)(pCmdBuf->pAddr + 2);
    MI_U32 *paramOffset = (MI_U32 *)(pCmdBuf->pAddr + 4);
    MI_U8 *paramArray[6] = {0};
    MI_U32 dataLen;
    int i = 0;

    if (!_MI_IQSERVER_HasParams(pCmdBuf->pAddr, CmdLen, 0))
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1555);
        printf("error param \n");
        printf("\033[0m");
        return ret;
    }
    dataLen = CmdLen - (paramNum + 1) * 4;
    for (i = 0; i < paramNum; i++)
    {
        if (paramOffset[i] > dataLen || dataLen > pISPBuf->u32Size)
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1555);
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
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1555);
        printf("error param \n");
        printf("\033[0m");
        return ret;
    }
    MI_U32 apiLen = CmdLen - (paramNum + 1) * sizeof(MI_U32);
    ret = MI_ISP_SET_ALL(channel, apiId, apiLen, pISPBuf->pAddr);
    switch (apiId)
    {
        case 10243:
            if (paramArray[0] == NULL || ((paramNum + 3) * 4) != CmdLen)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1568);
                printf("APIID:%d error param \n", apiId);
                printf("\033[0m");
                ret = -1;
                break;
            }
            {
                MI_ISP_API_BYPASS_TYPE_t *stParam = (MI_ISP_API_BYPASS_TYPE_t *)pISPBuf->pAddr;
                stParam->bEnable = *(MI_U32 *)(&pCmdBuf->pAddr[paramNum * 4 + 8]);
                stParam->eAPIIndex = *(MI_U32 *)(&pCmdBuf->pAddr[paramNum * 4 + 4]);
                ret = MI_ISP_IQ_SetAPIBypassMode(channel, stParam);
            }
            break;
        case 32:
        case 11265:
        case 11800:
            if (paramArray[0] == NULL || paramArray[1] == NULL || paramArray[2] == NULL || paramArray[3] == NULL || paramArray[4] == NULL || paramArray[5] == NULL || ((paramNum + 7) * 4) != CmdLen)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1588);
                printf("APIID : %d error param \n", apiId);
                printf("\033[0m");
                ret = -1;
                break;
            }
            {
                CusSensorI2cParam_t *stParam = (CusSensorI2cParam_t *)pISPBuf->pAddr;
                printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1594);
                printf("------> ID_API_PLUGIN_I2C_ACCESS = 0x%08X, 0x%08X, 0x%08X, 0x%08X, 0x%08X, 0x%08X\n", stParam->u32SlaveAddr, stParam->u32RegLen, stParam->u32DataLen, stParam->u32I2cSpeed, stParam->u32Reg, stParam->u32Data);
                printf("\033[0m");
                ret = MI_ISP_WriteSensorData(channel, stParam);
            }
            break;
        case 101:
            if (paramArray[0] == NULL || ((paramNum + 2) * 4) != CmdLen
                || *(MI_U32 *)(&pCmdBuf->pAddr[paramNum * 4 + 4]) >= IQSERVER_MAX_CHANNEL_NUM)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1610);
                printf("APIID:%d error param \n", apiId);
                printf("\033[0m");
                ret = -1;
                break;
            }
            g_vpeChn = *(MI_U32 *)(&pCmdBuf->pAddr[paramNum * 4 + 4]);
            printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1616);
            printf("APIID = %04d - Current Channel information = %d\n", 101, g_vpeChn);
            printf("\033[0m");
            ret = 0;
        default:
            break;
    }
    gettimeofday(&end, 0);
    diff = (((end.tv_sec - start.tv_sec) * 1000000) + end.tv_usec) - start.tv_usec;
    elapsed_time = (((double)(end.tv_sec - start.tv_sec)) * 1000.0) + (((double)(end.tv_usec - start.tv_usec)) / 1000.0);
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1628);
    printf("ID = %5d, cost time(us) = %7d\n", apiId, diff);
    printf("\033[0m");
    return ret;
}

int SendResponseHeader(int Sock, MI_IQSERVER_ResCode_e ResCode, MI_U32 DataLen)
{
    int ret = -1;
    MI_IQSERVER_CmdResponse_t CmdResponse;

    if (Sock <= 0)
    {
        return ret;
    }
    CmdResponse.ResCode = ResCode;
    CmdResponse.DataLen = DataLen;
    ret = mst_NoBlock_Send(Sock, (char *)&CmdResponse.ResCode, 8);
    if (ret != 8)
    {
        return -1;
    }
    return 0;
}

int SendResponseData(int Sock, MI_U8 *SndBuf, MI_U32 SndLen)
{
    int ret = -1;

    if (Sock <= 0 || SndBuf == NULL || SndLen == 0)
    {
        return ret;
    }
    ret = mst_NoBlock_Send(Sock, SndBuf, SndLen);
    if (ret != SndLen)
    {
        printf("[%s][%s][%d][%d]\n", "iqserver_cmd_handle.c", __FUNCTION__, ret, SndLen);
        return -1;
    }
    return 0;
}

int SendResponseDataArray(int Sock, MI_IQSERVER_BuffArray_t *pBufArray, MI_U32 SndLen)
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
            ConvertRawImageTo16Bits(p->buff.pAddr, iqsvr_buff.pAddr, sensor_width, sensor_height, sensor_bits, 0);
            p->buff.u32ContentSize = (sensor_width * sensor_height) * 2;
            p->buff.pAddr = iqsvr_buff.pAddr;
        }
        ret = mst_NoBlock_Send(Sock, p->buff.pAddr, p->buff.u32ContentSize);
        length += ret;
        printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 1699);
        printf("send buff size:%d\n", ret);
        printf("\033[0m");
        usleep(1000);
    }
    if (length != SndLen)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 1723);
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
            MI_IQSERVER_FreeDmaBuffer(pBufArray->type == 1 ? "iqsvr_isp_out" : "iqsvr_sensor_out", p->reserved, p->buff.pAddr, p->buff.u32ContentSize);
        }
        if (p != pBufArray)
        {
            free(p);
        }
    }
    if (pBufArray->type == 0)
    {
        MI_IQSERVER_DisableVif();
    }
    memset(pBufArray, 0, sizeof(MI_IQSERVER_BuffArray_t));
    *pGetBuf = iqsvr_buff;
}
