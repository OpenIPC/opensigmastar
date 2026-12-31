#define MI_MODULE_NAME "ipu"

#include <arm_neon.h>
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_ipu_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"
#include "mi_ipu.h"
#include "mi_ipu_internal.h"
#include "mi_sys.h"
#include "mi_syscall_2019.h"
#include "ipu_ioctl.h"

static char *_MI_IPU_MODEL_IMG_DEFAULT_PATHNAME = "/customer/mbnet.tflite_sgsimg.img";
static MI_IPU_CHN_t *g_pstCHN[64];
static MI_IPU_Dev_t g_stDev;

static char *_MI_IPU_FIREWARE_DEFAULT_PATHNAME = "/customer/ipu_firmware";

MI_MODULE_DEFINE()

#ifdef IPU_API_2019
/* The library of this SDK loses the values it loads: the last 1 to 3 results are wrong. */
static void neon_accelator_vector_1_bias(short int *input, float *output, float *bias)
{
    int16x4_t   input_s16vec0;
    int32x4_t   input_s32vec0;
    float32x4_t bias_f32vec, input_f32vec0, output_f32vec0;

    vld1_lane_s16(input, input_s16vec0, 0);
    input_s32vec0  = vmovl_s16(input_s16vec0);
    bias_f32vec    = vld1q_f32(bias);
    input_f32vec0  = vcvtq_f32_s32(input_s32vec0);
    output_f32vec0 = vmulq_f32(input_f32vec0, bias_f32vec);
    vst1q_lane_f32(output, output_f32vec0, 0);
}

static void neon_accelator_vector_2_bias(short int *input, float *output, float *bias)
{
    int16x4_t   input_s16vec0;
    int32x4_t   input_s32vec0;
    float32x4_t bias_f32vec, input_f32vec0, output_f32vec0;

    vld1_lane_s16(input, input_s16vec0, 0);
    input += 1;
    vld1_lane_s16(input, input_s16vec0, 1);
    input_s32vec0  = vmovl_s16(input_s16vec0);
    bias_f32vec    = vld1q_f32(bias);
    input_f32vec0  = vcvtq_f32_s32(input_s32vec0);
    output_f32vec0 = vmulq_f32(input_f32vec0, bias_f32vec);
    vst1q_lane_f32(output, output_f32vec0, 0);
    output += 1;
    vst1q_lane_f32(output, output_f32vec0, 1);
}
#else
static void neon_accelator_vector_1_bias(short int *input, float *output, float *bias)
{
    int16x4_t   input_s16vec0  = vdup_n_s16(0);
    int32x4_t   input_s32vec0;
    float32x4_t bias_f32vec, input_f32vec0, output_f32vec0;

    input_s16vec0  = vld1_lane_s16(input, input_s16vec0, 0);
    input_s32vec0  = vmovl_s16(input_s16vec0);
    bias_f32vec    = vld1q_f32(bias);
    input_f32vec0  = vcvtq_f32_s32(input_s32vec0);
    output_f32vec0 = vmulq_f32(input_f32vec0, bias_f32vec);
    vst1q_lane_f32(output, output_f32vec0, 0);
}

static void neon_accelator_vector_2_bias(short int *input, float *output, float *bias)
{
    int16x4_t   input_s16vec0 = vdup_n_s16(0);
    int32x4_t   input_s32vec0;
    float32x4_t bias_f32vec, input_f32vec0, output_f32vec0;

    input_s16vec0 = vld1_lane_s16(input, input_s16vec0, 0);
    input += 1;
    input_s16vec0  = vld1_lane_s16(input, input_s16vec0, 1);
    input_s32vec0  = vmovl_s16(input_s16vec0);
    bias_f32vec    = vld1q_f32(bias);
    input_f32vec0  = vcvtq_f32_s32(input_s32vec0);
    output_f32vec0 = vmulq_f32(input_f32vec0, bias_f32vec);
    vst1q_lane_f32(output, output_f32vec0, 0);
    output += 1;
    vst1q_lane_f32(output, output_f32vec0, 1);
}
#endif

static void neon_accelator_vector_4_bias(short int *input, float *output, float *bias)
{
    int16x4_t   input_s16vec0  = vld1_s16(input);
    int32x4_t   input_s32vec0  = vmovl_s16(input_s16vec0);
    float32x4_t bias_f32vec    = vld1q_f32(bias);
    float32x4_t input_f32vec0  = vcvtq_f32_s32(input_s32vec0);
    float32x4_t output_f32vec0 = vmulq_f32(input_f32vec0, bias_f32vec);

    vst1q_f32(output, output_f32vec0);
}

static void neon_accelator_vector_8_bias(short int *input, float *output, float *bias)
{
    int16x4_t   input_s16vec0, input_s16vec1;
    int32x4_t   input_s32vec0, input_s32vec1;
    float32x4_t bias_f32vec, input_f32vec0, input_f32vec1, output_f32vec0, output_f32vec1;

    input_s16vec0 = vld1_s16(input);
    input += 4;
    input_s16vec1  = vld1_s16(input);
    input_s32vec0  = vmovl_s16(input_s16vec0);
    input_s32vec1  = vmovl_s16(input_s16vec1);
    bias_f32vec    = vld1q_f32(bias);
    input_f32vec0  = vcvtq_f32_s32(input_s32vec0);
    input_f32vec1  = vcvtq_f32_s32(input_s32vec1);
    output_f32vec0 = vmulq_f32(input_f32vec0, bias_f32vec);
    output_f32vec1 = vmulq_f32(input_f32vec1, bias_f32vec);
    vst1q_f32(output, output_f32vec0);
    output += 4;
    vst1q_f32(output, output_f32vec1);
}

static void int16_to_float_with_neon(void *input, unsigned int input_size, void *output, float bias)
{
    unsigned int i;
    int j;
    int vector_size = 8;
    int size;
    short int *s_in;
    float *f_out;
    float bias_q[4];
    vector_struct_t vs[4];

    memset(vs, 0, sizeof(vs));
    bias_q[0] = bias;
    bias_q[1] = bias;
    bias_q[2] = bias;
    bias_q[3] = bias;
    size = input_size / 2;
    for (i = 0; i < 4; i++)
    {
        vs[i].vector_size = vector_size;
        vs[i].vector_cnt = size / vector_size;
        size = size % vector_size;
        vector_size = vector_size / 2;
        if (size == 0)
        {
            break;
        }
    }
    s_in = input;
    f_out = output;
    vs[0].neon_func = neon_accelator_vector_8_bias;
    vs[1].neon_func = neon_accelator_vector_4_bias;
    vs[2].neon_func = neon_accelator_vector_2_bias;
    vs[3].neon_func = neon_accelator_vector_1_bias;
    for (i = 0; i < 4; i++)
    {
        if (vs[i].vector_cnt)
        {
            for (j = 0; j < vs[i].vector_cnt; j++)
            {
                vs[i].neon_func(s_in, f_out, bias_q);
                s_in += vs[i].vector_size;
                f_out += vs[i].vector_size;
            }
        }
    }
}

static MI_S32 _MI_IPU_DeviceLock(void)
{
    return MI_SYSCALL_VOID(MI_IPU_DEVICE_LOCK);
}

static MI_S32 _MI_IPU_DeviceUnlock(void)
{
    return MI_SYSCALL_VOID(MI_IPU_DEVICE_UNLOCK);
}

static MI_S32 _MI_IPU_DeviceIsAlive(void)
{
    return MI_SYSCALL_VOID(MI_IPU_DEVICE_IS_ALIVE);
}

static MI_S32 _MI_IPU_CreateDeviceRecord(void)
{
    return MI_SYSCALL_VOID(MI_IPU_CREATE_DEVICE_RECORD);
}

static MI_S32 _MI_IPU_DestroyDeviceRecord(void)
{
    return MI_SYSCALL_VOID(MI_IPU_DESTROY_DEVICE_RECORD);
}

static MI_S32 _MI_IPU_SetFirmwareMem(MI_IPU_Dev_t *pstDev)
{
    MI_IPU_FirmwareAttr_t firmAttr;

    firmAttr.stFW.pFWBuf = pstDev->stFW.pFWBuf;
    firmAttr.stFW.variableTensorBufPhyAddr = pstDev->stFW.variableTensorBufPhyAddr;
    firmAttr.stFW.heap_start = pstDev->stFW.heap_start;
    firmAttr.stDevAttr.u32MaxVariableBufSize = pstDev->stDevAttr.u32MaxVariableBufSize;
    return MI_SYSCALL(MI_IPU_SET_FIRMWARE_MEM, &firmAttr);
}

static MI_S32 _MI_IPU_GetFirmwareMem(MI_IPU_Dev_t *pstDev)
{
    MI_S32 s32Ret;
    MI_IPU_FirmwareAttr_t firmAttr;

    s32Ret = MI_SYSCALL(MI_IPU_GET_FIRMWARE_MEM, &firmAttr);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to get firmware memory address, err=%d\n", s32Ret);
    }
    else
    {
        pstDev->stFW.pFWBuf = firmAttr.stFW.pFWBuf;
        pstDev->stFW.variableTensorBufPhyAddr = firmAttr.stFW.variableTensorBufPhyAddr;
        pstDev->stFW.heap_start = firmAttr.stFW.heap_start;
        pstDev->stDevAttr.u32MaxVariableBufSize = firmAttr.stDevAttr.u32MaxVariableBufSize;
    }
    return s32Ret;
}

static MI_S32 _MI_IPU_InitFirmware(MI_IPU_InitFirmware_t *pstFirmwareAttr)
{
    return MI_SYSCALL(MI_IPU_INIT_FIRMWARE, pstFirmwareAttr);
}

static MI_S32 _MI_IPU_DestroyDevice(void)
{
    return MI_SYSCALL_VOID(MI_IPU_DESTROY_DEVICE);
}

static MI_S32 _MI_IPU_GetChannelId(MI_IPU_CHN *ptChnId)
{
    return MI_SYSCALL(MI_IPU_GET_CHANNEL_ID, ptChnId);
}

static MI_S32 _MI_IPU_PutChannelId(MI_IPU_CHN *ptChnId)
{
    return MI_SYSCALL(MI_IPU_PUT_CHANNEL_ID, ptChnId);
}

static MI_S32 _MI_IPU_CreateChannel(MI_IPU_CHN channel, unsigned int Model, unsigned int Desc, unsigned int variableTensorBufPhyAddr, MI_U32 variableTensorBufSize)
{
    IPU_info_t info;

    info.count = 5;
    info.info[0] = channel;
    info.info[1] = Model;
    info.info[2] = Desc;
    info.info[3] = variableTensorBufPhyAddr;
    info.info[4] = variableTensorBufSize;
    return MI_SYSCALL(MI_IPU_CREATE_CHANNEL, &info);
}

static MI_S32 _MI_IPU_DestroyCHN(MI_IPU_CHN u32ChnId)
{
    IPU_info_t rpc_info;

    rpc_info.count = 1;
    rpc_info.info[0] = u32ChnId;
    return MI_SYSCALL(MI_IPU_DESTROY_CHN, &rpc_info);
}

static MI_S32 _MI_IPU_Invoke(MI_IPU_InOutTensorVector_t *vector)
{
    return MI_SYSCALL(MI_IPU_INVOKE, vector);
}

static MI_S32 _MI_IPU_SetMallocRegion(unsigned int start, unsigned int end)
{
    IPU_info_t info;

    info.count = 2;
    info.info[0] = start;
    info.info[1] = end;
    return MI_SYSCALL(MI_IPU_SET_MALLOC_REGION, &info);
}

static MI_S32 _MI_IPU_SetIpuParameter(MI_IPU_DevAttr_t *pstDevAttr, MI_IPU_InitFirmware_t *pstFirmwareAttr)
{
    IPU_info_t info;

    info.count = 5;
    info.info[0] = pstDevAttr->u32YUV420_W_Pitch_Alignment;
    info.info[1] = pstDevAttr->u32YUV420_H_Pitch_Alignment;
    info.info[2] = pstDevAttr->u32XRGB_W_Pitch_Alignment;
    info.info[3] = pstFirmwareAttr->firmware_data_addr + pstFirmwareAttr->firmware_code_size;
    info.info[4] = (pstFirmwareAttr->firmware_data_addr + pstFirmwareAttr->firmware_code_size) + pstFirmwareAttr->firmware_data_size;
    return MI_SYSCALL(MI_IPU_SET_IPU_PARAMETER, &info);
}

static int _MI_IPU_DefaultReadFunc(void *dst_buf, int offset, int size, char *ctx)
{
    MI_S32 len = 0;
    MI_S32 read_size = 0;
    const char *filename = ctx;
    CamFsFd tFD;

    MI_S32 s32Ret = CamFsOpen(&tFD, filename, 0, 420);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("Open %s FAIL\n", filename);
        return s32Ret;
    }
    if (offset > 0)
    {
        CamFsSeek(tFD, offset, 0);
    }
    while (len < size)
    {
        read_size = CamFsRead(tFD, len + dst_buf, size - len);
        if (read_size < 0)
        {
            CamOsPrintf("read error in %s\n", filename);
            CamFsClose(tFD);
            return read_size;
        }
        if (read_size == 0)
        {
            CamFsClose(tFD);
            return 0;
        }
        len += read_size;
    }
    CamFsClose(tFD);
    return 0;
}

static int _GetFileSize(const char *file)
{
    CamFsFd tFD;
    MI_U32 filelen;
    MI_S32 s32Ret = CamFsOpen(&tFD, file, 0, 420);

    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("Open %s FAIL\n", file);
        return s32Ret;
    }
    filelen = CamFsSeek(tFD, 0, 2);
    CamFsClose(tFD);
    return filelen;
}

static int sgs_get_padding(unsigned int itemsize, int pagesize)
{
    unsigned int pagemask = pagesize - 1;
    unsigned int count;

    if ((itemsize & pagemask) == 0)
    {
        return 0;
    }
    count = pagesize - (itemsize & pagemask);
    return count;
}

static long int _MI_IPU_ModelImgCheck(SerializedReadFunc pReadFunc, char *read_ctx, long int *modelImgSize, MI_U32 variableTensorBufSize)
{
    long int imgSize = 0;
    struct sgs_img_hdr *modelHead = CamOsMemAlloc(646);

    if (modelHead == NULL)
    {
        CamOsPrintf("fail to allocate memory for model head\n");
        return 4;
    }
    if (pReadFunc(modelHead, 0, 646, read_ctx) != 0)
    {
        CamOsMemRelease(modelHead);
        CamOsPrintf("error: fail to read model file %s\n", read_ctx);
        return 8;
    }
    if (modelHead->u32BufferSize > variableTensorBufSize)
    {
        CamOsPrintf("variable tensor buffer size(%u) is small than model's need(%u)\n", variableTensorBufSize, modelHead->u32BufferSize);
        CamOsMemRelease(modelHead);
        return 9;
    }
    imgSize += 646;
    imgSize = sgs_get_padding(646, modelHead->u32PageSize) + imgSize;
    imgSize = modelHead->u32ModelSize + imgSize;
    imgSize = sgs_get_padding(modelHead->u32ModelSize, modelHead->u32PageSize) + imgSize;
    imgSize = modelHead->u32OfflineCmdSize + imgSize;
    imgSize = sgs_get_padding(modelHead->u32OfflineCmdSize, modelHead->u32PageSize) + imgSize;
    CamOsMemRelease(modelHead);
    *modelImgSize = imgSize;
    return 0;
}

static int _MI_IPU_AllocPrivateBuffer(MI_IPU_CHN_t *pstCHN, MI_IPU_PrivatePool_t *pvPool, MI_U8 depthSet, MI_BOOL InOut)
{
    MI_S32 s32Ret;
    char buffer_name[48];
    MI_U8 depth;
    MI_U8 port;
    MI_U8 portCount;
    MI_U32 buf_size;
    MI_U32 u32ChnId = pstCHN->u32ChnId;
    MI_IPU_TensorDescInternal_t *shape;

    if (InOut == 0)
    {
        portCount = pstCHN->chnInOutDesc->u32InputTensorCount;
        shape = &pstCHN->chnInOutDesc->stMI_InputTensorShapes[0];
    }
    else
    {
        portCount = pstCHN->chnInOutDesc->u32OutputTensorCount;
        shape = &pstCHN->chnInOutDesc->stMI_OutputTensorShapes[0];
    }
    for (depth = 0; depth < depthSet; depth++)
    {
        for (port = 0; port < portCount; port++)
        {
            buf_size = shape[port].s32AlignedBufSize;
            snprintf(buffer_name, 48, "ipu_chn%d_%s_port%d_depth%d", u32ChnId, InOut != 0 ? "output" : "input", port, depth);
            s32Ret = MI_SYS_PrivateDevChnHeapAlloc(29, 0, u32ChnId, &buffer_name[0], buf_size, &pvPool->singleGroup[depth].phyAddr[port], 0);
            if (s32Ret != MI_SUCCESS)
            {
                CamOsPrintf("fail to allocate memory for port%d from private poll, please adjust the configuration or max depth of input-output buffers\n", port);
                return s32Ret;
            }
            s32Ret = MI_SYS_Mmap(pvPool->singleGroup[depth].phyAddr[port], buf_size, &pvPool->singleGroup[depth].virAddr[port], 1);
            if (s32Ret != MI_SUCCESS)
            {
                CamOsPrintf("fail to map port%d's buffer on depth%d\n", port, depth);
                return s32Ret;
            }
        }
        pvPool->singleGroup[depth].bAvailable = 1;
    }
    return 0;
}

static void _MI_IPU_FreePrivateBuffer(MI_IPU_CHN_t *pstCHN, MI_IPU_PrivatePool_t *pvPool, MI_U8 depthSet, MI_BOOL InOut)
{
    MI_U8 depth;
    MI_U8 port;
    MI_U8 portCount;
    MI_U32 buf_size;
    MI_U32 u32ChnId = pstCHN->u32ChnId;
    MI_IPU_TensorDescInternal_t *shape;

    if (InOut == 0)
    {
        portCount = pstCHN->chnInOutDesc->u32InputTensorCount;
        shape = &pstCHN->chnInOutDesc->stMI_InputTensorShapes[0];
    }
    else
    {
        portCount = pstCHN->chnInOutDesc->u32OutputTensorCount;
        shape = &pstCHN->chnInOutDesc->stMI_OutputTensorShapes[0];
    }
    for (depth = 0; depth < depthSet; depth++)
    {
        for (port = 0; port < portCount; port++)
        {
            buf_size = shape[port].s32AlignedBufSize;
            if (pvPool->singleGroup[depth].virAddr[port] != NULL)
            {
                MI_SYS_Munmap(pvPool->singleGroup[depth].virAddr[port], buf_size);
            }
            if (pvPool->singleGroup[depth].phyAddr[port] != 0)
            {
                MI_SYS_PrivateDevChnHeapFree(29, 0, u32ChnId, pvPool->singleGroup[depth].phyAddr[port]);
            }
        }
    }
    memset(pvPool, 0, sizeof(MI_IPU_PrivatePool_t));
}

static MI_IPU_CHN_t *_MI_IPU_ChnValidCheck(MI_IPU_CHN u32ChnId)
{
    if (u32ChnId > 63)
    {
        CamOsPrintf("invalid Channel ID: %u\n", u32ChnId);
        return NULL;
    }
    if (g_pstCHN[u32ChnId] == NULL)
    {
        CamOsPrintf("invalid Channel ID: %u\n", u32ChnId);
        return NULL;
    }
    return g_pstCHN[u32ChnId];
}

static int _Pitch_Alignment_Check(MI_IPU_DevAttr_t *pstDevAttr)
{
    if (pstDevAttr->u32YUV420_W_Pitch_Alignment == 0 || pstDevAttr->u32YUV420_H_Pitch_Alignment == 0 || pstDevAttr->u32XRGB_W_Pitch_Alignment == 0)
    {
        return 20;
    }
    if ((pstDevAttr->u32YUV420_W_Pitch_Alignment & 15) != 0 || (pstDevAttr->u32YUV420_H_Pitch_Alignment & 1) != 0 || (pstDevAttr->u32XRGB_W_Pitch_Alignment & 15) != 0)
    {
        return 20;
    }
    return 0;
}

static MI_S32 MI_IPU_CreateDeviceWrap(MI_IPU_DevAttr_t *pstDevAttr, SerializedReadFunc pReadFunc, char *pReadCtx, MI_U32 FWSize)
{
    MI_S32 s32Ret = 22;
    MI_PHY pcharFWBufPhy = 0;
    void *pVirtualAddress;
    MI_IPU_Dev_t *pstDev = &g_stDev;
    MI_IPU_InitFirmware_t firmwareAttr;

    s32Ret = _Pitch_Alignment_Check(pstDevAttr);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("pitch alignment error\n");
        return s32Ret;
    }
    if (pstDevAttr->u32MaxVariableBufSize == 0)
    {
        CamOsPrintf("variable buffer size(%u) is invalid\n", pstDevAttr->u32MaxVariableBufSize);
        return 9;
    }
    if (pReadFunc == NULL)
    {
        pReadFunc = _MI_IPU_DefaultReadFunc;
    }
    if (pReadCtx == NULL)
    {
        pReadCtx = _MI_IPU_FIREWARE_DEFAULT_PATHNAME;
    }
    if (FWSize == 0)
    {
        s32Ret = _GetFileSize(pReadCtx);
        if (s32Ret == -1)
        {
            CamOsPrintf("can't access default firmeware image:%s\n", pReadCtx);
            return 8;
        }
        FWSize = s32Ret;
    }
    pstDev->stFW.u32FWSize = 0x600000;
    snprintf(pstDev->stFW.charURL, 128, "%s", pReadCtx);
    s32Ret = MI_SYS_MMA_Alloc(0, pstDev->stFW.u32FWSize, &pcharFWBufPhy);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("MI_SYS_MMA_Alloc fail\n");
        return 4;
    }
    s32Ret = MI_SYS_Mmap(pcharFWBufPhy, pstDev->stFW.u32FWSize, (void **)&pVirtualAddress, 0);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYS_MMA_Free(pcharFWBufPhy);
        CamOsPrintf("MI_SYS_Mmap fail\n");
        return 13;
    }
    s32Ret = pReadFunc(pVirtualAddress, 0, FWSize, pReadCtx);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to open firmware\n");
        MI_SYS_Munmap(pVirtualAddress, pstDev->stFW.u32FWSize);
        MI_SYS_MMA_Free(pcharFWBufPhy);
        return 8;
    }
    pstDev->stFW.pFWBuf = pcharFWBufPhy;
    pstDev->stFW.pVirAddrFW = pVirtualAddress;
    pstDev->stDevAttr = *pstDevAttr;
    s32Ret = MI_SYS_MMA_Alloc(0, pstDevAttr->u32MaxVariableBufSize, &pstDev->stFW.variableTensorBufPhyAddr);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("out of memory when allocate MaxVariableBufSize:%u\n", pstDevAttr->u32MaxVariableBufSize);
        MI_SYS_Munmap(pVirtualAddress, pstDev->stFW.u32FWSize);
        MI_SYS_MMA_Free(pcharFWBufPhy);
        return 4;
    }
    s32Ret = MI_SYS_MMA_Alloc(0, 0x400000, &pstDev->stFW.heap_start);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("out of memory when allocate firmware heap:%u\n", 0x400000);
        MI_SYS_MMA_Free(pstDev->stFW.variableTensorBufPhyAddr);
        MI_SYS_Munmap(pVirtualAddress, pstDev->stFW.u32FWSize);
        MI_SYS_MMA_Free(pcharFWBufPhy);
        return 4;
    }
    pstDev->stFW.heap_end = pstDev->stFW.heap_start + 0x3fffff;
    firmwareAttr.phyFirmware = pcharFWBufPhy;
    firmwareAttr.firmware_heap_start = pstDev->stFW.heap_start;
    firmwareAttr.firmware_heap_end = pstDev->stFW.heap_end;
    firmwareAttr.firmware_code_addr = 0x20000000;
    firmwareAttr.firmware_data_addr = MI_ERR_ID;
    firmwareAttr.firmware_code_size = 0x100000;
    firmwareAttr.firmware_data_size = 0x500000;
    s32Ret = _MI_IPU_InitFirmware(&firmwareAttr);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to init firmware, error code=%d\n", s32Ret);
        MI_SYS_MMA_Free(pstDev->stFW.heap_start);
        MI_SYS_MMA_Free(pstDev->stFW.variableTensorBufPhyAddr);
        MI_SYS_Munmap(pVirtualAddress, pstDev->stFW.u32FWSize);
        MI_SYS_MMA_Free(pcharFWBufPhy);
        return s32Ret;
    }
    s32Ret = _MI_IPU_SetIpuParameter(pstDevAttr, &firmwareAttr);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_IPU_DestroyDevice();
        MI_SYS_MMA_Free(pstDev->stFW.heap_start);
        MI_SYS_MMA_Free(pstDev->stFW.variableTensorBufPhyAddr);
        MI_SYS_Munmap(pVirtualAddress, pstDev->stFW.u32FWSize);
        MI_SYS_MMA_Free(pcharFWBufPhy);
        CamOsPrintf("fail to set IPU parameter, error code=%d\n", s32Ret);
        return 19;
    }
    MI_SYS_Munmap(pstDev->stFW.pVirAddrFW, pstDev->stFW.u32FWSize);
    return 0;
}

static MI_S32 MI_IPU_DestroyDeviceWrap(void)
{
    MI_IPU_Dev_t *pstDev = &g_stDev;

    _MI_IPU_DestroyDevice();
    MI_SYS_MMA_Free(pstDev->stFW.heap_start);
    MI_SYS_MMA_Free(pstDev->stFW.variableTensorBufPhyAddr);
    MI_SYS_MMA_Free(pstDev->stFW.pFWBuf);
    return 0;
}

MI_S32 MI_IPU_CreateDevice(MI_IPU_DevAttr_t *pstDevAttr, SerializedReadFunc pReadFunc, char *pReadCtx, MI_U32 FWSize)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_IPU_Dev_t *pstDev = &g_stDev;

    _MI_IPU_DeviceLock();
    if (pstDev->beCreated == 0)
    {
        if (_MI_IPU_DeviceIsAlive() != 0)
        {
            _MI_IPU_GetFirmwareMem(pstDev);
            pstDev->beCreated = 1;
            CamOsMutexInit(&pstDev->CHNLock);
            _MI_IPU_CreateDeviceRecord();
            _MI_IPU_DeviceUnlock();
            return s32Ret;
        }
        s32Ret = MI_IPU_CreateDeviceWrap(pstDevAttr, pReadFunc, pReadCtx, FWSize);
        if (s32Ret == MI_SUCCESS)
        {
            _MI_IPU_SetFirmwareMem(pstDev);
            pstDev->beCreated = 1;
            CamOsMutexInit(&pstDev->CHNLock);
            _MI_IPU_CreateDeviceRecord();
        }
    }
    _MI_IPU_DeviceUnlock();
    return s32Ret;
}

MI_S32 MI_IPU_DestroyDevice(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_IPU_Dev_t *pstDev = &g_stDev;

    _MI_IPU_DeviceLock();
    if (pstDev->beCreated != 0)
    {
        if (_MI_IPU_DestroyDeviceRecord() == 0)
        {
            s32Ret = MI_IPU_DestroyDeviceWrap();
        }
        pstDev->beCreated = 0;
        CamOsMutexDestroy(&pstDev->CHNLock);
    }
    _MI_IPU_DeviceUnlock();
    return s32Ret;
}

static MI_S32 _MI_IPU_GetPrivatePool(MI_IPU_CHN_t *pstCHN, MI_IPUChnAttr_t *pstIPUChnAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 totalInputSize = 0;
    MI_U32 totalOutputSize = 0;
    MI_U8 port;
    MI_U8 portCount;
    MI_IPU_TensorDescInternal_t *shape;
    MI_SYS_GlobalPrivPoolConfig_t stGlobalPrivPoolConf;

    if (pstIPUChnAttr->u32InputBufDepth != 0)
    {
        portCount = pstCHN->chnInOutDesc->u32InputTensorCount;
        shape = &pstCHN->chnInOutDesc->stMI_InputTensorShapes[0];
        for (port = 0; port < portCount; port++)
        {
            totalInputSize = (((shape[port].s32AlignedBufSize + 4095) & ~ 4080) & ~ 15) + totalInputSize;
        }
        totalInputSize = pstIPUChnAttr->u32InputBufDepth * totalInputSize;
    }
    if (pstIPUChnAttr->u32OutputBufDepth != 0)
    {
        portCount = pstCHN->chnInOutDesc->u32OutputTensorCount;
        shape = &pstCHN->chnInOutDesc->stMI_OutputTensorShapes[0];
        for (port = 0; port < portCount; port++)
        {
            totalOutputSize = (((shape[port].s32AlignedBufSize + 4095) & ~ 4080) & ~ 15) + totalOutputSize;
        }
        totalOutputSize = pstIPUChnAttr->u32OutputBufDepth * totalOutputSize;
    }
    pstCHN->privatePoolSize = totalInputSize + totalOutputSize;
    if (pstCHN->privatePoolSize != 0)
    {
        memset(&stGlobalPrivPoolConf, 0, sizeof(MI_SYS_GlobalPrivPoolConfig_t));
        stGlobalPrivPoolConf.eConfigType = E_MI_SYS_PER_CHN_PRIVATE_POOL;
        stGlobalPrivPoolConf.uConfig.stPreChnPrivPoolConfig.eModule = E_MI_MODULE_ID_IPU;
        stGlobalPrivPoolConf.uConfig.stPreChnPrivPoolConfig.u32Devid = 0;
        stGlobalPrivPoolConf.uConfig.stPreChnPrivPoolConfig.u32Channel = pstCHN->u32ChnId;
        stGlobalPrivPoolConf.uConfig.stPreChnPrivPoolConfig.u32PrivateHeapSize = pstCHN->privatePoolSize;
        stGlobalPrivPoolConf.bCreate = 1;
        s32Ret = MI_SYS_ConfigPrivateMMAPool(&stGlobalPrivPoolConf);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsPrintf("create channel%d private pool error[0x%x]\n", pstCHN->u32ChnId, s32Ret);
        }
    }
    return s32Ret;
}

static MI_S32 _MI_IPU_PutPrivatePool(MI_IPU_CHN_t *pstCHN)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_GlobalPrivPoolConfig_t stGlobalPrivPoolConf;

    if (pstCHN->privatePoolSize != 0)
    {
        memset(&stGlobalPrivPoolConf, 0, sizeof(MI_SYS_GlobalPrivPoolConfig_t));
        stGlobalPrivPoolConf.eConfigType = E_MI_SYS_PER_CHN_PRIVATE_POOL;
        stGlobalPrivPoolConf.uConfig.stPreChnPrivPoolConfig.eModule = E_MI_MODULE_ID_IPU;
        stGlobalPrivPoolConf.uConfig.stPreChnPrivPoolConfig.u32Devid = 0;
        stGlobalPrivPoolConf.uConfig.stPreChnPrivPoolConfig.u32Channel = pstCHN->u32ChnId;
        stGlobalPrivPoolConf.uConfig.stPreChnPrivPoolConfig.u32PrivateHeapSize = pstCHN->privatePoolSize;
        stGlobalPrivPoolConf.bCreate = 0;
        s32Ret = MI_SYS_ConfigPrivateMMAPool(&stGlobalPrivPoolConf);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsPrintf("destroy channel%d private pool error[0x%x]\n", pstCHN->u32ChnId, s32Ret);
        }
    }
    return s32Ret;
}

static MI_S32 MI_IPU_CreateCHNWrap(MI_IPU_CHN *ptChnId, MI_IPUChnAttr_t *pstIPUChnAttr, SerializedReadFunc pReadFunc, char *pReadCtx)
{
    MI_S32 i = 0;
    MI_U32 NetworkSize;
    void *pVirtualAddress;
    MI_PHY pDesc;
    MI_IPU_SubNet_InputOutputDescInternal_t *chnInOutDesc;
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_Dev_t *pstDev = &g_stDev;
    long int modelImgSize = 0;
    MI_IPU_PrivatePool_t *pvPool;
    MI_IPU_CHN u32ChnId = 256;

    if (g_stDev.beCreated == 0)
    {
        return 21;
    }
    if (pstIPUChnAttr->u32InputBufDepth > 3 || pstIPUChnAttr->u32OutputBufDepth > 3)
    {
        CamOsPrintf("input or output buffer depth is big than max depth(%d)\n", 3);
        return 10;
    }
    if (pReadFunc == NULL)
    {
        pReadFunc = _MI_IPU_DefaultReadFunc;
    }
    if (pReadCtx == NULL)
    {
        pReadCtx = _MI_IPU_MODEL_IMG_DEFAULT_PATHNAME;
    }
    MI_S32 s32Ret = _MI_IPU_ModelImgCheck(pReadFunc, pReadCtx, &modelImgSize, pstDev->stDevAttr.u32MaxVariableBufSize);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    _MI_IPU_GetChannelId(&u32ChnId);
    if (u32ChnId == 256)
    {
        CamOsPrintf("no available IPU channel\n");
        return u32ChnId;
    }
    g_pstCHN[u32ChnId] = CamOsMemAlloc(1344);
    if (g_pstCHN[u32ChnId] == NULL)
    {
        CamOsPrintf("out of memory when malloc channle%u\n", u32ChnId);
        _MI_IPU_PutChannelId(&u32ChnId);
        return 4;
    }
    pstCHN = g_pstCHN[u32ChnId];
    pstCHN->u32ChnId = u32ChnId;
    NetworkSize = modelImgSize;
    pstCHN->modelFileSize = modelImgSize;
    s32Ret = MI_SYS_MMA_Alloc(0, NetworkSize, &pstCHN->phyAddrModel);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsMemRelease(g_pstCHN[u32ChnId]);
        g_pstCHN[u32ChnId] = NULL;
        _MI_IPU_PutChannelId(&u32ChnId);
        return 4;
    }
    s32Ret = MI_SYS_Mmap(pstCHN->phyAddrModel, NetworkSize, (void **)&pVirtualAddress, 0);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYS_MMA_Free(pstCHN->phyAddrModel);
        CamOsMemRelease(g_pstCHN[u32ChnId]);
        g_pstCHN[u32ChnId] = NULL;
        _MI_IPU_PutChannelId(&u32ChnId);
        CamOsPrintf("map model failed\n");
        return 13;
    }
    pstCHN->pVirtualAddress = pVirtualAddress;
    s32Ret = pReadFunc(pVirtualAddress, 0, NetworkSize, pReadCtx);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYS_Munmap(pVirtualAddress, NetworkSize);
        MI_SYS_MMA_Free(pstCHN->phyAddrModel);
        CamOsMemRelease(g_pstCHN[u32ChnId]);
        g_pstCHN[u32ChnId] = NULL;
        _MI_IPU_PutChannelId(&u32ChnId);
        return 8;
    }
    s32Ret = MI_SYS_MMA_Alloc(0, 9864, &pDesc);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYS_Munmap(pVirtualAddress, NetworkSize);
        MI_SYS_MMA_Free(pstCHN->phyAddrModel);
        CamOsMemRelease(g_pstCHN[u32ChnId]);
        g_pstCHN[u32ChnId] = NULL;
        _MI_IPU_PutChannelId(&u32ChnId);
        return 4;
    }
    s32Ret = MI_SYS_Mmap(pDesc, 9864, (void **)&chnInOutDesc, 0);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYS_MMA_Free(pDesc);
        MI_SYS_Munmap(pVirtualAddress, NetworkSize);
        MI_SYS_MMA_Free(pstCHN->phyAddrModel);
        CamOsMemRelease(g_pstCHN[u32ChnId]);
        g_pstCHN[u32ChnId] = NULL;
        _MI_IPU_PutChannelId(&u32ChnId);
        return 13;
    }
    pstCHN->phyAddrDesc = pDesc;
    pstCHN->chnInOutDesc = chnInOutDesc;
    memset(chnInOutDesc, 0, sizeof(MI_IPU_SubNet_InputOutputDescInternal_t));
    s32Ret = _MI_IPU_CreateChannel(u32ChnId, pstCHN->phyAddrModel, pDesc, pstDev->stFW.variableTensorBufPhyAddr, pstDev->stDevAttr.u32MaxVariableBufSize);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to create channel%u\n", u32ChnId);
    }
    else
    {
        if (chnInOutDesc->u32InputTensorCount == 0 || chnInOutDesc->u32OutputTensorCount == 0)
        {
            CamOsPrintf("errors in InputTensorCount or OutputTensorCount\n");
            s32Ret = 11;
        }
        else
        {
            _MI_IPU_GetPrivatePool(pstCHN, pstIPUChnAttr);
            pvPool = &pstCHN->privateInputPool;
            memset(pvPool, 0, sizeof(MI_IPU_PrivatePool_t));
            s32Ret = _MI_IPU_AllocPrivateBuffer(pstCHN, pvPool, pstIPUChnAttr->u32InputBufDepth, 0);
            if (s32Ret != MI_SUCCESS)
            {
                s32Ret = 5;
            }
            else
            {
                pvPool = &pstCHN->privateOutputPool;
                memset(pvPool, 0, sizeof(MI_IPU_PrivatePool_t));
                s32Ret = _MI_IPU_AllocPrivateBuffer(pstCHN, pvPool, pstIPUChnAttr->u32OutputBufDepth, 1);
                if (s32Ret != MI_SUCCESS)
                {
                    s32Ret = 5;
                    pvPool = &pstCHN->privateOutputPool;
                    _MI_IPU_FreePrivateBuffer(pstCHN, pvPool, pstIPUChnAttr->u32OutputBufDepth, 1);
                }
                else
                {
                    pstCHN->u32InputBufDepth = pstIPUChnAttr->u32InputBufDepth;
                    pstCHN->u32OutputBufDepth = pstIPUChnAttr->u32OutputBufDepth;
                    CamOsMutexInit(&pstCHN->inputBufferLock);
                    CamOsMutexInit(&pstCHN->outputBufferLock);
                    *ptChnId = u32ChnId;
                    return 0;
                }
            }
            pvPool = &pstCHN->privateInputPool;
            _MI_IPU_FreePrivateBuffer(pstCHN, pvPool, pstIPUChnAttr->u32InputBufDepth, 0);
            _MI_IPU_PutPrivatePool(pstCHN);
        }
        _MI_IPU_DestroyCHN(u32ChnId);
    }
    MI_SYS_Munmap(chnInOutDesc, 9864);
    MI_SYS_MMA_Free(pDesc);
    MI_SYS_Munmap(pVirtualAddress, NetworkSize);
    MI_SYS_MMA_Free(pstCHN->phyAddrModel);
    CamOsMemRelease(g_pstCHN[u32ChnId]);
    g_pstCHN[u32ChnId] = NULL;
    _MI_IPU_PutChannelId(&u32ChnId);
    return s32Ret;
}

static MI_S32 MI_IPU_DestroyCHNWrap(MI_IPU_CHN u32ChnId)
{
    MI_IPU_CHN_t *pstCHN;

    if (g_stDev.beCreated == 0)
    {
        return 21;
    }
    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
    {
        return 1;
    }
    CamOsMutexDestroy(&pstCHN->inputBufferLock);
    CamOsMutexDestroy(&pstCHN->outputBufferLock);
    _MI_IPU_FreePrivateBuffer(pstCHN, &pstCHN->privateOutputPool, pstCHN->u32OutputBufDepth, 1);
    _MI_IPU_FreePrivateBuffer(pstCHN, &pstCHN->privateInputPool, pstCHN->u32InputBufDepth, 0);
    _MI_IPU_PutPrivatePool(pstCHN);
    _MI_IPU_DestroyCHN(u32ChnId);
    MI_SYS_Munmap(pstCHN->chnInOutDesc, 9864);
    MI_SYS_MMA_Free(pstCHN->phyAddrDesc);
    MI_SYS_Munmap(pstCHN->pVirtualAddress, pstCHN->modelFileSize);
    MI_SYS_MMA_Free(pstCHN->phyAddrModel);
    CamOsMemRelease(g_pstCHN[u32ChnId]);
    g_pstCHN[u32ChnId] = NULL;
    return _MI_IPU_PutChannelId(&u32ChnId);
}

MI_S32 MI_IPU_CreateCHN(MI_IPU_CHN *ptChnId, MI_IPUChnAttr_t *pstIPUChnAttr, SerializedReadFunc pReadFunc, char *pReadCtx)
{
    MI_S32 s32Ret;

    CamOsMutexLock(&g_stDev.CHNLock);
    s32Ret = MI_IPU_CreateCHNWrap(ptChnId, pstIPUChnAttr, pReadFunc, pReadCtx);
    CamOsMutexUnlock(&g_stDev.CHNLock);
    return s32Ret;
}

MI_S32 MI_IPU_DestroyCHN(MI_IPU_CHN u32ChnId)
{
    MI_S32 s32Ret;

    CamOsMutexLock(&g_stDev.CHNLock);
    s32Ret = MI_IPU_DestroyCHNWrap(u32ChnId);
    CamOsMutexUnlock(&g_stDev.CHNLock);
    return s32Ret;
}

MI_S32 MI_IPU_GetInOutTensorDesc(MI_IPU_CHN u32ChnId, MI_IPU_SubNet_InputOutputDesc_t *pstDesc)
{
    int port;
    MI_IPU_CHN_t *pstCHN;

    if (g_stDev.beCreated == 0)
    {
        return 21;
    }
    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
    {
        return 1;
    }
    if (pstCHN->chnInOutDesc->u32InputTensorCount > 16 || pstCHN->chnInOutDesc->u32OutputTensorCount > 16)
    {
        CamOsPrintf("tensor description is ERROR!!!InputCount:%d, OutputCount:%d\n", pstCHN->chnInOutDesc->u32InputTensorCount, pstCHN->chnInOutDesc->u32OutputTensorCount);
        return 11;
    }
    pstDesc->u32InputTensorCount = pstCHN->chnInOutDesc->u32InputTensorCount;
    pstDesc->u32OutputTensorCount = pstCHN->chnInOutDesc->u32OutputTensorCount;
    for (port = 0; port < pstDesc->u32InputTensorCount; port++)
    {
        pstDesc->astMI_InputTensorDescs[port].eElmFormat = pstCHN->chnInOutDesc->stMI_InputTensorShapes[port].eElmFormat;
        pstDesc->astMI_InputTensorDescs[port].u32TensorDim = pstCHN->chnInOutDesc->stMI_InputTensorShapes[port].u32TensorDim;
        memcpy(pstDesc->astMI_InputTensorDescs[port].u32TensorShape, pstCHN->chnInOutDesc->stMI_InputTensorShapes[port].u32TensorShape, 32);
        strcpy(&pstDesc->astMI_InputTensorDescs[port].name[0], &pstCHN->chnInOutDesc->stMI_InputTensorShapes[port].name[0]);
    }
    for (port = 0; port < pstDesc->u32OutputTensorCount; port++)
    {
        pstDesc->astMI_OutputTensorDescs[port].eElmFormat = pstCHN->chnInOutDesc->stMI_OutputTensorShapes[port].eElmFormat;
        pstDesc->astMI_OutputTensorDescs[port].u32TensorDim = pstCHN->chnInOutDesc->stMI_OutputTensorShapes[port].u32TensorDim;
        memcpy(pstDesc->astMI_OutputTensorDescs[port].u32TensorShape, pstCHN->chnInOutDesc->stMI_OutputTensorShapes[port].u32TensorShape, 32);
        strcpy(&pstDesc->astMI_OutputTensorDescs[port].name[0], &pstCHN->chnInOutDesc->stMI_OutputTensorShapes[port].name[0]);
    }
    return 0;
}

static MI_S32 _MI_IPU_GetBuffer(MI_IPU_CHN_t *pstCHN, MI_IPU_PrivatePool_t *pvPool, MI_IPU_TensorVector_t *pstInputTensorVector, MI_BOOL InOut)
{
    MI_U8 depth;
    MI_U8 port;
    MI_U8 portCount;
    MI_U8 depthSet;

    if (InOut == 0)
    {
        portCount = pstCHN->chnInOutDesc->u32InputTensorCount;
        depthSet = pstCHN->u32InputBufDepth;
    }
    else
    {
        portCount = pstCHN->chnInOutDesc->u32OutputTensorCount;
        depthSet = pstCHN->u32OutputBufDepth;
    }
    for (depth = 0; depth < depthSet; depth++)
    {
        if (pvPool->singleGroup[depth].bAvailable != 0)
        {
            pstInputTensorVector->u32TensorCount = portCount;
            for (port = 0; port < portCount; port++)
            {
                pstInputTensorVector->astArrayTensors[port].ptTensorData[0] = pvPool->singleGroup[depth].virAddr[port];
                pstInputTensorVector->astArrayTensors[port].phyTensorAddr[0] = pvPool->singleGroup[depth].phyAddr[port];
            }
            pvPool->singleGroup[depth].bAvailable = 0;
            return 0;
        }
    }
    CamOsPrintf("no avaiable %s buffers\n", InOut != 0 ? "output" : "input");
    return 5;
}

static MI_S32 _MI_IPU_PutBuffer(MI_IPU_CHN_t *pstCHN, MI_IPU_PrivatePool_t *pvPool, MI_IPU_TensorVector_t *pstInputTensorVector, MI_BOOL InOut)
{
    MI_U8 port;
    MI_U8 portCount;
    MI_U8 depth;
    MI_U8 depthSet;
    MI_IPU_TensorDescInternal_t *shape;

    if (InOut == 0)
    {
        portCount = pstCHN->chnInOutDesc->u32InputTensorCount;
        shape = &pstCHN->chnInOutDesc->stMI_InputTensorShapes[0];
        depthSet = pstCHN->u32InputBufDepth;
    }
    else
    {
        portCount = pstCHN->chnInOutDesc->u32OutputTensorCount;
        shape = &pstCHN->chnInOutDesc->stMI_OutputTensorShapes[0];
        depthSet = pstCHN->u32OutputBufDepth;
    }
    for (depth = 0; depth < depthSet; depth++)
    {
        for (port = 0; port < portCount; port++)
        {
            if (pstInputTensorVector->astArrayTensors[port].phyTensorAddr[0] != pvPool->singleGroup[depth].phyAddr[port])
            {
                break;
            }
        }
        if (port == portCount)
        {
            break;
        }
    }
    if (depth < depthSet)
    {
        if (pvPool->singleGroup[depth].bAvailable != 0)
        {
            return 0;
        }
        pvPool->singleGroup[depth].bAvailable = 1;
        return 0;
    }
    CamOsPrintf("the address is illegal\n");
    return 6;
}

MI_S32 MI_IPU_GetInputTensors(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector)
{
    MI_S32 ret;
    MI_IPU_CHN_t *pstCHN;

    if (g_stDev.beCreated == 0)
    {
        return 21;
    }
    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
    {
        return 1;
    }
    CamOsMutexLock(&pstCHN->inputBufferLock);
    ret = _MI_IPU_GetBuffer(pstCHN, &pstCHN->privateInputPool, pstInputTensorVector, 0);
    CamOsMutexUnlock(&pstCHN->inputBufferLock);
    return ret;
}

MI_S32 MI_IPU_PutInputTensors(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector)
{
    MI_S32 ret;
    MI_IPU_CHN_t *pstCHN;

    if (g_stDev.beCreated == 0)
    {
        return 21;
    }
    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
    {
        return 1;
    }
    CamOsMutexLock(&pstCHN->inputBufferLock);
    ret = _MI_IPU_PutBuffer(pstCHN, &pstCHN->privateInputPool, pstInputTensorVector, 0);
    CamOsMutexUnlock(&pstCHN->inputBufferLock);
    return ret;
}

MI_S32 MI_IPU_GetOutputTensors(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector)
{
    MI_S32 ret;
    MI_IPU_CHN_t *pstCHN;

    if (g_stDev.beCreated == 0)
    {
        return 21;
    }
    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
    {
        return 1;
    }
    CamOsMutexLock(&pstCHN->outputBufferLock);
    ret = _MI_IPU_GetBuffer(pstCHN, &pstCHN->privateOutputPool, pstInputTensorVector, 1);
    CamOsMutexUnlock(&pstCHN->outputBufferLock);
    return ret;
}

MI_S32 MI_IPU_PutOutputTensors(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector)
{
    MI_S32 ret;
    MI_IPU_CHN_t *pstCHN;

    if (g_stDev.beCreated == 0)
    {
        return 21;
    }
    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
    {
        return 1;
    }
    CamOsMutexLock(&pstCHN->outputBufferLock);
    ret = _MI_IPU_PutBuffer(pstCHN, &pstCHN->privateOutputPool, pstInputTensorVector, 1);
    CamOsMutexUnlock(&pstCHN->outputBufferLock);
    return ret;
}

MI_S32 MI_IPU_Invoke(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector, MI_IPU_TensorVector_t *pstOuputTensorVector)
{
    MI_U8 port;
    MI_S32 ret;
    MI_S32 bufsize;
    MI_IPU_InOutTensorVector_t vector;
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_SubNet_InputOutputDescInternal_t *pstDesc;
    MI_PHY phy;
    char *transform_input_addr;
    char *transform_output_addr;
    float bias;

    if (g_stDev.beCreated == 0)
    {
        return 21;
    }
    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
    {
        return 1;
    }
    pstDesc = pstCHN->chnInOutDesc;
    if (pstDesc->u32OutputTensorCount != pstOuputTensorVector->u32TensorCount || pstDesc->u32InputTensorCount != pstInputTensorVector->u32TensorCount)
    {
        CamOsPrintf("input or output tensor count is wrong\n");
        return 12;
    }
    vector.u32Chn = u32ChnId;
    vector.inputTensorVentor.u32TensorCount = pstInputTensorVector->u32TensorCount;
    for (port = 0; port < pstInputTensorVector->u32TensorCount; port++)
    {
        vector.inputTensorVentor.stArrayTensors[port].phyTensorAddr[0] = pstInputTensorVector->astArrayTensors[port].phyTensorAddr[0];
        vector.inputTensorVentor.stArrayTensors[port].phyTensorAddr[1] = pstInputTensorVector->astArrayTensors[port].phyTensorAddr[1];
    }
    vector.outputTensorVentor.u32TensorCount = pstOuputTensorVector->u32TensorCount;
    for (port = 0; port < pstOuputTensorVector->u32TensorCount; port++)
    {
        if (pstDesc->stMI_OutputTensorShapes[port].bFP32Out != 0)
        {
            phy = pstOuputTensorVector->astArrayTensors[port].phyTensorAddr[0];
            phy = (pstDesc->stMI_OutputTensorShapes[port].s32AlignedBufSize / 2) + phy;
            vector.outputTensorVentor.stArrayTensors[port].phyTensorAddr[0] = phy;
        }
        else
        {
            vector.outputTensorVentor.stArrayTensors[port].phyTensorAddr[0] = pstOuputTensorVector->astArrayTensors[port].phyTensorAddr[0];
            vector.outputTensorVentor.stArrayTensors[port].phyTensorAddr[1] = pstOuputTensorVector->astArrayTensors[port].phyTensorAddr[1];
        }
    }
    for (port = 0; port < pstDesc->u32OutputTensorCount; port++)
    {
        MI_SYS_FlushInvCache(pstOuputTensorVector->astArrayTensors[port].ptTensorData[0], pstDesc->stMI_OutputTensorShapes[port].s32AlignedBufSize);
    }
    ret = _MI_IPU_Invoke(&vector);
    if (ret != MI_SUCCESS)
    {
        return ret;
    }
    for (port = 0; port < pstDesc->u32OutputTensorCount; port++)
    {
        if (pstDesc->stMI_OutputTensorShapes[port].bFP32Out != 0)
        {
            if (pstDesc->stMI_OutputTensorShapes[port].eElmFormat != MI_IPU_FORMAT_INT16)
            {
                CamOsPrintf("The output data isn't int16 type while the data needs to be transformed to float type, eElmFormat=%d, bFP32Out=%d\n", pstDesc->stMI_OutputTensorShapes[port].eElmFormat, pstDesc->stMI_OutputTensorShapes[port].bFP32Out);
                return 12;
            }
            bufsize = pstDesc->stMI_OutputTensorShapes[port].s32AlignedBufSize;
            transform_output_addr = pstOuputTensorVector->astArrayTensors[port].ptTensorData[0];
            transform_input_addr = transform_output_addr;
            transform_input_addr = &transform_input_addr[bufsize / 2];
            bias = pstDesc->stMI_OutputTensorShapes[port].stScalar;
            int16_to_float_with_neon(transform_input_addr, bufsize / 2, transform_output_addr, bias);
        }
    }
    return 0;
}
