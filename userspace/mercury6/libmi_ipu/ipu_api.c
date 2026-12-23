#define SIGMASTAR_MODULE_VERSION Sigmastar Module mi_ipu version: project_commit.4314ad5 sdk_commit.0912413 build_time.20211116181542
#define MI_MODULE_NAME "ipu"

#include <arm_neon.h>
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_ipu_datatype.h"
#include "mi_syscall.h"
#include "cam_fs_wrapper.h"
#include "mi_ipu_common.h"
#include "mi_ipu_internal.h"
#include "mi_sys.h"
#include "mi_ipu.h"
#include "ipu_ioctl.h"

#define IPU_FIRMWARE_NAME "ipu_firmware"
#define IPU_HEADER_VERSION "579e2d5fa321b41c4f00ea5d76ec9fc8"
#define IPU_LIB_VERSION "T_0.0.1_210525"
#define IPU_VERSION_SIZE 128
#define IPU_BUFFER_ALIGN 4096
#define IPU_ALIGN_UP(x, align) (((x) + ((align) - 1)) & ~((align) - 1))

MI_MODULE_DEFINE()

static char *_MI_IPU_FIREWARE_DEFAULT_PATHNAME = "/config/dla/ipu_firmware.bin";
static MI_IPU_CHN_t *g_pstCHN[MI_IPU_CHN_MAX];
static MI_IPU_Dev_t g_stDev;

static void neon_accelator_vector_1_bias(short int *input, float *output, float *bias)
{
    int16x4_t input_s16vec0 = vdup_n_s16(0);

    input_s16vec0 = vld1_lane_s16(input, input_s16vec0, 0);
    int32x4_t input_s32vec0 = vmovl_s16(input_s16vec0);
    float32x4_t bias_f32vec = vld1q_f32(bias);
    float32x4_t input_f32vec0 = vcvtq_f32_s32(input_s32vec0);
    float32x4_t output_f32vec0 = vmulq_f32(input_f32vec0, bias_f32vec);
    vst1q_lane_f32(output, output_f32vec0, 0);
}

static void neon_accelator_vector_2_bias(short int *input, float *output, float *bias)
{
    int16x4_t input_s16vec0 = vdup_n_s16(0);

    input_s16vec0 = vld1_lane_s16(input, input_s16vec0, 0);
    input_s16vec0 = vld1_lane_s16(input + 1, input_s16vec0, 1);
    int32x4_t input_s32vec0 = vmovl_s16(input_s16vec0);
    float32x4_t bias_f32vec = vld1q_f32(bias);
    float32x4_t input_f32vec0 = vcvtq_f32_s32(input_s32vec0);
    float32x4_t output_f32vec0 = vmulq_f32(input_f32vec0, bias_f32vec);
    vst1q_lane_f32(output, output_f32vec0, 0);
    vst1q_lane_f32(output + 1, output_f32vec0, 1);
}

static void neon_accelator_vector_4_bias(short int *input, float *output, float *bias)
{
    int16x4_t input_s16vec0 = vld1_s16(input);
    int32x4_t input_s32vec0 = vmovl_s16(input_s16vec0);
    float32x4_t bias_f32vec = vld1q_f32(bias);
    float32x4_t input_f32vec0 = vcvtq_f32_s32(input_s32vec0);
    float32x4_t output_f32vec0 = vmulq_f32(input_f32vec0, bias_f32vec);
    vst1q_f32(output, output_f32vec0);
}

static void neon_accelator_vector_8_bias(short int *input, float *output, float *bias)
{
    int16x4_t input_s16vec0 = vld1_s16(input);
    int16x4_t input_s16vec1 = vld1_s16(input + 4);
    int32x4_t input_s32vec0 = vmovl_s16(input_s16vec0);
    int32x4_t input_s32vec1 = vmovl_s16(input_s16vec1);
    float32x4_t bias_f32vec = vld1q_f32(bias);
    float32x4_t input_f32vec0 = vcvtq_f32_s32(input_s32vec0);
    float32x4_t input_f32vec1 = vcvtq_f32_s32(input_s32vec1);
    float32x4_t output_f32vec0 = vmulq_f32(input_f32vec0, bias_f32vec);
    float32x4_t output_f32vec1 = vmulq_f32(input_f32vec1, bias_f32vec);
    vst1q_f32(output, output_f32vec0);
    vst1q_f32(output + 4, output_f32vec1);
}

static void neon_accelator_vector_16_bias(short int *input, float *output, float *bias)
{
    int16x4_t input_s16vec0 = vld1_s16(input);
    int16x4_t input_s16vec1 = vld1_s16(input + 4);
    int16x4_t input_s16vec2 = vld1_s16(input + 8);
    int16x4_t input_s16vec3 = vld1_s16(input + 12);
    int32x4_t input_s32vec0 = vmovl_s16(input_s16vec0);
    int32x4_t input_s32vec1 = vmovl_s16(input_s16vec1);
    int32x4_t input_s32vec2 = vmovl_s16(input_s16vec2);
    int32x4_t input_s32vec3 = vmovl_s16(input_s16vec3);
    float32x4_t bias_f32vec = vld1q_f32(bias);
    float32x4_t input_f32vec0 = vcvtq_f32_s32(input_s32vec0);
    float32x4_t input_f32vec1 = vcvtq_f32_s32(input_s32vec1);
    float32x4_t input_f32vec2 = vcvtq_f32_s32(input_s32vec2);
    float32x4_t input_f32vec3 = vcvtq_f32_s32(input_s32vec3);
    float32x4_t output_f32vec0 = vmulq_f32(input_f32vec0, bias_f32vec);
    float32x4_t output_f32vec1 = vmulq_f32(input_f32vec1, bias_f32vec);
    float32x4_t output_f32vec2 = vmulq_f32(input_f32vec2, bias_f32vec);
    float32x4_t output_f32vec3 = vmulq_f32(input_f32vec3, bias_f32vec);
    vst1q_f32(output, output_f32vec0);
    vst1q_f32(output + 4, output_f32vec1);
    vst1q_f32(output + 8, output_f32vec2);
    vst1q_f32(output + 12, output_f32vec3);
}

static void neon_accelator_vector_32_bias(short int *input, float *output, float *bias)
{
    int loop, size;
    int16x4_t input_s16vec[8];
    int32x4_t input_s32vec[8];
    float32x4_t input_f32vec[8];
    float32x4_t output_f32vec[8];

    size = 8;
    for (loop = 0; loop < size; loop++)
        input_s16vec[loop] = vld1_s16(input + loop * 4);
    for (loop = 0; loop < size; loop++)
        input_s32vec[loop] = vmovl_s16(input_s16vec[loop]);
    float32x4_t bias_f32vec = vld1q_f32(bias);
    for (loop = 0; loop < size; loop++)
        input_f32vec[loop] = vcvtq_f32_s32(input_s32vec[loop]);
    for (loop = 0; loop < size; loop++)
        output_f32vec[loop] = vmulq_f32(input_f32vec[loop], bias_f32vec);
    for (loop = 0; loop < size; loop++)
        vst1q_f32(output + loop * 4, output_f32vec[loop]);
}

static void neon_accelator_vector_fp2s16_1(short int *output, float *input, float *recip)
{
    float32x4_t input_f32vec = vdupq_n_f32(0);
    float32x4_t recip_f32vec;

    input_f32vec = vld1q_lane_f32(input, input_f32vec, 0);
    recip_f32vec = vld1q_f32(recip);
    float32x4_t output_f32vec = vmulq_f32(input_f32vec, recip_f32vec);
    int32x4_t output_s32vec = vcvtq_s32_f32(output_f32vec);
    int16x4_t output_s16vec = vqmovn_s32(output_s32vec);
    vst1_lane_s16(output, output_s16vec, 0);
}

static void neon_accelator_vector_fp2s16_2(short int *output, float *input, float *recip)
{
    float32x4_t input_f32vec = vdupq_n_f32(0);
    float32x4_t recip_f32vec;

    input_f32vec = vld1q_lane_f32(input, input_f32vec, 0);
    input_f32vec = vld1q_lane_f32(input + 1, input_f32vec, 1);
    recip_f32vec = vld1q_f32(recip);
    float32x4_t output_f32vec = vmulq_f32(input_f32vec, recip_f32vec);
    int32x4_t output_s32vec = vcvtq_s32_f32(output_f32vec);
    int16x4_t output_s16vec = vqmovn_s32(output_s32vec);
    vst1_lane_s16(output, output_s16vec, 0);
    vst1_lane_s16(output + 1, output_s16vec, 1);
}

static void neon_accelator_vector_fp2s16_4(short int *output, float *input, float *recip)
{
    float32x4_t input_f32vec = vld1q_f32(input);
    float32x4_t recip_f32vec = vld1q_f32(recip);
    float32x4_t output_f32vec = vmulq_f32(input_f32vec, recip_f32vec);
    int32x4_t output_s32vec = vcvtq_s32_f32(output_f32vec);
    int16x4_t output_s16vec = vqmovn_s32(output_s32vec);
    vst1_s16(output, output_s16vec);
}

static void neon_accelator_vector_fp2s16_8(short int *output, float *input, float *recip)
{
    float32x4_t input_f32vec[2];
    float32x4_t output_f32vec[2];
    int32x4_t output_s32vec[2];
    int16x4_t output_s16vec[2];
    float32x4_t recip_f32vec = vld1q_f32(recip);

    input_f32vec[0] = vld1q_f32(input);
    input_f32vec[1] = vld1q_f32(input + 4);
    output_f32vec[0] = vmulq_f32(input_f32vec[0], recip_f32vec);
    output_f32vec[1] = vmulq_f32(input_f32vec[1], recip_f32vec);
    output_s32vec[0] = vcvtq_s32_f32(output_f32vec[0]);
    output_s32vec[1] = vcvtq_s32_f32(output_f32vec[1]);
    output_s16vec[0] = vqmovn_s32(output_s32vec[0]);
    output_s16vec[1] = vqmovn_s32(output_s32vec[1]);
    vst1_s16(output, output_s16vec[0]);
    vst1_s16(output + 4, output_s16vec[1]);
}

static void neon_accelator_vector_fp2s16_16(short int *output, float *input, float *recip)
{
    float32x4_t input_f32vec[4];
    float32x4_t output_f32vec[4];
    int32x4_t output_s32vec[4];
    int16x4_t output_s16vec[4];
    float32x4_t recip_f32vec = vld1q_f32(recip);

    for (int i = 0; i < 4; i++)
        input_f32vec[i] = vld1q_f32(input + i * 4);
    for (int i = 0; i < 4; i++)
        output_f32vec[i] = vmulq_f32(input_f32vec[i], recip_f32vec);
    for (int i = 0; i < 4; i++)
        output_s32vec[i] = vcvtq_s32_f32(output_f32vec[i]);
    for (int i = 0; i < 4; i++)
        output_s16vec[i] = vqmovn_s32(output_s32vec[i]);
    for (int i = 0; i < 4; i++)
        vst1_s16(output + i * 4, output_s16vec[i]);
}

static void neon_accelator_vector_fp2s16_32(short int *output, float *input, float *recip)
{
    float32x4_t input_f32vec[8];
    float32x4_t output_f32vec[8];
    int32x4_t output_s32vec[8];
    int16x4_t output_s16vec[8];
    float32x4_t recip_f32vec = vld1q_f32(recip);

    for (int i = 0; i < 8; i++)
        input_f32vec[i] = vld1q_f32(input + i * 4);
    for (int i = 0; i < 8; i++)
        output_f32vec[i] = vmulq_f32(input_f32vec[i], recip_f32vec);
    for (int i = 0; i < 8; i++)
        output_s32vec[i] = vcvtq_s32_f32(output_f32vec[i]);
    for (int i = 0; i < 8; i++)
        output_s16vec[i] = vqmovn_s32(output_s32vec[i]);
    for (int i = 0; i < 8; i++)
        vst1_s16(output + i * 4, output_s16vec[i]);
}

static inline void int16_to_float_with_neon(void *input, int input_size, int nhw, int c, int c_align, void *output, float bias)
{
    float bias_q[4];
    int loop, cnt, base, vector, block, garbage;
    short int *s_in = (short int *)input;
    float *f_out = (float *)output;
    vector_struct_t vs[6];

    garbage = c_align - c;

    if (c_align < 4)
        CamOsPrintf("!!! Attention: c_align < 4, need to optimize neon algorithm\n");

    if (garbage < 3)
    {
        c = c_align;
        garbage = 0;
    }

    memset(vs, 0, sizeof(vs));
    bias_q[0] = bias_q[1] = bias_q[2] = bias_q[3] = bias;

    base = c;
    for (block = 0; block < 6; block++)
    {
        vs[block].vector_size = 32 >> block;
        vs[block].vector_cnt = base / vs[block].vector_size;
        base = base % vs[block].vector_size;

        if (base == 0)
            break;
    }

    vs[0].neon_func = neon_accelator_vector_32_bias;
    vs[1].neon_func = neon_accelator_vector_16_bias;
    vs[2].neon_func = neon_accelator_vector_8_bias;
    vs[3].neon_func = neon_accelator_vector_4_bias;
    vs[4].neon_func = neon_accelator_vector_2_bias;
    vs[5].neon_func = neon_accelator_vector_1_bias;

    for (loop = 0; loop < nhw; loop++)
    {
        for (block = 0; block < 6; block++)
        {
            cnt = vs[block].vector_cnt;
            for (vector = 0; vector < cnt; vector++)
            {
                vs[block].neon_func(s_in, f_out, bias_q);
                s_in += vs[block].vector_size;
                f_out += vs[block].vector_size;
            }
        }

        s_in += garbage;
        f_out += garbage;
    }
}

static inline void float_to_int16_with_neon(void *input, int nhwc, void *output, float recip)
{
    float recip_q[4];
    int loop, cnt, base, vector, block;
    float *f_in = (float *)input;
    short int *s_out = (short int *)output;
    vector_struct_t vs[6];

    memset(vs, 0, sizeof(vs));
    recip_q[0] = recip_q[1] = recip_q[2] = recip_q[3] = recip;

    base = nhwc;
    for (vector = 0; vector < 6; vector++)
    {
        vs[vector].vector_size = 32 >> vector;
        vs[vector].vector_cnt = base / vs[vector].vector_size;
        base = base % vs[vector].vector_size;

        if (base == 0)
            break;
    }

    vs[0].neon_func = neon_accelator_vector_fp2s16_32;
    vs[1].neon_func = neon_accelator_vector_fp2s16_16;
    vs[2].neon_func = neon_accelator_vector_fp2s16_8;
    vs[3].neon_func = neon_accelator_vector_fp2s16_4;
    vs[4].neon_func = neon_accelator_vector_fp2s16_2;
    vs[5].neon_func = neon_accelator_vector_fp2s16_1;

    for (block = 0; block < 6; block++)
    {
        cnt = vs[block].vector_cnt;
        for (loop = 0; loop < cnt; loop++)
        {
            vs[block].neon_func(s_out, f_in, recip_q);
            f_in += vs[block].vector_size;
            s_out += vs[block].vector_size;
        }
    }
}

static inline MI_S32 _MI_IPU_DeviceLock(void)
{
    return MI_SYSCALL_VOID(MI_IPU_DEVICE_LOCK);
}

static inline MI_S32 _MI_IPU_DeviceUnlock(void)
{
    return MI_SYSCALL_VOID(MI_IPU_DEVICE_UNLOCK);
}

static inline MI_S32 _MI_IPU_DeviceIsAlive(void)
{
    return MI_SYSCALL_VOID(MI_IPU_DEVICE_IS_ALIVE);
}

static inline MI_S32 _MI_IPU_CreateDeviceRecord(void)
{
    return MI_SYSCALL_VOID(MI_IPU_CREATE_DEVICE_RECORD);
}

static inline MI_S32 _MI_IPU_DestroyDeviceRecord(void)
{
    return MI_SYSCALL_VOID(MI_IPU_DESTROY_DEVICE_RECORD);
}

static inline MI_S32 _MI_IPU_SetFirmwareMem(MI_IPU_Dev_t *pstDev)
{
    MI_IPU_FirmwareAttr_t firmAttr;

    firmAttr.stFW.pFWBuf = pstDev->stFW.pFWBuf;
    firmAttr.stFW.variableTensorBufPhyAddr = pstDev->stFW.variableTensorBufPhyAddr;
    firmAttr.stFW.heap_start = pstDev->stFW.heap_start;
    firmAttr.stDevAttr.u32MaxVariableBufSize = pstDev->stDevAttr.u32MaxVariableBufSize;
    strcpy(firmAttr.stFW.aIpuSdkVer, pstDev->stFW.aIpuSdkVer);

    return MI_SYSCALL(MI_IPU_SET_FIRMWARE_MEM, &firmAttr);
}

static inline MI_S32 _MI_IPU_GetFirmwareMem(MI_IPU_Dev_t *pstDev)
{
    MI_S32 s32Ret;
    MI_IPU_FirmwareAttr_t firmAttr;

    s32Ret = MI_SYSCALL(MI_IPU_GET_FIRMWARE_MEM, &firmAttr);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to get firmware memory address, err=%d\n", s32Ret);
        return s32Ret;
    }

    pstDev->stFW.pFWBuf = firmAttr.stFW.pFWBuf;
    pstDev->stFW.variableTensorBufPhyAddr = firmAttr.stFW.variableTensorBufPhyAddr;
    pstDev->stFW.heap_start = firmAttr.stFW.heap_start;
    pstDev->stDevAttr.u32MaxVariableBufSize = firmAttr.stDevAttr.u32MaxVariableBufSize;
    strcpy(pstDev->stFW.aIpuSdkVer, firmAttr.stFW.aIpuSdkVer);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_IPU_InitFirmware(MI_IPU_InitFirmware_t *pstFirmwareAttr)
{
    return MI_SYSCALL(MI_IPU_INIT_FIRMWARE, pstFirmwareAttr);
}

static inline MI_S32 _MI_IPU_DestroyDevice(void)
{
    return MI_SYSCALL_VOID(MI_IPU_DESTROY_FIRMWARE);
}

static inline MI_S32 _MI_IPU_GetChannelId(MI_IPU_CHN *ptChnId)
{
    return MI_SYSCALL(MI_IPU_GET_CHANNEL_ID, ptChnId);
}

static inline MI_S32 _MI_IPU_PutChannelId(MI_IPU_CHN *ptChnId)
{
    return MI_SYSCALL(MI_IPU_PUT_CHANNEL_ID, ptChnId);
}

static inline MI_S32 _MI_IPU_CreateChannel(MI_IPU_CHN channel, unsigned int Model, unsigned int Desc,
                                           unsigned int variableTensorBufPhyAddr, MI_U32 variableTensorBufSize)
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

static inline MI_S32 _MI_IPU_DestroyCHN(MI_IPU_CHN u32ChnId)
{
    IPU_info_t rpc_info;

    rpc_info.count = 1;
    rpc_info.info[0] = u32ChnId;

    return MI_SYSCALL(MI_IPU_DESTROY_CHANNEL, &rpc_info);
}

static inline MI_S32 _MI_IPU_Invoke(MI_IPU_InOutTensorVector_t *vector)
{
    return MI_SYSCALL(MI_IPU_INVOKE, vector);
}

static inline MI_S32 _MI_IPU_SetIpuParameter(MI_IPU_DevAttr_t *pstDevAttr, MI_IPU_InitFirmware_t *pstFirmwareAttr)
{
    IPU_info_t info;

    info.count = 3;
    info.info[0] = pstDevAttr->u32YUV420_W_Pitch_Alignment;
    info.info[1] = pstDevAttr->u32YUV420_H_Pitch_Alignment;
    info.info[2] = pstDevAttr->u32XRGB_W_Pitch_Alignment;

    return MI_SYSCALL(MI_IPU_SET_IPU_PARAMETER, &info);
}

static inline MI_S32 _MI_IPU_PrivateDevChnHeapAlloc(MI_S32 s32ChnId, MI_U8 *pu8BufName, MI_U32 u32blkSize, MI_PHY *pphyAddr)
{
    return MI_SYS_PrivateDevChnHeapAlloc(0, E_MI_MODULE_ID_IPU, 0, s32ChnId, pu8BufName, u32blkSize, pphyAddr, FALSE);
}

static inline MI_S32 _MI_IPU_PrivateDevChnHeapFree(MI_S32 s32ChnId, MI_PHY phyAddr)
{
    return MI_SYS_PrivateDevChnHeapFree(0, E_MI_MODULE_ID_IPU, 0, s32ChnId, phyAddr);
}

static inline MI_S32 _MI_IPU_GetIpuVersion(char *pVersion)
{
    MI_S32 s32Ret;
    MI_IPU_Version_t stVersion;

    stVersion.size = IPU_VERSION_SIZE;
    s32Ret = _MI_IPU_PrivateDevChnHeapAlloc(-1, (MI_U8 *)"ipu_version", stVersion.size, &stVersion.phyAddr);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to allocate memory for ipu version\n");
        return E_IPU_ERR_NOMEM;
    }

    s32Ret = MI_SYS_Mmap(stVersion.phyAddr, stVersion.size, &stVersion.virAddr, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_IPU_PrivateDevChnHeapFree(-1, stVersion.phyAddr);
        CamOsPrintf("fail to map memory for IPU version\n");
        return E_IPU_ERR_MAP;
    }

    MI_SYS_FlushInvCache(stVersion.virAddr, stVersion.size);
    s32Ret = MI_SYSCALL(MI_IPU_GET_IPU_VERSION, &stVersion);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYS_Munmap(stVersion.virAddr, stVersion.size);
        _MI_IPU_PrivateDevChnHeapFree(-1, stVersion.phyAddr);
        return s32Ret;
    }

    strcpy(pVersion, stVersion.virAddr);
    MI_SYS_Munmap(stVersion.virAddr, stVersion.size);
    _MI_IPU_PrivateDevChnHeapFree(-1, stVersion.phyAddr);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_IPU_SendVer2Drv(void)
{
    MI_S32 s32Ret;
    MI_IPU_LibVer_t stLibVer;

    memset(&stLibVer, 0, sizeof(stLibVer));
    strncpy(stLibVer.header_file_ver, IPU_HEADER_VERSION, sizeof(stLibVer.header_file_ver) - 1);
    strncpy(stLibVer.lib_ver, IPU_LIB_VERSION, sizeof(stLibVer.lib_ver) - 1);
    s32Ret = MI_SYSCALL(MI_IPU_SET_LIB_VER, &stLibVer);
    if (s32Ret != MI_SUCCESS)
        CamOsPrintf("Error: fail to gather ipu lib version\n");

    return s32Ret;
}

static inline MI_S32 _MI_IPU_GetMajorVersion(char *str_ver, char *str_major_ver)
{
    char *pstr = str_major_ver;
    MI_BOOL bStart = FALSE;
    size_t ver_len = strlen(str_ver);
    int i;

    for (i = 0; i < ver_len; i++)
    {
        if (str_ver[i] >= '0' && str_ver[i] <= '9')
        {
            bStart = TRUE;
            *pstr++ = str_ver[i];
        }
        else if (str_ver[i] == '.')
        {
            return bStart ? MI_SUCCESS : -1;
        }
        else if (bStart)
        {
            bStart = FALSE;
            memset(str_major_ver, 0, strlen(str_major_ver));
            pstr = str_major_ver;
        }
    }

    return -1;
}

static inline MI_S32 _MI_IPU_VerifyMajorVersion(char *str_fw_ver, char *str_mi_ver)
{
    char fw_major_ver[IPU_VERSION_SIZE] = {0};
    char mi_major_ver[IPU_VERSION_SIZE] = {0};

    if (_MI_IPU_GetMajorVersion(str_fw_ver, fw_major_ver))
    {
        CamOsPrintf("Get IPU FW major version fail!\n");
        return -1;
    }
    if (_MI_IPU_GetMajorVersion(str_mi_ver, mi_major_ver))
    {
        CamOsPrintf("Get IPU MI major version fail!\n");
        return -1;
    }
    if (strcmp(fw_major_ver, mi_major_ver))
    {
        CamOsPrintf("IPU fw major version(%s) and mi major version(%s) not matching!\n", fw_major_ver, mi_major_ver);
        return -1;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_IPU_VerifyIpuVersion(char *ipu_header_ver, char *pVersion, MI_IPU_Dev_t *pstDev)
{
    char *dash;

    _MI_IPU_SendVer2Drv();

    dash = strchr(pVersion, '-');
    if (dash)
    {
        if ((MI_U32)(dash + 1 - pVersion) < strlen(pVersion))
        {
            CamOsPrintf("IPU SDK version: %s\n", dash + 1);
            snprintf(pstDev->stFW.aIpuSdkVer, sizeof(pstDev->stFW.aIpuSdkVer), "%s", dash + 1);
        }
        else
        {
            CamOsPrintf("No IPU SDK version\n");
            pstDev->stFW.aIpuSdkVer[0] = '\0';
        }
        *dash = '\0';
    }
    else
    {
        CamOsPrintf("No IPU SDK version\n");
        pstDev->stFW.aIpuSdkVer[0] = '\0';
    }

    if (strcmp(ipu_header_ver, pVersion))
        return -1;

    if (pstDev->stFW.aIpuSdkVer[0] && _MI_IPU_VerifyMajorVersion(pstDev->stFW.aIpuSdkVer, IPU_LIB_VERSION))
    {
        CamOsPrintf("IPU fw version(%s) and mi version(%s) not matching!\n", pstDev->stFW.aIpuSdkVer, IPU_LIB_VERSION);
        return -1;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_IPU_GetMmaName(MI_IPU_MmaName_t *pMmaName)
{
    return MI_SYSCALL(MI_IPU_GET_IPU_MMA_NAME, pMmaName);
}

static int _MI_IPU_DefaultReadFunc(void *dst_buf, int offset, int size, char *ctx)
{
    MI_S32 s32Ret, len, read_size;
    const char *filename = ctx;
    CamFsFd tFD;

    s32Ret = CamFsOpen(&tFD, filename, O_RDONLY, 0644);
    if (s32Ret != CAM_FS_OK)
    {
        CamOsPrintf("Open %s FAIL\n", filename);
        return s32Ret;
    }

    if (offset > 0)
        CamFsSeek(tFD, offset, SEEK_SET);

    len = 0;
    while (len < size)
    {
        read_size = CamFsRead(tFD, (char *)dst_buf + len, size - len);
        if (read_size < 0)
        {
            CamOsPrintf("read error in %s\n", filename);
            CamFsClose(tFD);
            return read_size;
        }
        else if (read_size == 0)
        {
            break;
        }
        len += read_size;
    }

    CamFsClose(tFD);
    return 0;
}

static inline int _GetFileSize(const char *file)
{
    CamFsFd tFD;
    MI_U32 filelen;
    MI_S32 s32Ret;

    s32Ret = CamFsOpen(&tFD, file, O_RDONLY, 0644);
    if (s32Ret != CAM_FS_OK)
    {
        CamOsPrintf("Open %s FAIL\n", file);
        return s32Ret;
    }

    filelen = CamFsSeek(tFD, 0, SEEK_END);
    CamFsClose(tFD);
    return filelen;
}

static inline int sgs_get_padding(unsigned int itemsize, int pagesize)
{
    unsigned int pagemask = pagesize - 1;
    unsigned int count = 0;

    if (itemsize & pagemask)
        count = pagesize - (itemsize & pagemask);

    return count;
}

static inline long int _MI_IPU_ModelImgCheck(SerializedReadFunc pReadFunc, char *read_ctx, long int *modelImgSize, MI_IPU_Dev_t *pstDev)
{
    long int imgSize;
    struct sgs_img_hdr *modelHead;
    MI_U32 variableTensorBufSize = pstDev->stDevAttr.u32MaxVariableBufSize;

    modelHead = CamOsMemAlloc(sizeof(struct sgs_img_hdr));
    if (modelHead == NULL)
    {
        CamOsPrintf("fail to allocate memory for model head\n");
        return E_IPU_ERR_NOMEM;
    }

    if (pReadFunc(modelHead, 0, sizeof(struct sgs_img_hdr), read_ctx) != 0)
    {
        CamOsMemRelease(modelHead);
        CamOsPrintf("error: fail to read model file %s\n", read_ctx);
        return E_IPU_ERR_FILE_OPERATION;
    }

    if (modelHead->u32BufferSize > variableTensorBufSize)
    {
        CamOsPrintf("variable tensor buffer size(%u) is small than model's need(%u)\n", variableTensorBufSize,
                    modelHead->u32BufferSize);
        CamOsMemRelease(modelHead);
        return E_IPU_ERR_ILLEGAL_TENSOR_BUFFER_SIZE;
    }

    CamOsPrintf("Model version: %s\n", modelHead->u8Version);

    imgSize = sizeof(struct sgs_img_hdr) + sgs_get_padding(sizeof(struct sgs_img_hdr), modelHead->u32PageSize);
    imgSize += modelHead->u32ModelSize;
    imgSize += sgs_get_padding(modelHead->u32ModelSize, modelHead->u32PageSize);
    imgSize += modelHead->u32OfflineCmdSize;
    imgSize += sgs_get_padding(modelHead->u32OfflineCmdSize, modelHead->u32PageSize);
    imgSize += modelHead->u32FastRunModelSize;
    imgSize += sgs_get_padding(modelHead->u32FastRunModelSize, modelHead->u32PageSize);
    *modelImgSize = imgSize;
    CamOsMemRelease(modelHead);

    return MI_SUCCESS;
}

static inline int _MI_IPU_AllocPrivateBuffer(MI_IPU_CHN_t *pstCHN, MI_IPU_PrivatePool_t *pvPool, MI_U8 depthSet, MI_BOOL InOut)
{
    MI_S32 s32Ret;
    MI_U8 buffer_name[48];
    MI_U8 depth, port, portCount;
    MI_U32 buf_size, u32ChnId;
    MI_IPU_TensorDescInternal_t *shape;

    u32ChnId = pstCHN->u32ChnId;
    if (InOut == FALSE)
    {
        portCount = pstCHN->chnInOutDesc->u32InputTensorCount;
        shape = pstCHN->chnInOutDesc->stMI_InputTensorShapes;
    }
    else
    {
        portCount = pstCHN->chnInOutDesc->u32OutputTensorCount;
        shape = pstCHN->chnInOutDesc->stMI_OutputTensorShapes;
    }

    for (depth = 0; depth < depthSet; depth++)
    {
        for (port = 0; port < portCount; port++)
        {
            buf_size = shape[port].s32AlignedBufSize;

            snprintf((char *)buffer_name, sizeof(buffer_name), "ipu_chn%d_%s_port%d_depth%d", u32ChnId,
                     InOut ? "output" : "input", port, depth);
            s32Ret = _MI_IPU_PrivateDevChnHeapAlloc(u32ChnId, buffer_name, buf_size, &pvPool->singleGroup[depth].phyAddr[port]);
            if (s32Ret != MI_SUCCESS)
            {
                CamOsPrintf("fail to allocate memory for port%d from private poll, please adjust the configuration or "
                            "max depth of input-output buffers\n",
                            port);
                return s32Ret;
            }

            s32Ret = MI_SYS_Mmap(pvPool->singleGroup[depth].phyAddr[port], buf_size, &pvPool->singleGroup[depth].virAddr[port], TRUE);
            if (s32Ret != MI_SUCCESS)
            {
                CamOsPrintf("fail to map port%d's buffer on depth%d\n", port, depth);
                return s32Ret;
            }
        }

        pvPool->singleGroup[depth].bAvailable = TRUE;
    }

    return MI_SUCCESS;
}

static inline void _MI_IPU_FreePrivateBuffer(MI_IPU_CHN_t *pstCHN, MI_IPU_PrivatePool_t *pvPool, MI_U8 depthSet, MI_BOOL InOut)
{
    MI_U8 depth, port, portCount;
    MI_U32 buf_size, u32ChnId;
    MI_IPU_TensorDescInternal_t *shape;

    u32ChnId = pstCHN->u32ChnId;
    if (InOut == FALSE)
    {
        portCount = pstCHN->chnInOutDesc->u32InputTensorCount;
        shape = pstCHN->chnInOutDesc->stMI_InputTensorShapes;
    }
    else
    {
        portCount = pstCHN->chnInOutDesc->u32OutputTensorCount;
        shape = pstCHN->chnInOutDesc->stMI_OutputTensorShapes;
    }

    for (depth = 0; depth < depthSet; depth++)
    {
        for (port = 0; port < portCount; port++)
        {
            buf_size = shape[port].s32AlignedBufSize;
            if (pvPool->singleGroup[depth].virAddr[port])
            {
                MI_SYS_FlushInvCache(pvPool->singleGroup[depth].virAddr[port], buf_size);
                MI_SYS_Munmap(pvPool->singleGroup[depth].virAddr[port], buf_size);
            }

            if (pvPool->singleGroup[depth].phyAddr[port])
                _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pvPool->singleGroup[depth].phyAddr[port]);
        }
    }

    memset(pvPool, 0, sizeof(MI_IPU_PrivatePool_t));
}

static inline MI_IPU_CHN_t *_MI_IPU_ChnValidCheck(MI_IPU_CHN u32ChnId)
{
    if (u32ChnId >= MI_IPU_CHN_MAX || g_pstCHN[u32ChnId] == NULL)
    {
        CamOsPrintf("invalid Channel ID: %u\n", u32ChnId);
        return NULL;
    }

    return g_pstCHN[u32ChnId];
}

static inline int _Pitch_Alignment_Check(MI_IPU_DevAttr_t *pstDevAttr)
{
    if (pstDevAttr->u32YUV420_W_Pitch_Alignment == 0
        || pstDevAttr->u32YUV420_H_Pitch_Alignment == 0
        || pstDevAttr->u32XRGB_W_Pitch_Alignment == 0)
    {
        return -1;
    }

    if ((pstDevAttr->u32YUV420_W_Pitch_Alignment % YUV420_W_PITCH_ALIGNMENT)
        || (pstDevAttr->u32YUV420_H_Pitch_Alignment % YUV420_H_PITCH_ALIGNMENT)
        || (pstDevAttr->u32XRGB_W_Pitch_Alignment % XRGB_W_PITCH_ALIGNMENT))
    {
        return -1;
    }

    return 0;
}

static inline MI_S32 _MI_IPU_CheckMmaName(MI_IPU_MmaName_t *pMmaName)
{
    MI_S32 s32Ret;

    memset(pMmaName, 0, sizeof(MI_IPU_MmaName_t));
    s32Ret = _MI_IPU_GetMmaName(pMmaName);
    if (s32Ret != MI_SUCCESS)
    {
        pMmaName->name[0] = '\0';
        CamOsPrintf("fail to get IPU MMA heap name\n");
    }
    else if (strlen((char *)pMmaName->name) == sizeof(pMmaName->name) - 1)
    {
        pMmaName->name[0] = '\0';
        CamOsPrintf("MMA buffer is too small, pls enlarge it\n");
    }
    else
    {
        memmove(pMmaName->name + 1, pMmaName->name, strlen((char *)pMmaName->name));
        pMmaName->name[0] = '#';
    }

    return s32Ret;
}

static inline MI_S32 _MI_IPU_GetPid(void)
{
    int pid;

    pid = getpid();

    return pid;
}

static inline MI_S32 _MI_IPU_GetFirmwareInfo(MI_IPU_FirmwareSize_t *pstFirmwareSize)
{
    return MI_SYSCALL(MI_IPU_GET_IPU_FIRMWARE_INFO, pstFirmwareSize);
}

static inline MI_S32 _MI_IPU_GetTensorUnitDataSize(MI_IPU_ELEMENT_FORMAT eElmFormat)
{
    switch (eElmFormat)
    {
        case MI_IPU_FORMAT_INT16:
            return sizeof(short);
        case MI_IPU_FORMAT_INT32:
            return sizeof(int);
        case MI_IPU_FORMAT_FP32:
            return sizeof(float);
        case MI_IPU_FORMAT_ARGB8888:
        case MI_IPU_FORMAT_ABGR8888:
            return 4 * sizeof(char);
        default:
            return sizeof(char);
    }
}

static MI_S32 MI_IPU_CreateDeviceWrap(MI_IPU_DevAttr_t *pstDevAttr, SerializedReadFunc pReadFunc, char *pReadCtx, MI_U32 FWSize)
{
    MI_S32 s32Ret;
    MI_PHY pcharFWBufPhy = 0;
    void *pVirtualAddress;
    MI_IPU_Dev_t *pstDev = &g_stDev;
    MI_IPU_InitFirmware_t firmwareAttr;
    char version[IPU_VERSION_SIZE];
    char str[128];
    MI_IPU_MmaName_t mmaName;
    MI_IPU_FirmwareSize_t stFirmwareSize;

    if (_Pitch_Alignment_Check(pstDevAttr))
    {
        CamOsPrintf("pitch alignment error\n");
        return E_IPU_ERR_INVALID_PITCH_ALIGNMENT;
    }

    if (pstDevAttr->u32MaxVariableBufSize == 0)
    {
        CamOsPrintf("variable buffer size(%u) is invalid\n", pstDevAttr->u32MaxVariableBufSize);
        return E_IPU_ERR_ILLEGAL_TENSOR_BUFFER_SIZE;
    }

    if (pReadFunc == NULL)
        pReadFunc = _MI_IPU_DefaultReadFunc;
    if (pReadCtx == NULL)
        pReadCtx = _MI_IPU_FIREWARE_DEFAULT_PATHNAME;
    if (FWSize == 0)
    {
        FWSize = _GetFileSize(pReadCtx);
        if (FWSize == -1)
        {
            CamOsPrintf("can't access default firmeware image:%s\n", pReadCtx);
            return E_IPU_ERR_FILE_OPERATION;
        }
    }

    s32Ret = _MI_IPU_GetFirmwareInfo(&stFirmwareSize);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to get ipu firmware information\n");
        return E_IPU_ERR_GET_FIRMWARE_INFO;
    }

    pstDev->stFW.u32FWSize = stFirmwareSize.codeSize + stFirmwareSize.dataSize;
    if (pstDev->stFW.u32FWSize < FWSize)
    {
        CamOsPrintf("!!!error: firmware runtime size is small than binary size\n");
        return E_IPU_ERR_FAILED;
    }

    snprintf(pstDev->stFW.charURL, sizeof(pstDev->stFW.charURL), "%s", pReadCtx);

    _MI_IPU_CheckMmaName(&mmaName);
    snprintf(str, sizeof(str), "%s%s", IPU_FIRMWARE_NAME, mmaName.name);
    s32Ret = _MI_IPU_PrivateDevChnHeapAlloc(-1, (MI_U8 *)str, pstDev->stFW.u32FWSize, &pcharFWBufPhy);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("_MI_IPU_MMA_Alloc fail\n");
        return E_IPU_ERR_NOMEM;
    }

    s32Ret = MI_SYS_Mmap(pcharFWBufPhy, pstDev->stFW.u32FWSize, &pVirtualAddress, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_IPU_PrivateDevChnHeapFree(-1, pcharFWBufPhy);
        CamOsPrintf("MI_SYS_Mmap fail\n");
        return E_IPU_ERR_MAP;
    }

    s32Ret = pReadFunc(pVirtualAddress, 0, FWSize, pReadCtx);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to open firmware\n");
        MI_SYS_Munmap(pVirtualAddress, pstDev->stFW.u32FWSize);
        _MI_IPU_PrivateDevChnHeapFree(-1, pcharFWBufPhy);
        return E_IPU_ERR_FILE_OPERATION;
    }

    pstDev->stFW.pFWBuf = pcharFWBufPhy;
    pstDev->stFW.pVirAddrFW = pVirtualAddress;
    memcpy(&pstDev->stDevAttr, pstDevAttr, sizeof(MI_IPU_DevAttr_t));

    s32Ret = _MI_IPU_PrivateDevChnHeapAlloc(-1, (MI_U8 *)"ipu_variable", pstDevAttr->u32MaxVariableBufSize,
                                            &pstDev->stFW.variableTensorBufPhyAddr);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("out of memory when allocate MaxVariableBufSize:%u\n", pstDevAttr->u32MaxVariableBufSize);
        MI_SYS_Munmap(pVirtualAddress, pstDev->stFW.u32FWSize);
        _MI_IPU_PrivateDevChnHeapFree(-1, pcharFWBufPhy);
        return E_IPU_ERR_NOMEM;
    }

    s32Ret = _MI_IPU_PrivateDevChnHeapAlloc(-1, (MI_U8 *)"ipu_heap", stFirmwareSize.heapSize, &pstDev->stFW.heap_start);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("out of memory when allocate firmware heap:%u\n", stFirmwareSize.heapSize);
        _MI_IPU_PrivateDevChnHeapFree(-1, pstDev->stFW.variableTensorBufPhyAddr);
        MI_SYS_Munmap(pVirtualAddress, pstDev->stFW.u32FWSize);
        _MI_IPU_PrivateDevChnHeapFree(-1, pcharFWBufPhy);
        return E_IPU_ERR_NOMEM;
    }

    pstDev->stFW.heap_end = pstDev->stFW.heap_start + stFirmwareSize.heapSize - 1;

    firmwareAttr.phyFirmware = pcharFWBufPhy;
    firmwareAttr.firmware_heap_start = pstDev->stFW.heap_start;
    firmwareAttr.firmware_heap_end = pstDev->stFW.heap_end;

    MI_SYS_FlushInvCache(pVirtualAddress, pstDev->stFW.u32FWSize);

    MI_SYS_Munmap(pstDev->stFW.pVirAddrFW, pstDev->stFW.u32FWSize);

    s32Ret = _MI_IPU_InitFirmware(&firmwareAttr);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to init firmware, error code=%d\n", s32Ret);
        _MI_IPU_PrivateDevChnHeapFree(-1, pstDev->stFW.heap_start);
        _MI_IPU_PrivateDevChnHeapFree(-1, pstDev->stFW.variableTensorBufPhyAddr);
        _MI_IPU_PrivateDevChnHeapFree(-1, pcharFWBufPhy);
        return s32Ret;
    }

    s32Ret = _MI_IPU_GetIpuVersion(version);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_IPU_DestroyDevice();
        _MI_IPU_PrivateDevChnHeapFree(-1, pstDev->stFW.heap_start);
        _MI_IPU_PrivateDevChnHeapFree(-1, pstDev->stFW.variableTensorBufPhyAddr);
        _MI_IPU_PrivateDevChnHeapFree(-1, pcharFWBufPhy);
        CamOsPrintf("fail to get IPU version, error code=%d\n", s32Ret);
        return s32Ret;
    }

    s32Ret = _MI_IPU_VerifyIpuVersion(IPU_HEADER_VERSION, version, pstDev);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_IPU_DestroyDevice();
        _MI_IPU_PrivateDevChnHeapFree(-1, pstDev->stFW.heap_start);
        _MI_IPU_PrivateDevChnHeapFree(-1, pstDev->stFW.variableTensorBufPhyAddr);
        _MI_IPU_PrivateDevChnHeapFree(-1, pcharFWBufPhy);
        CamOsPrintf("IPU version isn't matching\n");
        return E_IPU_ERR_MISMATCH_IPU_HEAD_FILE;
    }

    s32Ret = _MI_IPU_SetIpuParameter(pstDevAttr, &firmwareAttr);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_IPU_DestroyDevice();
        _MI_IPU_PrivateDevChnHeapFree(-1, pstDev->stFW.heap_start);
        _MI_IPU_PrivateDevChnHeapFree(-1, pstDev->stFW.variableTensorBufPhyAddr);
        _MI_IPU_PrivateDevChnHeapFree(-1, pcharFWBufPhy);
        CamOsPrintf("fail to set IPU parameter, error code=%d\n", s32Ret);
        return E_IPU_ERR_SET_IPU_PARAMETER;
    }

    return s32Ret;
}

static inline MI_S32 MI_IPU_DestroyDeviceWrap(void)
{
    MI_IPU_Dev_t *pstDev = &g_stDev;

    _MI_IPU_DestroyDevice();

    _MI_IPU_PrivateDevChnHeapFree(-1, pstDev->stFW.heap_start);
    _MI_IPU_PrivateDevChnHeapFree(-1, pstDev->stFW.variableTensorBufPhyAddr);
    _MI_IPU_PrivateDevChnHeapFree(-1, pstDev->stFW.pFWBuf);

    return MI_SUCCESS;
}

MI_S32 MI_IPU_CreateDevice(MI_IPU_DevAttr_t *pstDevAttr, SerializedReadFunc pReadFunc, char *pReadCtx, MI_U32 FWSize)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_IPU_Dev_t *pstDev = &g_stDev;

    _MI_IPU_DeviceLock();

    if (pstDev->s32RefCnt == 0)
    {
        if (_MI_IPU_DeviceIsAlive())
        {
            _MI_IPU_GetFirmwareMem(pstDev);
            pstDev->s32RefCnt++;
            CamOsMutexInit(&pstDev->CHNLock);
            _MI_IPU_CreateDeviceRecord();
            _MI_IPU_DeviceUnlock();
            CamOsPrintf("client [%d] Create IPU device, reference=%d\n", _MI_IPU_GetPid(), pstDev->s32RefCnt);
            return MI_SUCCESS;
        }

        s32Ret = MI_IPU_CreateDeviceWrap(pstDevAttr, pReadFunc, pReadCtx, FWSize);
        if (s32Ret == MI_SUCCESS)
        {
            _MI_IPU_SetFirmwareMem(pstDev);
            pstDev->s32RefCnt++;
            CamOsMutexInit(&pstDev->CHNLock);
            _MI_IPU_CreateDeviceRecord();
            CamOsPrintf("client [%d] Create IPU device, reference=%d\n", _MI_IPU_GetPid(), pstDev->s32RefCnt);
        }
    }
    else
    {
        pstDev->s32RefCnt++;
        CamOsPrintf("client [%d] Create IPU device, reference=%d\n", _MI_IPU_GetPid(), pstDev->s32RefCnt);
    }

    _MI_IPU_DeviceUnlock();

    return s32Ret;
}

MI_S32 MI_IPU_DestroyDevice(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_IPU_Dev_t *pstDev = &g_stDev;

    _MI_IPU_DeviceLock();

    if (pstDev->s32RefCnt != 0)
    {
        pstDev->s32RefCnt--;
        if (pstDev->s32RefCnt == 0)
        {
            if (_MI_IPU_DestroyDeviceRecord() == MI_SUCCESS)
                MI_IPU_DestroyDeviceWrap();

            CamOsMutexDestroy(&pstDev->CHNLock);
            CamOsPrintf("client [%d] Destroy IPU device, reference=%d\n", _MI_IPU_GetPid(), pstDev->s32RefCnt);
            _MI_IPU_DeviceUnlock();
            MI_SYSCALL_CLOSE();

            return MI_SUCCESS;
        }

        CamOsPrintf("client [%d] Destroy IPU device, reference=%d\n", _MI_IPU_GetPid(), pstDev->s32RefCnt);
    }
    else
    {
        s32Ret = E_IPU_ERR_NO_CREATED_IPU_DEVICE;
    }

    _MI_IPU_DeviceUnlock();

    return s32Ret;
}

static inline MI_S32 _MI_IPU_GetPrivatePool(MI_IPU_CHN_t *pstCHN, MI_IPUChnAttr_t *pstIPUChnAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 totalInputSize = 0, totalOutputSize = 0;
    MI_U8 port, portCount;
    MI_IPU_TensorDescInternal_t *shape;
    MI_SYS_GlobalPrivPoolConfig_t stGlobalPrivPoolConf;

    if (pstIPUChnAttr->u32InputBufDepth > 0)
    {
        portCount = pstCHN->chnInOutDesc->u32InputTensorCount;
        shape = pstCHN->chnInOutDesc->stMI_InputTensorShapes;
        for (port = 0; port < portCount; port++)
            totalInputSize += IPU_ALIGN_UP(shape[port].s32AlignedBufSize, IPU_BUFFER_ALIGN);
        totalInputSize *= pstIPUChnAttr->u32InputBufDepth;
    }

    if (pstIPUChnAttr->u32OutputBufDepth > 0)
    {
        portCount = pstCHN->chnInOutDesc->u32OutputTensorCount;
        shape = pstCHN->chnInOutDesc->stMI_OutputTensorShapes;
        for (port = 0; port < portCount; port++)
            totalOutputSize += IPU_ALIGN_UP(shape[port].s32AlignedBufSize, IPU_BUFFER_ALIGN);
        totalOutputSize *= pstIPUChnAttr->u32OutputBufDepth;
    }

    pstCHN->privatePoolSize = totalInputSize + totalOutputSize;

    if (pstCHN->privatePoolSize)
    {
        memset(&stGlobalPrivPoolConf, 0, sizeof(stGlobalPrivPoolConf));
        stGlobalPrivPoolConf.eConfigType = E_MI_SYS_PER_CHN_PRIVATE_POOL;
        stGlobalPrivPoolConf.uConfig.stPreChnPrivPoolConfig.eModule = E_MI_MODULE_ID_IPU;
        stGlobalPrivPoolConf.uConfig.stPreChnPrivPoolConfig.u32Devid = 0;
        stGlobalPrivPoolConf.uConfig.stPreChnPrivPoolConfig.u32Channel = pstCHN->u32ChnId;
        stGlobalPrivPoolConf.uConfig.stPreChnPrivPoolConfig.u32PrivateHeapSize = pstCHN->privatePoolSize;
        stGlobalPrivPoolConf.bCreate = TRUE;
        s32Ret = MI_SYS_ConfigPrivateMMAPool(0, &stGlobalPrivPoolConf);
        if (s32Ret != MI_SUCCESS)
            CamOsPrintf("create channel%d private pool error[0x%x]\n", pstCHN->u32ChnId, s32Ret);
    }

    return s32Ret;
}

static inline MI_S32 _MI_IPU_PutPrivatePool(MI_IPU_CHN_t *pstCHN)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_GlobalPrivPoolConfig_t stGlobalPrivPoolConf;

    if (pstCHN->privatePoolSize)
    {
        memset(&stGlobalPrivPoolConf, 0, sizeof(stGlobalPrivPoolConf));
        stGlobalPrivPoolConf.eConfigType = E_MI_SYS_PER_CHN_PRIVATE_POOL;
        stGlobalPrivPoolConf.uConfig.stPreChnPrivPoolConfig.eModule = E_MI_MODULE_ID_IPU;
        stGlobalPrivPoolConf.uConfig.stPreChnPrivPoolConfig.u32Devid = 0;
        stGlobalPrivPoolConf.uConfig.stPreChnPrivPoolConfig.u32Channel = pstCHN->u32ChnId;
        stGlobalPrivPoolConf.uConfig.stPreChnPrivPoolConfig.u32PrivateHeapSize = pstCHN->privatePoolSize;
        stGlobalPrivPoolConf.bCreate = FALSE;
        s32Ret = MI_SYS_ConfigPrivateMMAPool(0, &stGlobalPrivPoolConf);
        if (s32Ret != MI_SUCCESS)
            CamOsPrintf("destroy channel%d private pool error[0x%x]\n", pstCHN->u32ChnId, s32Ret);
    }

    return s32Ret;
}

static inline MI_S32 MI_IPU_CreateCHNWrap(MI_IPU_CHN *ptChnId, MI_IPUChnAttr_t *pstIPUChnAttr, SerializedReadFunc pReadFunc, char *pReadCtx)
{
    MI_S32 s32Ret;
    MI_U32 NetworkSize;
    void *pVirtualAddress;
    MI_PHY pDesc;
    MI_IPU_SubNet_InputOutputDescInternal_t *chnInOutDesc;
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_Dev_t *pstDev = &g_stDev;
    long int modelImgSize;
    MI_IPU_PrivatePool_t *pvPool;
    MI_IPU_CHN u32ChnId = E_IPU_ERR_NO_AVAILABLE_CHNID;
    MI_U8 str[128];

    if (pstDev->s32RefCnt == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    if (pstIPUChnAttr->u32InputBufDepth > MAX_IPU_INPUT_OUTPUT_BUF_DEPTH
        || pstIPUChnAttr->u32OutputBufDepth > MAX_IPU_INPUT_OUTPUT_BUF_DEPTH)
    {
        CamOsPrintf("input or output buffer depth is big than max depth(%d)\n", MAX_IPU_INPUT_OUTPUT_BUF_DEPTH);
        return E_IPU_ERR_ILLEGAL_BUFFER_DEPTH;
    }

    if (pReadFunc == NULL)
        pReadFunc = _MI_IPU_DefaultReadFunc;
    if (pReadCtx == NULL)
    {
        CamOsPrintf("Error: offline model file path is empty!!!\n");
        return E_IPU_ERR_FAILED;
    }

    s32Ret = _MI_IPU_ModelImgCheck(pReadFunc, pReadCtx, &modelImgSize, pstDev);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;
    NetworkSize = modelImgSize;

    _MI_IPU_GetChannelId(&u32ChnId);
    if (u32ChnId == E_IPU_ERR_NO_AVAILABLE_CHNID)
    {
        CamOsPrintf("no available IPU channel\n");
        return u32ChnId;
    }

    g_pstCHN[u32ChnId] = CamOsMemCalloc(1, sizeof(MI_IPU_CHN_t));
    pstCHN = g_pstCHN[u32ChnId];
    if (pstCHN == NULL)
    {
        CamOsPrintf("out of memory when malloc channle%u\n", u32ChnId);
        _MI_IPU_PutChannelId(&u32ChnId);
        return E_IPU_ERR_NOMEM;
    }

    pstCHN->u32ChnId = u32ChnId;
    pstCHN->modelFileSize = NetworkSize;

    snprintf((char *)str, sizeof(str), "ipu_chn%u_network", u32ChnId);
    s32Ret = _MI_IPU_PrivateDevChnHeapAlloc(u32ChnId, str, NetworkSize, &pstCHN->phyAddrModel);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsMemRelease(g_pstCHN[u32ChnId]);
        g_pstCHN[u32ChnId] = NULL;
        _MI_IPU_PutChannelId(&u32ChnId);
        return E_IPU_ERR_NOMEM;
    }

    s32Ret = MI_SYS_Mmap(pstCHN->phyAddrModel, NetworkSize, &pVirtualAddress, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pstCHN->phyAddrModel);
        CamOsMemRelease(g_pstCHN[u32ChnId]);
        g_pstCHN[u32ChnId] = NULL;
        _MI_IPU_PutChannelId(&u32ChnId);
        CamOsPrintf("map model failed\n");
        return E_IPU_ERR_MAP;
    }

    pstCHN->pVirtualAddress = pVirtualAddress;

    s32Ret = pReadFunc(pVirtualAddress, 0, NetworkSize, pReadCtx);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYS_Munmap(pVirtualAddress, NetworkSize);
        _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pstCHN->phyAddrModel);
        CamOsMemRelease(g_pstCHN[u32ChnId]);
        g_pstCHN[u32ChnId] = NULL;
        _MI_IPU_PutChannelId(&u32ChnId);
        return E_IPU_ERR_FILE_OPERATION;
    }

    snprintf((char *)str, sizeof(str), "ipu_chn%u_desc", u32ChnId);
    s32Ret = _MI_IPU_PrivateDevChnHeapAlloc(u32ChnId, str, sizeof(MI_IPU_SubNet_InputOutputDescInternal_t), &pDesc);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYS_Munmap(pVirtualAddress, NetworkSize);
        _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pstCHN->phyAddrModel);
        CamOsMemRelease(g_pstCHN[u32ChnId]);
        g_pstCHN[u32ChnId] = NULL;
        _MI_IPU_PutChannelId(&u32ChnId);
        return E_IPU_ERR_NOMEM;
    }

    s32Ret = MI_SYS_Mmap(pDesc, sizeof(MI_IPU_SubNet_InputOutputDescInternal_t), (void **)&chnInOutDesc, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pDesc);
        MI_SYS_Munmap(pVirtualAddress, NetworkSize);
        _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pstCHN->phyAddrModel);
        CamOsMemRelease(g_pstCHN[u32ChnId]);
        g_pstCHN[u32ChnId] = NULL;
        _MI_IPU_PutChannelId(&u32ChnId);
        return E_IPU_ERR_MAP;
    }

    pstCHN->phyAddrDesc = pDesc;
    pstCHN->chnInOutDesc = chnInOutDesc;
    memset(chnInOutDesc, 0, sizeof(MI_IPU_SubNet_InputOutputDescInternal_t));

    MI_SYS_FlushInvCache(pVirtualAddress, NetworkSize);
    MI_SYS_FlushInvCache(chnInOutDesc, sizeof(MI_IPU_SubNet_InputOutputDescInternal_t));

    s32Ret = _MI_IPU_CreateChannel(u32ChnId, pstCHN->phyAddrModel, pDesc, pstDev->stFW.variableTensorBufPhyAddr,
                                   pstDev->stDevAttr.u32MaxVariableBufSize);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to create channel%u\n", u32ChnId);
        goto create_channel_fail;
    }

    if (chnInOutDesc->u32InputTensorCount == 0 || chnInOutDesc->u32OutputTensorCount == 0)
    {
        CamOsPrintf("errors in InputTensorCount or OutputTensorCount\n");
        s32Ret = E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;
        goto destroy_channel;
    }

    _MI_IPU_GetPrivatePool(pstCHN, pstIPUChnAttr);

    pvPool = &pstCHN->privateInputPool;
    memset(pvPool, 0, sizeof(MI_IPU_PrivatePool_t));
    s32Ret = _MI_IPU_AllocPrivateBuffer(pstCHN, pvPool, pstIPUChnAttr->u32InputBufDepth, FALSE);
    if (s32Ret != MI_SUCCESS)
        goto free_input_buffer;

    pvPool = &pstCHN->privateOutputPool;
    memset(pvPool, 0, sizeof(MI_IPU_PrivatePool_t));
    s32Ret = _MI_IPU_AllocPrivateBuffer(pstCHN, pvPool, pstIPUChnAttr->u32OutputBufDepth, TRUE);
    if (s32Ret != MI_SUCCESS)
        goto free_output_buffer;

    pstCHN->u32InputBufDepth = pstIPUChnAttr->u32InputBufDepth;
    pstCHN->u32OutputBufDepth = pstIPUChnAttr->u32OutputBufDepth;

    CamOsMutexInit(&pstCHN->inputBufferLock);
    CamOsMutexInit(&pstCHN->outputBufferLock);

    *ptChnId = u32ChnId;

    MI_SYS_Munmap(pstCHN->pVirtualAddress, pstCHN->modelFileSize);
    CamOsPrintf("client [%d] Create IPU channel %u\n", _MI_IPU_GetPid(), u32ChnId);
    return MI_SUCCESS;

free_output_buffer:
    _MI_IPU_FreePrivateBuffer(pstCHN, &pstCHN->privateOutputPool, pstIPUChnAttr->u32OutputBufDepth, TRUE);
free_input_buffer:
    _MI_IPU_FreePrivateBuffer(pstCHN, &pstCHN->privateInputPool, pstIPUChnAttr->u32InputBufDepth, FALSE);

    _MI_IPU_PutPrivatePool(pstCHN);
    s32Ret = E_IPU_ERR_NOBUF;
destroy_channel:
    _MI_IPU_DestroyCHN(u32ChnId);
create_channel_fail:
    MI_SYS_Munmap(chnInOutDesc, sizeof(MI_IPU_SubNet_InputOutputDescInternal_t));
    _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pDesc);
    MI_SYS_Munmap(pVirtualAddress, NetworkSize);
    _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pstCHN->phyAddrModel);
    CamOsMemRelease(g_pstCHN[u32ChnId]);
    g_pstCHN[u32ChnId] = NULL;
    _MI_IPU_PutChannelId(&u32ChnId);

    return s32Ret;
}

static inline MI_S32 MI_IPU_DestroyCHNWrap(MI_IPU_CHN u32ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_IPU_CHN_t *pstCHN;

    if (g_stDev.s32RefCnt == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    CamOsMutexDestroy(&pstCHN->inputBufferLock);
    CamOsMutexDestroy(&pstCHN->outputBufferLock);

    _MI_IPU_FreePrivateBuffer(pstCHN, &pstCHN->privateOutputPool, pstCHN->u32OutputBufDepth, TRUE);
    _MI_IPU_FreePrivateBuffer(pstCHN, &pstCHN->privateInputPool, pstCHN->u32InputBufDepth, FALSE);

    _MI_IPU_PutPrivatePool(pstCHN);

    _MI_IPU_DestroyCHN(u32ChnId);

    MI_SYS_Munmap(pstCHN->chnInOutDesc, sizeof(MI_IPU_SubNet_InputOutputDescInternal_t));
    _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pstCHN->phyAddrDesc);

    _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pstCHN->phyAddrModel);

    CamOsMemRelease(g_pstCHN[u32ChnId]);
    g_pstCHN[u32ChnId] = NULL;

    _MI_IPU_PutChannelId(&u32ChnId);

    CamOsPrintf("client [%d] Destroy IPU channel %u\n", _MI_IPU_GetPid(), u32ChnId);

    return s32Ret;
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

    if (g_stDev.s32RefCnt == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    if (pstCHN->chnInOutDesc->u32InputTensorCount > MI_IPU_MAX_INPUT_TENSOR_CNT
        || pstCHN->chnInOutDesc->u32OutputTensorCount > MI_IPU_MAX_OUTPUT_TENSOR_CNT)
    {
        CamOsPrintf("tensor description is ERROR!!!InputCount:%d, OutputCount:%d\n",
                    pstCHN->chnInOutDesc->u32InputTensorCount, pstCHN->chnInOutDesc->u32OutputTensorCount);
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;
    }

    pstDesc->u32InputTensorCount = pstCHN->chnInOutDesc->u32InputTensorCount;
    pstDesc->u32OutputTensorCount = pstCHN->chnInOutDesc->u32OutputTensorCount;
    for (port = 0; port < pstDesc->u32InputTensorCount; port++)
    {
        pstDesc->astMI_InputTensorDescs[port].u32InnerMostStride = pstCHN->chnInOutDesc->stMI_InputTensorShapes[port].u32InnerMostStride;
        pstDesc->astMI_InputTensorDescs[port].u32TensorDim = pstCHN->chnInOutDesc->stMI_InputTensorShapes[port].u32TensorDim;
        memcpy(pstDesc->astMI_InputTensorDescs[port].u32TensorShape, pstCHN->chnInOutDesc->stMI_InputTensorShapes[port].u32TensorShape,
               sizeof(pstDesc->astMI_InputTensorDescs[port].u32TensorShape));

        strcpy(pstDesc->astMI_InputTensorDescs[port].name, (char *)pstCHN->chnInOutDesc->stMI_InputTensorShapes[port].name);
        if (pstCHN->chnInOutDesc->stMI_InputTensorShapes[port].eElmFormat == MI_IPU_FORMAT_INT16
            && pstCHN->chnInOutDesc->stMI_InputTensorShapes[port].bFp2s16)
        {
            pstDesc->astMI_InputTensorDescs[port].eElmFormat = MI_IPU_FORMAT_FP32;
            pstDesc->astMI_InputTensorDescs[port].fScalar = 1.0;
            pstDesc->astMI_InputTensorDescs[port].s64ZeroPoint = 0;
        }
        else
        {
            pstDesc->astMI_InputTensorDescs[port].eElmFormat = pstCHN->chnInOutDesc->stMI_InputTensorShapes[port].eElmFormat;
            pstDesc->astMI_InputTensorDescs[port].fScalar = pstCHN->chnInOutDesc->stMI_InputTensorShapes[port].fScalar;
            pstDesc->astMI_InputTensorDescs[port].s64ZeroPoint = pstCHN->chnInOutDesc->stMI_InputTensorShapes[port].s64ZeroPoint;
        }
        pstDesc->astMI_InputTensorDescs[port].s32AlignedBufSize = pstCHN->chnInOutDesc->stMI_InputTensorShapes[port].s32AlignedBufSize;
    }

    for (port = 0; port < pstDesc->u32OutputTensorCount; port++)
    {
        if (pstCHN->chnInOutDesc->stMI_OutputTensorShapes[port].eElmFormat == MI_IPU_FORMAT_INT16
            && pstCHN->chnInOutDesc->stMI_OutputTensorShapes[port].bFP32Out)
        {
            pstDesc->astMI_OutputTensorDescs[port].eElmFormat = MI_IPU_FORMAT_FP32;
            pstDesc->astMI_OutputTensorDescs[port].u32InnerMostStride = pstCHN->chnInOutDesc->stMI_OutputTensorShapes[port].u32InnerMostStride * 2;
            pstDesc->astMI_OutputTensorDescs[port].fScalar = 1.0;
            pstDesc->astMI_OutputTensorDescs[port].s64ZeroPoint = 0;
        }
        else
        {
            pstDesc->astMI_OutputTensorDescs[port].eElmFormat = pstCHN->chnInOutDesc->stMI_OutputTensorShapes[port].eElmFormat;
            pstDesc->astMI_OutputTensorDescs[port].u32InnerMostStride = pstCHN->chnInOutDesc->stMI_OutputTensorShapes[port].u32InnerMostStride;
            pstDesc->astMI_OutputTensorDescs[port].fScalar = pstCHN->chnInOutDesc->stMI_OutputTensorShapes[port].fScalar;
            pstDesc->astMI_OutputTensorDescs[port].s64ZeroPoint = pstCHN->chnInOutDesc->stMI_OutputTensorShapes[port].s64ZeroPoint;
        }

        pstDesc->astMI_OutputTensorDescs[port].s32AlignedBufSize = pstCHN->chnInOutDesc->stMI_OutputTensorShapes[port].s32AlignedBufSize;
        pstDesc->astMI_OutputTensorDescs[port].u32TensorDim = pstCHN->chnInOutDesc->stMI_OutputTensorShapes[port].u32TensorDim;
        memcpy(pstDesc->astMI_OutputTensorDescs[port].u32TensorShape, pstCHN->chnInOutDesc->stMI_OutputTensorShapes[port].u32TensorShape,
               sizeof(pstDesc->astMI_OutputTensorDescs[port].u32TensorShape));

        strcpy(pstDesc->astMI_OutputTensorDescs[port].name, (char *)pstCHN->chnInOutDesc->stMI_OutputTensorShapes[port].name);
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_IPU_GetBuffer(MI_IPU_CHN_t *pstCHN, MI_IPU_PrivatePool_t *pvPool,
                                       MI_IPU_TensorVector_t *pstInputTensorVector, MI_BOOL InOut)
{
    MI_U8 depth, port, portCount, depthSet;

    if (InOut == FALSE)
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
        if (pvPool->singleGroup[depth].bAvailable)
        {
            pstInputTensorVector->u32TensorCount = portCount;
            for (port = 0; port < portCount; port++)
            {
                pstInputTensorVector->astArrayTensors[port].phyTensorAddr[0] = pvPool->singleGroup[depth].phyAddr[port];
                pstInputTensorVector->astArrayTensors[port].ptTensorData[0] = pvPool->singleGroup[depth].virAddr[port];
            }
            pvPool->singleGroup[depth].bAvailable = FALSE;
            return MI_SUCCESS;
        }
    }

    CamOsPrintf("no avaiable %s buffers\n", InOut ? "output" : "input");
    return E_IPU_ERR_NOBUF;
}

static inline MI_S32 _MI_IPU_PutBuffer(MI_IPU_CHN_t *pstCHN, MI_IPU_PrivatePool_t *pvPool,
                                       MI_IPU_TensorVector_t *pstInputTensorVector, MI_BOOL InOut)
{
    MI_U8 port, portCount, depth, depthSet;

    if (InOut == FALSE)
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
        for (port = 0; port < portCount; port++)
        {
            if (pstInputTensorVector->astArrayTensors[port].phyTensorAddr[0] != pvPool->singleGroup[depth].phyAddr[port])
                break;
        }

        if (port == portCount)
        {
            if (pvPool->singleGroup[depth].bAvailable)
                return MI_SUCCESS;

            pvPool->singleGroup[depth].bAvailable = TRUE;
            return MI_SUCCESS;
        }
    }

    CamOsPrintf("the address is illegal\n");
    return E_IPU_ERR_BADADDR;
}

MI_S32 MI_IPU_GetInputTensors(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector)
{
    MI_S32 ret;
    MI_IPU_CHN_t *pstCHN;

    if (g_stDev.s32RefCnt == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    CamOsMutexLock(&pstCHN->inputBufferLock);
    ret = _MI_IPU_GetBuffer(pstCHN, &pstCHN->privateInputPool, pstInputTensorVector, FALSE);
    CamOsMutexUnlock(&pstCHN->inputBufferLock);

    return ret;
}

MI_S32 MI_IPU_PutInputTensors(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector)
{
    MI_S32 ret;
    MI_IPU_CHN_t *pstCHN;

    if (g_stDev.s32RefCnt == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    CamOsMutexLock(&pstCHN->inputBufferLock);
    ret = _MI_IPU_PutBuffer(pstCHN, &pstCHN->privateInputPool, pstInputTensorVector, FALSE);
    CamOsMutexUnlock(&pstCHN->inputBufferLock);

    return ret;
}

MI_S32 MI_IPU_GetOutputTensors(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector)
{
    MI_S32 ret;
    MI_IPU_CHN_t *pstCHN;

    if (g_stDev.s32RefCnt == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    CamOsMutexLock(&pstCHN->outputBufferLock);
    ret = _MI_IPU_GetBuffer(pstCHN, &pstCHN->privateOutputPool, pstInputTensorVector, TRUE);
    CamOsMutexUnlock(&pstCHN->outputBufferLock);

    return ret;
}

MI_S32 MI_IPU_PutOutputTensors(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector)
{
    MI_S32 ret;
    MI_IPU_CHN_t *pstCHN;

    if (g_stDev.s32RefCnt == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    CamOsMutexLock(&pstCHN->outputBufferLock);
    ret = _MI_IPU_PutBuffer(pstCHN, &pstCHN->privateOutputPool, pstInputTensorVector, TRUE);
    CamOsMutexUnlock(&pstCHN->outputBufferLock);

    return ret;
}

MI_S32 MI_IPU_Invoke(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector, MI_IPU_TensorVector_t *pstOuputTensorVector)
{
    MI_U8 port;
    MI_S32 ret, bufsize, nhw, dim, c_align, nhwc;
    MI_IPU_InOutTensorVector_t vector;
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_SubNet_InputOutputDescInternal_t *pstDesc;
    MI_PHY phy;
    char *transform_input_addr, *transform_output_addr;
    float bias, recip;
    MI_U32 au32Size[MI_IPU_MAX_INPUT_TENSOR_CNT];

    if (g_stDev.s32RefCnt == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    pstDesc = pstCHN->chnInOutDesc;
    if (pstDesc->u32OutputTensorCount != pstOuputTensorVector->u32TensorCount
        || pstDesc->u32InputTensorCount != pstInputTensorVector->u32TensorCount)
    {
        CamOsPrintf("input or output tensor count is wrong\n");
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_PARAM;
    }

    memset(&vector, 0, sizeof(vector));
    vector.u32Chn = u32ChnId;
    vector.inputTensorVentor.u32TensorCount = pstDesc->u32InputTensorCount;
    for (port = 0; port < vector.inputTensorVentor.u32TensorCount; port++)
    {
        vector.inputTensorVentor.stArrayTensors[port].phyTensorAddr[0] = pstInputTensorVector->astArrayTensors[port].phyTensorAddr[0];
        vector.inputTensorVentor.stArrayTensors[port].phyTensorAddr[1] = pstInputTensorVector->astArrayTensors[port].phyTensorAddr[1];
    }

    vector.outputTensorVentor.u32TensorCount = pstDesc->u32OutputTensorCount;
    for (port = 0; port < vector.outputTensorVentor.u32TensorCount; port++)
    {
        phy = pstOuputTensorVector->astArrayTensors[port].phyTensorAddr[0];
        if (pstDesc->stMI_OutputTensorShapes[port].bFP32Out)
        {
            if (pstDesc->stMI_OutputTensorShapes[port].u32TensorDim == 0)
                return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_PARAM;
            vector.outputTensorVentor.stArrayTensors[port].phyTensorAddr[0] = phy + pstDesc->stMI_OutputTensorShapes[port].s32AlignedBufSize / 2;
        }
        else
        {
            vector.outputTensorVentor.stArrayTensors[port].phyTensorAddr[0] = phy;
            vector.outputTensorVentor.stArrayTensors[port].phyTensorAddr[1] = pstOuputTensorVector->astArrayTensors[port].phyTensorAddr[1];
        }
    }

    for (port = 0; port < pstInputTensorVector->u32TensorCount; port++)
    {
        if (pstDesc->stMI_InputTensorShapes[port].bFp2s16 && pstDesc->stMI_InputTensorShapes[port].eElmFormat == MI_IPU_FORMAT_INT16)
        {
            nhwc = 1;
            recip = 1.0f / pstDesc->stMI_InputTensorShapes[port].fScalar;
            transform_input_addr = (char *)pstInputTensorVector->astArrayTensors[port].ptTensorData[0];
            for (dim = 0; dim < pstDesc->stMI_InputTensorShapes[port].u32TensorDim; dim++)
                nhwc *= pstDesc->stMI_InputTensorShapes[port].u32TensorShape[dim];

            au32Size[port] = nhwc * sizeof(short);

            float_to_int16_with_neon(transform_input_addr, nhwc, transform_input_addr, recip);
        }
    }

    for (port = 0; port < pstInputTensorVector->u32TensorCount; port++)
    {
        if (pstDesc->stMI_InputTensorShapes[port].bFp2s16 && pstDesc->stMI_InputTensorShapes[port].eElmFormat == MI_IPU_FORMAT_INT16)
            MI_SYS_FlushInvCache(pstInputTensorVector->astArrayTensors[port].ptTensorData[0], au32Size[port]);
    }

    for (port = 0; port < pstDesc->u32OutputTensorCount; port++)
        MI_SYS_FlushInvCache(pstOuputTensorVector->astArrayTensors[port].ptTensorData[0],
                             pstDesc->stMI_OutputTensorShapes[port].s32AlignedBufSize);

    ret = _MI_IPU_Invoke(&vector);
    if (ret == MI_SUCCESS)
    {
        for (port = 0; port < pstDesc->u32OutputTensorCount; port++)
        {
            if (pstDesc->stMI_OutputTensorShapes[port].bFP32Out)
            {
                if (pstDesc->stMI_OutputTensorShapes[port].eElmFormat != MI_IPU_FORMAT_INT16)
                {
                    CamOsPrintf("The output data isn't int16 type while the data needs to be transformed to float type, "
                                "eElmFormat=%d, bFP32Out=%d\n",
                                pstDesc->stMI_OutputTensorShapes[port].eElmFormat,
                                pstDesc->stMI_OutputTensorShapes[port].bFP32Out);
                    return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_PARAM;
                }

                bufsize = pstDesc->stMI_OutputTensorShapes[port].s32AlignedBufSize;
                transform_output_addr = (char *)pstOuputTensorVector->astArrayTensors[port].ptTensorData[0];
                transform_input_addr = transform_output_addr + bufsize / 2;
                bias = pstDesc->stMI_OutputTensorShapes[port].fScalar;
                c_align = pstDesc->stMI_OutputTensorShapes[port].u32InnerMostStride / 2;

                nhw = 1;
                for (dim = 0; dim < pstDesc->stMI_OutputTensorShapes[port].u32TensorDim - 1; dim++)
                    nhw *= pstDesc->stMI_OutputTensorShapes[port].u32TensorShape[dim];

                int16_to_float_with_neon(transform_input_addr, bufsize / 2, nhw,
                                         pstDesc->stMI_OutputTensorShapes[port].u32TensorShape[pstDesc->stMI_OutputTensorShapes[port].u32TensorDim - 1],
                                         c_align, transform_output_addr, bias);
            }
        }
    }

    return ret;
}

static inline MI_S32 _MI_IPU_GetOfflineModeStaticInfo(SerializedReadFunc pReadFunc, char *read_ctx, MI_IPU_OfflineModelStaticInfo_t *pStaticInfo)
{
    long unsigned int imgSize;
    struct sgs_img_hdr *modelHead;

    modelHead = CamOsMemAlloc(sizeof(struct sgs_img_hdr));
    if (modelHead == NULL)
    {
        CamOsPrintf("fail to allocate memory for model head\n");
        return E_IPU_ERR_NOMEM;
    }

    if (pReadFunc(modelHead, 0, sizeof(struct sgs_img_hdr), read_ctx) != 0)
    {
        CamOsMemRelease(modelHead);
        CamOsPrintf("error: fail to read model file %s\n", read_ctx);
        return E_IPU_ERR_FILE_OPERATION;
    }

    imgSize = sizeof(struct sgs_img_hdr) + sgs_get_padding(sizeof(struct sgs_img_hdr), modelHead->u32PageSize);
    imgSize += modelHead->u32ModelSize;
    imgSize += sgs_get_padding(modelHead->u32ModelSize, modelHead->u32PageSize);
    imgSize += modelHead->u32OfflineCmdSize;
    imgSize += sgs_get_padding(modelHead->u32OfflineCmdSize, modelHead->u32PageSize);
    imgSize += modelHead->u32FastRunModelSize;
    imgSize += sgs_get_padding(modelHead->u32FastRunModelSize, modelHead->u32PageSize);

    pStaticInfo->u32OfflineModelSize = imgSize;
    pStaticInfo->u32VariableBufferSize = modelHead->u32BufferSize;

    CamOsMemRelease(modelHead);

    return MI_SUCCESS;
}

MI_S32 MI_IPU_GetOfflineModeStaticInfo(SerializedReadFunc pReadFunc, char *pReadCtx, MI_IPU_OfflineModelStaticInfo_t *pStaticInfo)
{
    if (pReadFunc == NULL)
        pReadFunc = _MI_IPU_DefaultReadFunc;

    if (pReadCtx == NULL)
    {
        CamOsPrintf("Error: offline model file path is empty!!!\n");
        return E_IPU_ERR_FAILED;
    }

    return _MI_IPU_GetOfflineModeStaticInfo(pReadFunc, pReadCtx, pStaticInfo);
}
