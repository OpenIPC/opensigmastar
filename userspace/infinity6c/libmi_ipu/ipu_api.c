#define MI_MODULE_NAME "ipu"

#include <arm_neon.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#ifndef CHIP_IFADO
#include "ipu/maruko/mi_ipu_datatype.h"
#endif
#include "mi_ipu_internal.h"
#include "sgs_img_hdr.h"
#include "sgs_img_sha256.h"
#include "mi_print.h"
#include "mi_syscall.h"

#ifndef CHIP_IFADO
#define MI_IPU_GET_CHANNEL_ID      _IOWR('i', 0, MI_IPU_CHN)
#define MI_IPU_PUT_CHANNEL_ID      _IOWR('i', 1, MI_IPU_CHN)
#define MI_IPU_DEVICE_LOCK         _IO('i', 2)
#define MI_IPU_DEVICE_UNLOCK       _IO('i', 3)
#define MI_IPU_DEVICE_ALIVE_STATUS _IOWR('i', 4, MI_U32)
#define MI_IPU_CREATE_DEV          _IOWR('i', 10, MI_IPU_DevParam_t)
#define MI_IPU_DESTROY_DEV         _IOWR('i', 11, MI_IPU_DestroyParam_t)
#define MI_IPU_RESET_DEV           _IOWR('i', 12, MI_U32)
#define MI_IPU_CREATE_CHN          _IOWR('i', 13, MI_IPU_Model_Info_t)
#define MI_IPU_DESTROY_CHN         _IOWR('i', 14, MI_IPU_CHN)
#define MI_IPU_INVOKE              _IOWR('i', 15, MI_IPU_InOutTensorVector_t)
#define MI_IPU_SET_LIB_VER         _IOWR('i', 16, MI_IPU_LibVer_t)
#define MI_IPU_SET_FW_INFO         _IOWR('i', 17, MI_IPU_Fw_Info_t)
#define MI_IPU_GET_FW_INFO         _IOWR('i', 18, MI_IPU_Fw_Info_t)
#define MI_IPU_RECOVER_DEV_STAT    _IOWR('i', 21, MI_U32)

#define IPU_LIB_VERSION             "v1.0.21"
#endif
#define SGS_MODEL_MAGIC             "SGSI"
#define SGS_MODEL_EXT_HEADER_MAGIC  "EXTH"
#define SGS_MODEL_EXT_HEADER_FLAG   0x80000000
#define SGS_MODEL_XOR_DISABLE_FLAG  0x40000000
#define IPU_PAGE_SIZE               4096
#define IPU_PHY_ADDR_ALIGNMENT      64
#define IPU_PHY_ADDR_SHIFT          4
#define IPU_TASK_PRIO_MIN           (-10)
#define IPU_TASK_PRIO_MAX           39
#define IPU_TASK_PRIO_DEFAULT       20
#define IPU_ALL_CORES               ((1 << MI_IPU_MAX_DEV_NUM) - 1)
#define IPU_VARIABLE_GROUP_MAGIC    0x56474E00
#ifndef CHIP_IFORD
#define IPU_NEEDS_POOL(depth)       1
#define IPU_EXT_HEADER_SIZE         offsetof(SGS_ImgHdrExt_t, au32Reserved)
#define IPU_FS_RDONLY               O_RDONLY
#define IPU_FS_SEEK_SET             SEEK_SET
#else
#define IPU_NEEDS_POOL(depth)       ((depth) != 0)
#define IPU_EXT_HEADER_SIZE         sizeof(SGS_ImgHdrExt_t)
#define IPU_FS_RDONLY               CAM_FS_O_RDONLY
#define IPU_FS_SEEK_SET             CAM_FS_SEEK_SET
#endif
#define IPU_INVALID_CHN_ID          E_IPU_ERR_NO_AVAILABLE_CHNID
#define IPU_ALIGN_UP(x, align)      (((x) + ((align) - 1)) & ~((align) - 1))
#define IPU_ALIGN_UP_NEG(x, align)  (((x) + (align) - 1) & (-(align)))
#define IPU_ALIGN_DOWN(x, align)    ((x) & ~((MI_U64)(align) - 1))

#define IPU_PRINT(level, fmt, args...)    \
    do                                    \
    {                                     \
        if (g_eDebugLevel >= (level))     \
        {                                 \
            CamOsPrintf(fmt, ##args);     \
        }                                 \
    } while (0)

#define IPU_CHECK_SIZE(name, size, ctx, phy)                                                               \
    ({                                                                                                     \
        int ret = 0;                                                                                       \
        if ((size) == 0)                                                                                   \
        {                                                                                                  \
            if (phy)                                                                                       \
            {                                                                                              \
                CamOsPrintf("Error: %s size is 0, model physical address=0x%llx\n", name, phy);            \
            }                                                                                              \
            else                                                                                           \
            {                                                                                              \
                CamOsPrintf("Error: %s size is 0, model=%s\n", name, ctx);                                 \
            }                                                                                              \
            ret = -1;                                                                                      \
        }                                                                                                  \
        ret;                                                                                               \
    })

MI_MODULE_DEFINE()

static MI_IPU_CHN_t  *g_pstCHN[MI_IPU_MAX_CHN_NUM];
static MI_IPU_Dev_t   g_stDev;
static MI_DBG_LEVEL_e g_eDebugLevel = MI_DBG_WRN;

#ifdef CHIP_IFADO
#include <ipu_device.h>
#endif

void __attribute__((constructor)) __MI_IPU_LibInit__(void)
{
    memset(&g_stDev, 0, sizeof(g_stDev));
#ifdef CHIP_IFADO
#ifndef CHIP_IFORD
    CamOsMutexInit(&g_stDev.CHNLock);
#endif
    _MI_IPU_InitDeviceLock();
#endif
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

static inline MI_S32 _MI_IPU_GetPid(void)
{
    int pid;

    pid = getpid();

    return pid;
}

static inline MI_S32 _MI_IPU_GetChannelId(MI_IPU_CHN *ptChnId)
{
    return MI_SYSCALL(0, MI_IPU_GET_CHANNEL_ID, ptChnId);
}

static inline MI_S32 _MI_IPU_PutChannelId(MI_IPU_CHN *ptChnId)
{
    return MI_SYSCALL(0, MI_IPU_PUT_CHANNEL_ID, ptChnId);
}

static inline MI_S32 _MI_IPU_PrivateDevChnHeapAlloc(MI_S32 s32ChnId, MI_U8 *pu8BufName, MI_U32 u32blkSize, MI_PHY *pphyAddr)
{
    return MI_SYS_PrivateDevChnHeapAlloc(0, E_MI_MODULE_ID_IPU, 0, s32ChnId, pu8BufName, u32blkSize, pphyAddr, FALSE);
}

static inline MI_S32 _MI_IPU_PrivateDevChnHeapFree(MI_S32 s32ChnId, MI_PHY phyAddr)
{
    return MI_SYS_PrivateDevChnHeapFree(0, E_MI_MODULE_ID_IPU, 0, s32ChnId, phyAddr);
}

#ifndef CHIP_IFADO
static inline MI_S32 _MI_IPU_DeviceLock(void)
{
    return MI_SYSCALL_VOID(MI_IPU_DEVICE_LOCK);
}

static inline MI_S32 _MI_IPU_DeviceUnlock(void)
{
    return MI_SYSCALL_VOID(MI_IPU_DEVICE_UNLOCK);
}

static inline MI_S32 _MI_IPU_DeviceAliveStatus(MI_U32 *pu32IpuAliveStat)
{
    return MI_SYSCALL(0, MI_IPU_DEVICE_ALIVE_STATUS, pu32IpuAliveStat);
}

#endif
static MI_S32 _MI_IPU_DefaultReadFunc(void *dst_buf, int offset, int size, char *ctx)
{
    MI_S32 s32Ret, len, read_size;
    const char *filename = ctx;
    CamFsFd tFD;

    s32Ret = CamFsOpen(&tFD, filename, IPU_FS_RDONLY, 0644);
    if (s32Ret != 0)
    {
        CamOsPrintf("Open %s FAIL\n", filename);
        return s32Ret;
    }

    if (offset > 0)
        CamFsSeek(tFD, offset, IPU_FS_SEEK_SET);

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
    if (len < size)
    {
        CamOsPrintf("%s is too short, %d bytes expected at offset %d, %d read\n", filename, size, offset, len);
        return -1;
    }

    return 0;
}

static MI_S32 _MI_IPU_DefaultMemReadFunc(void *dst_buf, int offset, int size, char *ctx)
{
    memcpy(dst_buf, ctx + offset, size);
    return 0;
}

static inline MI_S32 _MI_IPU_Create_Dev(MI_IPU_DevParam_t *pstDevParam)
{
    return MI_SYSCALL(0, MI_IPU_CREATE_DEV, pstDevParam);
}

static inline MI_S32 _MI_IPU_Destroy_Dev(MI_IPU_DestroyParam_t *pstDestroyParam)
{
    return MI_SYSCALL(0, MI_IPU_DESTROY_DEV, pstDestroyParam);
}

static inline MI_S32 _MI_IPU_Reset_Dev(MI_U32 u32ResetIpu)
{
    return MI_SYSCALL(0, MI_IPU_RESET_DEV, &u32ResetIpu);
}

static inline MI_S32 _MI_IPU_Recover_DevStat(MI_U32 u32ResetIpu)
{
    return MI_SYSCALL(0, MI_IPU_RECOVER_DEV_STAT, &u32ResetIpu);
}

static inline MI_S32 _MI_IPU_CreateCHN(MI_IPU_Model_Info_t *pstModelInfo)
{
    return MI_SYSCALL(0, MI_IPU_CREATE_CHN, pstModelInfo);
}

static inline MI_S32 _MI_IPU_DestroyCHN(MI_IPU_CHN u32ChnId)
{
    return MI_SYSCALL(0, MI_IPU_DESTROY_CHN, &u32ChnId);
}

#ifndef CHIP_IFADO
static inline MI_S32 _MI_IPU_Invoke(MI_IPU_InOutTensorVector_t *pstVector)
{
    return MI_SYSCALL(0, MI_IPU_INVOKE, pstVector);
}

#endif
static inline MI_BOOL _MI_IPU_IsSGSModel(char *pMagic)
{
    return strncmp(pMagic, SGS_MODEL_MAGIC, strlen(SGS_MODEL_MAGIC)) == 0;
}

static inline MI_BOOL _MI_IPU_IsSGSModelExtHeader(char *pMagic)
{
    return strncmp(pMagic, SGS_MODEL_EXT_HEADER_MAGIC, strlen(SGS_MODEL_EXT_HEADER_MAGIC)) == 0;
}

static inline MI_S32 _MI_IPU_ModelImgCheck(SerializedReadFunc pReadFunc, char *read_ctx, MI_IPU_Model_Info_t *pstModelInfo,
                                           MI_IPU_VarInfo_t *pstVarInfo)
{
    MI_S32 i, s32Index, s32Loop;
    MI_U32 u32Val;
    MI_U32 au32Batch[MI_IPU_MAX_BATCH_TYPE_NUM];
    sgs_img_hdr *pstModelHead;

    pstModelHead = CamOsMemAlloc(sizeof(sgs_img_hdr));
    if (pstModelHead == NULL)
    {
        CamOsPrintf("fail to allocate memory for model head\n");
        return E_IPU_ERR_NOMEM;
    }

    if (pReadFunc(pstModelHead, 0, sizeof(sgs_img_hdr), read_ctx) != 0)
    {
        CamOsMemRelease(pstModelHead);
        CamOsPrintf("error: fail to read model file %s\n", read_ctx);
        return E_IPU_ERR_FILE_OPERATION;
    }

    if (!_MI_IPU_IsSGSModel((char *)pstModelHead->u8Magic))
    {
        IPU_PRINT(MI_DBG_ERR, "Model not recognized!!! This model is not SGS offline model\n");
        CamOsMemRelease(pstModelHead);
        return E_IPU_ERR_MISMATCH_MODEL;
    }

    IPU_PRINT(MI_DBG_API, "Model version: %s\n", pstModelHead->u8Version);

#ifndef CHIP_IFADO
    if (pstModelHead->u8Version[0] != 'S' || pstModelHead->u8Version[1] != '1')
#else
    if (memcmp(pstModelHead->u8Version, IPU_MODEL_VERSION, strlen(IPU_MODEL_VERSION)) != 0)
#endif
    {
        CamOsPrintf("Model version: %s doesn't match this platform\n", pstModelHead->u8Version);
        CamOsMemRelease(pstModelHead);
        return E_IPU_ERR_MISMATCH_MODEL;
    }

    if (pstModelHead->u32ImageSize < sizeof(sgs_img_hdr))
    {
        CamOsPrintf("error: model size %u is too small\n", pstModelHead->u32ImageSize);
        CamOsMemRelease(pstModelHead);
        return E_IPU_ERR_MISMATCH_MODEL;
    }

    pstModelInfo->u32NonStackSize = pstModelHead->u32BufferSize1;
    pstModelInfo->u32StackSize = pstModelHead->u32BufferSize;
    pstModelInfo->u32ModelPhyAddr = pstModelHead->u32ModelOffset;
    pstModelInfo->u32ModelSize = pstModelHead->u32ModelSize;
    pstModelInfo->u32ImgSize = pstModelHead->u32ImageSize;
    pstModelInfo->u8IpuAffinity = IPU_ALL_CORES;
    pstModelInfo->u8HeavyTask = pstModelHead->u32IPUWorkMode;
    pstModelInfo->u32IpuFwSize = pstModelHead->u32LfwSize & 0xffff;
    pstModelInfo->u32SwdispDataPhyAddr = pstModelHead->u32SwdispOffset;
    pstModelInfo->u32SwdispDataSize = pstModelHead->u32SwdispSize;
    pstModelInfo->s32HashAlg = pstModelHead->eHashAlg;
    memcpy(pstModelInfo->u32Hash, pstModelHead->u32Hash, sizeof(pstModelInfo->u32Hash));

    if ((pstModelHead->u32OfflineCount & 0xffff) && (pstModelHead->u32OfflineCount & 0xffff0000))
    {
        CamOsPrintf("model batch num is error: 0x%x\n", pstModelHead->u32OfflineCount);
        CamOsMemRelease(pstModelHead);
        return -1;
    }

    if ((pstModelHead->u32OfflineCount & 0xffff0000) == 0)
    {
        pstModelInfo->u32TotalBatchTypes = pstModelHead->u32OfflineCount;
        pstModelInfo->u8Classic = 1;
    }
    else
    {
        pstModelInfo->u32TotalBatchTypes = pstModelHead->u32OfflineCount >> 16;
        pstModelInfo->u8Classic = 0;
    }

    if (pstModelInfo->u32TotalBatchTypes > MI_IPU_MAX_BATCH_TYPE_NUM)
    {
        CamOsPrintf("Error: batch types exceed limit: %u, %u\n", pstModelInfo->u32TotalBatchTypes, MI_IPU_MAX_BATCH_TYPE_NUM);
        CamOsMemRelease(pstModelHead);
        return -1;
    }

    if (pstModelInfo->u8Classic)
    {
        memcpy(au32Batch, pstModelHead->u32Batch, sizeof(au32Batch));
        for (i = 0; i < pstModelInfo->u32TotalBatchTypes; i++)
        {
            u32Val = 0xfffffffe;
            s32Index = -1;
            for (s32Loop = 0; s32Loop < pstModelInfo->u32TotalBatchTypes; s32Loop++)
            {
                if (au32Batch[s32Loop] <= u32Val)
                {
                    u32Val = au32Batch[s32Loop];
                    s32Index = s32Loop;
                }
            }
            if (s32Index == -1)
            {
                CamOsPrintf("Error: batch infomation is wrong, batch mode: ");
                for (i = 0; i < pstModelInfo->u32TotalBatchTypes; i++)
                {
                    CamOsPrintf("%u ", pstModelHead->u32Batch[i]);
                }
                CamOsPrintf("\n");
                CamOsMemRelease(pstModelHead);
                return -1;
            }
            au32Batch[s32Index] = 0xffffffff;

            pstModelInfo->au32BatchMode[i] = pstModelHead->u32Batch[s32Index];
            pstModelInfo->au32OfflineCmdAddr[i] = pstModelHead->u32OfflineOffset[s32Index];
            pstModelInfo->au32OfflineCmdSize[i] = pstModelHead->u32OfflineCmdSize[s32Index];
            pstModelInfo->au32MmuCfgAddr[i] = pstModelHead->u32MMUCFGOffset[s32Index];
            pstModelInfo->au32MmuCfgSize[i] = pstModelHead->u32MMUCFGSize[s32Index];
        }
    }
    else
    {
        for (i = 0; i < pstModelInfo->u32TotalBatchTypes; i++)
        {
            pstModelInfo->au32BatchMode[i] = pstModelHead->u32Batch[i];
            pstModelInfo->au32OfflineCmdAddr[i] = pstModelHead->u32OfflineOffset[i];
            pstModelInfo->au32OfflineCmdSize[i] = pstModelHead->u32OfflineCmdSize[i];
            pstModelInfo->au32MmuCfgAddr[i] = pstModelHead->u32MMUCFGOffset[i];
            pstModelInfo->au32MmuCfgSize[i] = pstModelHead->u32MMUCFGSize[i];
        }
    }

    CamOsMemRelease(pstModelHead);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_IPU_GetPrivatePool(MI_IPU_CHN_t *pstCHN, MI_IPU_ChnAttrInternal_t *pstIPUChnAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 totalInputSize = 0, totalOutputSize = 0;
    MI_U32 port, portCount;
    MI_IPU_TensorDescInternal_t *shape;
    MI_SYS_GlobalPrivPoolConfig_t stGlobalPrivPoolConf;

    if (pstIPUChnAttr->u32InputBufDepth * pstIPUChnAttr->u32BatchMax != 0)
    {
        portCount = pstCHN->stChnInOutDesc.u32InputTensorCount;
        shape = pstCHN->stChnInOutDesc.astMI_InputTensorShapes;
        for (port = 0; port < portCount; port++)
        {
            totalInputSize += IPU_ALIGN_UP(shape[port].s32AlignedBufSize, IPU_PAGE_SIZE);
        }
        totalInputSize *= pstIPUChnAttr->u32InputBufDepth * pstIPUChnAttr->u32BatchMax;
    }

    if (pstIPUChnAttr->u32OutputBufDepth * pstIPUChnAttr->u32BatchMax != 0)
    {
        portCount = pstCHN->stChnInOutDesc.u32OutputTensorCount;
        shape = pstCHN->stChnInOutDesc.astMI_OutputTensorShapes;
        for (port = 0; port < portCount; port++)
        {
            totalOutputSize += IPU_ALIGN_UP(shape[port].s32AlignedBufSize, IPU_PAGE_SIZE);
        }
        totalOutputSize *= pstIPUChnAttr->u32OutputBufDepth * pstIPUChnAttr->u32BatchMax;
    }

#ifndef CHIP_IFADO
    pstCHN->privatePoolSize = totalInputSize + totalOutputSize;
#else
    pstCHN->privatePoolSize = 0;
#endif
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
        {
            CamOsPrintf("create channel%d private pool error[0x%x]\n", pstCHN->u32ChnId, s32Ret);
        }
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
        {
            CamOsPrintf("destroy channel%d private pool error[0x%x]\n", pstCHN->u32ChnId, s32Ret);
        }
    }

    return s32Ret;
}

static int _MI_IPU_AllocPrivateBuffer(MI_IPU_CHN_t *pstCHN, MI_IPU_PrivatePool_t *pvPool, MI_U32 depthSet, MI_BOOL InOut)
{
    MI_S32 s32Ret;
    MI_U8 buffer_name[48];
    MI_U32 depth, port, portCount;
    MI_U32 buf_size, u32ChnId;
    MI_IPU_TensorDescInternal_t *shape;

    u32ChnId = pstCHN->u32ChnId;
    if (InOut == FALSE)
    {
        portCount = pstCHN->stChnInOutDesc.u32InputTensorCount;
        shape = pstCHN->stChnInOutDesc.astMI_InputTensorShapes;
    }
    else
    {
        portCount = pstCHN->stChnInOutDesc.u32OutputTensorCount;
        shape = pstCHN->stChnInOutDesc.astMI_OutputTensorShapes;
    }

    pvPool->u32TotalDepth = depthSet;
    pvPool->u32TotalAvailable = depthSet;
    pvPool->pbAvailable = CamOsMemCalloc(1, depthSet * sizeof(MI_BOOL));
    if (pvPool->pbAvailable == NULL && IPU_NEEDS_POOL(depthSet))
    {
        CamOsPrintf("Error: out of memory when allocate memory for private pool\n");
        return E_IPU_ERR_NOMEM;
    }
    pvPool->pstTensorBuffer = CamOsMemCalloc(1, depthSet * portCount * sizeof(MI_IPU_TensorBuffer_t));
    if (pvPool->pstTensorBuffer == NULL && IPU_NEEDS_POOL(depthSet))
    {
        CamOsMemRelease(pvPool->pbAvailable);
        pvPool->pbAvailable = NULL;
        CamOsPrintf("Error: out of memory when allocate memory for private pool\n");
        return E_IPU_ERR_NOMEM;
    }

    for (depth = 0; depth < depthSet; depth++)
    {
        for (port = 0; port < portCount; port++)
        {
            buf_size = shape[port].s32AlignedBufSize;

            snprintf((char *)buffer_name, sizeof(buffer_name), "ipu_chn%d_%s_port%d_depth%d", u32ChnId,
                     InOut ? "output" : "input", port, depth);
            s32Ret = _MI_IPU_PrivateDevChnHeapAlloc(u32ChnId, buffer_name, buf_size,
                                                    &pvPool->pstTensorBuffer[depth * portCount + port].u64PhyAddr);
            if (s32Ret != MI_SUCCESS)
            {
                CamOsPrintf("fail to allocate memory for port%d from private poll, please adjust the configuration or "
                            "max depth of input-output buffers\n",
                            port);
                return s32Ret;
            }

            s32Ret = MI_SYS_Mmap(pvPool->pstTensorBuffer[depth * portCount + port].u64PhyAddr, buf_size,
                                 &pvPool->pstTensorBuffer[depth * portCount + port].pVirAddr, TRUE);
            if (s32Ret != MI_SUCCESS)
            {
                CamOsPrintf("fail to map port%d's buffer on depth%d\n", port, depth);
                return s32Ret;
            }
        }

        pvPool->pbAvailable[depth] = TRUE;
    }

    return MI_SUCCESS;
}

static void _MI_IPU_FreePrivateBuffer(MI_IPU_CHN_t *pstCHN, MI_IPU_PrivatePool_t *pvPool, MI_U32 depthSet, MI_BOOL InOut)
{
    MI_U32 depth, port, portCount;
    MI_U32 buf_size, u32ChnId;
    MI_IPU_TensorDescInternal_t *shape;

    u32ChnId = pstCHN->u32ChnId;
    if (InOut == FALSE)
    {
        portCount = pstCHN->stChnInOutDesc.u32InputTensorCount;
        shape = pstCHN->stChnInOutDesc.astMI_InputTensorShapes;
    }
    else
    {
        portCount = pstCHN->stChnInOutDesc.u32OutputTensorCount;
        shape = pstCHN->stChnInOutDesc.astMI_OutputTensorShapes;
    }

    for (depth = 0; depth < depthSet && pvPool->pstTensorBuffer != NULL; depth++)
    {
        for (port = 0; port < portCount; port++)
        {
            buf_size = shape[port].s32AlignedBufSize;
            if (pvPool->pstTensorBuffer[depth * portCount + port].pVirAddr)
            {
                MI_SYS_FlushInvCache(pvPool->pstTensorBuffer[depth * portCount + port].pVirAddr, buf_size);
                MI_SYS_Munmap(pvPool->pstTensorBuffer[depth * portCount + port].pVirAddr, buf_size);
            }
            if (pvPool->pstTensorBuffer[depth * portCount + port].u64PhyAddr)
                _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pvPool->pstTensorBuffer[depth * portCount + port].u64PhyAddr);
        }
    }

#ifdef CHIP_IFORD
    if (pvPool->pstTensorBuffer)
#endif
    CamOsMemRelease(pvPool->pstTensorBuffer);
#ifdef CHIP_IFORD
    if (pvPool->pbAvailable)
#endif
    CamOsMemRelease(pvPool->pbAvailable);
    memset(pvPool, 0, sizeof(MI_IPU_PrivatePool_t));
}

static inline MI_IPU_CHN_t *_MI_IPU_ChnValidCheck(MI_IPU_CHN u32ChnId)
{
    if (u32ChnId >= MI_IPU_MAX_CHN_NUM)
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
        case MI_IPU_FORMAT_COMPLEX64:
            return 2 * sizeof(float);
        default:
            return sizeof(char);
    }
}

static inline int TensorType_Mapping_Format(SGS_TensorType_e tensorType)
{
    switch (tensorType)
    {
        case E_TENSOR_TYPE_UINT8:
            return MI_IPU_FORMAT_U8;
        case E_TENSOR_TYPE_INT16:
            return MI_IPU_FORMAT_INT16;
        case E_TENSOR_TYPE_INT32:
            return MI_IPU_FORMAT_INT32;
        case E_TENSOR_TYPE_INT8:
            return MI_IPU_FORMAT_INT8;
        case E_TENSOR_TYPE_FLOAT32:
            return MI_IPU_FORMAT_FP32;
        case E_TENSOR_TYPE_COMPLEX64:
            return MI_IPU_FORMAT_COMPLEX64;
        default:
            return MI_IPU_FORMAT_UNKNOWN;
    }
}

static inline int DDRType_Mapping_U8_Format(SGS_TensorDDRType_e ddrType, MI_U32 u32ModelWithExtHeader)
{
    switch (ddrType)
    {
        case E_TENSOR_DDR_TYPE_RGBA:
            return MI_IPU_FORMAT_ABGR8888;
        case E_TENSOR_DDR_TYPE_BGRA:
            return MI_IPU_FORMAT_ARGB8888;
        case E_TENSOR_DDR_TYPE_YUV420:
            return MI_IPU_FORMAT_NV12;
        case E_TENSOR_DDR_TYPE_GRAY:
            return u32ModelWithExtHeader ? MI_IPU_FORMAT_GRAY : MI_IPU_FORMAT_NV12;
        default:
            return MI_IPU_FORMAT_U8;
    }
}

static inline MI_S32 _MI_IPU_CalcTensorSize(SGS_TensorDDRType_e ddrType, MI_IPU_TensorDescInternal_t *pstTensorDesc,
                                            SGS_InputTensorAlignInfo_t *pstInTensorAlignInfo)
{
    MI_U32 u32HAlign = pstInTensorAlignInfo->u32InputHeightAlignment;
    MI_U32 u32WAlign = pstInTensorAlignInfo->u32InputWidthAlignment;
    MI_U32 i, n, h, w, c;

    n = pstTensorDesc->u32TensorShape[0];
    h = pstTensorDesc->u32TensorShape[1];
    w = pstTensorDesc->u32TensorShape[2];
    c = pstTensorDesc->u32TensorShape[3];

    switch (ddrType)
    {
        case E_TENSOR_DDR_TYPE_RGB:
        case E_TENSOR_DDR_TYPE_BGR:
        case E_TENSOR_DDR_TYPE_GRAY:
            h = IPU_ALIGN_UP_NEG(h, u32HAlign);
            w = IPU_ALIGN_UP_NEG(w, u32WAlign);
            pstTensorDesc->u32RealBufSize = n * h * w * c;
            break;
        case E_TENSOR_DDR_TYPE_RGBA:
        case E_TENSOR_DDR_TYPE_BGRA:
            w = IPU_ALIGN_UP_NEG(w, u32WAlign);
            pstTensorDesc->u32RealBufSize = n * h * w * 4;
            break;
        case E_TENSOR_DDR_TYPE_YUV420:
            h = IPU_ALIGN_UP_NEG(h, u32HAlign);
            w = IPU_ALIGN_UP_NEG(w, u32WAlign);
            pstTensorDesc->u32RealBufSize = n * w * (h * 3 / 2);
            break;
        case E_TENSOR_DDR_TYPE_IPU_S16_NHWC:
        case E_TENSOR_DDR_TYPE_IPU_FLOAT32_NHWC:
        case E_TENSOR_DDR_TYPE_IPU_COMPLEX64_NHWC:
        case E_TENSOR_DDR_TYPE_IPU_U16_NHWC:
            pstTensorDesc->u32RealBufSize = 1;
            for (i = 0; i < pstTensorDesc->u32TensorDim; i++)
                pstTensorDesc->u32RealBufSize *= pstTensorDesc->u32TensorShape[i];

            if (ddrType == E_TENSOR_DDR_TYPE_IPU_S16_NHWC || ddrType == E_TENSOR_DDR_TYPE_IPU_U16_NHWC)
                pstTensorDesc->u32RealBufSize *= sizeof(short);
            else if (ddrType == E_TENSOR_DDR_TYPE_IPU_FLOAT32_NHWC)
                pstTensorDesc->u32RealBufSize *= sizeof(float);
            else if (ddrType == E_TENSOR_DDR_TYPE_IPU_COMPLEX64_NHWC)
                pstTensorDesc->u32RealBufSize *= 2 * sizeof(float);
            break;
        default:
            CamOsPrintf("unknown tensor ddr type: %d\n", ddrType);
            pstTensorDesc->u32RealBufSize = pstTensorDesc->s32AlignedBufSize;
            break;
    }

    pstTensorDesc->u32InputWidthAlignment = pstInTensorAlignInfo->u32InputWidthAlignment;
    pstTensorDesc->u32InputHeightAlignment = pstInTensorAlignInfo->u32InputHeightAlignment;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_IPU_ParseWHAlignWithoutExtHeader(SGS_TensorDDRType_e ddrType, MI_IPU_TensorDescInternal_t *pstTensorDesc,
                                                          sgs_img_hdr *pstModelHead)
{
    switch (ddrType)
    {
        case E_TENSOR_DDR_TYPE_RGB:
        case E_TENSOR_DDR_TYPE_BGR:
        case E_TENSOR_DDR_TYPE_IPU_S16_NHWC:
        case E_TENSOR_DDR_TYPE_IPU_FLOAT32_NHWC:
            pstTensorDesc->u32InputWidthAlignment = 1;
            pstTensorDesc->u32InputHeightAlignment = 1;
            break;
        case E_TENSOR_DDR_TYPE_YUV420:
        case E_TENSOR_DDR_TYPE_GRAY:
            pstTensorDesc->u32InputWidthAlignment = pstModelHead->u32YUV420_H_Pitch_Alignment;
            pstTensorDesc->u32InputHeightAlignment = pstModelHead->u32YUV420_V_Pitch_Alignment;
            break;
        case E_TENSOR_DDR_TYPE_RGBA:
        case E_TENSOR_DDR_TYPE_BGRA:
            pstTensorDesc->u32InputWidthAlignment = pstModelHead->u32XRGB_H_Pitch_Alignment;
            pstTensorDesc->u32InputHeightAlignment = 1;
            break;
        default:
            CamOsPrintf("unknown tensor ddr type: %d\n", ddrType);
            pstTensorDesc->u32InputWidthAlignment = 1;
            pstTensorDesc->u32InputHeightAlignment = 1;
            break;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_IPU_SendVer2Drv(char *lib_ver)
{
    MI_S32 s32Ret;
    MI_IPU_LibVer_t stLibVer;

    memset(&stLibVer, 0, sizeof(stLibVer));
    strncpy(stLibVer.lib_ver, lib_ver, sizeof(stLibVer.lib_ver) - 1);

    s32Ret = MI_SYSCALL(0, MI_IPU_SET_LIB_VER, &stLibVer);
    if (s32Ret != MI_SUCCESS)
        CamOsPrintf("Error: fail to gather ipu lib version\n");

    return s32Ret;
}

#ifndef CHIP_IFADO
static inline MI_S32 _MI_IPU_GetFwInfo(MI_IPU_Fw_Info_t *pstFwInfo)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(0, MI_IPU_GET_FW_INFO, pstFwInfo);
    if (s32Ret != MI_SUCCESS)
        CamOsPrintf("fail to get ipu firmware info, err=%d\n", s32Ret);

    return s32Ret;
}

static inline MI_S32 _MI_IPU_SetFwInfo(MI_IPU_Fw_Info_t *pstFwInfo)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(0, MI_IPU_SET_FW_INFO, pstFwInfo);
    if (s32Ret != MI_SUCCESS)
        CamOsPrintf("fail to set ipu firmware info, err=%d\n", s32Ret);

    return s32Ret;
}

static inline MI_S32 _MI_IPU_Load_Ipu_Lfw(MI_PHY *pu64PhyAddr, MI_U32 *pu32FwSize)
{
    MI_IPU_Fw_Info_t stFwInfo;

    *pu64PhyAddr = 0;
    *pu32FwSize = 0;
    stFwInfo.u32FwSize = *pu32FwSize;
    stFwInfo.u64IpuLfwPhyAddr = *pu64PhyAddr;

    return _MI_IPU_SetFwInfo(&stFwInfo);
}

#endif
static inline MI_U32 _MI_IPU_Map_VariableGroup(MI_U32 u32VariableGroup)
{
    MI_U32 i, id;

    for (i = 1; i < MI_IPU_MAX_VARIABLE_GROUP; i++)
    {
        id = IPU_VARIABLE_GROUP_MAGIC + i;
        if (u32VariableGroup == id)
        {
            return u32VariableGroup - IPU_VARIABLE_GROUP_MAGIC;
        }
    }

    return 0;
}

static inline MI_S32 MI_IPU_CreateDeviceWrap(MI_U32 u32BootArg, MI_IPU_DevAttrInternal_t *pstDevAttr)
{
    MI_S32 s32Ret;
    MI_IPU_DevParam_t stDevParam;

    stDevParam.u32BootArg = u32BootArg;
    stDevParam.u32VariableGroup = pstDevAttr->u32VariableGroup;
    stDevParam.u32VariableSize = pstDevAttr->u32MaxVariableBufSize;

    s32Ret = _MI_IPU_Create_Dev(&stDevParam);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to create ipu dev(arg=0x%x), error code=%d\n", pstDevAttr->u32Ipu, s32Ret);
        return s32Ret;
    }

#ifndef CHIP_IFADO
    _MI_IPU_SendVer2Drv(IPU_LIB_VERSION);
#endif

    return s32Ret;
}

static inline MI_S32 MI_IPU_DestroyDeviceWrap(MI_IPU_DestroyParam_t *pstDestroyParam)
{
    return _MI_IPU_Destroy_Dev(pstDestroyParam);
}

static inline MI_S32 MI_IPU_CreateDeviceExt(MI_IPU_DevAttrInternal_t *pstDevAttr, SerializedReadFunc pReadFunc, char *pReadCtx,
                                            MI_U32 FWSize)
{
    MI_S32 s32Ret;
    MI_U32 u32DevId;
    MI_U32 u32UserBootArg = pstDevAttr->u32Ipu;
    MI_U32 u32TotalRef = 0;
    MI_IPU_Dev_t *pstDev = &g_stDev;
#ifndef CHIP_IFADO
    MI_U32 u32IpuAliveStatus = 0;
    MI_PHY u64IpuLfwPhyAddr;
    MI_U32 u32FwSize;
#endif

    _MI_IPU_DeviceLock();

#ifndef CHIP_IFADO
    s32Ret = _MI_IPU_DeviceAliveStatus(&u32IpuAliveStatus);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_IPU_DeviceUnlock();
        CamOsPrintf("fail to get ipu device status\n");
        return s32Ret;
    }

    if (u32IpuAliveStatus == 0)
    {
        s32Ret = _MI_IPU_Load_Ipu_Lfw(&u64IpuLfwPhyAddr, &u32FwSize);
        if (s32Ret != MI_SUCCESS)
        {
            _MI_IPU_DeviceUnlock();
            CamOsPrintf("fail to create ipu device, boot args = %x\n", u32UserBootArg);
            return s32Ret;
        }
    }
#endif

    s32Ret = MI_IPU_CreateDeviceWrap(IPU_ALL_CORES, pstDevAttr);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_IPU_DeviceUnlock();
        CamOsPrintf("fail to create ipu device, boot args = %x\n", u32UserBootArg);
        return s32Ret;
    }

    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
    {
        u32TotalRef += pstDev->as32RefCnt[u32DevId];
        pstDev->as32RefCnt[u32DevId]++;
        if (pstDev->astVariableSizeInfo[pstDevAttr->u32VariableGroup].au32MaxVariableBufSize[u32DevId]
            < pstDevAttr->u32MaxVariableBufSize)
        {
            pstDev->astVariableSizeInfo[pstDevAttr->u32VariableGroup].au32MaxVariableBufSize[u32DevId] =
                pstDevAttr->u32MaxVariableBufSize;
        }
        pstDev->astVariableSizeInfo[pstDevAttr->u32VariableGroup].as32VariableRefCnt[u32DevId]++;
    }

    if (u32TotalRef == 0)
    {
#ifdef CHIP_IFORD
        _MI_IPU_SendVer2Drv(IPU_LIB_VERSION);
        CamOsMutexInit(&pstDev->CHNLock);
#elif defined(CHIP_IFADO)
        _MI_IPU_SendVer2Drv(IPU_LIB_VERSION);
#else
        CamOsMutexInit(&pstDev->CHNLock);
        _MI_IPU_GetFwInfo(&pstDev->stFwInfo);
#endif
    }

    IPU_PRINT(MI_DBG_API, "client [%d] Create IPU device, reference = ", _MI_IPU_GetPid());
    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
        IPU_PRINT(MI_DBG_API, "%d ", pstDev->as32RefCnt[u32DevId]);
    IPU_PRINT(MI_DBG_API, "\n");

    _MI_IPU_DeviceUnlock();

    return s32Ret;
}

MI_S32 MI_IPU_CreateDevice(MI_IPU_DevAttr_t *pstDevAttr, SerializedReadFunc pReadFunc, char *pReadCtx, MI_U32 FWSize)
{
    MI_IPU_DevAttrInternal_t stDevAttrInternal;
#ifdef CHIP_IFORD
    MI_SYS_RunEnv_e eRunEnv;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return -1;
#endif

    g_eDebugLevel = _MI_PRINT_GetDebugLevel(MI_MODULE_NAME);
    if (pstDevAttr == NULL)
    {
        CamOsPrintf("Error: device attribute is NULL\n");
        return -1;
    }

    stDevAttrInternal.u32MaxVariableBufSize = pstDevAttr->u32MaxVariableBufSize;
    stDevAttrInternal.u32Ipu = pstDevAttr->u32CoreMask;
    stDevAttrInternal.u32VariableGroup = _MI_IPU_Map_VariableGroup(pstDevAttr->u32VariableGroup);
#ifdef CHIP_IFORD
    _MI_IPU_LimitDevAttr(eRunEnv, &stDevAttrInternal.u32Ipu, &stDevAttrInternal.u32VariableGroup);
#elif defined(CHIP_IFADO)
    _MI_IPU_LimitDevAttr(&stDevAttrInternal.u32Ipu, &stDevAttrInternal.u32VariableGroup);
#endif

    return MI_IPU_CreateDeviceExt(&stDevAttrInternal, pReadFunc, pReadCtx, FWSize);
}

static MI_S32 _MI_IPU_DestroyDeviceExt(MI_IPU_DestroyDevAttr_t *pstDestroyDevAttr)
{
    MI_S32 s32Ret;
    MI_U32 u32DevId;
    MI_IPU_Dev_t *pstDev = &g_stDev;
    MI_IPU_DestroyParam_t stDestroyParam;
#if !defined(CHIP_IFADO) || defined(CHIP_IFORD)
    MI_U32 u32Valid = 0;
#endif
#ifndef CHIP_IFADO
    MI_U32 u32IpuAliveStatus;
#endif

    _MI_IPU_DeviceLock();

    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
    {
        if (pstDev->as32RefCnt[u32DevId] > 0)
        {
            pstDev->as32RefCnt[u32DevId]--;
#if !defined(CHIP_IFADO) || defined(CHIP_IFORD)
            u32Valid = pstDev->as32RefCnt[u32DevId] == 0;
#endif
        }
        if (pstDev->astVariableSizeInfo[pstDestroyDevAttr->u32VariableGroup].as32VariableRefCnt[u32DevId] > 0)
        {
            pstDev->astVariableSizeInfo[pstDestroyDevAttr->u32VariableGroup].as32VariableRefCnt[u32DevId]--;
            if (pstDev->astVariableSizeInfo[pstDestroyDevAttr->u32VariableGroup].as32VariableRefCnt[u32DevId] == 0)
                pstDev->astVariableSizeInfo[pstDestroyDevAttr->u32VariableGroup].au32MaxVariableBufSize[u32DevId] = 0;
        }
    }

    stDestroyParam.u32Ipu = IPU_ALL_CORES;
    stDestroyParam.u32VariableGroup = pstDestroyDevAttr->u32VariableGroup;
    s32Ret = MI_IPU_DestroyDeviceWrap(&stDestroyParam);
#ifndef CHIP_IFADO
    if (s32Ret == MI_SUCCESS)
        _MI_IPU_DeviceAliveStatus(&u32IpuAliveStatus);

#endif
#if !defined(CHIP_IFADO) || defined(CHIP_IFORD)
    if (u32Valid)
        CamOsMutexDestroy(&pstDev->CHNLock);
#endif

    IPU_PRINT(MI_DBG_API, "client [%d] Destroy IPU device, reference = ", _MI_IPU_GetPid());
    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
        IPU_PRINT(MI_DBG_API, "%d ", pstDev->as32RefCnt[u32DevId]);
    IPU_PRINT(MI_DBG_API, "\n");

    _MI_IPU_DeviceUnlock();

    return s32Ret;
}

MI_S32 MI_IPU_DestroyDevice(void)
{
    MI_IPU_DestroyDevAttr_t stDestroyDevAttr;

    memset(&stDestroyDevAttr, 0, sizeof(stDestroyDevAttr));

    return _MI_IPU_DestroyDeviceExt(&stDestroyDevAttr);
}

MI_S32 MI_IPU_DestroyDeviceExt(MI_IPU_DevAttr_t *pstIPUDevAttr)
{
    MI_IPU_DestroyDevAttr_t stAttr;
#ifdef CHIP_IFORD
    MI_SYS_RunEnv_e eRunEnv;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return -1;
    if (eRunEnv <= E_MI_SYS_RUN_ON_RTOS_SIDE)
        return MI_IPU_DestroyDevice();
#endif

    stAttr.u32Ipu = pstIPUDevAttr->u32CoreMask;
    stAttr.u32VariableGroup = _MI_IPU_Map_VariableGroup(pstIPUDevAttr->u32VariableGroup);
#if defined(CHIP_IFADO) && !defined(CHIP_IFORD)
    _MI_IPU_LimitDevAttr(&stAttr.u32Ipu, &stAttr.u32VariableGroup);
#endif

    return _MI_IPU_DestroyDeviceExt(&stAttr);
}

static inline MI_S32 _MI_IPU_CheckModelDataSize(MI_IPU_Model_Info_t *pstModelInfo, char *pReadCtx, MI_PHY u64UserModelPhyAddr)
{
    MI_S32 i;
    char str[36];

    if (IPU_CHECK_SIZE("model image", pstModelInfo->u32ImgSize, pReadCtx, u64UserModelPhyAddr))
        return -1;

    if (IPU_CHECK_SIZE("model data", pstModelInfo->u32ModelSize, pReadCtx, u64UserModelPhyAddr))
        return -1;

    for (i = 0; i < pstModelInfo->u32TotalBatchTypes; i++)
    {
        snprintf(str, sizeof(str), "offline cmd[%d]", i);
        if (IPU_CHECK_SIZE(str, pstModelInfo->au32OfflineCmdSize[i], pReadCtx, u64UserModelPhyAddr))
            return -1;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_IPU_Update_Fw_Addr(MI_IPU_CHN_t *pstCHN, MI_IPU_Model_Info_t *pstModelInfo, void *pSwdispData)
{
    pstCHN->u64IpuFwPhyAddrExt = 0;
    pstModelInfo->u32IpuFwPhyAddrExt = 0;

    return MI_SUCCESS;
}

static inline MI_U32 _MI_IPU_Xor(const void *pBuf, MI_U32 u32Len)
{
    MI_U32 u32XORValue = 0;
    MI_U32 u32Size = u32Len / sizeof(MI_U32);
    MI_U32 i;
    MI_U32 *pu32Data = (MI_U32 *)pBuf;

    for (i = 0; i < u32Size; i++)
        u32XORValue ^= pu32Data[i];

    return u32XORValue;
}


static MI_BOOL _MI_IPU_InModel(const MI_IPU_CHN_t *pstCHN, MI_U32 u32Offset, MI_U32 u32Size)
{
    return u32Offset <= pstCHN->modelFileSize && u32Size <= pstCHN->modelFileSize - u32Offset;
}

static MI_BOOL _MI_IPU_TensorsInModel(const MI_IPU_CHN_t *pstCHN, MI_U32 u32Offset, MI_U32 u32Count)
{
    const SGS_Tensor_t *pstTensor = (const SGS_Tensor_t *)((const char *)pstCHN->pVirtualAddress + u32Offset);
    MI_U32 i, u32NameLen;

    if (!_MI_IPU_InModel(pstCHN, u32Offset, u32Count * sizeof(SGS_Tensor_t)))
        return FALSE;

    for (i = 0; i < u32Count; i++)
    {
        u32NameLen = pstTensor[i].u32TensorNameLength < MAX_TENSOR_NAME_LEN - 1 ? pstTensor[i].u32TensorNameLength
                                                                               : MAX_TENSOR_NAME_LEN - 1;
        if (u32NameLen && !_MI_IPU_InModel(pstCHN, pstTensor[i].u32TensorNameOffset, u32NameLen))
            return FALSE;
    }

    return TRUE;
}

static MI_BOOL _MI_IPU_ExtHeaderInModel(const MI_IPU_CHN_t *pstCHN, MI_U32 u32Offset, MI_U32 u32InputCount)
{
    const SGS_ImgHdrExt_t *pstExtHead = (const SGS_ImgHdrExt_t *)((const char *)pstCHN->pVirtualAddress + u32Offset);

#ifndef CHIP_IFADO
    return _MI_IPU_InModel(pstCHN, u32Offset, offsetof(SGS_ImgHdrExt_t, au32Reserved))
#else
    return _MI_IPU_InModel(pstCHN, u32Offset, offsetof(SGS_ImgHdrExt_t, au32Reserved[6]))
#endif
           && _MI_IPU_InModel(pstCHN, pstExtHead->u32TensorWHAlignOffset,
                              u32InputCount * sizeof(SGS_InputTensorAlignInfo_t));
}

#ifdef CHIP_IFORD
static inline MI_S32 _MI_IPU_AllocTensorShapes(MI_IPU_CHN_t *pstCHN, const sgs_img_hdr *pstModelHead)
{
    MI_IPU_SubNet_InputOutputDescInternal_t *pstDesc = &pstCHN->stChnInOutDesc;

    pstDesc->astMI_InputTensorShapes = CamOsMemCalloc(1, pstModelHead->s32InputNum * sizeof(MI_IPU_TensorDescInternal_t));
    pstDesc->astMI_OutputTensorShapes = CamOsMemCalloc(1, pstModelHead->s32OutputNum * sizeof(MI_IPU_TensorDescInternal_t));
    if (pstDesc->astMI_InputTensorShapes == NULL || pstDesc->astMI_OutputTensorShapes == NULL)
    {
        IPU_PRINT(MI_DBG_ERR, "out of memory when malloc channel%u's inputTensorShapes\n", pstCHN->u32ChnId);
        return E_IPU_ERR_NOMEM;
    }

    return MI_SUCCESS;
}

static inline void _MI_IPU_FreeTensorShapes(MI_IPU_CHN_t *pstCHN)
{
    if (pstCHN->stChnInOutDesc.astMI_InputTensorShapes)
        CamOsMemRelease(pstCHN->stChnInOutDesc.astMI_InputTensorShapes);
    if (pstCHN->stChnInOutDesc.astMI_OutputTensorShapes)
        CamOsMemRelease(pstCHN->stChnInOutDesc.astMI_OutputTensorShapes);
}

#endif
static MI_S32 MI_IPU_CreateCHNWrap(MI_IPU_CHN *ptChnId, MI_IPU_ChnAttrInternal_t *pstChnAttr, SerializedReadFunc pReadFunc,
                                   char *pReadCtx)
{
    MI_S32 s32Ret;
    MI_S32 i, j, k;
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_Dev_t *pstDev = &g_stDev;
    MI_IPU_PrivatePool_t *pvPool;
    MI_IPU_CHN u32ChnId = IPU_INVALID_CHN_ID;
    MI_U8 str[128];
#ifndef CHIP_IFADO
    MI_IPU_Model_Info_t stModelInfo;
#else
    MI_IPU_Model_Info_t stModelInfo = {0};
#endif
    MI_U32 u32DevId;
    MI_U32 u32TotalRef = 0;
    sgs_img_hdr *pstModelHead;
    SGS_Tensor_t *pstTensorData;
    void *pSwdispData = NULL;
    MI_U64 u64ModelPhyAddr_AlignDown = 0;
    void *pModelVirAddr_AlignDown = NULL;
    SGS_ImgHdrExt_t *pstExtHead;
    SGS_InputTensorAlignInfo_t *pstInTensorAlignInfo;
    MI_U32 u32ModelWithExtHeader;

    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
        u32TotalRef += pstDev->as32RefCnt[u32DevId];
    if (u32TotalRef == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    if (pstChnAttr->u32InputBufDepth > MAX_IPU_INPUT_OUTPUT_BUF_DEPTH
        || pstChnAttr->u32OutputBufDepth > MAX_IPU_INPUT_OUTPUT_BUF_DEPTH)
    {
        CamOsPrintf("input or output buffer depth is big than max depth(%d)\n", MAX_IPU_INPUT_OUTPUT_BUF_DEPTH);
        return E_IPU_ERR_ILLEGAL_BUFFER_DEPTH;
    }

    if (pReadFunc == NULL)
    {
        if (pstChnAttr->u64UserModelPhyAddr == 0)
            pReadFunc = _MI_IPU_DefaultReadFunc;
        else
            pReadFunc = _MI_IPU_DefaultMemReadFunc;
    }

    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
    {
        if (pstDev->as32RefCnt[u32DevId] == 0)
            return E_IPU_ERR_NO_CREATED_IPU_DEVICE;
    }

    if (pReadCtx == NULL)
    {
        if (pstChnAttr->u64UserModelPhyAddr == 0)
        {
            CamOsPrintf("Error: offline model file path is empty!!!\n");
            return E_IPU_ERR_FAILED;
        }
        u64ModelPhyAddr_AlignDown = IPU_ALIGN_DOWN(pstChnAttr->u64UserModelPhyAddr, IPU_PAGE_SIZE);
        s32Ret = MI_SYS_Mmap(u64ModelPhyAddr_AlignDown,
                             sizeof(sgs_img_hdr) + pstChnAttr->u64UserModelPhyAddr - u64ModelPhyAddr_AlignDown,
                             &pModelVirAddr_AlignDown, TRUE);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsPrintf("Error: fail to map user's model physical address, error=%d\n", s32Ret);
            return E_IPU_ERR_MAP;
        }
        pReadCtx = (char *)pModelVirAddr_AlignDown + (pstChnAttr->u64UserModelPhyAddr - u64ModelPhyAddr_AlignDown);
    }

    s32Ret = _MI_IPU_ModelImgCheck(pReadFunc, pReadCtx, &stModelInfo, NULL);
    if (pstChnAttr->u64UserModelPhyAddr)
        MI_SYS_Munmap(pModelVirAddr_AlignDown,
                      sizeof(sgs_img_hdr) + pstChnAttr->u64UserModelPhyAddr - u64ModelPhyAddr_AlignDown);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    s32Ret = _MI_IPU_CheckModelDataSize(&stModelInfo, pReadCtx, pstChnAttr->u64UserModelPhyAddr);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    if (stModelInfo.u8HeavyTask)
    {
        for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
        {
            if (pstDev->as32RefCnt[u32DevId] == 0)
            {
                IPU_PRINT(MI_DBG_ERR, "client [%d] error: please open ", _MI_IPU_GetPid());
                IPU_PRINT(MI_DBG_ERR, "ipu%u ", u32DevId);
                IPU_PRINT(MI_DBG_ERR, "because the model is multicore mode\n");
                return E_IPU_ERR_NO_MULTICORE_ENV;
            }
        }
    }

    _MI_IPU_GetChannelId(&u32ChnId);
    if (u32ChnId == IPU_INVALID_CHN_ID)
    {
        CamOsPrintf("no available IPU channel\n");
        return u32ChnId;
    }

    g_pstCHN[u32ChnId] = CamOsMemCalloc(1, sizeof(MI_IPU_CHN_t));
    if (g_pstCHN[u32ChnId] == NULL)
    {
        CamOsPrintf("out of memory when malloc channel%u\n", u32ChnId);
        _MI_IPU_PutChannelId(&u32ChnId);
        return E_IPU_ERR_NOMEM;
    }
    pstCHN = g_pstCHN[u32ChnId];
    pstCHN->u32ChnId = u32ChnId;
    pstCHN->modelFileSize = stModelInfo.u32ImgSize;
    pstCHN->s32HashAlg = stModelInfo.s32HashAlg;
    memcpy(pstCHN->u32Hash, stModelInfo.u32Hash, sizeof(pstCHN->u32Hash));
    pstCHN->u32TotalBatchTypes = stModelInfo.u32TotalBatchTypes;
    pstCHN->u8Classic = stModelInfo.u8Classic;
    memcpy(pstCHN->au32BatchMode, stModelInfo.au32BatchMode, sizeof(pstCHN->au32BatchMode));
    pstCHN->u32VariableSize = stModelInfo.u32NonStackSize + stModelInfo.u32StackSize;

    if (pstChnAttr->u64UserModelPhyAddr == 0)
    {
        snprintf((char *)str, sizeof(str), "ipu_chn%u_network", u32ChnId);
        s32Ret = _MI_IPU_PrivateDevChnHeapAlloc(u32ChnId, str, pstCHN->modelFileSize, &pstCHN->phyAddrModel);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsMemRelease(g_pstCHN[u32ChnId]);
            g_pstCHN[u32ChnId] = NULL;
            _MI_IPU_PutChannelId(&u32ChnId);
            return E_IPU_ERR_NOMEM;
        }
        s32Ret = MI_SYS_Mmap(pstCHN->phyAddrModel, pstCHN->modelFileSize, &pstCHN->pVirtualAddress, TRUE);
        if (s32Ret != MI_SUCCESS)
        {
            _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pstCHN->phyAddrModel);
            CamOsMemRelease(g_pstCHN[u32ChnId]);
            g_pstCHN[u32ChnId] = NULL;
            _MI_IPU_PutChannelId(&u32ChnId);
            CamOsPrintf("map model failed\n");
            return E_IPU_ERR_MAP;
        }

        s32Ret = pReadFunc(pstCHN->pVirtualAddress, 0, pstCHN->modelFileSize, pReadCtx);
        if (s32Ret != MI_SUCCESS)
        {
            s32Ret = E_IPU_ERR_FILE_OPERATION;
            goto ERR_FREE_MODEL;
        }
    }
    else
    {
        pstCHN->phyAddrModel = pstChnAttr->u64UserModelPhyAddr;
        s32Ret = MI_SYS_Mmap(u64ModelPhyAddr_AlignDown,
                             pstCHN->modelFileSize + pstChnAttr->u64UserModelPhyAddr - u64ModelPhyAddr_AlignDown,
                             &pModelVirAddr_AlignDown, TRUE);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsMemRelease(g_pstCHN[u32ChnId]);
            g_pstCHN[u32ChnId] = NULL;
            _MI_IPU_PutChannelId(&u32ChnId);
            CamOsPrintf("map user model failed\n");
            return E_IPU_ERR_MAP;
        }
        pstCHN->pVirtualAddress =
            (char *)pModelVirAddr_AlignDown + (pstChnAttr->u64UserModelPhyAddr - u64ModelPhyAddr_AlignDown);
    }

    stModelInfo.u8ChnId = u32ChnId;
    stModelInfo.u32ModelPhyAddr = (pstCHN->phyAddrModel + stModelInfo.u32ModelPhyAddr) >> IPU_PHY_ADDR_SHIFT;
    for (i = 0; i < stModelInfo.u32TotalBatchTypes; i++)
    {
        stModelInfo.au32OfflineCmdAddr[i] = (pstCHN->phyAddrModel + stModelInfo.au32OfflineCmdAddr[i]) >> IPU_PHY_ADDR_SHIFT;
        stModelInfo.au32MmuCfgAddr[i] = (pstCHN->phyAddrModel + stModelInfo.au32MmuCfgAddr[i]) >> IPU_PHY_ADDR_SHIFT;
    }
    stModelInfo.u32SwdispDataPhyAddr = (pstCHN->phyAddrModel + stModelInfo.u32SwdispDataPhyAddr) >> IPU_PHY_ADDR_SHIFT;

    _MI_IPU_Update_Fw_Addr(pstCHN, &stModelInfo, pSwdispData);

    pstModelHead = (sgs_img_hdr *)pstCHN->pVirtualAddress;
    if (pstModelHead->u32LfwSize & SGS_MODEL_XOR_DISABLE_FLAG)
    {
        pstCHN->bUseXor = FALSE;
    }
    else
    {
        pstCHN->bUseXor = TRUE;
        pstCHN->u32ModelXorVal = _MI_IPU_Xor(pstModelHead, pstCHN->modelFileSize);
    }
    u32ModelWithExtHeader = pstModelHead->u32LfwSize >> 31;

    if ((MI_U32)pstModelHead->s32InputNum > MI_IPU_MAX_INPUT_TENSOR_CNT
        || (MI_U32)pstModelHead->s32OutputNum > MI_IPU_MAX_OUTPUT_TENSOR_CNT)
    {
        CamOsPrintf("tensor description is ERROR!!!InputCount:%d, OutputCount:%d\n", pstModelHead->s32InputNum,
                    pstModelHead->s32OutputNum);
        s32Ret = E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;
        goto ERR_FREE_MODEL;
    }

    if (!_MI_IPU_TensorsInModel(pstCHN, pstModelHead->u32InputOffset, pstModelHead->s32InputNum)
        || !_MI_IPU_TensorsInModel(pstCHN, pstModelHead->u32OutputOffset, pstModelHead->s32OutputNum)
        || (u32ModelWithExtHeader
            && !_MI_IPU_ExtHeaderInModel(pstCHN, pstModelHead->u32YUV420_H_Pitch_Alignment, pstModelHead->s32InputNum)))
    {
        CamOsPrintf("tensor description is outside the model\n");
        s32Ret = E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;
        goto ERR_FREE_MODEL;
    }

#ifdef CHIP_IFORD
    s32Ret = _MI_IPU_AllocTensorShapes(pstCHN, pstModelHead);
    if (s32Ret != MI_SUCCESS)
        goto ERR_FREE_MODEL;

#endif
    pstTensorData = (SGS_Tensor_t *)((char *)pstModelHead + pstModelHead->u32InputOffset);
    pstCHN->stChnInOutDesc.u32InputTensorCount = pstModelHead->s32InputNum;
    for (i = 0; i < pstCHN->stChnInOutDesc.u32InputTensorCount; i++)
    {
        if ((MI_U32)pstTensorData[i].s32TensorDim > MI_IPU_MAX_TENSOR_DIM)
        {
            CamOsPrintf("Error: input tensor[%d] dimension %d exceeds limit\n", i, pstTensorData[i].s32TensorDim);
            s32Ret = E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;
            goto ERR_FREE_MODEL;
        }

        pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].eElmFormat = TensorType_Mapping_Format(pstTensorData[i].eTensorType);
        if (pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].eElmFormat == MI_IPU_FORMAT_U8)
            pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].eElmFormat =
                DDRType_Mapping_U8_Format(pstTensorData[i].eDDRType, u32ModelWithExtHeader);
        pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].u32InnerMostStride = pstTensorData[i].u32RootInnermostStride;
        pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].u32TensorDim = pstTensorData[i].s32TensorDim;
        pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].u32BufSize = 1;
        for (j = MI_IPU_MAX_TENSOR_DIM - pstTensorData[i].s32TensorDim, k = 0; j < MI_IPU_MAX_TENSOR_DIM; j++, k++)
        {
            pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].u32TensorShape[k] = pstTensorData[i].s32Tensorshape[j];
            pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].u32BufSize *= pstTensorData[i].s32Tensorshape[j];
        }
        pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].u32BufSize *=
            _MI_IPU_GetTensorUnitDataSize(pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].eElmFormat);
        pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].s32AlignedBufSize = pstTensorData[i].s32AlignedBufSize;
        snprintf((char *)str, sizeof(str), "input buffer[%d]", i);
        if (IPU_CHECK_SIZE(str, pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].s32AlignedBufSize, pReadCtx,
                           pstChnAttr->u64UserModelPhyAddr))
        {
            s32Ret = E_IPU_ERR_ILLEGAL_TENSOR_BUFFER_SIZE;
            goto ERR_FREE_MODEL;
        }

        k = pstTensorData[i].u32TensorNameLength < MAX_TENSOR_NAME_LEN - 1 ? pstTensorData[i].u32TensorNameLength
                                                                          : MAX_TENSOR_NAME_LEN - 1;
        memcpy(pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].name,
               (char *)pstCHN->pVirtualAddress + pstTensorData[i].u32TensorNameOffset, k);
        pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].name[k] = 0;

        if (pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].eElmFormat == MI_IPU_FORMAT_INT16)
        {
            pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].fScalar = pstTensorData[i].fScalar;
            pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].s64ZeroPoint = pstTensorData[i].s64ZeroPoint;
        }
        else
        {
            pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].fScalar = 1.0;
            pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].s64ZeroPoint = 0;
        }
        pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].bFp2s16 = pstTensorData[i].s32ExtFlag & 0x1;
        pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].bLayoutNCHW = (pstTensorData[i].s32ExtFlag >> 8) & 0x1;
    }

    pstTensorData = (SGS_Tensor_t *)((char *)pstCHN->pVirtualAddress + pstModelHead->u32OutputOffset);
    pstCHN->stChnInOutDesc.u32OutputTensorCount = pstModelHead->s32OutputNum;
    for (i = 0; i < pstCHN->stChnInOutDesc.u32OutputTensorCount; i++)
    {
        if ((MI_U32)pstTensorData[i].s32TensorDim > MI_IPU_MAX_TENSOR_DIM)
        {
            CamOsPrintf("Error: output tensor[%d] dimension %d exceeds limit\n", i, pstTensorData[i].s32TensorDim);
            s32Ret = E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;
            goto ERR_FREE_MODEL;
        }

        pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].eElmFormat = TensorType_Mapping_Format(pstTensorData[i].eTensorType);
        pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].u32InnerMostStride = pstTensorData[i].u32RootInnermostStride;
        pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].u32TensorDim = pstTensorData[i].s32TensorDim;
        pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].u32BufSize = 1;
        for (j = MI_IPU_MAX_TENSOR_DIM - pstTensorData[i].s32TensorDim, k = 0; j < MI_IPU_MAX_TENSOR_DIM; j++, k++)
        {
            pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].u32TensorShape[k] = pstTensorData[i].s32Tensorshape[j];
            pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].u32BufSize *= pstTensorData[i].s32Tensorshape[j];
        }
        pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].u32BufSize *=
            _MI_IPU_GetTensorUnitDataSize(pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].eElmFormat);
        pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].bFp32Out = (pstTensorData[i].s32ExtFlag >> 1) & 0x1;
        pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].s32AlignedBufSize = pstTensorData[i].s32AlignedBufSize;
#ifndef CHIP_IFADO
        if (pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].bFp32Out)
#else
        if (IPU_FP32_OUT(&pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i]))
#endif
        {
            pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].s32AlignedBufSize *= 2;
            pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].u32BufSize *= 2;
        }
        snprintf((char *)str, sizeof(str), "output buffer[%d]", i);
        if (IPU_CHECK_SIZE(str, pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].s32AlignedBufSize, pReadCtx,
                           pstChnAttr->u64UserModelPhyAddr))
        {
            s32Ret = E_IPU_ERR_ILLEGAL_TENSOR_BUFFER_SIZE;
            goto ERR_FREE_MODEL;
        }

        if (pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].eElmFormat == MI_IPU_FORMAT_INT16)
        {
            pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].fScalar = pstTensorData[i].fScalar;
            pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].s64ZeroPoint = pstTensorData[i].s64ZeroPoint;
        }
        else
        {
            pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].fScalar = 1.0;
            pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].s64ZeroPoint = 0;
        }
        k = pstTensorData[i].u32TensorNameLength < MAX_TENSOR_NAME_LEN - 1 ? pstTensorData[i].u32TensorNameLength
                                                                          : MAX_TENSOR_NAME_LEN - 1;
        memcpy(pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].name,
               (char *)pstCHN->pVirtualAddress + pstTensorData[i].u32TensorNameOffset, k);
        pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].name[k] = 0;
        pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].bLayoutNCHW = (pstTensorData[i].s32ExtFlag >> 8) & 0x1;
    }

    pstTensorData = (SGS_Tensor_t *)((char *)pstCHN->pVirtualAddress + pstModelHead->u32InputOffset);
    if (u32ModelWithExtHeader)
    {
        pstExtHead = (SGS_ImgHdrExt_t *)((char *)pstCHN->pVirtualAddress + pstModelHead->u32YUV420_H_Pitch_Alignment);
        pstInTensorAlignInfo =
            (SGS_InputTensorAlignInfo_t *)((char *)pstCHN->pVirtualAddress + pstExtHead->u32TensorWHAlignOffset);
        for (i = 0; i < pstCHN->stChnInOutDesc.u32InputTensorCount; i++)
            _MI_IPU_CalcTensorSize(pstTensorData[i].eDDRType, &pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i],
                                   &pstInTensorAlignInfo[i]);
#ifdef CHIP_IFADO

        s32Ret = _MI_IPU_UseExtHeader(&stModelInfo, pstExtHead);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsPrintf("Model imge efuse mismatch this platform\n");
            goto ERR_FREE_MODEL;
        }
#endif
    }
    else
    {
        for (i = 0; i < pstCHN->stChnInOutDesc.u32InputTensorCount; i++)
        {
            pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].u32RealBufSize =
                pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i].s32AlignedBufSize;
            _MI_IPU_ParseWHAlignWithoutExtHeader(pstTensorData[i].eDDRType, &pstCHN->stChnInOutDesc.astMI_InputTensorShapes[i],
                                                 pstModelHead);
        }
    }

    for (i = 0; i < pstCHN->stChnInOutDesc.u32OutputTensorCount; i++)
    {
        for (j = 0, k = 1; j < pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].u32TensorDim; j++)
            k *= pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].u32TensorShape[j];
        pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].u32RealBufSize =
            k * _MI_IPU_GetTensorUnitDataSize(pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[i].eElmFormat);
    }

    if (stModelInfo.u8IpuAffinity == 0)
        CamOsPrintf("[channel %u] !!!error: ipu affinity is zero\n", pstCHN->u32ChnId);

    if (pstCHN->stChnInOutDesc.u32InputTensorCount == 0 || pstCHN->stChnInOutDesc.u32OutputTensorCount == 0)
    {
        CamOsPrintf("errors in InputTensorCount or OutputTensorCount\n");
        s32Ret = E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;
        goto ERR_FREE_MODEL;
    }

    if (pstChnAttr->u64UserModelPhyAddr == 0)
        MI_SYS_FlushInvCache(pstCHN->pVirtualAddress, pstCHN->modelFileSize);

    stModelInfo.u32UserModelAddr = pstChnAttr->u64UserModelPhyAddr >> IPU_PHY_ADDR_SHIFT;

    s32Ret = _MI_IPU_CreateCHN(&stModelInfo);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to create channel%u\n", u32ChnId);
        goto ERR_FREE_MODEL;
    }

    if (pstCHN->u8Classic)
    {
        _MI_IPU_GetPrivatePool(pstCHN, pstChnAttr);

        pvPool = &pstCHN->privateInputPool;
        memset(pvPool, 0, sizeof(MI_IPU_PrivatePool_t));
        s32Ret = _MI_IPU_AllocPrivateBuffer(pstCHN, pvPool, pstChnAttr->u32InputBufDepth * pstChnAttr->u32BatchMax, FALSE);
        if (s32Ret != MI_SUCCESS)
            goto ERR_FREE_INPUT;

        pvPool = &pstCHN->privateOutputPool;
        memset(pvPool, 0, sizeof(MI_IPU_PrivatePool_t));
        s32Ret = _MI_IPU_AllocPrivateBuffer(pstCHN, pvPool, pstChnAttr->u32OutputBufDepth * pstChnAttr->u32BatchMax, TRUE);
        if (s32Ret != MI_SUCCESS)
            goto ERR_FREE_OUTPUT;

        pstCHN->u32InputBufDepth = pstChnAttr->u32InputBufDepth;
        pstCHN->u32OutputBufDepth = pstChnAttr->u32OutputBufDepth;
        pstCHN->u32BatchMax = pstChnAttr->u32BatchMax;
    }
    else if (pstChnAttr->u32InputBufDepth || pstChnAttr->u32OutputBufDepth)
    {
        CamOsPrintf("mi ipu won't allocate input/output buffer for customized model\n");
    }

    CamOsMutexInit(&pstCHN->inputBufferLock);
    CamOsMutexInit(&pstCHN->outputBufferLock);

    *ptChnId = u32ChnId;

    if (pstChnAttr->u64UserModelPhyAddr == 0)
        MI_SYS_Munmap(pstCHN->pVirtualAddress, pstCHN->modelFileSize);
    else
        MI_SYS_Munmap(pModelVirAddr_AlignDown,
                      pstCHN->modelFileSize + pstChnAttr->u64UserModelPhyAddr - u64ModelPhyAddr_AlignDown);
    pstCHN->u64UserModelPhyAddr = pstChnAttr->u64UserModelPhyAddr;

    IPU_PRINT(MI_DBG_API, "client [%d] Create IPU channel %u\n", _MI_IPU_GetPid(), u32ChnId);

    return s32Ret;

ERR_FREE_OUTPUT:
    pvPool = &pstCHN->privateOutputPool;
    _MI_IPU_FreePrivateBuffer(pstCHN, pvPool, pstChnAttr->u32OutputBufDepth * pstChnAttr->u32BatchMax, TRUE);
ERR_FREE_INPUT:
    pvPool = &pstCHN->privateInputPool;
    _MI_IPU_FreePrivateBuffer(pstCHN, pvPool, pstChnAttr->u32InputBufDepth * pstChnAttr->u32BatchMax, FALSE);
    _MI_IPU_PutPrivatePool(pstCHN);
    s32Ret = E_IPU_ERR_NOBUF;
    _MI_IPU_DestroyCHN(u32ChnId);
ERR_FREE_MODEL:
#ifdef CHIP_IFORD
    _MI_IPU_FreeTensorShapes(pstCHN);
#endif
    if (pstCHN->u64IpuFwPhyAddrExt)
        _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pstCHN->u64IpuFwPhyAddrExt);

    if (pstChnAttr->u64UserModelPhyAddr == 0)
    {
#ifdef CHIP_IFADO
        MI_SYS_FlushInvCache(pstCHN->pVirtualAddress, pstCHN->modelFileSize);
#endif
        MI_SYS_Munmap(pstCHN->pVirtualAddress, pstCHN->modelFileSize);
    }
    else
        MI_SYS_Munmap(pModelVirAddr_AlignDown,
                      pstCHN->modelFileSize + pstChnAttr->u64UserModelPhyAddr - u64ModelPhyAddr_AlignDown);
    if (pstChnAttr->u64UserModelPhyAddr == 0)
        _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pstCHN->phyAddrModel);

    CamOsMemRelease(g_pstCHN[u32ChnId]);
    g_pstCHN[u32ChnId] = NULL;
    _MI_IPU_PutChannelId(&u32ChnId);

    return s32Ret;
}

static inline MI_S32 MI_IPU_DestroyCHNWrap(MI_IPU_CHN u32ChnId)
{
    MI_U32 u32DevId;
    MI_U32 u32TotalRef = 0;
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_Dev_t *pstDev = &g_stDev;
#ifdef CHIP_IFORD
    MI_S32 s32Ret;
#endif

    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
        u32TotalRef += pstDev->as32RefCnt[u32DevId];
    if (u32TotalRef == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    CamOsMutexDestroy(&pstCHN->inputBufferLock);
    CamOsMutexDestroy(&pstCHN->outputBufferLock);

    if (pstCHN->u8Classic)
    {
        _MI_IPU_FreePrivateBuffer(pstCHN, &pstCHN->privateOutputPool, pstCHN->u32OutputBufDepth * pstCHN->u32BatchMax, TRUE);
        _MI_IPU_FreePrivateBuffer(pstCHN, &pstCHN->privateInputPool, pstCHN->u32InputBufDepth * pstCHN->u32BatchMax, FALSE);
        _MI_IPU_PutPrivatePool(pstCHN);
    }

#ifndef CHIP_IFORD
    _MI_IPU_DestroyCHN(u32ChnId);
#else
    s32Ret = _MI_IPU_DestroyCHN(u32ChnId);
    _MI_IPU_FreeTensorShapes(pstCHN);
    if (s32Ret == IPU_CHN_STILL_SHARED)
        goto FREE_CHN;
#endif

    if (pstCHN->u64IpuFwPhyAddrExt)
        _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pstCHN->u64IpuFwPhyAddrExt);

    if (pstCHN->u64UserModelPhyAddr == 0)
        _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pstCHN->phyAddrModel);

#ifdef CHIP_IFORD
FREE_CHN:
    if (pstCHN->pstCHNShare)
        CamOsMemRelease(pstCHN->pstCHNShare);
#endif
    CamOsMemRelease(g_pstCHN[u32ChnId]);
    g_pstCHN[u32ChnId] = NULL;

#ifndef CHIP_IFORD
    MI_S32 s32Ret = _MI_IPU_PutChannelId(&u32ChnId);
#else
    if (s32Ret != IPU_CHN_STILL_SHARED)
        s32Ret = _MI_IPU_PutChannelId(&u32ChnId);
#endif

    IPU_PRINT(MI_DBG_API, "client [%d] Destroy IPU channel %u\n", _MI_IPU_GetPid(), u32ChnId);

    return s32Ret;
}

static inline MI_S32 MI_IPU_CreateCHNExt(MI_IPU_CHN *ptChnId, MI_IPU_ChnAttrInternal_t *pstChnAttr, SerializedReadFunc pReadFunc,
                                         char *pReadCtx)
{
    MI_S32 s32Ret;

    CamOsMutexLock(&g_stDev.CHNLock);
    s32Ret = MI_IPU_CreateCHNWrap(ptChnId, pstChnAttr, pReadFunc, pReadCtx);
    CamOsMutexUnlock(&g_stDev.CHNLock);

    return s32Ret;
}

MI_S32 MI_IPU_CreateCHN(MI_IPU_CHN *ptChnId, MI_IPUChnAttr_t *pstChnAttr, SerializedReadFunc pReadFunc, char *pReadCtx)
{
    MI_IPU_ChnAttrInternal_t stChnAttrInternal;

    if (pstChnAttr == NULL)
    {
        CamOsPrintf("Error: pstChnAttr is NULL\n");
        return -1;
    }
    if (pstChnAttr->u32BatchMax == 0)
        pstChnAttr->u32BatchMax = 1;

    stChnAttrInternal.u32SubNetId = pstChnAttr->u32SubNetId;
    stChnAttrInternal.u32OutputBufDepth = pstChnAttr->u32OutputBufDepth;
    stChnAttrInternal.u32InputBufDepth = pstChnAttr->u32InputBufDepth;
    stChnAttrInternal.u32BatchMax = pstChnAttr->u32BatchMax;
    stChnAttrInternal.u32IpuAffinity = 0;
    stChnAttrInternal.u64UserModelPhyAddr = 0;

    return MI_IPU_CreateCHNExt(ptChnId, &stChnAttrInternal, pReadFunc, pReadCtx);
}

MI_S32 MI_IPU_CreateCHNWithUserMem(MI_IPU_CHN *ptChnId, MI_IPUChnAttr_t *pstChnAttr, MI_PHY u64ModelPA)
{
    MI_IPU_ChnAttrInternal_t stChnAttrInternal;

    if (pstChnAttr == NULL)
    {
        CamOsPrintf("Error: pstChnAttr is NULL\n");
        return -1;
    }
    if (u64ModelPA == 0)
    {
        CamOsPrintf("Error: u64ModelPA is 0\n");
        return -1;
    }
    if (u64ModelPA & (IPU_PHY_ADDR_ALIGNMENT - 1))
    {
        CamOsPrintf("Error: Model user mem phy addr not %d bytes aligned: 0x%llX\n", IPU_PHY_ADDR_ALIGNMENT, u64ModelPA);
        return E_IPU_ERR_BAD_PHY_ADDR_ALIGNMENT;
    }
    if (pstChnAttr->u32BatchMax == 0)
        pstChnAttr->u32BatchMax = 1;

    stChnAttrInternal.u32SubNetId = pstChnAttr->u32SubNetId;
    stChnAttrInternal.u32OutputBufDepth = pstChnAttr->u32OutputBufDepth;
    stChnAttrInternal.u32InputBufDepth = pstChnAttr->u32InputBufDepth;
    stChnAttrInternal.u32BatchMax = pstChnAttr->u32BatchMax;
    stChnAttrInternal.u32IpuAffinity = 0;
    stChnAttrInternal.u64UserModelPhyAddr = u64ModelPA;

    return MI_IPU_CreateCHNExt(ptChnId, &stChnAttrInternal, NULL, NULL);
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
    MI_S32 port;
    MI_U32 u32DevId;
    MI_U32 u32TotalRef = 0;
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_Dev_t *pstDev = &g_stDev;

    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
        u32TotalRef += pstDev->as32RefCnt[u32DevId];
    if (u32TotalRef == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    if (pstCHN->stChnInOutDesc.u32InputTensorCount > MI_IPU_MAX_INPUT_TENSOR_CNT
        || pstCHN->stChnInOutDesc.u32OutputTensorCount > MI_IPU_MAX_OUTPUT_TENSOR_CNT)
    {
        CamOsPrintf("tensor description is ERROR!!!InputCount:%d, OutputCount:%d\n", pstCHN->stChnInOutDesc.u32InputTensorCount,
                    pstCHN->stChnInOutDesc.u32OutputTensorCount);
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;
    }

    memset(pstDesc, 0, sizeof(MI_IPU_SubNet_InputOutputDesc_t));
    pstDesc->u32InputTensorCount = pstCHN->stChnInOutDesc.u32InputTensorCount;
    pstDesc->u32OutputTensorCount = pstCHN->stChnInOutDesc.u32OutputTensorCount;
    for (port = 0; port < pstDesc->u32InputTensorCount; port++)
    {
        if (pstCHN->stChnInOutDesc.astMI_InputTensorShapes[port].eElmFormat == MI_IPU_FORMAT_INT16
            && pstCHN->stChnInOutDesc.astMI_InputTensorShapes[port].bFp2s16)
        {
            pstDesc->astMI_InputTensorDescs[port].eElmFormat = MI_IPU_FORMAT_FP32;
            pstDesc->astMI_InputTensorDescs[port].fScalar = 1.0;
            pstDesc->astMI_InputTensorDescs[port].s64ZeroPoint = 0;
        }
        else
        {
            pstDesc->astMI_InputTensorDescs[port].eElmFormat = pstCHN->stChnInOutDesc.astMI_InputTensorShapes[port].eElmFormat;
            pstDesc->astMI_InputTensorDescs[port].fScalar = pstCHN->stChnInOutDesc.astMI_InputTensorShapes[port].fScalar;
            pstDesc->astMI_InputTensorDescs[port].s64ZeroPoint =
                pstCHN->stChnInOutDesc.astMI_InputTensorShapes[port].s64ZeroPoint;
        }
        pstDesc->astMI_InputTensorDescs[port].u32InnerMostStride =
            pstCHN->stChnInOutDesc.astMI_InputTensorShapes[port].u32InnerMostStride;
        pstDesc->astMI_InputTensorDescs[port].u32TensorDim = pstCHN->stChnInOutDesc.astMI_InputTensorShapes[port].u32TensorDim;
        memcpy(pstDesc->astMI_InputTensorDescs[port].u32TensorShape,
               pstCHN->stChnInOutDesc.astMI_InputTensorShapes[port].u32TensorShape,
               sizeof(pstDesc->astMI_InputTensorDescs[port].u32TensorShape));
        strcpy(pstDesc->astMI_InputTensorDescs[port].name,
               (char *)pstCHN->stChnInOutDesc.astMI_InputTensorShapes[port].name);
        pstDesc->astMI_InputTensorDescs[port].s32AlignedBufSize =
            pstCHN->stChnInOutDesc.astMI_InputTensorShapes[port].s32AlignedBufSize;
        pstDesc->astMI_InputTensorDescs[port].u32BufSize = pstCHN->stChnInOutDesc.astMI_InputTensorShapes[port].u32RealBufSize;
        pstDesc->astMI_InputTensorDescs[port].u32InputWidthAlignment =
            pstCHN->stChnInOutDesc.astMI_InputTensorShapes[port].u32InputWidthAlignment;
        pstDesc->astMI_InputTensorDescs[port].u32InputHeightAlignment =
            pstCHN->stChnInOutDesc.astMI_InputTensorShapes[port].u32InputHeightAlignment;
        pstDesc->astMI_InputTensorDescs[port].eLayoutType = pstCHN->stChnInOutDesc.astMI_InputTensorShapes[port].bLayoutNCHW
                                                                ? E_IPU_LAYOUT_TYPE_NCHW
                                                                : E_IPU_LAYOUT_TYPE_NHWC;
    }

    for (port = 0; port < pstDesc->u32OutputTensorCount; port++)
    {
        if (pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[port].eElmFormat == MI_IPU_FORMAT_INT16
            && pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[port].bFp32Out)
        {
            pstDesc->astMI_OutputTensorDescs[port].eElmFormat = MI_IPU_FORMAT_FP32;
            pstDesc->astMI_OutputTensorDescs[port].u32InnerMostStride =
                pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[port].u32InnerMostStride * 2;
            pstDesc->astMI_OutputTensorDescs[port].fScalar = 1.0;
            pstDesc->astMI_OutputTensorDescs[port].s64ZeroPoint = 0;
        }
        else
        {
            pstDesc->astMI_OutputTensorDescs[port].eElmFormat = pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[port].eElmFormat;
            pstDesc->astMI_OutputTensorDescs[port].u32InnerMostStride =
                pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[port].u32InnerMostStride;
            pstDesc->astMI_OutputTensorDescs[port].fScalar = pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[port].fScalar;
            pstDesc->astMI_OutputTensorDescs[port].s64ZeroPoint =
                pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[port].s64ZeroPoint;
        }
        pstDesc->astMI_OutputTensorDescs[port].s32AlignedBufSize =
            pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[port].s32AlignedBufSize;
        pstDesc->astMI_OutputTensorDescs[port].u32TensorDim = pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[port].u32TensorDim;
        memcpy(pstDesc->astMI_OutputTensorDescs[port].u32TensorShape,
               pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[port].u32TensorShape,
               sizeof(pstDesc->astMI_OutputTensorDescs[port].u32TensorShape));
        strcpy(pstDesc->astMI_OutputTensorDescs[port].name,
               (char *)pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[port].name);
        pstDesc->astMI_OutputTensorDescs[port].u32BufSize = pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[port].u32RealBufSize;
        pstDesc->astMI_OutputTensorDescs[port].u32InputWidthAlignment = 1;
        pstDesc->astMI_OutputTensorDescs[port].u32InputHeightAlignment = 1;
        pstDesc->astMI_OutputTensorDescs[port].eLayoutType = pstCHN->stChnInOutDesc.astMI_OutputTensorShapes[port].bLayoutNCHW
                                                                 ? E_IPU_LAYOUT_TYPE_NCHW
                                                                 : E_IPU_LAYOUT_TYPE_NHWC;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_IPU_GetBuffer(MI_IPU_CHN_t *pstCHN, MI_IPU_PrivatePool_t *pvPool,
                                       MI_IPU_TensorVector_t *pstInputTensorVector, MI_BOOL InOut)
{
    MI_U32 depth, port, portCount;

    if (InOut == FALSE)
        portCount = pstCHN->stChnInOutDesc.u32InputTensorCount;
    else
        portCount = pstCHN->stChnInOutDesc.u32OutputTensorCount;

    if (pvPool->u32TotalAvailable == 0)
    {
        CamOsPrintf("no avaiable %s buffers, need 1 but 0 left\n", InOut ? "output" : "input");
        return E_IPU_ERR_NOBUF;
    }

    for (depth = 0; depth < pvPool->u32TotalDepth; depth++)
    {
        if (pvPool->pbAvailable[depth] == TRUE)
        {
            pvPool->pbAvailable[depth] = FALSE;
            pvPool->u32TotalAvailable--;

            pstInputTensorVector->u32TensorCount = portCount;
            for (port = 0; port < portCount; port++)
            {
                pstInputTensorVector->astArrayTensors[port].ptTensorData[0] =
                    pvPool->pstTensorBuffer[depth * portCount + port].pVirAddr;
                pstInputTensorVector->astArrayTensors[port].phyTensorAddr[0] =
                    pvPool->pstTensorBuffer[depth * portCount + port].u64PhyAddr;
            }
            return MI_SUCCESS;
        }
    }

    CamOsPrintf("unexpect error when get %s buffer\n", InOut ? "output" : "input");
    return E_IPU_ERR_NOBUF;
}

static inline MI_S32 _MI_IPU_PutBuffer(MI_IPU_CHN_t *pstCHN, MI_IPU_PrivatePool_t *pvPool,
                                       MI_IPU_TensorVector_t *pstInputTensorVector, MI_BOOL InOut)
{
    MI_U32 port, portCount, depth;

    if (InOut == FALSE)
        portCount = pstCHN->stChnInOutDesc.u32InputTensorCount;
    else
        portCount = pstCHN->stChnInOutDesc.u32OutputTensorCount;

    for (depth = 0; depth < pvPool->u32TotalDepth; depth++)
    {
        for (port = 0; port < portCount; port++)
        {
            if (pstInputTensorVector->astArrayTensors[port].phyTensorAddr[0]
                != pvPool->pstTensorBuffer[depth * portCount + port].u64PhyAddr)
                break;
        }

        if (port == portCount)
        {
            if (pvPool->pbAvailable[depth] == TRUE)
            {
                return MI_SUCCESS;
            }
            else
            {
                pvPool->u32TotalAvailable++;
                pvPool->pbAvailable[depth] = TRUE;
                return MI_SUCCESS;
            }
        }
    }

    CamOsPrintf("the address is illegal\n");
    return E_IPU_ERR_BADADDR;
}

static MI_S32 _MI_IPU_GetBuffer2(MI_IPU_CHN_t *pstCHN, MI_IPU_PrivatePool_t *pvPool, MI_IPU_BatchInvokeParam_t *pstInvokeParam,
                                 MI_BOOL InOut)
{
    MI_U32 depth, port, portCount;
    MI_U32 count = 0;
    MI_U32 i, base;

    if (InOut == FALSE)
    {
        portCount = pstCHN->stChnInOutDesc.u32InputTensorCount;
        base = 0;
    }
    else
    {
        portCount = pstCHN->stChnInOutDesc.u32OutputTensorCount;
        base = pstCHN->stChnInOutDesc.u32InputTensorCount * pstInvokeParam->u32BatchN;
    }

    if (pvPool->u32TotalAvailable < pstInvokeParam->u32BatchN)
    {
        CamOsPrintf("no avaiable %s buffers, need %u but %u left\n", InOut ? "output" : "input", pstInvokeParam->u32BatchN,
                    pvPool->u32TotalAvailable);
        return E_IPU_ERR_NOBUF;
    }

    for (depth = 0; depth < pvPool->u32TotalDepth; depth++)
    {
        if (pvPool->pbAvailable[depth] == TRUE)
        {
            pvPool->pbAvailable[depth] = FALSE;
            pvPool->u32TotalAvailable--;

            for (port = 0; port < portCount; port++)
            {
                pstInvokeParam->astArrayTensors[base + count * portCount + port].ptTensorData[0] =
                    pvPool->pstTensorBuffer[depth * portCount + port].pVirAddr;
                pstInvokeParam->astArrayTensors[base + count * portCount + port].phyTensorAddr[0] =
                    pvPool->pstTensorBuffer[depth * portCount + port].u64PhyAddr;
            }
            count++;
            if (count == pstInvokeParam->u32BatchN)
                return MI_SUCCESS;
        }
    }

    for (i = 0; i < count; i++)
    {
        for (depth = 0; depth < pvPool->u32TotalDepth; depth++)
        {
            if (pvPool->pstTensorBuffer[depth * portCount].u64PhyAddr
                == pstInvokeParam->astArrayTensors[base + i * portCount].phyTensorAddr[0])
            {
                pvPool->u32TotalAvailable++;
                pvPool->pbAvailable[depth] = TRUE;
            }
        }
    }

    CamOsPrintf("unexpect error when get %s buffer\n", InOut ? "output" : "input");
    return E_IPU_ERR_NOBUF;
}

static MI_S32 _MI_IPU_PutBuffer2(MI_IPU_CHN_t *pstCHN, MI_IPU_PrivatePool_t *pvPool, MI_IPU_BatchInvokeParam_t *pstInvokeParam,
                                 MI_BOOL InOut)
{
    MI_U32 depth, port, portCount;
    MI_U32 count = 0;
    MI_U32 base;
    MI_U32 equal;
    MI_U32 au32Rec[MI_IPU_MAX_BATCH_TENSOR_CNT];

    memset(au32Rec, 0, sizeof(au32Rec));

    if (InOut == FALSE)
    {
        portCount = pstCHN->stChnInOutDesc.u32InputTensorCount;
        base = 0;
    }
    else
    {
        portCount = pstCHN->stChnInOutDesc.u32OutputTensorCount;
        base = pstCHN->stChnInOutDesc.u32InputTensorCount * pstInvokeParam->u32BatchN;
    }

    for (depth = 0; depth < pvPool->u32TotalDepth; depth++)
    {
        equal = 0;
        for (port = 0; port < portCount; port++)
        {
            if (pstInvokeParam->astArrayTensors[base + count * portCount + port].phyTensorAddr[0]
                != pvPool->pstTensorBuffer[depth * portCount + port].u64PhyAddr)
                break;
            equal = 1;
        }

        if (port == portCount)
        {
            au32Rec[count++] = depth;
        }
        else if (equal)
        {
            CamOsPrintf("part of %s buffer address is wrong, offse=%u, port=%u\n, addr=%llx\n", InOut ? "output" : "input",
                        count, port, pstInvokeParam->astArrayTensors[base + count * portCount + port].phyTensorAddr[0]);
            break;
        }
    }

    if (count == pstInvokeParam->u32BatchN)
    {
        for (depth = 0; depth < count; depth++)
        {
            if (pvPool->pbAvailable[au32Rec[depth]] == TRUE)
            {
                CamOsPrintf("Error: put %s buffer, depth%u already free\n", InOut ? "output" : "input", depth);
                return E_IPU_ERR_BADADDR;
            }
        }
        for (depth = 0; depth < count; depth++)
        {
            pvPool->pbAvailable[au32Rec[depth]] = TRUE;
            pvPool->u32TotalAvailable++;
        }
        return MI_SUCCESS;
    }
    else
    {
        return E_IPU_ERR_BADADDR;
    }
}

MI_S32 MI_IPU_GetInputTensors(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector)
{
    MI_S32 ret;
    MI_IPU_CHN_t *pstCHN;
    MI_U32 u32DevId;
    MI_U32 u32TotalRef = 0;
    MI_IPU_Dev_t *pstDev = &g_stDev;
#ifdef CHIP_IFORD
    MI_SYS_RunEnv_e eRunEnv;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return E_IPU_ERR_FAILED;
#endif

    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
        u32TotalRef += pstDev->as32RefCnt[u32DevId];
    if (u32TotalRef == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

#ifdef CHIP_IFORD
    if (eRunEnv == E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE && pstCHN->bDupChn)
        return _MI_IPU_SyncInterProcessTensors(pstCHN, pstInputTensorVector, E_INTER_PROCESS_INPUT_TENSORS, E_INTER_PROCESS_GET_TENSORS);

#endif
    CamOsMutexLock(&pstCHN->inputBufferLock);
    ret = _MI_IPU_GetBuffer(pstCHN, &pstCHN->privateInputPool, pstInputTensorVector, FALSE);
    CamOsMutexUnlock(&pstCHN->inputBufferLock);

    return ret;
}

MI_S32 MI_IPU_PutInputTensors(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector)
{
    MI_S32 ret;
    MI_IPU_CHN_t *pstCHN;
    MI_U32 u32DevId;
    MI_U32 u32TotalRef = 0;
    MI_IPU_Dev_t *pstDev = &g_stDev;
#ifdef CHIP_IFORD
    MI_SYS_RunEnv_e eRunEnv;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return E_IPU_ERR_FAILED;
#endif

    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
        u32TotalRef += pstDev->as32RefCnt[u32DevId];
    if (u32TotalRef == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

#ifdef CHIP_IFORD
    if (eRunEnv == E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE && pstCHN->bDupChn)
        return _MI_IPU_SyncInterProcessTensors(pstCHN, pstInputTensorVector, E_INTER_PROCESS_INPUT_TENSORS, E_INTER_PROCESS_PUT_TENSORS);

#endif
    CamOsMutexLock(&pstCHN->inputBufferLock);
    ret = _MI_IPU_PutBuffer(pstCHN, &pstCHN->privateInputPool, pstInputTensorVector, FALSE);
    CamOsMutexUnlock(&pstCHN->inputBufferLock);

    return ret;
}

MI_S32 MI_IPU_GetOutputTensors(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector)
{
    MI_S32 ret;
    MI_IPU_CHN_t *pstCHN;
    MI_U32 u32DevId;
    MI_U32 u32TotalRef = 0;
    MI_IPU_Dev_t *pstDev = &g_stDev;
#ifdef CHIP_IFORD
    MI_SYS_RunEnv_e eRunEnv;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return E_IPU_ERR_FAILED;
#endif

    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
        u32TotalRef += pstDev->as32RefCnt[u32DevId];
    if (u32TotalRef == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

#ifdef CHIP_IFORD
    if (eRunEnv == E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE && pstCHN->bDupChn)
        return _MI_IPU_SyncInterProcessTensors(pstCHN, pstInputTensorVector, E_INTER_PROCESS_OUTPUT_TENSORS, E_INTER_PROCESS_GET_TENSORS);

#endif
    CamOsMutexLock(&pstCHN->outputBufferLock);
    ret = _MI_IPU_GetBuffer(pstCHN, &pstCHN->privateOutputPool, pstInputTensorVector, TRUE);
    CamOsMutexUnlock(&pstCHN->outputBufferLock);

    return ret;
}

MI_S32 MI_IPU_PutOutputTensors(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector)
{
    MI_S32 ret;
    MI_IPU_CHN_t *pstCHN;
    MI_U32 u32DevId;
    MI_U32 u32TotalRef = 0;
    MI_IPU_Dev_t *pstDev = &g_stDev;
#ifdef CHIP_IFORD
    MI_SYS_RunEnv_e eRunEnv;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return E_IPU_ERR_FAILED;
#endif

    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
        u32TotalRef += pstDev->as32RefCnt[u32DevId];
    if (u32TotalRef == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

#ifdef CHIP_IFORD
    if (eRunEnv == E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE && pstCHN->bDupChn)
        return _MI_IPU_SyncInterProcessTensors(pstCHN, pstInputTensorVector, E_INTER_PROCESS_OUTPUT_TENSORS, E_INTER_PROCESS_PUT_TENSORS);

#endif
    CamOsMutexLock(&pstCHN->outputBufferLock);
    ret = _MI_IPU_PutBuffer(pstCHN, &pstCHN->privateOutputPool, pstInputTensorVector, TRUE);
    CamOsMutexUnlock(&pstCHN->outputBufferLock);

    return ret;
}

static MI_S32 _MI_IPU_InvokeExt(MI_IPU_Tensor_t *pstInTensor, MI_IPU_Tensor_t *pstOutTensor, MI_IPU_InOutTensorVector_t *pstVector)
{
    MI_U32 port, index;
    MI_U32 u32Core;
    MI_S32 s32Ret, s32ResetVal;
    MI_S32 nhwc[MI_IPU_MAX_INPUT_TENSOR_CNT] = {0};
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_SubNet_InputOutputDescInternal_t *pstDesc;
    float recip[MI_IPU_MAX_INPUT_TENSOR_CNT] = {0};
    MI_U32 au32Size[MI_IPU_MAX_INPUT_TENSOR_CNT] = {0};
    MI_U32 u32DevId;
    MI_U32 u32TotalRef = 0;
    MI_IPU_Dev_t *pstDev = &g_stDev;
    MI_U32 u32Piece;
    void *pModelVirAddr;
    MI_S32 s32Tmp;
    MI_S32 i;
    MI_U32 u32Hash[8];
    MI_U32 u32ModelXorVal;
    MI_U64 u64ModelPhyAddr_AlignDown;
    void *pModelVirAddr_AlignDown = NULL;
    MI_U32 u32VarAffinity = 0;

    if (pstVector->s32TaskPrio < IPU_TASK_PRIO_MIN || pstVector->s32TaskPrio > IPU_TASK_PRIO_MAX)
    {
        CamOsPrintf("Error: priority(%d) is out of boundary, valid range: [%d, %d]\n", pstVector->s32TaskPrio, IPU_TASK_PRIO_MIN,
                    IPU_TASK_PRIO_MAX);
        return E_IPU_ERR_INVALID_TASK_PRIORITY;
    }

    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
        u32TotalRef += pstDev->as32RefCnt[u32DevId];
    if (u32TotalRef == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(pstVector->u32Chn);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;
    pstDesc = &pstCHN->stChnInOutDesc;

    pstVector->u32IpuAffinity = IPU_ALL_CORES;

    if (pstVector->u32VariableSize)
    {
        if (pstVector->u32VariableSize < pstCHN->u32VariableSize)
        {
            CamOsPrintf("user's variable buffer size(%u) is small than model's need(%u)\n", pstVector->u32VariableSize,
                        pstCHN->u32VariableSize);
            return E_IPU_ERR_ILLEGAL_TENSOR_BUFFER_SIZE;
        }
    }
    else
    {
        for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
        {
            for (i = 0; i < MI_IPU_MAX_VARIABLE_GROUP; i++)
            {
                if (pstDev->astVariableSizeInfo[i].as32VariableRefCnt[u32DevId] > 0
                    && pstDev->astVariableSizeInfo[i].au32MaxVariableBufSize[u32DevId] >= pstCHN->u32VariableSize)
                    u32VarAffinity |= 1 << u32DevId;
            }
        }
        if (u32VarAffinity == 0)
        {
            CamOsPrintf("device variable buffer size is small than model's need(%u)\n", pstCHN->u32VariableSize);
            for (u32Core = 0; u32Core < MI_IPU_MAX_DEV_NUM; u32Core++)
            {
                if (pstVector->u32IpuAffinity & (1 << u32Core))
                {
                    CamOsPrintf("core%u: ", u32Core);
                    for (i = 0; i < MI_IPU_MAX_VARIABLE_GROUP; i++)
                    {
                        if (pstDev->astVariableSizeInfo[i].as32VariableRefCnt[u32Core] > 0)
                            CamOsPrintf("group%d(%u) ", i, pstDev->astVariableSizeInfo[i].au32MaxVariableBufSize[u32Core]);
                    }
                    CamOsPrintf("\n");
                }
            }
            return E_IPU_ERR_ILLEGAL_TENSOR_BUFFER_SIZE;
        }
        pstVector->u32VariableAddr = 0;
        pstVector->u32VariableSize = 0;
    }

    if (pstVector->u32BatchN == 0)
    {
        CamOsPrintf("unexpected error: batch number is 0\n");
        return E_IPU_ERR_INVALID_BATCH_NUM;
    }
    u32Piece = pstVector->u32BatchN;
    if (pstCHN->u8Classic)
        u32Piece = 1;

    for (port = 0; port < pstVector->u32TotalInputTensors; port++)
    {
        index = port % pstDesc->u32InputTensorCount;
        if (pstDesc->astMI_InputTensorShapes[index].bFp2s16
            && pstDesc->astMI_InputTensorShapes[index].eElmFormat == MI_IPU_FORMAT_INT16)
        {
            if (port < pstDesc->u32InputTensorCount)
            {
                nhwc[index] = pstDesc->astMI_InputTensorShapes[index].u32BufSize / sizeof(short);
                au32Size[index] = pstDesc->astMI_InputTensorShapes[index].u32BufSize * u32Piece;
                recip[index] = 1.0f / pstDesc->astMI_InputTensorShapes[index].fScalar;
            }
            float_to_int16_with_neon(pstInTensor[port].ptTensorData[0], nhwc[index] * u32Piece, pstInTensor[port].ptTensorData[0],
                                     recip[index]);
        }
    }

    for (port = 0; port < pstVector->u32TotalInputTensors; port++)
    {
        index = port % pstDesc->u32InputTensorCount;
        if (pstDesc->astMI_InputTensorShapes[index].bFp2s16
            && pstDesc->astMI_InputTensorShapes[index].eElmFormat == MI_IPU_FORMAT_INT16)
#ifndef CHIP_IFADO
            MI_SYS_FlushInvCache(pstInTensor[port].ptTensorData[0], au32Size[index]);
#else
            MI_SYS_FlushInvCache(pstInTensor[port].ptTensorData[0], IPU_FLUSH_SIZE(au32Size[index]));
        pstVector->pstArrayTensors[port].u32TensorSize = pstDesc->astMI_InputTensorShapes[index].s32AlignedBufSize;
#endif
    }

    for (port = 0; port < pstVector->u32TotalOutputTensors; port++)
    {
        index = port % pstDesc->u32OutputTensorCount;
#ifndef CHIP_IFADO
        MI_SYS_FlushInvCache(pstOutTensor[port].ptTensorData[0], pstDesc->astMI_OutputTensorShapes[index].u32BufSize * u32Piece);
#else
        MI_SYS_FlushInvCache(pstOutTensor[port].ptTensorData[0],
                             IPU_FLUSH_SIZE(pstDesc->astMI_OutputTensorShapes[index].u32BufSize * u32Piece));
        pstVector->pstArrayTensors[pstVector->u32TotalInputTensors + port].u32TensorSize =
            pstDesc->astMI_OutputTensorShapes[index].s32AlignedBufSize;
#endif
    }

    s32Ret = _MI_IPU_Invoke(pstVector);
    if (s32Ret == E_IPU_ERR_SYS_TIMEOUT)
    {
        u64ModelPhyAddr_AlignDown = IPU_ALIGN_DOWN(pstCHN->phyAddrModel, IPU_PAGE_SIZE);
        s32Tmp = MI_SYS_Mmap(u64ModelPhyAddr_AlignDown,
                             pstCHN->modelFileSize + pstCHN->phyAddrModel - u64ModelPhyAddr_AlignDown, &pModelVirAddr_AlignDown,
                             TRUE);
        if (s32Tmp != MI_SUCCESS)
        {
            CamOsPrintf("fail to mmap channel %u model when check sha256/xor\n", pstCHN->u32ChnId);
        }
        else
        {
            pModelVirAddr = (char *)pModelVirAddr_AlignDown + (pstCHN->phyAddrModel - u64ModelPhyAddr_AlignDown);
            if (!pstCHN->bUseXor)
            {
                GenImgSha256ByContiguousMemory((sgs_img_hdr *)pModelVirAddr, u32Hash);
                for (i = 0; i < 8; i++)
                {
                    if (pstCHN->u32Hash[i] != u32Hash[i])
                        break;
                }
                s32Tmp = i == 8 ? 0 : -1;
                CamOsPrintf("channel %u model sha256 value: orginal = %08x%08x%08x%08x%08x%08x%08x%08x, now = "
                            "%08x%08x%08x%08x%08x%08x%08x%08x\n",
                            pstCHN->u32ChnId, pstCHN->u32Hash[0], pstCHN->u32Hash[1], pstCHN->u32Hash[2], pstCHN->u32Hash[3],
                            pstCHN->u32Hash[4], pstCHN->u32Hash[5], pstCHN->u32Hash[6], pstCHN->u32Hash[7], u32Hash[0],
                            u32Hash[1], u32Hash[2], u32Hash[3], u32Hash[4], u32Hash[5], u32Hash[6], u32Hash[7]);
            }
            else
            {
                u32ModelXorVal = _MI_IPU_Xor(pModelVirAddr, pstCHN->modelFileSize);
                s32Tmp = u32ModelXorVal == pstCHN->u32ModelXorVal ? 0 : -1;
                CamOsPrintf("channel %u model xor value: orginal = 0x%x, now = 0x%x\n", pstCHN->u32ChnId, pstCHN->u32ModelXorVal,
                            u32ModelXorVal);
            }
            MI_SYS_Munmap(pModelVirAddr_AlignDown,
                          pstCHN->modelFileSize + pstCHN->phyAddrModel - u64ModelPhyAddr_AlignDown);
        }

        if (s32Tmp == 0)
        {
#ifndef CHIP_IFORD
            _MI_IPU_DeviceLock();
#endif
            s32ResetVal = _MI_IPU_Reset_Dev(pstVector->u32ResetIpu);
#ifndef CHIP_IFORD
            _MI_IPU_DeviceUnlock();
#endif
            if (s32ResetVal == MI_SUCCESS)
            {
                s32Ret = _MI_IPU_Invoke(pstVector);
                if (s32Ret == E_IPU_ERR_SYS_TIMEOUT)
                {
                    s32ResetVal = _MI_IPU_Recover_DevStat(pstVector->u32ResetIpu);
                    if (s32ResetVal < 0)
                        CamOsPrintf("error: fail to recover ipu:0x%x queue status\n", pstVector->u32ResetIpu);
                }
            }
        }
        else
        {
            s32ResetVal = _MI_IPU_Recover_DevStat(pstVector->u32ResetIpu);
            if (s32ResetVal < 0)
                CamOsPrintf("error: fail to recover ipu:0x%x queue status\n", pstVector->u32ResetIpu);
        }
    }
    else if (s32Ret == E_IPU_ERR_ILLEGAL_TENSOR_BUFFER_SIZE)
    {
        CamOsPrintf("device variable buffer size is small than model's need(%u)\n", pstCHN->u32VariableSize);
        for (u32Core = 0; u32Core < MI_IPU_MAX_DEV_NUM; u32Core++)
        {
            if (pstVector->u32IpuAffinity & (1 << u32Core))
            {
                CamOsPrintf("core%u: ", u32Core);
                for (i = 0; i < MI_IPU_MAX_VARIABLE_GROUP; i++)
                {
                    if (pstDev->astVariableSizeInfo[i].as32VariableRefCnt[u32Core] > 0)
                        CamOsPrintf("group%d(%u) ", i, pstDev->astVariableSizeInfo[i].au32MaxVariableBufSize[u32Core]);
                }
                CamOsPrintf("\n");
            }
        }
    }

    if (s32Ret == MI_SUCCESS)
    {
        for (port = 0; port < pstVector->u32TotalOutputTensors; port++)
        {
            index = port % pstDesc->u32OutputTensorCount;
            MI_SYS_FlushInvCache(pstOutTensor[port].ptTensorData[0],
#ifndef CHIP_IFADO
                                 pstDesc->astMI_OutputTensorShapes[index].u32BufSize * u32Piece);
#else
                                 IPU_FLUSH_SIZE(pstDesc->astMI_OutputTensorShapes[index].u32BufSize * u32Piece));
#endif
        }
    }

    return s32Ret;
}

#ifndef CHIP_IFORD
#define IPU_INVOKE_EXT(in, out, vector) _MI_IPU_InvokeExt(in, out, vector)
#else
#define IPU_INVOKE_EXT(in, out, vector) _MI_IPU_InvokeShared(eRunEnv, in, out, vector)

static MI_S32 _MI_IPU_InvokeShared(MI_SYS_RunEnv_e eRunEnv, MI_IPU_Tensor_t *pstInTensor, MI_IPU_Tensor_t *pstOutTensor,
                                   MI_IPU_InOutTensorVector_t *pstVector)
{
    MI_S32 s32Ret;
    MI_U32 u32Size = (pstVector->u32TotalInputTensors + pstVector->u32TotalOutputTensors) * sizeof(MI_IPU_TensorInternal_t);
    MI_IPU_TensorInternal_t *pstShared;

    if (eRunEnv != E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE)
        return _MI_IPU_InvokeExt(pstInTensor, pstOutTensor, pstVector);

    s32Ret = _MI_IPU_AllocSyncBuffer(u32Size, &pstVector->u64ArrayTensorsPhyAddr, &pstShared);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    memcpy(pstShared, pstVector->pstArrayTensors, u32Size);
    pstVector->pstArrayTensors = pstShared;
    MI_SYS_FlushInvCache(pstShared, u32Size);
    s32Ret = _MI_IPU_InvokeExt(pstInTensor, pstOutTensor, pstVector);
    _MI_IPU_FreeSyncBuffer(u32Size, pstVector->u64ArrayTensorsPhyAddr, pstShared);

    return s32Ret;
}

#endif
MI_S32 MI_IPU_Invoke(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector, MI_IPU_TensorVector_t *pstOutputTensorVector)
{
    MI_S32 s32Ret;
    MI_U32 i;
    MI_U32 u32BatchModeIndex;
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_SubNet_InputOutputDescInternal_t *pstDesc;
    MI_IPU_InOutTensorVector_t stVector;
    MI_IPU_TensorInternal_t astArrayTensors[MI_IPU_MAX_TENSOR_CNT];
    MI_IPU_TensorInternal_t *pstTensorInternal;
#ifdef CHIP_IFORD
    MI_SYS_RunEnv_e eRunEnv;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return E_IPU_ERR_FAILED;
#endif

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    pstDesc = &pstCHN->stChnInOutDesc;
    if (pstOutputTensorVector->u32TensorCount != pstDesc->u32OutputTensorCount
        || pstInputTensorVector->u32TensorCount != pstDesc->u32InputTensorCount)
    {
        CamOsPrintf("input or output tensor count is wrong, %u %u %u %u\n", pstDesc->u32OutputTensorCount,
                    pstOutputTensorVector->u32TensorCount, pstDesc->u32InputTensorCount, pstInputTensorVector->u32TensorCount);
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_PARAM;
    }

    if (pstInputTensorVector->u32TensorCount + pstOutputTensorVector->u32TensorCount > MI_IPU_MAX_TENSOR_CNT)
    {
        CamOsPrintf("Error: invalid param, batch mode=1, input tensor=%u, output tensor=%u\n",
                    pstInputTensorVector->u32TensorCount, pstOutputTensorVector->u32TensorCount);
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_PARAM;
    }

    for (i = 0; i < pstInputTensorVector->u32TensorCount; i++)
    {
        if (pstInputTensorVector->astArrayTensors[i].phyTensorAddr[0] & (IPU_PHY_ADDR_ALIGNMENT - 1))
        {
            CamOsPrintf("Error: input tensor [%d] phy addr not %d bytes aligned: 0x%llX\n", i, IPU_PHY_ADDR_ALIGNMENT,
                        pstInputTensorVector->astArrayTensors[i].phyTensorAddr[0]);
            return E_IPU_ERR_BAD_PHY_ADDR_ALIGNMENT;
        }
    }

    for (i = 0; i < pstOutputTensorVector->u32TensorCount; i++)
    {
        if (pstOutputTensorVector->astArrayTensors[i].phyTensorAddr[0] & (IPU_PHY_ADDR_ALIGNMENT - 1))
        {
            CamOsPrintf("Error: output tensor [%d] phy addr not %d bytes aligned: 0x%llX\n", i, IPU_PHY_ADDR_ALIGNMENT,
                        pstOutputTensorVector->astArrayTensors[i].phyTensorAddr[0]);
            return E_IPU_ERR_BAD_PHY_ADDR_ALIGNMENT;
        }
    }

    for (u32BatchModeIndex = 0; u32BatchModeIndex < pstCHN->u32TotalBatchTypes; u32BatchModeIndex++)
    {
        if (pstCHN->au32BatchMode[u32BatchModeIndex] == 1)
            break;
    }
    if (u32BatchModeIndex == pstCHN->u32TotalBatchTypes)
    {
        CamOsPrintf("Error: do not find batch mode 1, available batch mode: ");
        for (i = 0; i < pstCHN->u32TotalBatchTypes; i++)
            CamOsPrintf("%u ", pstCHN->au32BatchMode[i]);
        CamOsPrintf("\n");
        return E_IPU_ERR_NO_AVAILABLE_BATCH_MODE;
    }

    memset(&stVector, 0, sizeof(stVector));
    stVector.u32Chn = u32ChnId;
    stVector.s32TaskPrio = IPU_TASK_PRIO_DEFAULT;
    stVector.u32TaskCnt = 1;
    stVector.au32InputTensorCnt[0] = pstInputTensorVector->u32TensorCount;
    stVector.au32OutputTensorCnt[0] = pstOutputTensorVector->u32TensorCount;
    stVector.au32BatchGroup[0] = 1;
    stVector.au32BatchModeIndex[0] = u32BatchModeIndex;
    stVector.u32TotalInputTensors = pstInputTensorVector->u32TensorCount;
    stVector.u32TotalOutputTensors = pstOutputTensorVector->u32TensorCount;

    pstTensorInternal = astArrayTensors;
    stVector.pstArrayTensors = pstTensorInternal;
    for (i = 0; i < stVector.u32TotalInputTensors; i++)
        pstTensorInternal[i].u32PhyTensorAddr =
            pstInputTensorVector->astArrayTensors[i].phyTensorAddr[0] >> IPU_PHY_ADDR_SHIFT;

    pstTensorInternal += stVector.u32TotalInputTensors;
    for (i = 0; i < stVector.u32TotalOutputTensors; i++)
        pstTensorInternal[i].u32PhyTensorAddr =
            pstOutputTensorVector->astArrayTensors[i].phyTensorAddr[0] >> IPU_PHY_ADDR_SHIFT;

    stVector.u32BatchN = 1;
    s32Ret = IPU_INVOKE_EXT(pstInputTensorVector->astArrayTensors, pstOutputTensorVector->astArrayTensors, &stVector);

    return s32Ret;
}

MI_S32 MI_IPU_GetInputTensors2(MI_IPU_CHN u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam)
{
    MI_S32 ret;
    MI_IPU_CHN_t *pstCHN;
    MI_U32 u32DevId;
    MI_U32 u32TotalRef = 0;
    MI_IPU_Dev_t *pstDev = &g_stDev;
#ifdef CHIP_IFORD
    MI_SYS_RunEnv_e eRunEnv;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return E_IPU_ERR_FAILED;
#endif

    if (pstInvokeParam == NULL)
    {
        CamOsPrintf("Error: Batch parameter is NULL\n");
        return E_IPU_ERR_NO_BATCH_PARAM;
    }

    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
        u32TotalRef += pstDev->as32RefCnt[u32DevId];
    if (u32TotalRef == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    if (pstInvokeParam->u32BatchN == 0)
    {
        CamOsPrintf("Error: u32BatchN == 0\n");
        return E_IPU_ERR_INVALID_BATCH_NUM;
    }
    if ((pstCHN->stChnInOutDesc.u32InputTensorCount + pstCHN->stChnInOutDesc.u32OutputTensorCount) * pstInvokeParam->u32BatchN
        > MI_IPU_MAX_BATCH_TENSOR_CNT)
    {
        CamOsPrintf("Error: u32BatchN exceeds limit: %u\n", pstInvokeParam->u32BatchN);
        return E_IPU_ERR_INVALID_BATCH_NUM;
    }

#ifdef CHIP_IFORD
    if (eRunEnv == E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE && pstCHN->bDupChn)
        return _MI_IPU_SyncInterProcessTensors2(pstCHN, pstInvokeParam, E_INTER_PROCESS_INPUT_TENSORS2, E_INTER_PROCESS_GET_TENSORS);

#endif
    CamOsMutexLock(&pstCHN->inputBufferLock);
    ret = _MI_IPU_GetBuffer2(pstCHN, &pstCHN->privateInputPool, pstInvokeParam, FALSE);
    CamOsMutexUnlock(&pstCHN->inputBufferLock);

    return ret;
}

MI_S32 MI_IPU_PutInputTensors2(MI_IPU_CHN u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam)
{
    MI_S32 ret;
    MI_IPU_CHN_t *pstCHN;
    MI_U32 u32DevId;
    MI_U32 u32TotalRef = 0;
    MI_IPU_Dev_t *pstDev = &g_stDev;
#ifdef CHIP_IFORD
    MI_SYS_RunEnv_e eRunEnv;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return E_IPU_ERR_FAILED;
#endif

    if (pstInvokeParam == NULL)
    {
        CamOsPrintf("Error: Batch parameter is NULL\n");
        return E_IPU_ERR_NO_BATCH_PARAM;
    }

    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
        u32TotalRef += pstDev->as32RefCnt[u32DevId];
    if (u32TotalRef == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    if (pstInvokeParam->u32BatchN == 0)
    {
        CamOsPrintf("Error: u32BatchN == 0\n");
        return E_IPU_ERR_INVALID_BATCH_NUM;
    }

    if ((pstCHN->stChnInOutDesc.u32InputTensorCount + pstCHN->stChnInOutDesc.u32OutputTensorCount) * pstInvokeParam->u32BatchN
        > MI_IPU_MAX_BATCH_TENSOR_CNT)
    {
        CamOsPrintf("Error: u32BatchN exceeds limit: %u\n", pstInvokeParam->u32BatchN);
        return E_IPU_ERR_INVALID_BATCH_NUM;
    }

#ifdef CHIP_IFORD
    if (eRunEnv == E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE && pstCHN->bDupChn)
        return _MI_IPU_SyncInterProcessTensors2(pstCHN, pstInvokeParam, E_INTER_PROCESS_INPUT_TENSORS2, E_INTER_PROCESS_PUT_TENSORS);

#endif
    CamOsMutexLock(&pstCHN->inputBufferLock);
    ret = _MI_IPU_PutBuffer2(pstCHN, &pstCHN->privateInputPool, pstInvokeParam, FALSE);
    CamOsMutexUnlock(&pstCHN->inputBufferLock);

    return ret;
}

MI_S32 MI_IPU_GetOutputTensors2(MI_IPU_CHN u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam)
{
    MI_S32 ret;
    MI_IPU_CHN_t *pstCHN;
    MI_U32 u32DevId;
    MI_U32 u32TotalRef = 0;
    MI_IPU_Dev_t *pstDev = &g_stDev;
#ifdef CHIP_IFORD
    MI_SYS_RunEnv_e eRunEnv;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return E_IPU_ERR_FAILED;
#endif

    if (pstInvokeParam == NULL)
    {
        CamOsPrintf("Error: Batch parameter is NULL\n");
        return E_IPU_ERR_NO_BATCH_PARAM;
    }

    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
        u32TotalRef += pstDev->as32RefCnt[u32DevId];
    if (u32TotalRef == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    if (pstInvokeParam->u32BatchN == 0)
    {
        CamOsPrintf("Error: u32BatchN == 0\n");
        return E_IPU_ERR_INVALID_BATCH_NUM;
    }
    if ((pstCHN->stChnInOutDesc.u32InputTensorCount + pstCHN->stChnInOutDesc.u32OutputTensorCount) * pstInvokeParam->u32BatchN
        > MI_IPU_MAX_BATCH_TENSOR_CNT)
    {
        CamOsPrintf("Error: u32BatchN exceeds limit: %u\n", pstInvokeParam->u32BatchN);
        return E_IPU_ERR_INVALID_BATCH_NUM;
    }

#ifdef CHIP_IFORD
    if (eRunEnv == E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE && pstCHN->bDupChn)
        return _MI_IPU_SyncInterProcessTensors2(pstCHN, pstInvokeParam, E_INTER_PROCESS_OUTPUT_TENSORS2, E_INTER_PROCESS_GET_TENSORS);

#endif
    CamOsMutexLock(&pstCHN->outputBufferLock);
    ret = _MI_IPU_GetBuffer2(pstCHN, &pstCHN->privateOutputPool, pstInvokeParam, TRUE);
    CamOsMutexUnlock(&pstCHN->outputBufferLock);

    return ret;
}

MI_S32 MI_IPU_PutOutputTensors2(MI_IPU_CHN u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam)
{
    MI_S32 ret;
    MI_IPU_CHN_t *pstCHN;
    MI_U32 u32DevId;
    MI_U32 u32TotalRef = 0;
    MI_IPU_Dev_t *pstDev = &g_stDev;
#ifdef CHIP_IFORD
    MI_SYS_RunEnv_e eRunEnv;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return E_IPU_ERR_FAILED;
#endif

    if (pstInvokeParam == NULL)
    {
        CamOsPrintf("Error: Batch parameter is NULL\n");
        return E_IPU_ERR_NO_BATCH_PARAM;
    }

    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
        u32TotalRef += pstDev->as32RefCnt[u32DevId];
    if (u32TotalRef == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    if (pstInvokeParam->u32BatchN == 0)
    {
        CamOsPrintf("Error: u32BatchN == 0\n");
        return E_IPU_ERR_INVALID_BATCH_NUM;
    }

    if ((pstCHN->stChnInOutDesc.u32InputTensorCount + pstCHN->stChnInOutDesc.u32OutputTensorCount) * pstInvokeParam->u32BatchN
        > MI_IPU_MAX_BATCH_TENSOR_CNT)
    {
        CamOsPrintf("Error: u32BatchN exceeds limit: %u\n", pstInvokeParam->u32BatchN);
        return E_IPU_ERR_INVALID_BATCH_NUM;
    }

#ifdef CHIP_IFORD
    if (eRunEnv == E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE && pstCHN->bDupChn)
        return _MI_IPU_SyncInterProcessTensors2(pstCHN, pstInvokeParam, E_INTER_PROCESS_OUTPUT_TENSORS2, E_INTER_PROCESS_PUT_TENSORS);

#endif
    CamOsMutexLock(&pstCHN->outputBufferLock);
    ret = _MI_IPU_PutBuffer2(pstCHN, &pstCHN->privateOutputPool, pstInvokeParam, TRUE);
    CamOsMutexUnlock(&pstCHN->outputBufferLock);

    return ret;
}

static inline MI_S32 _MI_IPU_BatchN_Log2Table(MI_S32 s32Num)
{
    switch (s32Num)
    {
        case 512:
            return 0;
        case 256:
            return 1;
        case 128:
            return 2;
        case 64:
            return 3;
        case 32:
            return 4;
        case 16:
            return 5;
        case 8:
            return 6;
        case 4:
            return 7;
        case 2:
            return 8;
        case 1:
            return 9;
        default:
            return -1;
    }
}

static MI_S32 _MI_IPU_Invoke2(MI_IPU_CHN u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam, MI_IPU_RuntimeInfo_t *pstRuntimeInfo)
{
    MI_U32 au32BatchMode[MI_IPU_MAX_BATCH_TYPE_NUM] = {0};
    MI_S32 i, s32Index;
    MI_S32 s32Ret;
    MI_U32 u32BatchN, u32Total, u32Piece, u32Cnt, u32Tmp;
    MI_U32 u32InputCnt, u32OutputCnt;
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_Tensor_t *pstInTensor, *pstOutTensor;
    MI_IPU_InOutTensorVector_t stVector;
    MI_IPU_TensorInternal_t astArrayTensors[MI_IPU_MAX_BATCH_TENSOR_CNT];
#ifdef CHIP_IFORD
    MI_SYS_RunEnv_e eRunEnv;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return E_IPU_ERR_FAILED;
#endif

    if (pstInvokeParam == NULL)
    {
        CamOsPrintf("Error: Batch parameter is NULL\n");
        return E_IPU_ERR_NO_BATCH_PARAM;
    }

    u32BatchN = pstInvokeParam->u32BatchN;
    if (u32BatchN == 0)
    {
        CamOsPrintf("Error: invalid u32BatchN: 0\n");
        return E_IPU_ERR_INVALID_BATCH_NUM;
    }

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    if (pstCHN->u8Classic)
    {
        u32Total = (pstCHN->stChnInOutDesc.u32InputTensorCount + pstCHN->stChnInOutDesc.u32OutputTensorCount) * u32BatchN;
        if (u32Total > MI_IPU_MAX_BATCH_TENSOR_CNT)
        {
            CamOsPrintf("Error: u32BatchN exceeds limit: %u\n", u32BatchN);
            return E_IPU_ERR_INVALID_BATCH_NUM;
        }
        for (i = 0; i < u32Total; i++)
        {
            if (pstInvokeParam->astArrayTensors[i].phyTensorAddr[0] & (IPU_PHY_ADDR_ALIGNMENT - 1))
            {
                CamOsPrintf("Error: input/output tensor [%d] phy addr not %d bytes aligned: 0x%llX  batchNum %d inputNum %d "
                            "outputNum %d\n",
                            i, IPU_PHY_ADDR_ALIGNMENT, pstInvokeParam->astArrayTensors[i].phyTensorAddr[0], u32BatchN,
                            pstCHN->stChnInOutDesc.u32InputTensorCount, pstCHN->stChnInOutDesc.u32OutputTensorCount);
                return E_IPU_ERR_BAD_PHY_ADDR_ALIGNMENT;
            }
        }
    }
    else
    {
        u32Total = pstCHN->stChnInOutDesc.u32InputTensorCount + pstCHN->stChnInOutDesc.u32OutputTensorCount;
        if (u32Total > MI_IPU_MAX_BATCH_TENSOR_CNT)
        {
            CamOsPrintf("Error: Input tensor num %u + output tensor num %u exceed limit.\n",
                        pstCHN->stChnInOutDesc.u32InputTensorCount, pstCHN->stChnInOutDesc.u32OutputTensorCount);
            return E_IPU_ERR_INVALID_BATCH_NUM;
        }
        for (i = 0; i < u32Total; i++)
        {
            if (pstInvokeParam->astArrayTensors[i].phyTensorAddr[0] & (IPU_PHY_ADDR_ALIGNMENT - 1))
            {
                CamOsPrintf("Error: input/output tensor [%d] phy addr not %d bytes aligned: 0x%llX  batchNum %d inputNum %d "
                            "outputNum %d\n",
                            i, IPU_PHY_ADDR_ALIGNMENT, pstInvokeParam->astArrayTensors[i].phyTensorAddr[0], u32BatchN,
                            pstCHN->stChnInOutDesc.u32InputTensorCount, pstCHN->stChnInOutDesc.u32OutputTensorCount);
                return E_IPU_ERR_BAD_PHY_ADDR_ALIGNMENT;
            }
        }
    }

    if (pstInvokeParam->u64VarBufPhyAddr & (IPU_PHY_ADDR_ALIGNMENT - 1))
    {
        CamOsPrintf("Error: user variable buffer phy addr not %d bytes aligned: 0x%llX\n", IPU_PHY_ADDR_ALIGNMENT,
                    pstInvokeParam->u64VarBufPhyAddr);
        return E_IPU_ERR_BAD_PHY_ADDR_ALIGNMENT;
    }

    memset(&stVector, 0, sizeof(stVector));
    if (!pstCHN->u8Classic)
    {
        for (i = 0; i < pstCHN->u32TotalBatchTypes; i++)
        {
            if (pstCHN->au32BatchMode[i] == u32BatchN)
                break;
        }
        if (i == pstCHN->u32TotalBatchTypes)
        {
            CamOsPrintf("Error: do not find batch mode %u, available batch mode: ",
                        pstInvokeParam->u32BatchN);
            for (i = 0; i < pstCHN->u32TotalBatchTypes; i++)
                CamOsPrintf("%u ", pstCHN->au32BatchMode[i]);
            CamOsPrintf("\n");
            return E_IPU_ERR_NO_AVAILABLE_BATCH_MODE;
        }

        stVector.au32BatchGroup[0] = 1;
        stVector.au32BatchModeIndex[0] = i;
        stVector.au32InputTensorCnt[0] = pstCHN->stChnInOutDesc.u32InputTensorCount;
        stVector.au32OutputTensorCnt[0] = pstCHN->stChnInOutDesc.u32OutputTensorCount;
        stVector.u32TaskCnt = 1;

        stVector.u32TotalInputTensors = pstCHN->stChnInOutDesc.u32InputTensorCount;
        stVector.u32TotalOutputTensors = pstCHN->stChnInOutDesc.u32OutputTensorCount;

        stVector.pstArrayTensors = astArrayTensors;

        stVector.u32Chn = u32ChnId;
        stVector.s32TaskPrio = pstInvokeParam->s32TaskPrio;
        stVector.u32IpuAffinity = pstInvokeParam->u32IpuAffinity;

        pstInTensor = pstInvokeParam->astArrayTensors;
        pstOutTensor = &pstInvokeParam->astArrayTensors[stVector.u32TotalInputTensors];

        s32Index = 0;
        for (i = 0; i < stVector.u32TotalInputTensors; i++)
            astArrayTensors[s32Index++].u32PhyTensorAddr = pstInTensor[i].phyTensorAddr[0] >> IPU_PHY_ADDR_SHIFT;
        for (i = 0; i < stVector.u32TotalOutputTensors; i++)
            astArrayTensors[s32Index++].u32PhyTensorAddr = pstOutTensor[i].phyTensorAddr[0] >> IPU_PHY_ADDR_SHIFT;

        goto __invoke;
    }

        for (i = pstCHN->u32TotalBatchTypes - 1; i >= 0 && u32BatchN != 0; i--)
        {
            s32Index = _MI_IPU_BatchN_Log2Table(pstCHN->au32BatchMode[i]);
            if (s32Index < 0)
            {
                CamOsPrintf("Error: batch[%d] type %u\n", i, pstCHN->au32BatchMode[i]);
                return E_IPU_ERR_BATCH_TYPE;
            }
            au32BatchMode[s32Index] = pstCHN->au32BatchMode[i];
            stVector.au32BatchGroup[s32Index] = u32BatchN / pstCHN->au32BatchMode[i];
            u32BatchN %= pstCHN->au32BatchMode[i];
            stVector.au32BatchModeIndex[s32Index] = i;
            stVector.au32InputTensorCnt[s32Index] = pstCHN->au32BatchMode[i] * pstCHN->stChnInOutDesc.u32InputTensorCount;
            stVector.au32OutputTensorCnt[s32Index] = pstCHN->au32BatchMode[i] * pstCHN->stChnInOutDesc.u32OutputTensorCount;
        }

        for (i = 0; i < MI_IPU_MAX_BATCH_TYPE_NUM; i++)
            stVector.u32TaskCnt += stVector.au32BatchGroup[i];
        if (stVector.u32TaskCnt == 0)
        {
            CamOsPrintf("Error: do not find match batch mode, u32BatchN:%u, batch mode: ",
                        pstInvokeParam->u32BatchN);
            for (i = 0; i < pstCHN->u32TotalBatchTypes; i++)
                CamOsPrintf("%u ", pstCHN->au32BatchMode[i]);
            CamOsPrintf("\n");
            return E_IPU_ERR_NO_AVAILABLE_BATCH_MODE;
        }

        u32InputCnt = pstCHN->stChnInOutDesc.u32InputTensorCount;
        u32OutputCnt = pstCHN->stChnInOutDesc.u32OutputTensorCount;
        stVector.u32TotalInputTensors = pstInvokeParam->u32BatchN * pstCHN->stChnInOutDesc.u32InputTensorCount;
        stVector.u32TotalOutputTensors = pstInvokeParam->u32BatchN * pstCHN->stChnInOutDesc.u32OutputTensorCount;

        stVector.pstArrayTensors = astArrayTensors;

        stVector.u32Chn = u32ChnId;
        stVector.s32TaskPrio = pstInvokeParam->s32TaskPrio;
        stVector.u32IpuAffinity = pstInvokeParam->u32IpuAffinity;

        s32Index = 0;
        pstInTensor = pstInvokeParam->astArrayTensors;
        pstOutTensor = &pstInvokeParam->astArrayTensors[stVector.u32TotalInputTensors];
        for (i = 0; i < MI_IPU_MAX_BATCH_TYPE_NUM; i++)
        {
            for (u32Piece = stVector.au32BatchGroup[i]; u32Piece > 0; u32Piece--)
            {
                for (u32Cnt = 0; u32Cnt < u32InputCnt; u32Cnt++)
                {
                    for (u32Tmp = 0; u32Tmp < au32BatchMode[i]; u32Tmp++)
                        astArrayTensors[s32Index++].u32PhyTensorAddr =
                            pstInTensor[u32Tmp * u32InputCnt + u32Cnt].phyTensorAddr[0] >> IPU_PHY_ADDR_SHIFT;
                }
                for (u32Cnt = 0; u32Cnt < u32OutputCnt; u32Cnt++)
                {
                    for (u32Tmp = 0; u32Tmp < au32BatchMode[i]; u32Tmp++)
                        astArrayTensors[s32Index++].u32PhyTensorAddr =
                            pstOutTensor[u32Tmp * u32OutputCnt + u32Cnt].phyTensorAddr[0] >> IPU_PHY_ADDR_SHIFT;
                }
                pstInTensor += stVector.au32InputTensorCnt[i];
                pstOutTensor += stVector.au32OutputTensorCnt[i];
            }
        }

        u32Total = stVector.u32TotalInputTensors + stVector.u32TotalOutputTensors;
        if (s32Index != u32Total)
        {
            CamOsPrintf("Error: s32Index(%d) != u32Total(%u)\n", s32Index, u32Total);
            return -1;
        }

__invoke:
    stVector.u32VariableAddr = pstInvokeParam->u64VarBufPhyAddr >> IPU_PHY_ADDR_SHIFT;
    stVector.u32VariableSize = pstInvokeParam->u32VarBufSize;
    stVector.u32BatchN = pstInvokeParam->u32BatchN;

    pstInTensor = pstInvokeParam->astArrayTensors;
    pstOutTensor = &pstInvokeParam->astArrayTensors[stVector.u32TotalInputTensors];

    s32Ret = IPU_INVOKE_EXT(pstInTensor, pstOutTensor, &stVector);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    if (pstRuntimeInfo != NULL)
    {
        *pstRuntimeInfo = stVector.stRuntimeInfo;
        pstRuntimeInfo->u64IpuTime /= pstInvokeParam->u32BatchN;
        pstRuntimeInfo->u64BandWidth /= pstInvokeParam->u32BatchN;
        pstRuntimeInfo->u64BandWidthRead /= pstInvokeParam->u32BatchN;
        pstRuntimeInfo->u64BandWidthWrite /= pstInvokeParam->u32BatchN;
    }

    return s32Ret;
}

MI_S32 MI_IPU_Invoke2(MI_IPU_CHN u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam, MI_IPU_RuntimeInfo_t *pstRuntimeInfo)
{
    MI_IPU_CHN_t *pstCHN;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    if (!pstCHN->u8Classic)
    {
        CamOsPrintf("[channel %u] please use MI_IPU_Invoke2Custom to invoke customized model\n", u32ChnId);
        return E_IPU_ERR_MISMATCH_INVOKE_FUNC;
    }

    return _MI_IPU_Invoke2(u32ChnId, pstInvokeParam, pstRuntimeInfo);
}

MI_S32 MI_IPU_Invoke2Custom(MI_IPU_CHN u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam, MI_IPU_RuntimeInfo_t *pstRuntimeInfo)
{
    MI_IPU_CHN_t *pstCHN;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    if (pstCHN->u8Classic)
    {
        CamOsPrintf("[channel %u] please use MI_IPU_Invoke2 to invoke original model\n", u32ChnId);
        return E_IPU_ERR_MISMATCH_INVOKE_FUNC;
    }

    return _MI_IPU_Invoke2(u32ChnId, pstInvokeParam, pstRuntimeInfo);
}

static inline MI_S32 _MI_IPU_GetOfflineModeStaticInfo(SerializedReadFunc pReadFunc, char *read_ctx,
                                                      MI_IPU_OfflineModelStaticInfo_t *pStaticInfo)
{
    sgs_img_hdr *modelHead;
    SGS_ImgHdrExt_t *pstExtHead;
    MI_U32 u32Loop;
    MI_U32 u32TotalBatchNumTypes;
    MI_U32 u32ModelWithExtHeader;
    MI_U32 u32UserMaxBatchNum = 0;
    MI_U32 u32MaxSuggestBatch = 0;

    modelHead = CamOsMemAlloc(sizeof(sgs_img_hdr));
    if (modelHead == NULL)
    {
        CamOsPrintf("fail to allocate memory for model head\n");
        return E_IPU_ERR_NOMEM;
    }
    if (pReadFunc(modelHead, 0, sizeof(sgs_img_hdr), read_ctx) != 0)
    {
        CamOsMemRelease(modelHead);
        CamOsPrintf("error: fail to read model file %s\n", read_ctx);
        return E_IPU_ERR_FILE_OPERATION;
    }

    memset(pStaticInfo, 0, sizeof(MI_IPU_OfflineModelStaticInfo_t));
    pStaticInfo->u32OfflineModelSize = modelHead->u32ImageSize;
    pStaticInfo->u32VariableBufferSize = modelHead->u32BufferSize + modelHead->u32BufferSize1;
    if (!_MI_IPU_IsSGSModel((char *)modelHead->u8Magic))
    {
        IPU_PRINT(MI_DBG_ERR, "Model not recognized!!! This model is not SGS offline model\n");
        CamOsMemRelease(modelHead);
        return E_IPU_ERR_MISMATCH_MODEL;
    }

    if ((modelHead->u32OfflineCount & 0xffff0000) == 0)
    {
        u32ModelWithExtHeader = modelHead->u32LfwSize >> 31;
        if (u32ModelWithExtHeader)
        {
            pstExtHead = CamOsMemAlloc(sizeof(SGS_ImgHdrExt_t));
            if (pstExtHead == NULL)
            {
                CamOsMemRelease(modelHead);
                CamOsPrintf("fail to allocate memory for model ext header\n");
                return E_IPU_ERR_NOMEM;
            }
            if (pReadFunc(pstExtHead, modelHead->u32YUV420_H_Pitch_Alignment, IPU_EXT_HEADER_SIZE, read_ctx)
                != 0)
            {
                CamOsMemRelease(modelHead);
                CamOsMemRelease(pstExtHead);
                CamOsPrintf("error: fail to read model file's ext header %s\n", read_ctx);
                return E_IPU_ERR_FILE_OPERATION;
            }
            if (!_MI_IPU_IsSGSModelExtHeader((char *)pstExtHead->au8Magic))
            {
                IPU_PRINT(MI_DBG_ERR, "Warning: Model's ext header not recognized!!! Pls check if pReadFunc's offset param works "
                                      "or not.\n");
                u32UserMaxBatchNum = 0;
            }
            else
            {
                u32UserMaxBatchNum = pstExtHead->u32UserMaxBatchNum;
            }
            CamOsMemRelease(pstExtHead);
        }

        u32TotalBatchNumTypes = modelHead->u32OfflineCount;
        if (u32TotalBatchNumTypes > MI_IPU_MAX_BATCH_TYPE_NUM)
        {
            IPU_PRINT(MI_DBG_ERR, "Error: model's u32TotalBatchNumTypes exceed limit: %u, %u\n", u32TotalBatchNumTypes,
                      MI_IPU_MAX_BATCH_TYPE_NUM);
            CamOsMemRelease(modelHead);
            return E_IPU_ERR_FAILED;
        }
        for (u32Loop = 0; u32Loop < u32TotalBatchNumTypes; u32Loop++)
            u32MaxSuggestBatch =
                u32MaxSuggestBatch > modelHead->u32Batch[u32Loop] ? u32MaxSuggestBatch : modelHead->u32Batch[u32Loop];

        pStaticInfo->eBatchMode = E_IPU_BATCH_N_BUF_MODE;
        pStaticInfo->u32TotalBatchNumTypes = 2;
        pStaticInfo->au32BatchNumTypes[0] = u32UserMaxBatchNum;
        pStaticInfo->au32BatchNumTypes[1] = u32MaxSuggestBatch;
    }
    else
    {
        u32TotalBatchNumTypes = modelHead->u32OfflineCount >> 16;
        if (u32TotalBatchNumTypes > MI_IPU_MAX_BATCH_TYPE_NUM)
        {
            IPU_PRINT(MI_DBG_ERR, "Error: model's u32TotalBatchNumTypes exceed limit: %u, %u\n", u32TotalBatchNumTypes,
                      MI_IPU_MAX_BATCH_TYPE_NUM);
            CamOsMemRelease(modelHead);
            return E_IPU_ERR_FAILED;
        }
        pStaticInfo->eBatchMode = E_IPU_BATCH_ONE_BUF_MODE;
        pStaticInfo->u32TotalBatchNumTypes = u32TotalBatchNumTypes;
        for (u32Loop = 0; u32Loop < u32TotalBatchNumTypes; u32Loop++)
            pStaticInfo->au32BatchNumTypes[u32Loop] = modelHead->u32Batch[u32Loop];
    }

    pStaticInfo->eIpuWorkMode = modelHead->u32IPUWorkMode;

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

#ifdef CHIP_IFADO
MI_S32 MI_IPU_CancelInvoke(MI_U32 u32ThreadId, MI_IPU_CHN u32ChnId)
{
    MI_IPU_CancelInvokeParam_t stCancelParam;
#ifdef CHIP_IFORD
    MI_SYS_RunEnv_e eRunEnv;
#endif
    MI_U32 u32DevId;
    MI_U32 u32TotalRef = 0;

#ifdef CHIP_IFORD
    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return E_IPU_ERR_NOT_SUPPORT_CANCELINVOKE;
    if (eRunEnv == E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE)
    {
        CamOsPrintf("Error: do not support Dual-OS\n");
#else
    if (MI_SYS_IsBesideRtos())
    {
        CamOsPrintf("Error: MI_IPU_CancelInvoke does not work with an RTOS\n");
#endif
        return E_IPU_ERR_NOT_SUPPORT_CANCELINVOKE;
    }

    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
        u32TotalRef += g_stDev.as32RefCnt[u32DevId];
    if (u32TotalRef == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    if (_MI_IPU_ChnValidCheck(u32ChnId) == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    stCancelParam.u32ThreadId = u32ThreadId;
    stCancelParam.u32ChnId = u32ChnId;

    return MI_SYSCALL(0, MI_IPU_CANCEL_INVOKE, &stCancelParam);
}

#ifndef CHIP_IFORD
MI_S32 MI_IPU_DupCHN(MI_IPU_CHN u32ChnId)
{
    return E_IPU_ERR_PERMISSION_DENIED;
}
#endif
#endif
