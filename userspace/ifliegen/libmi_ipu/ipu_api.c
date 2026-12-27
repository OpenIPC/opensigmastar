#define MI_MODULE_NAME "ipu"

#include <arm_neon.h>
#include <stddef.h>
#include <string.h>
#include <unistd.h>

#include "mi_ipu_internal.h"
#include "mi_print.h"
#include "mi_sys_env.h"
#include "mi_syscall.h"
#include "sgs_img_hdr.h"
#include "sgs_img_sha256.h"

#define IPU_LIB_VERSION            "v1.0.7"
#define SGS_MODEL_MAGIC            "IG02"
#define SGS_MODEL_VERSION          "I31"
#define IPU_PAGE_SIZE              4096
#define IPU_PHY_ADDR_ALIGNMENT     64
#define IPU_PHY_ADDR_SHIFT         4
#define IPU_TASK_PRIO_MIN          (-10)
#define IPU_TASK_PRIO_MAX          39
#define IPU_TASK_PRIO_DEFAULT      20
#define IPU_ALL_CORES              (IPU_DEV_0 | IPU_DEV_1)
#define IPU_DEFAULT_CORE           IPU_DEV_1
#define IPU_VARIABLE_GROUP_MAGIC   0x56474E00
#define IPU_INVALID_CHN_ID         E_IPU_ERR_NO_AVAILABLE_CHNID
#define IPU_CHN_KEPT_BY_DRIVER     (-0x11115124)
#define IPU_CHN_DESC_AIISP         2
#define IPU_ALIGN_UP(x, align)     (((x) + (align) - 1) & (-(align)))
#define IPU_FLUSH_SIZE(size)       (((size) + 63) & ~63)

#define IPU_PRINT(level, fmt, args...) \
    do                                 \
    {                                  \
        if (g_eDebugLevel >= (level))  \
        {                              \
            CamOsPrintf(fmt, ##args);  \
        }                              \
    } while (0)

MI_MODULE_DEFINE()

static MI_IPU_CHN_t  *g_pstCHN[MI_IPU_MAX_CHN_NUM];
static MI_IPU_Dev_t   g_stDev;
static MI_DBG_LEVEL_e g_eDebugLevel = MI_DBG_WRN;

void __attribute__((constructor)) MI_IPU_LibInit(void)
{
    memset(&g_stDev, 0, sizeof(g_stDev));
    CamOsMutexInit(&g_stDev.stDevLock);
    CamOsMutexInit(&g_stDev.CHNLock);
}

void __attribute__((destructor)) MI_IPU_LibDeInit(void)
{
    CamOsMutexDestroy(&g_stDev.CHNLock);
    CamOsMutexDestroy(&g_stDev.stDevLock);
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

static MI_U32 _MI_IPU_OpenCores(void)
{
    MI_U32 u32DevId, u32Cores = 0;

    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
    {
        if (g_stDev.as32RefCnt[u32DevId] != 0)
            u32Cores |= 1 << u32DevId;
    }

    return u32Cores;
}

static inline MI_S32 _MI_IPU_PutChannelId(MI_IPU_CHN *ptChnId)
{
    return MI_SYSCALL(0, MI_IPU_PUT_CHANNEL_ID, ptChnId);
}

static inline MI_S32 _MI_IPU_DestroyCHN(MI_IPU_CHN u32ChnId)
{
    return MI_SYSCALL(0, MI_IPU_DESTROY_CHN, &u32ChnId);
}

static inline MI_S32 _MI_IPU_PrivateDevChnHeapFree(MI_S32 s32ChnId, MI_PHY phyAddr)
{
    return MI_SYS_PrivateDevChnHeapFree(0, E_MI_MODULE_ID_IPU, 0, s32ChnId, phyAddr);
}

static MI_S32 _MI_IPU_DefaultReadFunc(void *dst_buf, int offset, int size, char *ctx)
{
    MI_S32 s32Ret, len, read_size;
    const char *filename = ctx;
    CamFsFd tFD;

    s32Ret = CamFsOpen(&tFD, filename, CAM_FS_O_RDONLY, 0644);
    if (s32Ret != 0)
    {
        CamOsPrintf("Open %s FAIL\n", filename);
        return s32Ret;
    }

    if (offset > 0)
        CamFsSeek(tFD, offset, CAM_FS_SEEK_SET);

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
        CamOsPrintf("%s ends after %d of %d bytes\n", filename, len, size);
        return E_IPU_ERR_FILE_OPERATION;
    }
    return 0;
}

static MI_S32 _MI_IPU_DefaultMemReadFunc(void *dst_buf, int offset, int size, char *ctx)
{
    memcpy(dst_buf, ctx + offset, size);
    return 0;
}

static inline MI_BOOL _MI_IPU_IsSGSModel(const uint8_t *pMagic)
{
    return strncmp((const char *)pMagic, SGS_MODEL_MAGIC, strlen(SGS_MODEL_MAGIC)) == 0;
}

static MI_S32 _MI_IPU_MapModel(MI_PHY u64PhyAddr, MI_U32 u32Size, MI_IPU_ModelMap_t *pstMap)
{
    MI_U32 u32Offset = u64PhyAddr & (IPU_PAGE_SIZE - 1);
    MI_S32 s32Ret;

    pstMap->pBase = NULL;
    pstMap->u32Size = u32Size + u32Offset;
    s32Ret = MI_SYS_Mmap(u64PhyAddr - u32Offset, pstMap->u32Size, &pstMap->pBase, TRUE);
    pstMap->pData = (char *)pstMap->pBase + u32Offset;

    return s32Ret;
}

static MI_S32 _MI_IPU_CheckSize(const char *name, MI_U32 u32Size, const char *ctx, MI_PHY phy)
{
    if (u32Size != 0)
        return MI_SUCCESS;

    if (phy)
        CamOsPrintf("Error: %s size is 0, model physical address=0x%llx\n", name, phy);
    else
        CamOsPrintf("Error: %s size is 0, model=%s\n", name, ctx);

    return -1;
}

static MI_S32 _MI_IPU_GetSubGraphInfoFromRuntimeInfo(const SGS_ImgRuntimeContext_t *pstContext,
                                                     MI_IPU_Model_SubGraph_Info_t *pstSubGraph)
{
    MI_U32 i, u32Loop, u32Val;
    MI_S32 s32Index;
    MI_U32 au32Batch[MI_IPU_MAX_BATCH_TYPE_NUM];

    pstSubGraph->u8Classic = pstContext->u32BatchModel == 0;
    pstSubGraph->u32TotalBatchTypes = pstContext->u32NbatchCount;
    if (pstSubGraph->u32TotalBatchTypes > MI_IPU_MAX_BATCH_TYPE_NUM)
    {
        CamOsPrintf("Error: batch types exceed limit: %u, %u\n", pstSubGraph->u32TotalBatchTypes, MI_IPU_MAX_BATCH_TYPE_NUM);
        return -1;
    }

    memcpy(au32Batch, pstContext->au32NBatchNum, sizeof(au32Batch));
    for (i = 0; i < pstSubGraph->u32TotalBatchTypes; i++)
    {
        s32Index = i;
        if (pstSubGraph->u8Classic)
        {
            u32Val = 0xfffffffe;
            s32Index = -1;
            for (u32Loop = 0; u32Loop < pstSubGraph->u32TotalBatchTypes; u32Loop++)
            {
                if (au32Batch[u32Loop] <= u32Val)
                {
                    u32Val = au32Batch[u32Loop];
                    s32Index = u32Loop;
                }
            }
            if (s32Index == -1)
            {
                CamOsPrintf("Error: batch infomation is wrong, batch mode: ");
                for (i = 0; i < pstSubGraph->u32TotalBatchTypes; i++)
                    CamOsPrintf("%u ", pstContext->au32NBatchNum[i]);
                CamOsPrintf("\n");
                return -1;
            }
            au32Batch[s32Index] = 0xffffffff;
        }

        pstSubGraph->au32BatchMode[i] = pstContext->au32NBatchNum[s32Index];
        pstSubGraph->au32OfflineCmdAddr[i] = pstContext->au64NBatchInstOffset[s32Index];
        pstSubGraph->au32OfflineCmdSize[i] = pstContext->au32OfflineInstSize[s32Index];
        pstSubGraph->au32MmuCfgAddr[i] = pstContext->au64MMUCFGOffset[s32Index];
        pstSubGraph->au32MmuCfgSize[i] = pstContext->au32MMUCFGSize[s32Index];
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_IPU_ReadExtGraphNum(SerializedReadFunc pReadFunc, char *read_ctx, MI_PHY u64UserModelPhyAddr,
                                      const sgs_img_hdr *pstModelHead, MI_IPU_Model_Info_t *pstModelInfo)
{
    SGS_AICommonMultiGraphInfo_t stMultiGraphInfo;
    MI_IPU_ModelMap_t stMap = {0};
    MI_S32 s32Ret;

    if (u64UserModelPhyAddr)
    {
        s32Ret = _MI_IPU_MapModel(u64UserModelPhyAddr, pstModelHead->u64ImageSize, &stMap);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsPrintf("Error: fail to map user's model physical address when parse subnet, error=%d\n", s32Ret);
            return E_IPU_ERR_MAP;
        }
        read_ctx = stMap.pData;
    }

    s32Ret = pReadFunc(&stMultiGraphInfo, pstModelHead->u64ModelPrivateOffset, sizeof(stMultiGraphInfo), read_ctx);
    if (s32Ret != 0)
        CamOsPrintf("error: fail to read model file %s\n", read_ctx);
    if (u64UserModelPhyAddr)
        MI_SYS_Munmap(stMap.pBase, stMap.u32Size);
    if (s32Ret != 0)
        return E_IPU_ERR_FILE_OPERATION;

    if (stMultiGraphInfo.s32ExtGraphNum < 0 || stMultiGraphInfo.s32ExtGraphNum >= MI_IPU_MAX_SUBNET_COUNT)
    {
        CamOsPrintf("error: model has %d additional sub nets, limit is %d\n", stMultiGraphInfo.s32ExtGraphNum,
                    MI_IPU_MAX_SUBNET_COUNT - 1);
        return E_IPU_ERR_MISMATCH_MODEL;
    }
    pstModelInfo->u32SubGraphCnt += stMultiGraphInfo.s32ExtGraphNum;

    return MI_SUCCESS;
}

static MI_S32 _MI_IPU_ReadRuntimeInfo(SerializedReadFunc pReadFunc, char *read_ctx, MI_PHY u64UserModelPhyAddr,
                                      const sgs_img_hdr *pstModelHead, MI_IPU_Model_Info_t *pstModelInfo)
{
    SGS_ImgRuntimeContext_t *pstContext;
    MI_IPU_ModelMap_t stMap = {0};
    MI_S32 s32Ret;

    if (u64UserModelPhyAddr)
    {
        s32Ret = _MI_IPU_MapModel(u64UserModelPhyAddr + pstModelHead->u64RunTimeConfigOffset, sizeof(*pstContext), &stMap);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsPrintf("Error: fail to map user's model runtime information, error=%d\n", s32Ret);
            return E_IPU_ERR_MAP;
        }
    }

    pstContext = CamOsMemAlloc(sizeof(*pstContext));
    if (pstContext == NULL)
    {
        if (u64UserModelPhyAddr)
            MI_SYS_Munmap(stMap.pBase, stMap.u32Size);
        CamOsPrintf("fail to allocate memory for model runtime info\n");
        return E_IPU_ERR_NOMEM;
    }

    if (u64UserModelPhyAddr)
    {
        s32Ret = pReadFunc(pstContext, 0, sizeof(*pstContext), stMap.pData);
        MI_SYS_Munmap(stMap.pBase, stMap.u32Size);
    }
    else
    {
        s32Ret = pReadFunc(pstContext, pstModelHead->u64RunTimeConfigOffset, sizeof(*pstContext), read_ctx);
    }
    if (s32Ret != 0)
    {
        CamOsPrintf("error: fail to read model runtime info %s\n", read_ctx);
        CamOsMemRelease(pstContext);
        return E_IPU_ERR_FILE_OPERATION;
    }

    pstModelInfo->u32DataBufL3Size = pstContext->u32DataBufL3Size;
    s32Ret = _MI_IPU_GetSubGraphInfoFromRuntimeInfo(pstContext, pstModelInfo->pstModelSubGraph);
    CamOsMemRelease(pstContext);

    return s32Ret == MI_SUCCESS ? MI_SUCCESS : E_IPU_ERR_FAILED;
}

static MI_BOOL _MI_IPU_IsInImage(const sgs_img_hdr *pstModelHead, MI_U64 u64Offset, MI_U32 u32Size)
{
    return u32Size <= pstModelHead->u64ImageSize && u64Offset <= pstModelHead->u64ImageSize - u32Size;
}

static MI_S32 _MI_IPU_CheckModelHead(const sgs_img_hdr *pstModelHead)
{
    if (!_MI_IPU_IsSGSModel(pstModelHead->au8Magic))
    {
        IPU_PRINT(MI_DBG_ERR, "Model not recognized!!! This model is not SGS offline model\n");
        return E_IPU_ERR_MISMATCH_MODEL;
    }

    IPU_PRINT(MI_DBG_API, "Model version: %.*s\n", (int)sizeof(pstModelHead->au8Version), pstModelHead->au8Version);

    if (memcmp(pstModelHead->au8Version, SGS_MODEL_VERSION, strlen(SGS_MODEL_VERSION)) != 0)
    {
        CamOsPrintf("Model version: %.*s doesn't match this platform\n", (int)sizeof(pstModelHead->au8Version),
                    pstModelHead->au8Version);
        return E_IPU_ERR_MISMATCH_MODEL;
    }

    if (pstModelHead->u64ImageSize && pstModelHead->u64ImageSize < sizeof(sgs_img_hdr))
    {
        CamOsPrintf("error: model size %llu is too small\n", pstModelHead->u64ImageSize);
        return E_IPU_ERR_MISMATCH_MODEL;
    }

    if (pstModelHead->u64ImageSize
        && (!_MI_IPU_IsInImage(pstModelHead, pstModelHead->u64ModelPrivateOffset, sizeof(SGS_AICommonMultiGraphInfo_t))
            || !_MI_IPU_IsInImage(pstModelHead, pstModelHead->u64RunTimeConfigOffset, sizeof(SGS_ImgRuntimeContext_t))))
    {
        CamOsPrintf("error: model header points outside the model\n");
        return E_IPU_ERR_MISMATCH_MODEL;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_IPU_ModelImgCheck(SerializedReadFunc pReadFunc, char *read_ctx, MI_PHY u64UserModelPhyAddr,
                                    MI_IPU_Model_Info_t *pstModelInfo)
{
    MI_IPU_Model_SubGraph_Info_t *pstSubGraph;
    sgs_img_hdr *pstModelHead;
    MI_S32 s32Ret;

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

    s32Ret = _MI_IPU_CheckModelHead(pstModelHead);
    if (s32Ret != MI_SUCCESS)
        goto EXIT;

    pstModelInfo->u32SubGraphCnt = 1;
    if (pstModelHead->u32ModelType == E_IPU_MODEL_TYPE_AICOMMON_MULTI_SUB_NET)
    {
        s32Ret = _MI_IPU_ReadExtGraphNum(pReadFunc, read_ctx, u64UserModelPhyAddr, pstModelHead, pstModelInfo);
        if (s32Ret != MI_SUCCESS)
            goto EXIT;
    }

    if (pstModelHead->u32ModelType == E_IPU_MODEL_TYPE_RESERVED)
    {
        CamOsPrintf("Not support YNR model\n");
        s32Ret = E_IPU_ERR_MISMATCH_MODEL;
        goto EXIT;
    }

    pstSubGraph = CamOsMemCalloc(pstModelInfo->u32SubGraphCnt, sizeof(*pstSubGraph));
    if (pstSubGraph == NULL)
    {
        CamOsPrintf("fail to allocate memory for model subgraph info\n");
        s32Ret = E_IPU_ERR_NOMEM;
        goto EXIT;
    }
    pstModelInfo->pstModelSubGraph = pstSubGraph;

    pstSubGraph->u32NonStackSize = pstModelHead->u64VariableBuffer1Size;
    pstSubGraph->u32StackSize = pstModelHead->u64VariableBuffer0Size;
    pstSubGraph->u32SwdispDataPhyAddr = pstModelHead->u64SwdispOffset;
    pstSubGraph->u32SwdispDataSize = pstModelHead->u64SwdispSize;

    pstModelInfo->u32UserModelAddr = u64UserModelPhyAddr >> IPU_PHY_ADDR_SHIFT;
    pstModelInfo->u32ModelPhyAddr = pstModelHead->u64ConstBufOffset;
    pstModelInfo->u32ModelSize = pstModelHead->u64ConstBufSize;
    pstModelInfo->u32ImgSize = pstModelHead->u64ImageSize;
    pstModelInfo->u32ModelType = pstModelHead->u32ModelType;
    if (pstModelHead->u32ModelType == E_IPU_MODEL_TYPE_AICOMMON
        || pstModelHead->u32ModelType == E_IPU_MODEL_TYPE_AICOMMON_MULTI_SUB_NET)
    {
        pstModelInfo->u8ExclusiveTask = pstModelHead->u32ModelProperty & 1;
        pstModelInfo->u8IpuAffinity = IPU_DEV_1;
    }
    else
    {
        pstModelInfo->u8ExclusiveTask = 0;
        pstModelInfo->u8IpuAffinity = IPU_DEV_0;
    }
    pstModelInfo->u8HeavyTask = pstModelHead->u32IPUWorkMode;
    pstModelInfo->u32IpuFwSize = pstModelHead->u64LfwSize & 0xffff;
    pstModelInfo->s32HashAlg = pstModelHead->eHashAlg;
    memcpy(pstModelInfo->u32Hash, pstModelHead->au32Hash, sizeof(pstModelInfo->u32Hash));

    s32Ret = _MI_IPU_ReadRuntimeInfo(pReadFunc, read_ctx, u64UserModelPhyAddr, pstModelHead, pstModelInfo);

EXIT:
    CamOsMemRelease(pstModelHead);

    return s32Ret;
}

static MI_IPU_TensorDescInternal_t *_MI_IPU_GetShapes(const MI_IPU_Chn_SubGraph_t *pstChnSubGraph, MI_BOOL InOut,
                                                      MI_U32 *pu32PortCount)
{
    const MI_IPU_SubNet_InputOutputDescInternal_t *pstDesc = &pstChnSubGraph->stChnInOutDesc;

    *pu32PortCount = InOut ? pstDesc->u32OutputTensorCount : pstDesc->u32InputTensorCount;

    return InOut ? pstDesc->astMI_OutputTensorShapes : pstDesc->astMI_InputTensorShapes;
}

static int _MI_IPU_AllocPrivateBuffer(MI_U32 u32ChnId, const MI_IPU_Chn_SubGraph_t *pstChnSubGraph,
                                      MI_IPU_PrivatePool_t *pvPool, MI_U32 depthSet, MI_BOOL InOut)
{
    MI_S32 s32Ret;
    char buffer_name[48];
    MI_U32 depth, port, portCount;
    MI_U32 buf_size;
    MI_IPU_TensorBuffer_t *pstBuffer;
    MI_IPU_TensorDescInternal_t *shape = _MI_IPU_GetShapes(pstChnSubGraph, InOut, &portCount);

    memset(pvPool, 0, sizeof(*pvPool));
    if (depthSet == 0)
        return MI_SUCCESS;

    pvPool->u32TotalDepth = depthSet;
    pvPool->u32TotalAvailable = depthSet;
    pvPool->pbAvailable = CamOsMemCalloc(1, depthSet * sizeof(MI_BOOL));
    pvPool->pstTensorBuffer = CamOsMemCalloc(1, depthSet * portCount * sizeof(MI_IPU_TensorBuffer_t));
    if (pvPool->pbAvailable == NULL || pvPool->pstTensorBuffer == NULL)
    {
        CamOsPrintf("Error: out of memory when allocate memory for private pool\n");
        return E_IPU_ERR_NOMEM;
    }

    pstBuffer = pvPool->pstTensorBuffer;
    for (depth = 0; depth < depthSet; depth++)
    {
        for (port = 0; port < portCount; port++, pstBuffer++)
        {
            buf_size = shape[port].s32AlignedBufSize;

            CamOsSnprintf(buffer_name, sizeof(buffer_name), "ipu_chn%u_%s_port%u_depth%u", u32ChnId,
                          InOut ? "output" : "input", port, depth);
            s32Ret = MI_SYS_PrivateDevChnHeapAlloc(0, E_MI_MODULE_ID_IPU, 0, u32ChnId, (MI_U8 *)buffer_name, buf_size,
                                                   &pstBuffer->u64PhyAddr, FALSE);
            if (s32Ret != MI_SUCCESS)
            {
                CamOsPrintf("fail to allocate memory for port%d from private poll, please adjust the configuration or "
                            "max depth of input-output buffers\n",
                            port);
                return s32Ret;
            }

            s32Ret = MI_SYS_Mmap(pstBuffer->u64PhyAddr, buf_size, &pstBuffer->pVirAddr, TRUE);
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

static void _MI_IPU_FreePrivateBuffer(MI_U32 u32ChnId, const MI_IPU_Chn_SubGraph_t *pstChnSubGraph,
                                      MI_IPU_PrivatePool_t *pvPool, MI_BOOL InOut)
{
    MI_U32 depth, port, portCount;
    MI_IPU_TensorBuffer_t *pstBuffer = pvPool->pstTensorBuffer;
    MI_IPU_TensorDescInternal_t *shape = _MI_IPU_GetShapes(pstChnSubGraph, InOut, &portCount);

    for (depth = 0; depth < pvPool->u32TotalDepth && pstBuffer != NULL; depth++)
    {
        for (port = 0; port < portCount; port++, pstBuffer++)
        {
            if (pstBuffer->pVirAddr)
            {
                MI_SYS_FlushInvCache(pstBuffer->pVirAddr, shape[port].s32AlignedBufSize);
                MI_SYS_Munmap(pstBuffer->pVirAddr, shape[port].s32AlignedBufSize);
            }
            if (pstBuffer->u64PhyAddr)
                _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pstBuffer->u64PhyAddr);
        }
    }

    CamOsMemRelease(pvPool->pstTensorBuffer);
    CamOsMemRelease(pvPool->pbAvailable);
    memset(pvPool, 0, sizeof(*pvPool));
}

static MI_IPU_CHN_t *_MI_IPU_ChnValidCheck(MI_IPU_CHN u32ChnId)
{
    if (u32ChnId >= MI_IPU_MAX_CHN_NUM || g_pstCHN[u32ChnId] == NULL)
    {
        CamOsPrintf("invalid Channel ID: %u\n", u32ChnId);
        return NULL;
    }

    return g_pstCHN[u32ChnId];
}

static MI_IPU_Chn_SubGraph_t *_MI_IPU_SubGraphValidCheck(const MI_IPU_CHN_t *pstCHN, MI_U32 u32SubGraphId)
{
    if (u32SubGraphId >= pstCHN->u32SubGraphCnt || pstCHN->pstChnSubGraph == NULL)
    {
        CamOsPrintf("invalid sub net ID: %u\n", u32SubGraphId);
        return NULL;
    }

    return &pstCHN->pstChnSubGraph[u32SubGraphId];
}

static MI_U32 _MI_IPU_GetTensorUnitDataSize(MI_IPU_ELEMENT_FORMAT eElmFormat)
{
    switch (eElmFormat)
    {
        case MI_IPU_FORMAT_INT16:
        case MI_IPU_FORMAT_UINT16:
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

static MI_IPU_ELEMENT_FORMAT TensorType_Mapping_Format(SGS_TensorType_e tensorType)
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
        case E_TENSOR_TYPE_UINT16:
            return MI_IPU_FORMAT_UINT16;
        default:
            return MI_IPU_FORMAT_UNKNOWN;
    }
}

static MI_IPU_ELEMENT_FORMAT DDRType_Mapping_U8_Format(SGS_TensorDDRType_e ddrType)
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
            return MI_IPU_FORMAT_GRAY;
        default:
            return MI_IPU_FORMAT_U8;
    }
}

static MI_U32 _MI_IPU_ShapeSize(const MI_IPU_TensorDescInternal_t *pstTensorDesc)
{
    MI_U32 i, u32Size = 1;

    for (i = 0; i < pstTensorDesc->u32TensorDim; i++)
        u32Size *= pstTensorDesc->u32TensorShape[i];

    return u32Size;
}

static void _MI_IPU_CalcTensorSize(const SGS_Tensor_t *pstTensor, MI_IPU_TensorDescInternal_t *pstTensorDesc)
{
    MI_U32 u32HAlign = pstTensor->u32HeightAlignment;
    MI_U32 u32WAlign = pstTensor->u32WidthAlignment;
    MI_U32 n = pstTensorDesc->u32TensorShape[0];
    MI_U32 h = pstTensorDesc->u32TensorShape[1];
    MI_U32 w = pstTensorDesc->u32TensorShape[2];
    MI_U32 c = pstTensorDesc->u32TensorShape[3];

    switch (pstTensor->eDDRType)
    {
        case E_TENSOR_DDR_TYPE_RGB:
        case E_TENSOR_DDR_TYPE_BGR:
        case E_TENSOR_DDR_TYPE_GRAY:
            pstTensorDesc->u32RealBufSize = n * IPU_ALIGN_UP(h, u32HAlign) * IPU_ALIGN_UP(w, u32WAlign) * c;
            break;
        case E_TENSOR_DDR_TYPE_RGBA:
        case E_TENSOR_DDR_TYPE_BGRA:
            pstTensorDesc->u32RealBufSize = n * h * IPU_ALIGN_UP(w, u32WAlign) * 4;
            break;
        case E_TENSOR_DDR_TYPE_YUV420:
            pstTensorDesc->u32RealBufSize = n * IPU_ALIGN_UP(w, u32WAlign) * (IPU_ALIGN_UP(h, u32HAlign) * 3 / 2);
            break;
        case E_TENSOR_DDR_TYPE_IPU_S16_NHWC:
        case E_TENSOR_DDR_TYPE_IPU_U16_NHWC:
            pstTensorDesc->u32RealBufSize = _MI_IPU_ShapeSize(pstTensorDesc) * sizeof(short);
            break;
        case E_TENSOR_DDR_TYPE_IPU_FLOAT32_NHWC:
            pstTensorDesc->u32RealBufSize = _MI_IPU_ShapeSize(pstTensorDesc) * sizeof(float);
            break;
        case E_TENSOR_DDR_TYPE_IPU_COMPLEX64_NHWC:
            pstTensorDesc->u32RealBufSize = _MI_IPU_ShapeSize(pstTensorDesc) * 2 * sizeof(float);
            break;
        default:
            CamOsPrintf("unknown tensor ddr type: %d\n", pstTensor->eDDRType);
            pstTensorDesc->u32RealBufSize = pstTensorDesc->s32AlignedBufSize;
            break;
    }

    pstTensorDesc->u32InputWidthAlignment = u32WAlign;
    pstTensorDesc->u32InputHeightAlignment = u32HAlign;
}

static MI_S32 _MI_IPU_SendVer2Drv(const char *lib_ver)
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

static MI_U32 _MI_IPU_Map_VariableGroup(MI_U32 u32VariableGroup)
{
    MI_U32 u32Group = u32VariableGroup - IPU_VARIABLE_GROUP_MAGIC;

    return u32Group < MI_IPU_MAX_VARIABLE_GROUP ? u32Group : 0;
}

static MI_U32 _MI_IPU_Map_CoreMask(MI_U32 u32CoreMask)
{
    return u32CoreMask & IPU_ALL_CORES ? u32CoreMask & IPU_ALL_CORES : IPU_DEFAULT_CORE;
}

static void _MI_IPU_PrintDevice(const char *szAction)
{
    MI_U32 u32DevId;

    IPU_PRINT(MI_DBG_API, "client [%d] %s IPU device, reference = ", getpid(), szAction);
    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
        IPU_PRINT(MI_DBG_API, "%d ", g_stDev.as32RefCnt[u32DevId]);
    IPU_PRINT(MI_DBG_API, "\n");
}

MI_S32 MI_IPU_CreateDevice(MI_IPU_DevAttr_t *pstDevAttr, SerializedReadFunc pReadFunc, char *pReadCtx, MI_U32 FWSize)
{
    MI_S32 s32Ret;
    MI_U32 u32DevId, u32Opened;
    MI_U32 u32CoreMask, u32VariableGroup, u32VariableSize;
    MI_IPU_DevParam_t stDevParam;
    MI_IPU_VariableGroup_Size_t *pstGroup;

    g_eDebugLevel = _MI_PRINT_GetDebugLevel(&stDeviceAttr);
    if (pstDevAttr == NULL)
    {
        CamOsPrintf("Error: device attribute is NULL\n");
        return -1;
    }

    u32CoreMask = _MI_IPU_Map_CoreMask(pstDevAttr->u32CoreMask);
    u32VariableGroup = _MI_IPU_Map_VariableGroup(pstDevAttr->u32VariableGroup);
    u32VariableSize = pstDevAttr->u32MaxVariableBufSize;
    pstGroup = &g_stDev.astVariableSizeInfo[u32VariableGroup];

    stDevParam.u32BootArg = u32CoreMask;
    stDevParam.u32VariableGroup = u32VariableGroup;
    stDevParam.u32VariableSize = u32VariableSize;

    CamOsMutexLock(&g_stDev.stDevLock);

    s32Ret = MI_SYSCALL(0, MI_IPU_CREATE_DEV, &stDevParam);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to create ipu dev(arg=0x%x), error code=%d\n", pstDevAttr->u32CoreMask, s32Ret);
        CamOsMutexUnlock(&g_stDev.stDevLock);
        CamOsPrintf("fail to create ipu device, boot args = %x\n", pstDevAttr->u32CoreMask);
        return s32Ret;
    }

    u32Opened = _MI_IPU_OpenCores();
    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
    {
        if (!(u32CoreMask & (1 << u32DevId)))
            continue;

        g_stDev.as32RefCnt[u32DevId]++;
        if (pstGroup->au32MaxVariableBufSize[u32DevId] < u32VariableSize)
            pstGroup->au32MaxVariableBufSize[u32DevId] = u32VariableSize;
        pstGroup->as32VariableRefCnt[u32DevId]++;
    }

    if (u32Opened == 0)
        _MI_IPU_SendVer2Drv(IPU_LIB_VERSION);

    _MI_IPU_PrintDevice("Create");

    CamOsMutexUnlock(&g_stDev.stDevLock);

    return MI_SUCCESS;
}

static MI_S32 _MI_IPU_DestroyDevice(MI_U32 u32CoreMask, MI_U32 u32VariableGroup)
{
    MI_S32 s32Ret;
    MI_U32 u32DevId;
    MI_IPU_DestroyParam_t stDestroyParam;
    MI_IPU_VariableGroup_Size_t *pstGroup = &g_stDev.astVariableSizeInfo[u32VariableGroup];

    CamOsMutexLock(&g_stDev.stDevLock);

    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
    {
        if (!(u32CoreMask & (1 << u32DevId)))
            continue;

        if (g_stDev.as32RefCnt[u32DevId] > 0)
            g_stDev.as32RefCnt[u32DevId]--;
        if (pstGroup->as32VariableRefCnt[u32DevId] > 0 && --pstGroup->as32VariableRefCnt[u32DevId] == 0)
            pstGroup->au32MaxVariableBufSize[u32DevId] = 0;
    }

    stDestroyParam.u32Ipu = u32CoreMask;
    stDestroyParam.u32VariableGroup = u32VariableGroup;
    s32Ret = MI_SYSCALL(0, MI_IPU_DESTROY_DEV, &stDestroyParam);

    _MI_IPU_PrintDevice("Destroy");

    CamOsMutexUnlock(&g_stDev.stDevLock);

    return s32Ret;
}

MI_S32 MI_IPU_DestroyDevice(void)
{
    return _MI_IPU_DestroyDevice(IPU_DEFAULT_CORE, 0);
}

MI_S32 MI_IPU_DestroyDeviceExt(MI_IPU_DevAttr_t *pstIPUDevAttr)
{
    return _MI_IPU_DestroyDevice(_MI_IPU_Map_CoreMask(pstIPUDevAttr->u32CoreMask),
                                 _MI_IPU_Map_VariableGroup(pstIPUDevAttr->u32VariableGroup));
}

static MI_S32 _MI_IPU_CheckModelDataSize(const MI_IPU_Model_Info_t *pstModelInfo, const char *pReadCtx,
                                         MI_PHY u64UserModelPhyAddr)
{
    MI_U32 i;
    char str[36];

    if (_MI_IPU_CheckSize("model image", pstModelInfo->u32ImgSize, pReadCtx, u64UserModelPhyAddr))
        return -1;

    if (_MI_IPU_CheckSize("model data", pstModelInfo->u32ModelSize, pReadCtx, u64UserModelPhyAddr))
        return -1;

    for (i = 0; i < pstModelInfo->pstModelSubGraph->u32TotalBatchTypes; i++)
    {
        CamOsSnprintf(str, sizeof(str), "offline cmd[%d]", i);
        if (_MI_IPU_CheckSize(str, pstModelInfo->pstModelSubGraph->au32OfflineCmdSize[i], pReadCtx, u64UserModelPhyAddr))
            return -1;
    }

    return MI_SUCCESS;
}

static MI_U32 _MI_IPU_Xor(const void *pBuf, MI_U32 u32Len)
{
    MI_U32 u32XORValue = 0;
    MI_U32 u32Size = u32Len / sizeof(MI_U32);
    MI_U32 i;
    const MI_U32 *pu32Data = pBuf;

    for (i = 0; i < u32Size; i++)
        u32XORValue ^= pu32Data[i];

    return u32XORValue;
}

static const void *_MI_IPU_InModel(const MI_IPU_CHN_t *pstCHN, MI_U64 u64Offset, MI_U64 u64Size)
{
    if (u64Offset > pstCHN->modelFileSize || u64Size > pstCHN->modelFileSize - u64Offset)
    {
        CamOsPrintf("tensor description is outside the model\n");
        return NULL;
    }

    return (const char *)pstCHN->pVirtualAddress + u64Offset;
}

static MI_S32 _MI_IPU_CopyName(const MI_IPU_CHN_t *pstCHN, char *szName, MI_U64 u64Offset, MI_U64 u64Length)
{
    const void *pName;

    if (u64Length > MAX_TENSOR_NAME_LEN - 1)
        u64Length = MAX_TENSOR_NAME_LEN - 1;
    if (u64Length)
    {
        pName = _MI_IPU_InModel(pstCHN, u64Offset, u64Length);
        if (pName == NULL)
            return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;
        memcpy(szName, pName, u64Length);
    }
    szName[u64Length] = 0;

    return MI_SUCCESS;
}

static MI_S32 _MI_IPU_ParseExtGraphs(const MI_IPU_CHN_t *pstCHN, MI_IPU_Model_Info_t *pstModelInfo,
                                     const SGS_AICommonExtSubInfo_t **ppstExtSubInfo)
{
    const sgs_img_hdr *pstModelHead = pstCHN->pVirtualAddress;
    const SGS_AICommonMultiGraphInfo_t *pstMultiGraphInfo;
    const SGS_AICommonExtSubInfo_t *pstExtSubInfo;
    const SGS_ImgRuntimeContext_t *pstContext;
    MI_IPU_Model_SubGraph_Info_t *pstModelSubGraph;
    MI_U32 i, u32ExtGraphNum = pstModelInfo->u32SubGraphCnt - 1;
    MI_S32 s32Ret;

    pstMultiGraphInfo = _MI_IPU_InModel(pstCHN, pstModelHead->u64ModelPrivateOffset, sizeof(*pstMultiGraphInfo));
    if (pstMultiGraphInfo == NULL)
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;

    pstExtSubInfo =
        _MI_IPU_InModel(pstCHN, pstMultiGraphInfo->u64ExtGraphInfoOffset, u32ExtGraphNum * sizeof(*pstExtSubInfo));
    pstContext = _MI_IPU_InModel(pstCHN, pstModelHead->u64RunTimeConfigOffset, (u32ExtGraphNum + 1) * sizeof(*pstContext));
    if (pstExtSubInfo == NULL || pstContext == NULL)
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;

    for (i = 0; i < u32ExtGraphNum; i++)
    {
        pstModelSubGraph = &pstModelInfo->pstModelSubGraph[i + 1];
        pstModelSubGraph->u32NonStackSize = pstExtSubInfo[i].u64VariableBuffer1Size;
        pstModelSubGraph->u32StackSize = pstExtSubInfo[i].u64VariableBuffer0Size;
        pstModelSubGraph->u32SwdispDataPhyAddr = 0;
        pstModelSubGraph->u32SwdispDataSize = 0;
        s32Ret = _MI_IPU_GetSubGraphInfoFromRuntimeInfo(&pstContext[i + 1], pstModelSubGraph);
        if (s32Ret != MI_SUCCESS)
            return s32Ret;

        s32Ret = _MI_IPU_CopyName(pstCHN, pstCHN->pstChnSubGraph[i + 1].name, pstExtSubInfo[i].u64SubGraphNameOffset,
                                  pstExtSubInfo[i].u32SubGraphNameLength);
        if (s32Ret != MI_SUCCESS)
            return s32Ret;
    }

    *ppstExtSubInfo = pstExtSubInfo;

    return _MI_IPU_CopyName(pstCHN, pstCHN->pstChnSubGraph->name, pstMultiGraphInfo->u64SubGraph0NameOffset,
                            pstMultiGraphInfo->u32SubGraph0NameLength);
}

static void _MI_IPU_SetSubGraphAddr(MI_IPU_Chn_SubGraph_t *pstChnSubGraph, MI_IPU_Model_SubGraph_Info_t *pstModelSubGraph,
                                    MI_PHY phyAddrModel)
{
    MI_U32 i;

    pstChnSubGraph->u32TotalBatchTypes = pstModelSubGraph->u32TotalBatchTypes;
    pstChnSubGraph->u8Classic = pstModelSubGraph->u8Classic;
    memcpy(pstChnSubGraph->au32BatchMode, pstModelSubGraph->au32BatchMode, sizeof(pstChnSubGraph->au32BatchMode));
    pstChnSubGraph->u32VariableSize = pstModelSubGraph->u32NonStackSize + pstModelSubGraph->u32StackSize;

    for (i = 0; i < pstModelSubGraph->u32TotalBatchTypes; i++)
    {
        pstModelSubGraph->au32OfflineCmdAddr[i] =
            (phyAddrModel + pstModelSubGraph->au32OfflineCmdAddr[i]) >> IPU_PHY_ADDR_SHIFT;
        pstModelSubGraph->au32MmuCfgAddr[i] = (phyAddrModel + pstModelSubGraph->au32MmuCfgAddr[i]) >> IPU_PHY_ADDR_SHIFT;
    }
    pstModelSubGraph->u32SwdispDataPhyAddr = (phyAddrModel + pstModelSubGraph->u32SwdispDataPhyAddr) >> IPU_PHY_ADDR_SHIFT;
}

static MI_S32 _MI_IPU_ParseAiispInfo(MI_IPU_CHN_t *pstCHN, const char **ppInExtraInfo, const char **ppOutExtraInfo)
{
    const sgs_img_hdr *pstModelHead = pstCHN->pVirtualAddress;
    const MI_IPU_SubNet_InputOutputDescInternal_t *pstDesc = &pstCHN->pstChnSubGraph->stChnInOutDesc;
    MI_IPU_SubNet_ModelPrivateData_t *pstPrivateData = pstCHN->stChnDesc.astModelPrivateData;
    MI_BOOL bV2 = pstCHN->u32ModelType == E_IPU_MODEL_TYPE_AIISP_MULTI_BLOCK;
    const SGS_ASAIInfo_t *pstInfo;
    const void *pAttr;
    MI_IPU_AiispDesc_t *pstAiispDesc;

    pstInfo = _MI_IPU_InModel(pstCHN,
                              pstModelHead->u64ModelPrivateOffset + (bV2 ? offsetof(SGS_ASAIInfoV2_t, stAsaiInfo) : 0),
                              sizeof(*pstInfo));
    if (pstInfo == NULL)
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;

    *ppInExtraInfo = _MI_IPU_InModel(pstCHN, pstInfo->u64InTensorExtraInfoOffset,
                                     pstDesc->u32InputTensorCount
                                         * (bV2 ? sizeof(SGS_ASAIInTensorExtraInfoV2_t) : sizeof(SGS_ASAIInTensorExtraInfo_t)));
    *ppOutExtraInfo =
        _MI_IPU_InModel(pstCHN, pstInfo->u64OutTensorExtraInfoOffset,
                        pstDesc->u32OutputTensorCount
                            * (bV2 ? sizeof(SGS_ASAIOutTensorExtraInfoV2_t) : sizeof(SGS_ASAIOutTensorExtraInfo_t)));
    if (*ppInExtraInfo == NULL || *ppOutExtraInfo == NULL)
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;

    pstCHN->stChnDesc.u32Type = IPU_CHN_DESC_AIISP;
    pstAiispDesc = CamOsMemCalloc(1, sizeof(*pstAiispDesc));
    if (pstAiispDesc == NULL)
    {
        IPU_PRINT(MI_DBG_ERR, "out of memory when malloc channel%u's description\n", pstCHN->u32ChnId);
        return E_IPU_ERR_NOMEM;
    }
    pstAiispDesc->u32AiispType = pstInfo->u16AiIspType;
    pstAiispDesc->u32AiispFeedbackType = pstInfo->u32FeedbackType;
    pstAiispDesc->u32RingMode = pstInfo->u16RingMode;
    pstPrivateData[0].u32SubType = 0;
    pstPrivateData[0].u32Size = sizeof(*pstAiispDesc);
    pstPrivateData[0].pData = pstAiispDesc;

    pstPrivateData[1].u32SubType = 1;
    if (pstInfo->s32AiIspAttrSizeInBytes > 0)
    {
        pAttr = _MI_IPU_InModel(pstCHN, pstInfo->u64AiIspAttrOffset, pstInfo->s32AiIspAttrSizeInBytes);
        if (pAttr == NULL)
            return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;
        pstPrivateData[1].pData = CamOsMemCalloc(1, pstInfo->s32AiIspAttrSizeInBytes);
        if (pstPrivateData[1].pData == NULL)
        {
            IPU_PRINT(MI_DBG_ERR, "out of memory when malloc channel%u's attribute data\n", pstCHN->u32ChnId);
            return E_IPU_ERR_NOMEM;
        }
        memcpy(pstPrivateData[1].pData, pAttr, pstInfo->s32AiIspAttrSizeInBytes);
        pstPrivateData[1].u32Size = pstInfo->s32AiIspAttrSizeInBytes;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_IPU_GetSharedBufIdx(const char *pExtraInfo, MI_BOOL bV2, MI_BOOL InOut, MI_U32 u32Port)
{
    if (pExtraInfo == NULL)
        return -1;

    if (InOut)
        return bV2 ? ((const SGS_ASAIOutTensorExtraInfoV2_t *)pExtraInfo)[u32Port].stTensorDescInfo.s32SharedBufIdx
                   : ((const SGS_ASAIOutTensorExtraInfo_t *)pExtraInfo)[u32Port].stTensorDescInfo.s32SharedBufIdx;

    return bV2 ? ((const SGS_ASAIInTensorExtraInfoV2_t *)pExtraInfo)[u32Port].stTensorDescInfo.s32SharedBufIdx
               : ((const SGS_ASAIInTensorExtraInfo_t *)pExtraInfo)[u32Port].stTensorDescInfo.s32SharedBufIdx;
}

static MI_S32 _MI_IPU_ParseTensors(const MI_IPU_CHN_t *pstCHN, const MI_IPU_Chn_SubGraph_t *pstChnSubGraph, MI_BOOL InOut,
                                   MI_U64 u64Offset, const char *pExtraInfo, const char *pReadCtx, MI_PHY u64UserModelPhyAddr)
{
    MI_U32 i, k, u32Count;
    MI_S32 s32Ret;
    char str[32];
    const SGS_Tensor_t *pstTensor;
    MI_IPU_TensorDescInternal_t *pstShape = _MI_IPU_GetShapes(pstChnSubGraph, InOut, &u32Count);

    pstTensor = _MI_IPU_InModel(pstCHN, u64Offset, u32Count * sizeof(*pstTensor));
    if (pstTensor == NULL)
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;

    for (i = 0; i < u32Count; i++, pstTensor++, pstShape++)
    {
        if ((MI_U32)pstTensor->s32TensorDim > MI_IPU_MAX_TENSOR_DIM)
        {
            CamOsPrintf("Error: %s tensor[%d] dimension %d exceeds limit\n", InOut ? "output" : "input", i,
                        pstTensor->s32TensorDim);
            return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;
        }

        pstShape->eElmFormat = TensorType_Mapping_Format(pstTensor->eTensorType);
        if (!InOut && pstShape->eElmFormat == MI_IPU_FORMAT_U8)
            pstShape->eElmFormat = DDRType_Mapping_U8_Format(pstTensor->eDDRType);
        pstShape->u32InnerMostStride = pstTensor->u32RootInnermostStride;
        pstShape->u32TensorDim = pstTensor->s32TensorDim;
        for (k = 0; k < pstShape->u32TensorDim; k++)
            pstShape->u32TensorShape[k] = pstTensor->s32Tensorshape[MI_IPU_MAX_TENSOR_DIM - pstShape->u32TensorDim + k];
        pstShape->u32BufSize = _MI_IPU_ShapeSize(pstShape) * _MI_IPU_GetTensorUnitDataSize(pstShape->eElmFormat);
        pstShape->s32AlignedBufSize = pstTensor->s64AlignedBufSize;
        if (InOut)
        {
            pstShape->bFp32Out = (pstTensor->s32ExtFlag >> 1) & 0x1;
            if (pstShape->bFp32Out && pstShape->eElmFormat == MI_IPU_FORMAT_INT16)
            {
                pstShape->s32AlignedBufSize *= 2;
                pstShape->u32BufSize *= 2;
            }
        }
        else
        {
            pstShape->bFp2s16 = pstTensor->s32ExtFlag & 0x1;
        }
        pstShape->bLayoutNCHW = (pstTensor->s32ExtFlag >> 8) & 0x1;

        CamOsSnprintf(str, sizeof(str), "%s buffer[%d]", InOut ? "output" : "input", i);
        if (_MI_IPU_CheckSize(str, pstShape->s32AlignedBufSize, pReadCtx, u64UserModelPhyAddr))
            return E_IPU_ERR_ILLEGAL_TENSOR_BUFFER_SIZE;

        if (pstShape->eElmFormat == MI_IPU_FORMAT_INT16)
        {
            pstShape->fScalar = pstTensor->fScalar;
            pstShape->s64ZeroPoint = pstTensor->s64ZeroPoint;
        }
        else
        {
            pstShape->fScalar = 1.0;
            pstShape->s64ZeroPoint = 0;
        }

        s32Ret = _MI_IPU_CopyName(pstCHN, (char *)pstShape->name, pstTensor->u64TensorNameOffset,
                                  pstTensor->u64TensorNameLength);
        if (s32Ret != MI_SUCCESS)
            return s32Ret;

        pstShape->s32SharedBufIdx = _MI_IPU_GetSharedBufIdx(
            pExtraInfo, pstCHN->u32ModelType == E_IPU_MODEL_TYPE_AIISP_MULTI_BLOCK, InOut, i);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_IPU_ParseModel(MI_IPU_CHN_t *pstCHN, MI_IPU_Model_Info_t *pstModelInfo, const char *pReadCtx,
                                 MI_PHY u64UserModelPhyAddr)
{
    MI_S32 s32Ret;
    MI_U32 i, port;
    MI_U64 u64InputOffset, u64OutputOffset;
    const char *pInExtraInfo = NULL, *pOutExtraInfo = NULL;
    const sgs_img_hdr *pstModelHead = pstCHN->pVirtualAddress;
    const SGS_AICommonExtSubInfo_t *pstExtSubInfo = NULL;
    const SGS_Tensor_t *pstTensor;
    MI_IPU_Chn_SubGraph_t *pstChnSubGraph;
    MI_IPU_SubNet_InputOutputDescInternal_t *pstDesc;

    if (pstCHN->u32SubGraphCnt > 1)
    {
        s32Ret = _MI_IPU_ParseExtGraphs(pstCHN, pstModelInfo, &pstExtSubInfo);
        if (s32Ret != MI_SUCCESS)
            return s32Ret;
    }

    pstModelInfo->u8ChnId = pstCHN->u32ChnId;
    pstModelInfo->u64ImgPhyAddr = pstCHN->phyAddrModel;
    pstModelInfo->u32ModelPhyAddr = (pstCHN->phyAddrModel + pstModelInfo->u32ModelPhyAddr) >> IPU_PHY_ADDR_SHIFT;

    for (i = 0; i < pstCHN->u32SubGraphCnt; i++)
    {
        pstChnSubGraph = &pstCHN->pstChnSubGraph[i];
        pstDesc = &pstChnSubGraph->stChnInOutDesc;
        _MI_IPU_SetSubGraphAddr(pstChnSubGraph, &pstModelInfo->pstModelSubGraph[i], pstCHN->phyAddrModel);

        pstDesc->u32InputTensorCount = i ? pstExtSubInfo[i - 1].s32InputNum : pstModelHead->s32InputNum;
        pstDesc->u32OutputTensorCount = i ? pstExtSubInfo[i - 1].s32OutputNum : pstModelHead->s32OutputNum;
        if (pstDesc->u32InputTensorCount == 0 || pstDesc->u32OutputTensorCount == 0)
        {
            CamOsPrintf("errors in InputTensorCount or OutputTensorCount\n");
            return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;
        }
        if (pstDesc->u32InputTensorCount > MI_IPU_MAX_INPUT_TENSOR_CNT
            || pstDesc->u32OutputTensorCount > MI_IPU_MAX_OUTPUT_TENSOR_CNT)
        {
            CamOsPrintf("tensor description is ERROR!!!InputCount:%d, OutputCount:%d\n", pstDesc->u32InputTensorCount,
                        pstDesc->u32OutputTensorCount);
            return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;
        }

        pstDesc->astMI_InputTensorShapes =
            CamOsMemCalloc(1, pstDesc->u32InputTensorCount * sizeof(*pstDesc->astMI_InputTensorShapes));
        pstDesc->astMI_OutputTensorShapes =
            CamOsMemCalloc(1, pstDesc->u32OutputTensorCount * sizeof(*pstDesc->astMI_OutputTensorShapes));
        if (pstDesc->astMI_InputTensorShapes == NULL || pstDesc->astMI_OutputTensorShapes == NULL)
        {
            IPU_PRINT(MI_DBG_ERR, "out of memory when malloc channel%u's inputTensorShapes\n", pstCHN->u32ChnId);
            return E_IPU_ERR_NOMEM;
        }
    }

    if (pstCHN->u32ModelType == E_IPU_MODEL_TYPE_AIISP || pstCHN->u32ModelType == E_IPU_MODEL_TYPE_AIISP_MULTI_BLOCK)
    {
        s32Ret = _MI_IPU_ParseAiispInfo(pstCHN, &pInExtraInfo, &pOutExtraInfo);
        if (s32Ret != MI_SUCCESS)
            return s32Ret;
    }

    for (i = 0; i < pstCHN->u32SubGraphCnt; i++)
    {
        pstChnSubGraph = &pstCHN->pstChnSubGraph[i];
        pstDesc = &pstChnSubGraph->stChnInOutDesc;
        u64InputOffset = i ? pstExtSubInfo[i - 1].u64InputOffset : pstModelHead->u64InputOffset;
        u64OutputOffset = i ? pstExtSubInfo[i - 1].u64OutputOffset : pstModelHead->u64OutputOffset;

        s32Ret = _MI_IPU_ParseTensors(pstCHN, pstChnSubGraph, FALSE, u64InputOffset, pInExtraInfo, pReadCtx,
                                      u64UserModelPhyAddr);
        if (s32Ret == MI_SUCCESS)
            s32Ret = _MI_IPU_ParseTensors(pstCHN, pstChnSubGraph, TRUE, u64OutputOffset, pOutExtraInfo, pReadCtx,
                                          u64UserModelPhyAddr);
        if (s32Ret != MI_SUCCESS)
            return s32Ret;

        pstTensor = _MI_IPU_InModel(pstCHN, u64InputOffset, pstDesc->u32InputTensorCount * sizeof(*pstTensor));
        if (pstTensor == NULL)
            return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;
        for (port = 0; port < pstDesc->u32InputTensorCount; port++)
            _MI_IPU_CalcTensorSize(&pstTensor[port], &pstDesc->astMI_InputTensorShapes[port]);

        for (port = 0; port < pstDesc->u32OutputTensorCount; port++)
            pstDesc->astMI_OutputTensorShapes[port].u32RealBufSize =
                _MI_IPU_ShapeSize(&pstDesc->astMI_OutputTensorShapes[port])
                * _MI_IPU_GetTensorUnitDataSize(pstDesc->astMI_OutputTensorShapes[port].eElmFormat);
    }

    return MI_SUCCESS;
}

static void _MI_IPU_FreeChannel(MI_IPU_CHN_t *pstCHN)
{
    MI_U32 i;

    g_pstCHN[pstCHN->u32ChnId] = NULL;

    CamOsMemRelease(pstCHN->stChnDesc.astModelPrivateData[0].pData);
    CamOsMemRelease(pstCHN->stChnDesc.astModelPrivateData[1].pData);
    CamOsMemRelease(pstCHN->pstCHNShare);
    for (i = 0; pstCHN->pstChnSubGraph != NULL && i < pstCHN->u32SubGraphCnt; i++)
    {
        CamOsMemRelease(pstCHN->pstChnSubGraph[i].stChnInOutDesc.astMI_InputTensorShapes);
        CamOsMemRelease(pstCHN->pstChnSubGraph[i].stChnInOutDesc.astMI_OutputTensorShapes);
    }
    CamOsMemRelease(pstCHN->pstChnSubGraph);
    CamOsMemRelease(pstCHN);
}

static MI_S32 _MI_IPU_CreateSubGraphPools(MI_IPU_CHN_t *pstCHN, const MI_IPU_ChnAttrInternal_t *pstChnAttr)
{
    MI_S32 s32Ret;
    MI_U32 i;
    MI_IPU_Chn_SubGraph_t *pstChnSubGraph;

    for (i = 0; i < pstCHN->u32SubGraphCnt; i++)
    {
        pstChnSubGraph = &pstCHN->pstChnSubGraph[i];
        if (!pstChnSubGraph->u8Classic || pstCHN->u32SubGraphCnt != 1)
        {
            if (pstChnAttr->u32InputBufDepth || pstChnAttr->u32OutputBufDepth)
                CamOsPrintf("mi ipu won't allocate input/output buffer for %s model\n",
                            pstChnSubGraph->u8Classic ? "multi graph" : "customized");
            continue;
        }

        s32Ret = _MI_IPU_AllocPrivateBuffer(pstCHN->u32ChnId, pstChnSubGraph, &pstChnSubGraph->privateInputPool,
                                            pstChnAttr->u32InputBufDepth * pstChnAttr->u32BatchMax, FALSE);
        if (s32Ret == MI_SUCCESS)
            s32Ret = _MI_IPU_AllocPrivateBuffer(pstCHN->u32ChnId, pstChnSubGraph, &pstChnSubGraph->privateOutputPool,
                                                pstChnAttr->u32OutputBufDepth * pstChnAttr->u32BatchMax, TRUE);
        if (s32Ret != MI_SUCCESS)
        {
            _MI_IPU_FreePrivateBuffer(pstCHN->u32ChnId, pstChnSubGraph, &pstChnSubGraph->privateOutputPool, TRUE);
            _MI_IPU_FreePrivateBuffer(pstCHN->u32ChnId, pstChnSubGraph, &pstChnSubGraph->privateInputPool, FALSE);
            return E_IPU_ERR_NOBUF;
        }

        pstChnSubGraph->u32InputBufDepth = pstChnAttr->u32InputBufDepth;
        pstChnSubGraph->u32OutputBufDepth = pstChnAttr->u32OutputBufDepth;
        pstChnSubGraph->u32BatchMax = pstChnAttr->u32BatchMax;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_IPU_CheckMulticore(void)
{
    MI_U32 u32DevId, u32Open = _MI_IPU_OpenCores();

    if (u32Open == IPU_ALL_CORES)
        return MI_SUCCESS;

    IPU_PRINT(MI_DBG_ERR, "client [%d] error: please open ", getpid());
    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
    {
        if (!(u32Open & (1 << u32DevId)))
            IPU_PRINT(MI_DBG_ERR, "ipu%u ", u32DevId);
    }
    IPU_PRINT(MI_DBG_ERR, "because the model is multicore mode\n");

    return E_IPU_ERR_NO_MULTICORE_ENV;
}

static MI_S32 _MI_IPU_LoadModel(MI_IPU_CHN_t *pstCHN, MI_IPU_ModelMap_t *pstMap, MI_PHY u64UserModelPhyAddr,
                                SerializedReadFunc pReadFunc, char *pReadCtx)
{
    char str[32];

    if (u64UserModelPhyAddr)
    {
        if (_MI_IPU_MapModel(u64UserModelPhyAddr, pstCHN->modelFileSize, pstMap) != MI_SUCCESS)
        {
            CamOsPrintf("map user model failed\n");
            return E_IPU_ERR_MAP;
        }
        pstCHN->phyAddrModel = u64UserModelPhyAddr;
        pstCHN->pVirtualAddress = pstMap->pData;
        return MI_SUCCESS;
    }

    CamOsSnprintf(str, sizeof(str), "ipu_chn%u_network", pstCHN->u32ChnId);
    if (MI_SYS_PrivateDevChnHeapAlloc(0, E_MI_MODULE_ID_IPU, 0, pstCHN->u32ChnId, (MI_U8 *)str, pstCHN->modelFileSize,
                                      &pstCHN->phyAddrModel, FALSE)
        != MI_SUCCESS)
        return E_IPU_ERR_NOBUF;

    if (MI_SYS_Mmap(pstCHN->phyAddrModel, pstCHN->modelFileSize, &pstMap->pBase, TRUE) != MI_SUCCESS)
    {
        _MI_IPU_PrivateDevChnHeapFree(pstCHN->u32ChnId, pstCHN->phyAddrModel);
        CamOsPrintf("map model failed\n");
        return E_IPU_ERR_MAP;
    }
    pstMap->u32Size = pstCHN->modelFileSize;
    pstCHN->pVirtualAddress = pstMap->pBase;

    if (pReadFunc(pstCHN->pVirtualAddress, 0, pstCHN->modelFileSize, pReadCtx) != 0)
    {
        MI_SYS_FlushInvCache(pstCHN->pVirtualAddress, pstCHN->modelFileSize);
        MI_SYS_Munmap(pstCHN->pVirtualAddress, pstCHN->modelFileSize);
        _MI_IPU_PrivateDevChnHeapFree(pstCHN->u32ChnId, pstCHN->phyAddrModel);
        return E_IPU_ERR_FILE_OPERATION;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_IPU_CreateModelChannel(MI_IPU_CHN *ptChnId, MI_IPU_ChnAttrInternal_t *pstChnAttr, MI_U32 u32Affinity,
                                         MI_IPU_Model_Info_t *pstModelInfo, SerializedReadFunc pReadFunc, char *pReadCtx)
{
    MI_S32 s32Ret;
    MI_U32 i;
    MI_IPU_CHN u32ChnId = IPU_INVALID_CHN_ID;
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_ModelMap_t stMap = {0};

    MI_SYSCALL(0, MI_IPU_GET_CHANNEL_ID, &u32ChnId);
    if (u32ChnId >= MI_IPU_MAX_CHN_NUM)
    {
        CamOsPrintf("no available IPU channel\n");
        return E_IPU_ERR_NO_AVAILABLE_CHNID;
    }

    pstCHN = CamOsMemCalloc(1, sizeof(MI_IPU_CHN_t));
    if (pstCHN == NULL)
    {
        CamOsPrintf("out of memory when malloc channel%u\n", u32ChnId);
        _MI_IPU_PutChannelId(&u32ChnId);
        return E_IPU_ERR_NOMEM;
    }
    pstCHN->u32ChnId = u32ChnId;
    pstCHN->u32SubGraphCnt = pstModelInfo->u32SubGraphCnt;
    pstCHN->modelFileSize = pstModelInfo->u32ImgSize;
    pstCHN->s32HashAlg = pstModelInfo->s32HashAlg;
    memcpy(pstCHN->u32Hash, pstModelInfo->u32Hash, sizeof(pstCHN->u32Hash));
    pstCHN->u32ModelType = pstModelInfo->u32ModelType;
    pstCHN->pstChnSubGraph = CamOsMemCalloc(pstCHN->u32SubGraphCnt, sizeof(MI_IPU_Chn_SubGraph_t));
    if (pstCHN->pstChnSubGraph == NULL)
    {
        CamOsPrintf("out of memory when malloc channel%u subgraph info\n", u32ChnId);
        s32Ret = E_IPU_ERR_NOMEM;
        goto ERR_FREE_CHANNEL;
    }

    s32Ret = _MI_IPU_LoadModel(pstCHN, &stMap, pstChnAttr->u64UserModelPhyAddr, pReadFunc, pReadCtx);
    if (s32Ret != MI_SUCCESS)
        goto ERR_FREE_CHANNEL;

    s32Ret = _MI_IPU_ParseModel(pstCHN, pstModelInfo, pReadCtx, pstChnAttr->u64UserModelPhyAddr);
    if (s32Ret != MI_SUCCESS)
        goto ERR_FREE_MODEL;

    if (u32Affinity != IPU_ALL_CORES)
        pstModelInfo->u8IpuAffinity = u32Affinity;
    pstCHN->u32ChnAffinity = pstModelInfo->u8IpuAffinity;

    if (pstChnAttr->u64UserModelPhyAddr == 0)
        MI_SYS_FlushInvCache(pstCHN->pVirtualAddress, pstCHN->modelFileSize);

    s32Ret = MI_SYSCALL(0, MI_IPU_CREATE_CHN, pstModelInfo);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to create channel%u\n", u32ChnId);
        goto ERR_FREE_MODEL;
    }

    s32Ret = _MI_IPU_CreateSubGraphPools(pstCHN, pstChnAttr);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_IPU_DestroyCHN(u32ChnId);
        goto ERR_FREE_MODEL;
    }

    for (i = 0; i < pstCHN->u32SubGraphCnt; i++)
    {
        CamOsMutexInit(&pstCHN->pstChnSubGraph[i].inputBufferLock);
        CamOsMutexInit(&pstCHN->pstChnSubGraph[i].outputBufferLock);
    }

    MI_SYS_Munmap(stMap.pBase, stMap.u32Size);
    pstCHN->pVirtualAddress = NULL;
    pstCHN->u64UserModelPhyAddr = pstChnAttr->u64UserModelPhyAddr;
    g_pstCHN[u32ChnId] = pstCHN;
    *ptChnId = u32ChnId;

    IPU_PRINT(MI_DBG_API, "client [%d] Create IPU channel %u\n", getpid(), u32ChnId);

    return MI_SUCCESS;

ERR_FREE_MODEL:
    if (pstChnAttr->u64UserModelPhyAddr == 0)
        MI_SYS_FlushInvCache(pstCHN->pVirtualAddress, pstCHN->modelFileSize);
    MI_SYS_Munmap(stMap.pBase, stMap.u32Size);
    if (pstChnAttr->u64UserModelPhyAddr == 0)
        _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pstCHN->phyAddrModel);
ERR_FREE_CHANNEL:
    _MI_IPU_FreeChannel(pstCHN);
    _MI_IPU_PutChannelId(&u32ChnId);

    return s32Ret;
}

static MI_S32 _MI_IPU_CreateCHNWrap(MI_IPU_CHN *ptChnId, MI_IPU_ChnAttrInternal_t *pstChnAttr, SerializedReadFunc pReadFunc,
                                    char *pReadCtx)
{
    MI_S32 s32Ret;
    MI_U32 u32Affinity = pstChnAttr->u32IpuAffinity & IPU_ALL_CORES;
    MI_IPU_Model_Info_t stModelInfo = {0};
    MI_IPU_ModelMap_t stMap = {0};

    if (u32Affinity == 0)
        u32Affinity = IPU_ALL_CORES;
    if ((_MI_IPU_OpenCores() & u32Affinity) == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    if (pstChnAttr->u32InputBufDepth > MAX_IPU_INPUT_OUTPUT_BUF_DEPTH
        || pstChnAttr->u32OutputBufDepth > MAX_IPU_INPUT_OUTPUT_BUF_DEPTH)
    {
        CamOsPrintf("input or output buffer depth is big than max depth(%d)\n", MAX_IPU_INPUT_OUTPUT_BUF_DEPTH);
        return E_IPU_ERR_ILLEGAL_BUFFER_DEPTH;
    }

    if (pReadFunc == NULL)
        pReadFunc = pstChnAttr->u64UserModelPhyAddr ? _MI_IPU_DefaultMemReadFunc : _MI_IPU_DefaultReadFunc;

    if (pstChnAttr->u64UserModelPhyAddr)
    {
        s32Ret = _MI_IPU_MapModel(pstChnAttr->u64UserModelPhyAddr, sizeof(sgs_img_hdr), &stMap);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsPrintf("Error: fail to map user's model physical address, error=%d\n", s32Ret);
            return E_IPU_ERR_MAP;
        }
        pReadCtx = stMap.pData;
    }
    else if (pReadCtx == NULL)
    {
        CamOsPrintf("Error: offline model file path is empty!!!\n");
        return E_IPU_ERR_FAILED;
    }

    s32Ret = _MI_IPU_ModelImgCheck(pReadFunc, pReadCtx, pstChnAttr->u64UserModelPhyAddr, &stModelInfo);
    if (pstChnAttr->u64UserModelPhyAddr)
        MI_SYS_Munmap(stMap.pBase, stMap.u32Size);
    if (s32Ret != MI_SUCCESS)
        goto EXIT;

    if ((_MI_IPU_OpenCores() & stModelInfo.u8IpuAffinity) == 0)
    {
        s32Ret = E_IPU_ERR_NO_CREATED_IPU_DEVICE;
        goto EXIT;
    }

    s32Ret = _MI_IPU_CheckModelDataSize(&stModelInfo, pReadCtx, pstChnAttr->u64UserModelPhyAddr);
    if (s32Ret != MI_SUCCESS)
        goto EXIT;

    if (stModelInfo.u8HeavyTask)
    {
        s32Ret = _MI_IPU_CheckMulticore();
        if (s32Ret != MI_SUCCESS)
            goto EXIT;
    }

    s32Ret = _MI_IPU_CreateModelChannel(ptChnId, pstChnAttr, u32Affinity, &stModelInfo, pReadFunc, pReadCtx);

EXIT:
    CamOsMemRelease(stModelInfo.pstModelSubGraph);

    return s32Ret;
}

MI_S32 MI_IPU_CreateCHN(MI_IPU_CHN *ptChnId, MI_IPUChnAttr_t *pstChnAttr, SerializedReadFunc pReadFunc, char *pReadCtx)
{
    MI_S32 s32Ret;
    MI_IPU_ChnAttrInternal_t stChnAttrInternal = {0};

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

    CamOsMutexLock(&g_stDev.CHNLock);
    s32Ret = _MI_IPU_CreateCHNWrap(ptChnId, &stChnAttrInternal, pReadFunc, pReadCtx);
    CamOsMutexUnlock(&g_stDev.CHNLock);

    return s32Ret;
}

MI_S32 MI_IPU_CreateCHNWithUserMem(MI_IPU_CHN *ptChnId, MI_IPUChnAttr_t *pstChnAttr, MI_PHY u64ModelPA)
{
    MI_S32 s32Ret;
    MI_IPU_ChnAttrInternal_t stChnAttrInternal = {0};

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
    stChnAttrInternal.u64UserModelPhyAddr = u64ModelPA;

    CamOsMutexLock(&g_stDev.CHNLock);
    s32Ret = _MI_IPU_CreateCHNWrap(ptChnId, &stChnAttrInternal, NULL, NULL);
    CamOsMutexUnlock(&g_stDev.CHNLock);

    return s32Ret;
}

static MI_S32 _MI_IPU_DestroyCHNWrap(MI_IPU_CHN u32ChnId)
{
    MI_S32 s32Ret;
    MI_U32 i;
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_Chn_SubGraph_t *pstChnSubGraph;

    if (_MI_IPU_OpenCores() == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    for (i = 0; i < pstCHN->u32SubGraphCnt; i++)
    {
        pstChnSubGraph = &pstCHN->pstChnSubGraph[i];
        CamOsMutexDestroy(&pstChnSubGraph->inputBufferLock);
        CamOsMutexDestroy(&pstChnSubGraph->outputBufferLock);
        _MI_IPU_FreePrivateBuffer(u32ChnId, pstChnSubGraph, &pstChnSubGraph->privateOutputPool, TRUE);
        _MI_IPU_FreePrivateBuffer(u32ChnId, pstChnSubGraph, &pstChnSubGraph->privateInputPool, FALSE);
    }

    s32Ret = _MI_IPU_DestroyCHN(u32ChnId);
    if (s32Ret != IPU_CHN_KEPT_BY_DRIVER)
    {
        if (pstCHN->u64IpuFwPhyAddrExt)
            _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pstCHN->u64IpuFwPhyAddrExt);
        if (pstCHN->u64UserModelPhyAddr == 0)
            _MI_IPU_PrivateDevChnHeapFree(u32ChnId, pstCHN->phyAddrModel);
    }

    _MI_IPU_FreeChannel(pstCHN);

    if (s32Ret != IPU_CHN_KEPT_BY_DRIVER)
        s32Ret = _MI_IPU_PutChannelId(&u32ChnId);

    IPU_PRINT(MI_DBG_API, "client [%d] Destroy IPU channel %u\n", getpid(), u32ChnId);

    return s32Ret;
}

MI_S32 MI_IPU_DestroyCHN(MI_IPU_CHN u32ChnId)
{
    MI_S32 s32Ret;

    CamOsMutexLock(&g_stDev.CHNLock);
    s32Ret = _MI_IPU_DestroyCHNWrap(u32ChnId);
    CamOsMutexUnlock(&g_stDev.CHNLock);

    return s32Ret;
}

static MI_S32 _MI_IPU_AllocSyncBuffer(MI_U32 u32Size, MI_PHY *pu64PhyAddr, void *ppVirAddr)
{
    if (MI_SYS_MMA_Alloc(0, NULL, u32Size, pu64PhyAddr) != MI_SUCCESS)
    {
        CamOsPrintf("Error: out of buffer when allocate temp buffer\n");
        return E_IPU_ERR_NOBUF;
    }

    if (MI_SYS_Mmap(*pu64PhyAddr, u32Size, ppVirAddr, TRUE) != MI_SUCCESS)
    {
        MI_SYS_MMA_Free(0, *pu64PhyAddr);
        CamOsPrintf("Error: mapping temp buffer\n");
        return E_IPU_ERR_MAP;
    }

    return MI_SUCCESS;
}

static void _MI_IPU_FreeSyncBuffer(MI_U32 u32Size, MI_PHY u64PhyAddr, void *pVirAddr)
{
    MI_SYS_Munmap(pVirAddr, u32Size);
    MI_SYS_MMA_Free(0, u64PhyAddr);
}

static MI_S32 _MI_IPU_SyncInterProcess(MI_IPU_CHN u32ChnId, MI_IPU_InterProcess_ResType_e eResType,
                                       MI_IPU_InterProcess_OpType_e eOpType, void *pBuffer, MI_U32 u32Size, MI_PHY u64PhyAddr)
{
    MI_IPU_SyncInterProcessRes_t stSyncChn;

    MI_SYS_FlushInvCache(pBuffer, u32Size);
    memset(&stSyncChn, 0, sizeof(stSyncChn));
    stSyncChn.u32ChnId = u32ChnId;
    stSyncChn.u64PhyAddr = u64PhyAddr;
    stSyncChn.eResType = eResType;
    stSyncChn.eOpType = eOpType;

    return MI_SYSCALL(0, MI_IPU_SYNC_INTERPROCESS, &stSyncChn);
}

static MI_S32 _MI_IPU_CopySharedChannel(MI_IPU_CHN u32ChnId, const MI_IPU_CHN_Share_t *pstShare)
{
    MI_U32 u32InputSize, u32OutputSize;
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_Chn_SubGraph_t *pstChnSubGraph;
    MI_IPU_SubNet_InputOutputDescInternal_t *pstDesc;

    if (pstShare->stChnInOutDesc.u32InputTensorCount > MI_IPU_MAX_INPUT_TENSOR_CNT
        || pstShare->stChnInOutDesc.u32OutputTensorCount > MI_IPU_MAX_OUTPUT_TENSOR_CNT
        || pstShare->u32TotalBatchTypes > MI_IPU_MAX_BATCH_TYPE_NUM)
    {
        CamOsPrintf("tensor description is ERROR!!!InputCount:%d, OutputCount:%d\n",
                    pstShare->stChnInOutDesc.u32InputTensorCount, pstShare->stChnInOutDesc.u32OutputTensorCount);
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;
    }

    pstCHN = CamOsMemCalloc(1, sizeof(*pstCHN));
    if (pstCHN == NULL)
    {
        CamOsPrintf("fail to allocate memory to sync interprocess channel\n");
        return E_IPU_ERR_NOMEM;
    }
    pstCHN->u32ChnId = u32ChnId;
    pstCHN->pstChnSubGraph = CamOsMemCalloc(1, sizeof(*pstChnSubGraph));
    if (pstCHN->pstChnSubGraph == NULL)
        goto ERR_FREE_CHANNEL;
    pstCHN->u32SubGraphCnt = 1;

    pstChnSubGraph = pstCHN->pstChnSubGraph;
    pstDesc = &pstChnSubGraph->stChnInOutDesc;
    pstDesc->u32InputTensorCount = pstShare->stChnInOutDesc.u32InputTensorCount;
    pstDesc->u32OutputTensorCount = pstShare->stChnInOutDesc.u32OutputTensorCount;
    u32InputSize = pstDesc->u32InputTensorCount * sizeof(MI_IPU_TensorDescInternal_t);
    u32OutputSize = pstDesc->u32OutputTensorCount * sizeof(MI_IPU_TensorDescInternal_t);
    pstDesc->astMI_InputTensorShapes = CamOsMemCalloc(1, u32InputSize);
    pstDesc->astMI_OutputTensorShapes = CamOsMemCalloc(1, u32OutputSize);
    if (pstDesc->astMI_InputTensorShapes == NULL || pstDesc->astMI_OutputTensorShapes == NULL)
        goto ERR_FREE_CHANNEL;
    memcpy(pstDesc->astMI_InputTensorShapes, pstShare->stChnInOutDesc.astMI_InputTensorShapes, u32InputSize);
    memcpy(pstDesc->astMI_OutputTensorShapes, pstShare->stChnInOutDesc.astMI_OutputTensorShapes, u32OutputSize);

    pstCHN->modelFileSize = pstShare->modelFileSize;
    pstCHN->phyAddrModel = pstShare->phyAddrModel;
    pstCHN->s32HashAlg = pstShare->s32HashAlg;
    memcpy(pstCHN->u32Hash, pstShare->u32Hash, sizeof(pstCHN->u32Hash));
    pstCHN->u64UserModelPhyAddr = pstShare->u64UserModelPhyAddr;
    pstCHN->u64IpuFwPhyAddrExt = pstShare->u64IpuFwPhyAddrExt;
    pstCHN->bUseXor = pstShare->bUseXor;
    pstCHN->u32ModelXorVal = pstShare->u32ModelXorVal;
    pstCHN->u32ChnAffinity = IPU_DEFAULT_CORE;
    pstCHN->bDupChn = TRUE;
    pstChnSubGraph->u32TotalBatchTypes = pstShare->u32TotalBatchTypes;
    memcpy(pstChnSubGraph->au32BatchMode, pstShare->au32BatchMode, sizeof(pstChnSubGraph->au32BatchMode));
    pstChnSubGraph->u32VariableSize = pstShare->u32VariableSize;
    pstChnSubGraph->u8Classic = pstShare->u8Classic;
    CamOsMutexInit(&pstChnSubGraph->inputBufferLock);
    CamOsMutexInit(&pstChnSubGraph->outputBufferLock);
    g_pstCHN[u32ChnId] = pstCHN;

    return MI_SUCCESS;

ERR_FREE_CHANNEL:
    _MI_IPU_FreeChannel(pstCHN);
    CamOsPrintf("out of memory when malloc channel%u's TensorShapes\n", u32ChnId);

    return E_IPU_ERR_NOMEM;
}

MI_S32 MI_IPU_DupCHN(MI_IPU_CHN u32ChnId)
{
    MI_S32 s32Ret;
    MI_PHY u64PhyAddr;
    MI_IPU_CHN_Share_t *pstShare;
    MI_SYS_RunEnv_e eRunEnv;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return E_IPU_ERR_FAILED;
    if (eRunEnv != E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE)
        return E_IPU_ERR_PERMISSION_DENIED;
    if (u32ChnId >= MI_IPU_MAX_CHN_NUM)
    {
        CamOsPrintf("invalid Channel ID: %u\n", u32ChnId);
        return E_IPU_ERR_INVALID_CHNID;
    }

    CamOsMutexLock(&g_stDev.CHNLock);
    if (g_pstCHN[u32ChnId] != NULL)
    {
        s32Ret = E_IPU_ERR_CHNID_EXIST;
        goto EXIT;
    }

    s32Ret = _MI_IPU_AllocSyncBuffer(sizeof(*pstShare), &u64PhyAddr, &pstShare);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to allocate buffer to sync interprocess channel\n");
        goto EXIT;
    }

    s32Ret = _MI_IPU_SyncInterProcess(u32ChnId, E_INTER_PROCESS_CHN_ID, E_INTER_PROCESS_GET_TENSORS, pstShare,
                                      sizeof(*pstShare), u64PhyAddr);
    if (s32Ret == MI_SUCCESS)
        s32Ret = _MI_IPU_CopySharedChannel(u32ChnId, pstShare);
    _MI_IPU_FreeSyncBuffer(sizeof(*pstShare), u64PhyAddr, pstShare);

EXIT:
    CamOsMutexUnlock(&g_stDev.CHNLock);

    return s32Ret;
}

static void _MI_IPU_FillTensorDesc(MI_IPU_TensorDesc_t *pstDesc, const MI_IPU_TensorDescInternal_t *pstShape, MI_BOOL InOut)
{
    MI_BOOL bFp32 = pstShape->eElmFormat == MI_IPU_FORMAT_INT16 && (InOut ? pstShape->bFp32Out : pstShape->bFp2s16);

    pstDesc->eElmFormat = bFp32 ? MI_IPU_FORMAT_FP32 : pstShape->eElmFormat;
    pstDesc->fScalar = bFp32 ? 1.0 : pstShape->fScalar;
    pstDesc->s64ZeroPoint = bFp32 ? 0 : pstShape->s64ZeroPoint;
    pstDesc->u32InnerMostStride = bFp32 && InOut ? pstShape->u32InnerMostStride * 2 : pstShape->u32InnerMostStride;
    pstDesc->u32TensorDim = pstShape->u32TensorDim;
    memcpy(pstDesc->u32TensorShape, pstShape->u32TensorShape, sizeof(pstDesc->u32TensorShape));
    strcpy(pstDesc->name, (const char *)pstShape->name);
    pstDesc->s32AlignedBufSize = pstShape->s32AlignedBufSize;
    pstDesc->u32BufSize = pstShape->u32RealBufSize;
    pstDesc->u32InputWidthAlignment = InOut ? 1 : pstShape->u32InputWidthAlignment;
    pstDesc->u32InputHeightAlignment = InOut ? 1 : pstShape->u32InputHeightAlignment;
    pstDesc->eLayoutType = pstShape->bLayoutNCHW ? E_IPU_LAYOUT_TYPE_NCHW : E_IPU_LAYOUT_TYPE_NHWC;
    pstDesc->s32SharedBufIdx = pstShape->s32SharedBufIdx;
}

static MI_S32 _MI_IPU_GetSubNetInOutTensorDesc(MI_IPU_CHN u32ChnId, MI_IPU_SubNet_InputOutputDesc_t *pstDesc,
                                               MI_U32 u32SubNetId)
{
    MI_U32 port;
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_Chn_SubGraph_t *pstChnSubGraph;
    MI_IPU_SubNet_InputOutputDescInternal_t *pstInOutDesc;

    if (_MI_IPU_OpenCores() == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    pstChnSubGraph = _MI_IPU_SubGraphValidCheck(pstCHN, u32SubNetId);
    if (pstChnSubGraph == NULL)
        return E_IPU_ERR_INVALID_SUBNET_ID;

    pstInOutDesc = &pstChnSubGraph->stChnInOutDesc;
    memset(pstDesc, 0, sizeof(MI_IPU_SubNet_InputOutputDesc_t));
    pstDesc->u32InputTensorCount = pstInOutDesc->u32InputTensorCount;
    pstDesc->u32OutputTensorCount = pstInOutDesc->u32OutputTensorCount;
    for (port = 0; port < pstDesc->u32InputTensorCount; port++)
        _MI_IPU_FillTensorDesc(&pstDesc->astMI_InputTensorDescs[port], &pstInOutDesc->astMI_InputTensorShapes[port], FALSE);
    for (port = 0; port < pstDesc->u32OutputTensorCount; port++)
        _MI_IPU_FillTensorDesc(&pstDesc->astMI_OutputTensorDescs[port], &pstInOutDesc->astMI_OutputTensorShapes[port], TRUE);

    return MI_SUCCESS;
}

MI_S32 MI_IPU_GetInOutTensorDesc(MI_IPU_CHN u32ChnId, MI_IPU_SubNet_InputOutputDesc_t *pstDesc)
{
    return _MI_IPU_GetSubNetInOutTensorDesc(u32ChnId, pstDesc, 0);
}

MI_S32 MI_IPU_GetSubNetDesc(MI_IPU_CHN u32ChnId, MI_IPU_ModelDesc_t *pstDesc)
{
    MI_S32 s32Ret;
    MI_U32 i;
    MI_IPU_CHN_t *pstCHN;

    if (pstDesc == NULL)
    {
        CamOsPrintf("Error: pstDesc is NULL\n");
        return E_IPU_ERR_FAILED;
    }

    if (_MI_IPU_OpenCores() == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    for (i = 0; i < pstCHN->u32SubGraphCnt; i++)
    {
        s32Ret = _MI_IPU_GetSubNetInOutTensorDesc(u32ChnId, &pstDesc->astSubNetDesc[i].stSubNetInputOutputDesc, i);
        if (s32Ret != MI_SUCCESS)
            return s32Ret;
        pstDesc->astSubNetDesc[i].u32SubNetId = i;
        memcpy(pstDesc->astSubNetDesc[i].name, pstCHN->pstChnSubGraph[i].name, sizeof(pstDesc->astSubNetDesc[i].name));
    }
    pstDesc->u32SubNetNum = pstCHN->u32SubGraphCnt;

    return MI_SUCCESS;
}

MI_S32 MI_IPU_GetChannelDesc(MI_IPU_CHN u32ChnId, MI_IPU_SubNet_ChannelDesc_t *pstDesc)
{
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_SubNet_ModelPrivateData_t *pstPrivateData;

    if (_MI_IPU_OpenCores() == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    if (pstDesc->u32Type != IPU_CHN_DESC_AIISP || pstDesc->u32SubType > 1)
    {
        CamOsPrintf("channel private data type(%u:%u) is invalid\n", pstDesc->u32Type, pstDesc->u32SubType);
        return E_IPU_ERR_FAILED;
    }

    pstPrivateData = &pstCHN->stChnDesc.astModelPrivateData[pstDesc->u32SubType];
    pstDesc->u32Size = pstPrivateData->u32Size;
    pstDesc->ppData = &pstPrivateData->pData;

    return MI_SUCCESS;
}

static MI_S32 _MI_IPU_GetBuffer(const MI_IPU_Chn_SubGraph_t *pstChnSubGraph, MI_IPU_PrivatePool_t *pvPool,
                                       MI_IPU_TensorVector_t *pstInputTensorVector, MI_BOOL InOut)
{
    MI_U32 depth, port, portCount;

    if (InOut == FALSE)
        portCount = pstChnSubGraph->stChnInOutDesc.u32InputTensorCount;
    else
        portCount = pstChnSubGraph->stChnInOutDesc.u32OutputTensorCount;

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

static MI_S32 _MI_IPU_PutBuffer(const MI_IPU_Chn_SubGraph_t *pstChnSubGraph, MI_IPU_PrivatePool_t *pvPool,
                                       MI_IPU_TensorVector_t *pstInputTensorVector, MI_BOOL InOut)
{
    MI_U32 port, portCount, depth;

    if (InOut == FALSE)
        portCount = pstChnSubGraph->stChnInOutDesc.u32InputTensorCount;
    else
        portCount = pstChnSubGraph->stChnInOutDesc.u32OutputTensorCount;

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

static MI_S32 _MI_IPU_GetBuffer2(const MI_IPU_Chn_SubGraph_t *pstChnSubGraph, MI_IPU_PrivatePool_t *pvPool, MI_IPU_BatchInvokeParam_t *pstInvokeParam,
                                 MI_BOOL InOut)
{
    MI_U32 depth, port, portCount;
    MI_U32 count = 0;
    MI_U32 i, base;

    if (InOut == FALSE)
    {
        portCount = pstChnSubGraph->stChnInOutDesc.u32InputTensorCount;
        base = 0;
    }
    else
    {
        portCount = pstChnSubGraph->stChnInOutDesc.u32OutputTensorCount;
        base = pstChnSubGraph->stChnInOutDesc.u32InputTensorCount * pstInvokeParam->u32BatchN;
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

static MI_S32 _MI_IPU_PutBuffer2(const MI_IPU_Chn_SubGraph_t *pstChnSubGraph, MI_IPU_PrivatePool_t *pvPool, MI_IPU_BatchInvokeParam_t *pstInvokeParam,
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
        portCount = pstChnSubGraph->stChnInOutDesc.u32InputTensorCount;
        base = 0;
    }
    else
    {
        portCount = pstChnSubGraph->stChnInOutDesc.u32OutputTensorCount;
        base = pstChnSubGraph->stChnInOutDesc.u32InputTensorCount * pstInvokeParam->u32BatchN;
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

static MI_S32 _MI_IPU_SyncInterProcessTensors(MI_IPU_CHN u32ChnId, const MI_IPU_Chn_SubGraph_t *pstChnSubGraph,
                                              MI_IPU_TensorVector_t *pstTensorVector, MI_IPU_InterProcess_ResType_e eResType,
                                              MI_IPU_InterProcess_OpType_e eOpType)
{
    MI_BOOL InOut = eResType == E_INTER_PROCESS_OUTPUT_TENSORS;
    MI_U32 port, portCount;
    MI_S32 s32Ret;
    MI_PHY u64PhyAddr;
    MI_IPU_TensorVector_t *pstShared;
    MI_IPU_Tensor_t *pstTensor = pstTensorVector->astArrayTensors;
    MI_IPU_TensorDescInternal_t *shape = _MI_IPU_GetShapes(pstChnSubGraph, InOut, &portCount);

    if (eOpType == E_INTER_PROCESS_PUT_TENSORS && pstTensorVector->u32TensorCount > portCount)
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_PARAM;

    s32Ret = _MI_IPU_AllocSyncBuffer(sizeof(*pstShared), &u64PhyAddr, &pstShared);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to allocate buffer to sync interprocess %s buffer\n", InOut ? "output" : "input");
        return s32Ret;
    }

    if (eOpType == E_INTER_PROCESS_PUT_TENSORS)
    {
        memcpy(pstShared, pstTensorVector, sizeof(*pstShared));
        for (port = 0; port < pstTensorVector->u32TensorCount; port++)
        {
            if (pstTensor[port].ptTensorData[0] != NULL)
                MI_SYS_Munmap(pstTensor[port].ptTensorData[0], shape[port].s32AlignedBufSize);
        }
    }

    s32Ret = _MI_IPU_SyncInterProcess(u32ChnId, eResType, eOpType, pstShared, sizeof(*pstShared), u64PhyAddr);
    if (s32Ret == MI_SUCCESS && eOpType == E_INTER_PROCESS_GET_TENSORS)
    {
        if (pstShared->u32TensorCount < portCount)
            portCount = pstShared->u32TensorCount;
        pstTensorVector->u32TensorCount = portCount;
        memcpy(pstTensor, pstShared->astArrayTensors, portCount * sizeof(*pstTensor));
        for (port = 0; port < portCount; port++)
        {
            if (MI_SYS_Mmap(pstTensor[port].phyTensorAddr[0], shape[port].s32AlignedBufSize, &pstTensor[port].ptTensorData[0],
                            TRUE)
                != MI_SUCCESS)
            {
                while (port-- > 0)
                    MI_SYS_Munmap(pstTensor[port].ptTensorData[0], shape[port].s32AlignedBufSize);
                CamOsPrintf("Error: mapping temp buffer\n");
                s32Ret = E_IPU_ERR_MAP;
                break;
            }
        }
    }

    _MI_IPU_FreeSyncBuffer(sizeof(*pstShared), u64PhyAddr, pstShared);

    return s32Ret;
}

static MI_S32 _MI_IPU_SyncInterProcessTensors2(MI_IPU_CHN u32ChnId, const MI_IPU_Chn_SubGraph_t *pstChnSubGraph,
                                               MI_IPU_BatchInvokeParam_t *pstInvokeParam,
                                               MI_IPU_InterProcess_ResType_e eResType, MI_IPU_InterProcess_OpType_e eOpType)
{
    MI_BOOL InOut = eResType == E_INTER_PROCESS_OUTPUT_TENSORS2;
    MI_U32 i, portCount, u32Total, u32Base;
    MI_S32 s32Ret;
    MI_PHY u64PhyAddr;
    MI_IPU_BatchInvokeParam_t *pstShared;
    MI_IPU_Tensor_t *pstTensor;
    MI_IPU_TensorDescInternal_t *shape = _MI_IPU_GetShapes(pstChnSubGraph, InOut, &portCount);

    u32Total = pstInvokeParam->u32BatchN * portCount;
    u32Base = InOut ? pstInvokeParam->u32BatchN * pstChnSubGraph->stChnInOutDesc.u32InputTensorCount : 0;
    pstTensor = &pstInvokeParam->astArrayTensors[u32Base];

    s32Ret = _MI_IPU_AllocSyncBuffer(sizeof(*pstShared), &u64PhyAddr, &pstShared);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to allocate batch buffer to sync interprocess %s buffer\n", InOut ? "output" : "input");
        return s32Ret;
    }

    if (eOpType == E_INTER_PROCESS_PUT_TENSORS)
    {
        memcpy(pstShared, pstInvokeParam, sizeof(*pstShared));
        for (i = 0; i < u32Total; i++)
        {
            if (pstTensor[i].ptTensorData[0] != NULL)
                MI_SYS_Munmap(pstTensor[i].ptTensorData[0], shape[i % portCount].s32AlignedBufSize);
        }
    }
    else
    {
        pstShared->u32BatchN = pstInvokeParam->u32BatchN;
    }

    s32Ret = _MI_IPU_SyncInterProcess(u32ChnId, eResType, eOpType, pstShared, sizeof(*pstShared), u64PhyAddr);
    if (s32Ret == MI_SUCCESS && eOpType == E_INTER_PROCESS_GET_TENSORS)
    {
        memcpy(pstTensor, &pstShared->astArrayTensors[u32Base], u32Total * sizeof(*pstTensor));
        for (i = 0; i < u32Total; i++)
        {
            if (MI_SYS_Mmap(pstTensor[i].phyTensorAddr[0], shape[i % portCount].s32AlignedBufSize,
                            &pstTensor[i].ptTensorData[0], TRUE)
                != MI_SUCCESS)
            {
                while (i-- > 0)
                    MI_SYS_Munmap(pstTensor[i].ptTensorData[0], shape[i % portCount].s32AlignedBufSize);
                CamOsPrintf("Error: mapping temp buffer\n");
                s32Ret = E_IPU_ERR_MAP;
                break;
            }
        }
    }

    _MI_IPU_FreeSyncBuffer(sizeof(*pstShared), u64PhyAddr, pstShared);

    return s32Ret;
}

static MI_S32 _MI_IPU_ExchangeTensors(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstTensorVector, MI_BOOL InOut,
                                      MI_IPU_InterProcess_OpType_e eOpType)
{
    MI_S32 s32Ret;
    MI_SYS_RunEnv_e eRunEnv;
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_Chn_SubGraph_t *pstChnSubGraph;
    MI_IPU_PrivatePool_t *pvPool;
    CamOsMutex_t *pstLock;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return E_IPU_ERR_FAILED;

    if (_MI_IPU_OpenCores() == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    pstChnSubGraph = _MI_IPU_SubGraphValidCheck(pstCHN, 0);
    if (pstChnSubGraph == NULL)
        return E_IPU_ERR_INVALID_SUBNET_ID;

    if (eRunEnv == E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE && pstCHN->bDupChn)
        return _MI_IPU_SyncInterProcessTensors(u32ChnId, pstChnSubGraph, pstTensorVector,
                                               InOut ? E_INTER_PROCESS_OUTPUT_TENSORS : E_INTER_PROCESS_INPUT_TENSORS, eOpType);

    pvPool = InOut ? &pstChnSubGraph->privateOutputPool : &pstChnSubGraph->privateInputPool;
    pstLock = InOut ? &pstChnSubGraph->outputBufferLock : &pstChnSubGraph->inputBufferLock;
    CamOsMutexLock(pstLock);
    if (eOpType == E_INTER_PROCESS_GET_TENSORS)
        s32Ret = _MI_IPU_GetBuffer(pstChnSubGraph, pvPool, pstTensorVector, InOut);
    else
        s32Ret = _MI_IPU_PutBuffer(pstChnSubGraph, pvPool, pstTensorVector, InOut);
    CamOsMutexUnlock(pstLock);

    return s32Ret;
}

static MI_S32 _MI_IPU_ExchangeTensors2(MI_IPU_CHN u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam, MI_BOOL InOut,
                                       MI_IPU_InterProcess_OpType_e eOpType)
{
    MI_S32 s32Ret;
    MI_SYS_RunEnv_e eRunEnv;
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_Chn_SubGraph_t *pstChnSubGraph;
    MI_IPU_PrivatePool_t *pvPool;
    CamOsMutex_t *pstLock;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return E_IPU_ERR_FAILED;

    if (pstInvokeParam == NULL)
    {
        CamOsPrintf("Error: Batch parameter is NULL\n");
        return E_IPU_ERR_NO_BATCH_PARAM;
    }

    if (_MI_IPU_OpenCores() == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    pstChnSubGraph = _MI_IPU_SubGraphValidCheck(pstCHN, 0);
    if (pstChnSubGraph == NULL)
        return E_IPU_ERR_INVALID_SUBNET_ID;

    if (pstInvokeParam->u32BatchN == 0)
    {
        CamOsPrintf("Error: u32BatchN == 0\n");
        return E_IPU_ERR_INVALID_BATCH_NUM;
    }
    if (pstInvokeParam->u32BatchN > MI_IPU_MAX_BATCH_TENSOR_CNT
                                        / (pstChnSubGraph->stChnInOutDesc.u32InputTensorCount
                                           + pstChnSubGraph->stChnInOutDesc.u32OutputTensorCount))
    {
        CamOsPrintf("Error: u32BatchN exceeds limit: %u\n", pstInvokeParam->u32BatchN);
        return E_IPU_ERR_INVALID_BATCH_NUM;
    }

    if (eRunEnv == E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE && pstCHN->bDupChn)
        return _MI_IPU_SyncInterProcessTensors2(u32ChnId, pstChnSubGraph, pstInvokeParam,
                                                InOut ? E_INTER_PROCESS_OUTPUT_TENSORS2 : E_INTER_PROCESS_INPUT_TENSORS2,
                                                eOpType);

    pvPool = InOut ? &pstChnSubGraph->privateOutputPool : &pstChnSubGraph->privateInputPool;
    pstLock = InOut ? &pstChnSubGraph->outputBufferLock : &pstChnSubGraph->inputBufferLock;
    CamOsMutexLock(pstLock);
    if (eOpType == E_INTER_PROCESS_GET_TENSORS)
        s32Ret = _MI_IPU_GetBuffer2(pstChnSubGraph, pvPool, pstInvokeParam, InOut);
    else
        s32Ret = _MI_IPU_PutBuffer2(pstChnSubGraph, pvPool, pstInvokeParam, InOut);
    CamOsMutexUnlock(pstLock);

    return s32Ret;
}

MI_S32 MI_IPU_GetInputTensors(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector)
{
    return _MI_IPU_ExchangeTensors(u32ChnId, pstInputTensorVector, FALSE, E_INTER_PROCESS_GET_TENSORS);
}

MI_S32 MI_IPU_PutInputTensors(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector)
{
    return _MI_IPU_ExchangeTensors(u32ChnId, pstInputTensorVector, FALSE, E_INTER_PROCESS_PUT_TENSORS);
}

MI_S32 MI_IPU_GetOutputTensors(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector)
{
    return _MI_IPU_ExchangeTensors(u32ChnId, pstInputTensorVector, TRUE, E_INTER_PROCESS_GET_TENSORS);
}

MI_S32 MI_IPU_PutOutputTensors(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector)
{
    return _MI_IPU_ExchangeTensors(u32ChnId, pstInputTensorVector, TRUE, E_INTER_PROCESS_PUT_TENSORS);
}

MI_S32 MI_IPU_GetInputTensors2(MI_IPU_CHN u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam)
{
    return _MI_IPU_ExchangeTensors2(u32ChnId, pstInvokeParam, FALSE, E_INTER_PROCESS_GET_TENSORS);
}

MI_S32 MI_IPU_PutInputTensors2(MI_IPU_CHN u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam)
{
    return _MI_IPU_ExchangeTensors2(u32ChnId, pstInvokeParam, FALSE, E_INTER_PROCESS_PUT_TENSORS);
}

MI_S32 MI_IPU_GetOutputTensors2(MI_IPU_CHN u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam)
{
    return _MI_IPU_ExchangeTensors2(u32ChnId, pstInvokeParam, TRUE, E_INTER_PROCESS_GET_TENSORS);
}

MI_S32 MI_IPU_PutOutputTensors2(MI_IPU_CHN u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam)
{
    return _MI_IPU_ExchangeTensors2(u32ChnId, pstInvokeParam, TRUE, E_INTER_PROCESS_PUT_TENSORS);
}

static MI_S32 _MI_IPU_Invoke(MI_IPU_InOutTensorVector_t *pstVector)
{
    MI_S32 s32Ret = MI_SYSCALL(0, MI_IPU_INVOKE, pstVector);

    if (s32Ret == E_IPU_ERR_INVOKE_INTERRUPT)
        s32Ret = MI_SYSCALL(0, MI_IPU_INVOKE, pstVector);

    return s32Ret;
}

static void _MI_IPU_RecoverDevStat(MI_U32 u32ResetIpu)
{
    if (MI_SYSCALL(0, MI_IPU_RECOVER_DEV_STAT, &u32ResetIpu) < 0)
        CamOsPrintf("error: fail to recover ipu:0x%x queue status\n", u32ResetIpu);
}

static MI_BOOL _MI_IPU_IsModelIntact(const MI_IPU_CHN_t *pstCHN)
{
    MI_BOOL bIntact;
    MI_U32 u32Hash[8];
    MI_U32 u32ModelXorVal;
    MI_IPU_ModelMap_t stMap;

    if (_MI_IPU_MapModel(pstCHN->phyAddrModel, pstCHN->modelFileSize, &stMap) != MI_SUCCESS)
    {
        CamOsPrintf("fail to mmap channel %u model when check sha256/xor\n", pstCHN->u32ChnId);
        return FALSE;
    }

    if (!pstCHN->bUseXor)
    {
        GenImgSha256ByContiguousMemory(stMap.pData, u32Hash);
        bIntact = memcmp(pstCHN->u32Hash, u32Hash, sizeof(u32Hash)) == 0;
        CamOsPrintf("channel %u model sha256 value: orginal = %08x%08x%08x%08x%08x%08x%08x%08x, now = "
                    "%08x%08x%08x%08x%08x%08x%08x%08x\n",
                    pstCHN->u32ChnId, pstCHN->u32Hash[0], pstCHN->u32Hash[1], pstCHN->u32Hash[2], pstCHN->u32Hash[3],
                    pstCHN->u32Hash[4], pstCHN->u32Hash[5], pstCHN->u32Hash[6], pstCHN->u32Hash[7], u32Hash[0], u32Hash[1],
                    u32Hash[2], u32Hash[3], u32Hash[4], u32Hash[5], u32Hash[6], u32Hash[7]);
    }
    else
    {
        u32ModelXorVal = _MI_IPU_Xor(stMap.pData, pstCHN->modelFileSize);
        bIntact = u32ModelXorVal == pstCHN->u32ModelXorVal;
        CamOsPrintf("channel %u model xor value: orginal = 0x%x, now = 0x%x\n", pstCHN->u32ChnId, pstCHN->u32ModelXorVal,
                    u32ModelXorVal);
    }
    MI_SYS_Munmap(stMap.pBase, stMap.u32Size);

    return bIntact;
}

static void _MI_IPU_PrintVariableGroups(MI_U32 u32IpuAffinity, MI_U32 u32Need)
{
    MI_U32 u32DevId, i;

    CamOsPrintf("device variable buffer size is small than model's need(%u)\n", u32Need);
    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
    {
        if (!(u32IpuAffinity & (1 << u32DevId)))
            continue;

        CamOsPrintf("core%u: ", u32DevId);
        for (i = 0; i < MI_IPU_MAX_VARIABLE_GROUP; i++)
        {
            if (g_stDev.astVariableSizeInfo[i].as32VariableRefCnt[u32DevId] > 0)
                CamOsPrintf("group%d(%u) ", i, g_stDev.astVariableSizeInfo[i].au32MaxVariableBufSize[u32DevId]);
        }
        CamOsPrintf("\n");
    }
}

static MI_U32 _MI_IPU_GetVariableAffinity(MI_U32 u32IpuAffinity, MI_U32 u32Need)
{
    MI_U32 u32DevId, i, u32Affinity = 0;

    for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
    {
        for (i = 0; i < MI_IPU_MAX_VARIABLE_GROUP; i++)
        {
            if (g_stDev.astVariableSizeInfo[i].as32VariableRefCnt[u32DevId] > 0
                && g_stDev.astVariableSizeInfo[i].au32MaxVariableBufSize[u32DevId] >= u32Need)
                u32Affinity |= 1 << u32DevId;
        }
    }

    return u32Affinity & u32IpuAffinity;
}

static MI_S32 _MI_IPU_SelectCores(const MI_IPU_CHN_t *pstCHN, const MI_IPU_Chn_SubGraph_t *pstChnSubGraph, MI_U32 u32Mask,
                                  MI_IPU_InOutTensorVector_t *pstVector)
{
    MI_U32 u32DevId;
    MI_U32 u32Open = _MI_IPU_OpenCores();
    MI_U32 u32Need = pstChnSubGraph->u32VariableSize;

    pstVector->u32IpuAffinity = u32Mask & u32Open & pstCHN->u32ChnAffinity;
    if (pstVector->u32IpuAffinity == 0)
    {
        if ((u32Mask & pstCHN->u32ChnAffinity) == 0)
        {
            CamOsPrintf("ipu affinity cannot meet channel requirement: 0x%x 0x%x\n", u32Mask, pstCHN->u32ChnAffinity);
            return E_IPU_ERR_FAILED;
        }

        CamOsPrintf("Error: no available dev( ");
        for (u32DevId = 0; u32DevId < MI_IPU_MAX_DEV_NUM; u32DevId++)
        {
            if (u32Open & (1 << u32DevId))
                CamOsPrintf("[%u]%d ", u32DevId, g_stDev.as32RefCnt[u32DevId]);
        }
        CamOsPrintf("), ipu affinity: %x, channel affinity: %x\n", u32Mask, pstCHN->u32ChnAffinity);
        return E_IPU_ERR_NO_AVAILABLE_DEV;
    }

    if (pstCHN->u32ModelType == E_IPU_MODEL_TYPE_AIISP || pstCHN->u32ModelType == E_IPU_MODEL_TYPE_AIISP_MULTI_BLOCK)
    {
        CamOsPrintf("ipu affinity cannot meet common cores ability: 0x%x 0x%x\n", pstVector->u32IpuAffinity, IPU_DEV_1);
        return E_IPU_ERR_FAILED;
    }

    if (pstVector->u32VariableSize)
    {
        if (pstVector->u32VariableSize < u32Need)
        {
            CamOsPrintf("user's variable buffer size(%u) is small than model's need(%u)\n", pstVector->u32VariableSize, u32Need);
            return E_IPU_ERR_ILLEGAL_TENSOR_BUFFER_SIZE;
        }
        if (pstVector->u32IpuAffinity == IPU_ALL_CORES)
        {
            CamOsPrintf("Error: please assign ipu core when use user's variable buffer, affinity:0x%x\n",
                        pstVector->u32IpuAffinity);
            return E_IPU_ERR_NOT_ASSIGN_CORE;
        }
        return MI_SUCCESS;
    }

    if (_MI_IPU_GetVariableAffinity(pstVector->u32IpuAffinity, u32Need) == 0)
    {
        _MI_IPU_PrintVariableGroups(pstVector->u32IpuAffinity, u32Need);
        return E_IPU_ERR_ILLEGAL_TENSOR_BUFFER_SIZE;
    }
    pstVector->u32IpuAffinity = _MI_IPU_GetVariableAffinity(pstVector->u32IpuAffinity, u32Need);
    pstVector->u32VariableAddr = 0;

    return MI_SUCCESS;
}

static MI_S32 _MI_IPU_InvokeExt(MI_IPU_Tensor_t *pstInTensor, MI_IPU_Tensor_t *pstOutTensor, MI_IPU_InOutTensorVector_t *pstVector)
{
    MI_U32 port;
    MI_U32 u32Mask;
    MI_U32 u32Piece;
    MI_S32 s32Ret;
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_Chn_SubGraph_t *pstChnSubGraph;
    MI_IPU_SubNet_InputOutputDescInternal_t *pstDesc;
    MI_IPU_TensorDescInternal_t *pstShape;

    if (pstVector->s32TaskPrio < IPU_TASK_PRIO_MIN || pstVector->s32TaskPrio > IPU_TASK_PRIO_MAX)
    {
        CamOsPrintf("Error: priority(%d) is out of boundary, valid range: [%d, %d]\n", pstVector->s32TaskPrio, IPU_TASK_PRIO_MIN,
                    IPU_TASK_PRIO_MAX);
        return E_IPU_ERR_INVALID_TASK_PRIORITY;
    }

    u32Mask = pstVector->u32IpuAffinity & IPU_ALL_CORES;
    if (u32Mask == 0)
        u32Mask = IPU_ALL_CORES;
    if ((_MI_IPU_OpenCores() & u32Mask) == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    pstCHN = _MI_IPU_ChnValidCheck(pstVector->u32Chn);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;
    pstChnSubGraph = _MI_IPU_SubGraphValidCheck(pstCHN, pstVector->u32SubGraphId);
    if (pstChnSubGraph == NULL)
        return E_IPU_ERR_INVALID_SUBNET_ID;
    pstDesc = &pstChnSubGraph->stChnInOutDesc;

    s32Ret = _MI_IPU_SelectCores(pstCHN, pstChnSubGraph, u32Mask, pstVector);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    if (pstVector->u32BatchN == 0)
    {
        CamOsPrintf("unexpected error: batch number is 0\n");
        return E_IPU_ERR_INVALID_BATCH_NUM;
    }
    u32Piece = pstChnSubGraph->u8Classic ? 1 : pstVector->u32BatchN;

    for (port = 0; port < pstVector->u32TotalInputTensors; port++)
    {
        pstShape = &pstDesc->astMI_InputTensorShapes[port % pstDesc->u32InputTensorCount];
        if (pstShape->bFp2s16 && pstShape->eElmFormat == MI_IPU_FORMAT_INT16)
            float_to_int16_with_neon(pstInTensor[port].ptTensorData[0], pstShape->u32BufSize / sizeof(short) * u32Piece,
                                     pstInTensor[port].ptTensorData[0], 1.0f / pstShape->fScalar);
    }

    for (port = 0; port < pstVector->u32TotalInputTensors; port++)
    {
        pstShape = &pstDesc->astMI_InputTensorShapes[port % pstDesc->u32InputTensorCount];
        if (pstShape->bFp2s16 && pstShape->eElmFormat == MI_IPU_FORMAT_INT16)
            MI_SYS_FlushInvCache(pstInTensor[port].ptTensorData[0], IPU_FLUSH_SIZE(pstShape->u32BufSize * u32Piece));
        pstVector->pstArrayTensors[port].u32TensorSize = pstShape->s32AlignedBufSize;
    }

    for (port = 0; port < pstVector->u32TotalOutputTensors; port++)
    {
        pstShape = &pstDesc->astMI_OutputTensorShapes[port % pstDesc->u32OutputTensorCount];
        MI_SYS_FlushInvCache(pstOutTensor[port].ptTensorData[0], IPU_FLUSH_SIZE(pstShape->u32BufSize * u32Piece));
        pstVector->pstArrayTensors[pstVector->u32TotalInputTensors + port].u32TensorSize = pstShape->s32AlignedBufSize;
    }

    s32Ret = _MI_IPU_Invoke(pstVector);
    if (s32Ret == E_IPU_ERR_SYS_TIMEOUT)
    {
        if (!_MI_IPU_IsModelIntact(pstCHN))
        {
            _MI_IPU_RecoverDevStat(pstVector->u32ResetIpu);
        }
        else if (MI_SYSCALL(0, MI_IPU_RESET_DEV, &pstVector->u32ResetIpu) == MI_SUCCESS)
        {
            s32Ret = _MI_IPU_Invoke(pstVector);
            if (s32Ret == E_IPU_ERR_SYS_TIMEOUT)
                _MI_IPU_RecoverDevStat(pstVector->u32ResetIpu);
        }
    }
    else if (s32Ret == E_IPU_ERR_ILLEGAL_TENSOR_BUFFER_SIZE)
    {
        _MI_IPU_PrintVariableGroups(pstVector->u32IpuAffinity, pstChnSubGraph->u32VariableSize);
    }

    if (s32Ret == MI_SUCCESS)
    {
        for (port = 0; port < pstVector->u32TotalOutputTensors; port++)
        {
            pstShape = &pstDesc->astMI_OutputTensorShapes[port % pstDesc->u32OutputTensorCount];
            MI_SYS_FlushInvCache(pstOutTensor[port].ptTensorData[0], IPU_FLUSH_SIZE(pstShape->u32BufSize * u32Piece));
        }
    }

    return s32Ret;
}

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

static MI_S32 _MI_IPU_CheckTensorAddr(const MI_IPU_TensorVector_t *pstTensorVector, const char *szName)
{
    MI_U32 i;

    for (i = 0; i < pstTensorVector->u32TensorCount; i++)
    {
        if (pstTensorVector->astArrayTensors[i].phyTensorAddr[0] & (IPU_PHY_ADDR_ALIGNMENT - 1))
        {
            CamOsPrintf("Error: %s tensor [%d] phy addr not %d bytes aligned: 0x%llX\n", szName, i, IPU_PHY_ADDR_ALIGNMENT,
                        pstTensorVector->astArrayTensors[i].phyTensorAddr[0]);
            return E_IPU_ERR_BAD_PHY_ADDR_ALIGNMENT;
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_IPU_FindBatchMode(const MI_IPU_Chn_SubGraph_t *pstChnSubGraph, MI_U32 u32BatchN, MI_U32 *pu32Index)
{
    MI_U32 i;

    for (i = 0; i < pstChnSubGraph->u32TotalBatchTypes; i++)
    {
        if (pstChnSubGraph->au32BatchMode[i] == u32BatchN)
        {
            *pu32Index = i;
            return MI_SUCCESS;
        }
    }

    CamOsPrintf("Error: do not find batch mode %u, available batch mode: ", u32BatchN);
    for (i = 0; i < pstChnSubGraph->u32TotalBatchTypes; i++)
        CamOsPrintf("%u ", pstChnSubGraph->au32BatchMode[i]);
    CamOsPrintf("\n");

    return E_IPU_ERR_NO_AVAILABLE_BATCH_MODE;
}

static void _MI_IPU_SetSingleTask(MI_IPU_InOutTensorVector_t *pstVector, const MI_IPU_SubNet_InputOutputDescInternal_t *pstDesc,
                                  const MI_IPU_Tensor_t *pstInTensor, const MI_IPU_Tensor_t *pstOutTensor, MI_U32 u32BatchMode)
{
    MI_U32 i;
    MI_IPU_TensorInternal_t *pstTensor = pstVector->pstArrayTensors;

    pstVector->u32TaskCnt = 1;
    pstVector->au32BatchGroup[0] = 1;
    pstVector->au32BatchModeIndex[0] = u32BatchMode;
    pstVector->au32InputTensorCnt[0] = pstDesc->u32InputTensorCount;
    pstVector->au32OutputTensorCnt[0] = pstDesc->u32OutputTensorCount;
    pstVector->u32TotalInputTensors = pstDesc->u32InputTensorCount;
    pstVector->u32TotalOutputTensors = pstDesc->u32OutputTensorCount;
    for (i = 0; i < pstVector->u32TotalInputTensors; i++)
        (pstTensor++)->u32PhyTensorAddr = pstInTensor[i].phyTensorAddr[0] >> IPU_PHY_ADDR_SHIFT;
    for (i = 0; i < pstVector->u32TotalOutputTensors; i++)
        (pstTensor++)->u32PhyTensorAddr = pstOutTensor[i].phyTensorAddr[0] >> IPU_PHY_ADDR_SHIFT;
}

MI_S32 MI_IPU_Invoke(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector, MI_IPU_TensorVector_t *pstOutputTensorVector)
{
    MI_S32 s32Ret;
    MI_U32 u32BatchModeIndex;
    MI_SYS_RunEnv_e eRunEnv;
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_Chn_SubGraph_t *pstChnSubGraph;
    MI_IPU_SubNet_InputOutputDescInternal_t *pstDesc;
    MI_IPU_InOutTensorVector_t stVector;
    MI_IPU_TensorInternal_t astArrayTensors[MI_IPU_MAX_TENSOR_CNT];

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return E_IPU_ERR_FAILED;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;
    pstChnSubGraph = _MI_IPU_SubGraphValidCheck(pstCHN, 0);
    if (pstChnSubGraph == NULL)
        return E_IPU_ERR_INVALID_SUBNET_ID;

    pstDesc = &pstChnSubGraph->stChnInOutDesc;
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

    s32Ret = _MI_IPU_CheckTensorAddr(pstInputTensorVector, "input");
    if (s32Ret == MI_SUCCESS)
        s32Ret = _MI_IPU_CheckTensorAddr(pstOutputTensorVector, "output");
    if (s32Ret == MI_SUCCESS)
        s32Ret = _MI_IPU_FindBatchMode(pstChnSubGraph, 1, &u32BatchModeIndex);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    memset(&stVector, 0, sizeof(stVector));
    memset(astArrayTensors, 0, sizeof(astArrayTensors));
    stVector.u32Chn = u32ChnId;
    stVector.s32TaskPrio = IPU_TASK_PRIO_DEFAULT;
    stVector.u32BatchN = 1;
    stVector.pstArrayTensors = astArrayTensors;
    _MI_IPU_SetSingleTask(&stVector, pstDesc, pstInputTensorVector->astArrayTensors, pstOutputTensorVector->astArrayTensors,
                          u32BatchModeIndex);

    return _MI_IPU_InvokeShared(eRunEnv, pstInputTensorVector->astArrayTensors, pstOutputTensorVector->astArrayTensors,
                                &stVector);
}

static MI_S32 _MI_IPU_BatchN_Log2Table(MI_U32 u32Num)
{
    if (u32Num == 0 || u32Num > 512 || (u32Num & (u32Num - 1)))
        return -1;

    return __builtin_clz(u32Num) - __builtin_clz(512);
}

static MI_S32 _MI_IPU_SetBatchTasks(MI_IPU_InOutTensorVector_t *pstVector, const MI_IPU_Chn_SubGraph_t *pstChnSubGraph,
                                    const MI_IPU_BatchInvokeParam_t *pstInvokeParam)
{
    MI_U32 au32BatchMode[MI_IPU_MAX_BATCH_TYPE_NUM] = {0};
    MI_S32 i, s32Index;
    MI_U32 u32BatchN = pstInvokeParam->u32BatchN;
    MI_U32 u32InputCnt = pstChnSubGraph->stChnInOutDesc.u32InputTensorCount;
    MI_U32 u32OutputCnt = pstChnSubGraph->stChnInOutDesc.u32OutputTensorCount;
    MI_U32 u32Piece, u32Cnt, u32Tmp, u32Mode;
    const MI_IPU_Tensor_t *pstInTensor, *pstOutTensor;
    MI_IPU_TensorInternal_t *pstTensor = pstVector->pstArrayTensors;

    for (i = pstChnSubGraph->u32TotalBatchTypes - 1; i >= 0 && u32BatchN != 0; i--)
    {
        u32Mode = pstChnSubGraph->au32BatchMode[i];
        s32Index = _MI_IPU_BatchN_Log2Table(u32Mode);
        if (s32Index < 0)
        {
            CamOsPrintf("Error: batch[%d] type %u\n", i, u32Mode);
            return E_IPU_ERR_BATCH_TYPE;
        }
        au32BatchMode[s32Index] = u32Mode;
        pstVector->au32BatchGroup[s32Index] = u32BatchN / u32Mode;
        u32BatchN %= u32Mode;
        pstVector->au32BatchModeIndex[s32Index] = i;
        pstVector->au32InputTensorCnt[s32Index] = u32Mode * u32InputCnt;
        pstVector->au32OutputTensorCnt[s32Index] = u32Mode * u32OutputCnt;
    }

    for (i = 0; i < MI_IPU_MAX_BATCH_TYPE_NUM; i++)
        pstVector->u32TaskCnt += pstVector->au32BatchGroup[i];
    if (pstVector->u32TaskCnt == 0)
    {
        CamOsPrintf("Error: do not find match batch mode, u32BatchN:%u, batch mode: ", pstInvokeParam->u32BatchN);
        for (i = 0; i < pstChnSubGraph->u32TotalBatchTypes; i++)
            CamOsPrintf("%u ", pstChnSubGraph->au32BatchMode[i]);
        CamOsPrintf("\n");
        return E_IPU_ERR_NO_AVAILABLE_BATCH_MODE;
    }

    pstVector->u32TotalInputTensors = pstInvokeParam->u32BatchN * u32InputCnt;
    pstVector->u32TotalOutputTensors = pstInvokeParam->u32BatchN * u32OutputCnt;

    pstInTensor = pstInvokeParam->astArrayTensors;
    pstOutTensor = &pstInvokeParam->astArrayTensors[pstVector->u32TotalInputTensors];
    for (i = 0; i < MI_IPU_MAX_BATCH_TYPE_NUM; i++)
    {
        for (u32Piece = pstVector->au32BatchGroup[i]; u32Piece > 0; u32Piece--)
        {
            for (u32Cnt = 0; u32Cnt < u32InputCnt; u32Cnt++)
            {
                for (u32Tmp = 0; u32Tmp < au32BatchMode[i]; u32Tmp++)
                    (pstTensor++)->u32PhyTensorAddr =
                        pstInTensor[u32Tmp * u32InputCnt + u32Cnt].phyTensorAddr[0] >> IPU_PHY_ADDR_SHIFT;
            }
            for (u32Cnt = 0; u32Cnt < u32OutputCnt; u32Cnt++)
            {
                for (u32Tmp = 0; u32Tmp < au32BatchMode[i]; u32Tmp++)
                    (pstTensor++)->u32PhyTensorAddr =
                        pstOutTensor[u32Tmp * u32OutputCnt + u32Cnt].phyTensorAddr[0] >> IPU_PHY_ADDR_SHIFT;
            }
            pstInTensor += pstVector->au32InputTensorCnt[i];
            pstOutTensor += pstVector->au32OutputTensorCnt[i];
        }
    }

    u32Tmp = pstVector->u32TotalInputTensors + pstVector->u32TotalOutputTensors;
    if (pstTensor - pstVector->pstArrayTensors != u32Tmp)
    {
        CamOsPrintf("Error: s32Index(%d) != u32Total(%u)\n", (int)(pstTensor - pstVector->pstArrayTensors), u32Tmp);
        return -1;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_IPU_CheckBatchParam(const MI_IPU_Chn_SubGraph_t *pstChnSubGraph,
                                      const MI_IPU_BatchInvokeParam_t *pstInvokeParam)
{
    MI_U32 i, u32Total;
    MI_U32 u32BatchN = pstInvokeParam->u32BatchN;
    MI_U32 u32InputCnt = pstChnSubGraph->stChnInOutDesc.u32InputTensorCount;
    MI_U32 u32OutputCnt = pstChnSubGraph->stChnInOutDesc.u32OutputTensorCount;

    u32Total = u32InputCnt + u32OutputCnt;
    if (pstChnSubGraph->u8Classic)
    {
        if (u32BatchN > MI_IPU_MAX_BATCH_TENSOR_CNT / u32Total)
        {
            CamOsPrintf("Error: u32BatchN exceeds limit: %u\n", u32BatchN);
            return E_IPU_ERR_INVALID_BATCH_NUM;
        }
        u32Total *= u32BatchN;
    }

    for (i = 0; i < u32Total; i++)
    {
        if (pstInvokeParam->astArrayTensors[i].phyTensorAddr[0] & (IPU_PHY_ADDR_ALIGNMENT - 1))
        {
            CamOsPrintf("Error: input/output tensor [%d] phy addr not %d bytes aligned: 0x%llX  batchNum %d inputNum %d "
                        "outputNum %d\n",
                        i, IPU_PHY_ADDR_ALIGNMENT, pstInvokeParam->astArrayTensors[i].phyTensorAddr[0], u32BatchN, u32InputCnt,
                        u32OutputCnt);
            return E_IPU_ERR_BAD_PHY_ADDR_ALIGNMENT;
        }
    }

    if (pstInvokeParam->u64VarBufPhyAddr & (IPU_PHY_ADDR_ALIGNMENT - 1))
    {
        CamOsPrintf("Error: user variable buffer phy addr not %d bytes aligned: 0x%llX\n", IPU_PHY_ADDR_ALIGNMENT,
                    pstInvokeParam->u64VarBufPhyAddr);
        return E_IPU_ERR_BAD_PHY_ADDR_ALIGNMENT;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_IPU_Invoke2(MI_IPU_CHN u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam,
                              MI_IPU_RuntimeInfo_t *pstRuntimeInfo, MI_U32 u32SubNetId)
{
    MI_S32 s32Ret;
    MI_U32 u32BatchModeIndex;
    MI_SYS_RunEnv_e eRunEnv;
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_Chn_SubGraph_t *pstChnSubGraph;
    MI_IPU_SubNet_InputOutputDescInternal_t *pstDesc;
    MI_IPU_InOutTensorVector_t stVector;
    MI_IPU_TensorInternal_t astArrayTensors[MI_IPU_MAX_BATCH_TENSOR_CNT];

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return E_IPU_ERR_FAILED;

    if (pstInvokeParam == NULL)
    {
        CamOsPrintf("Error: Batch parameter is NULL\n");
        return E_IPU_ERR_NO_BATCH_PARAM;
    }
    if (pstInvokeParam->u32BatchN == 0)
    {
        CamOsPrintf("Error: invalid u32BatchN: 0\n");
        return E_IPU_ERR_INVALID_BATCH_NUM;
    }

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;
    pstChnSubGraph = _MI_IPU_SubGraphValidCheck(pstCHN, u32SubNetId);
    if (pstChnSubGraph == NULL)
        return E_IPU_ERR_INVALID_SUBNET_ID;

    s32Ret = _MI_IPU_CheckBatchParam(pstChnSubGraph, pstInvokeParam);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    memset(&stVector, 0, sizeof(stVector));
    memset(astArrayTensors, 0, sizeof(astArrayTensors));
    stVector.u32Chn = u32ChnId;
    stVector.u32SubGraphId = u32SubNetId;
    stVector.s32TaskPrio = pstInvokeParam->s32TaskPrio;
    stVector.u32IpuAffinity = pstInvokeParam->u32IpuAffinity;
    stVector.pstArrayTensors = astArrayTensors;
    stVector.u32VariableAddr = pstInvokeParam->u64VarBufPhyAddr >> IPU_PHY_ADDR_SHIFT;
    stVector.u32VariableSize = pstInvokeParam->u32VarBufSize;
    stVector.u32BatchN = pstInvokeParam->u32BatchN;

    if (pstChnSubGraph->u8Classic)
    {
        s32Ret = _MI_IPU_SetBatchTasks(&stVector, pstChnSubGraph, pstInvokeParam);
    }
    else
    {
        pstDesc = &pstChnSubGraph->stChnInOutDesc;
        s32Ret = _MI_IPU_FindBatchMode(pstChnSubGraph, pstInvokeParam->u32BatchN, &u32BatchModeIndex);
        if (s32Ret == MI_SUCCESS)
            _MI_IPU_SetSingleTask(&stVector, pstDesc, pstInvokeParam->astArrayTensors,
                                  &pstInvokeParam->astArrayTensors[pstDesc->u32InputTensorCount], u32BatchModeIndex);
    }
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    s32Ret = _MI_IPU_InvokeShared(eRunEnv, pstInvokeParam->astArrayTensors,
                                  &pstInvokeParam->astArrayTensors[stVector.u32TotalInputTensors], &stVector);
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

    return MI_SUCCESS;
}

static MI_S32 _MI_IPU_InvokeSubNet(MI_IPU_CHN u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam,
                                   MI_IPU_RuntimeInfo_t *pstRuntimeInfo, MI_U32 u32SubNetId, MI_BOOL bClassic)
{
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_Chn_SubGraph_t *pstChnSubGraph;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;
    pstChnSubGraph = _MI_IPU_SubGraphValidCheck(pstCHN, u32SubNetId);
    if (pstChnSubGraph == NULL)
        return E_IPU_ERR_INVALID_SUBNET_ID;

    if (!pstChnSubGraph->u8Classic != !bClassic)
    {
        if (bClassic)
            CamOsPrintf("[channel %u] please use MI_IPU_Invoke2Custom to invoke customized model\n", u32ChnId);
        else
            CamOsPrintf("[channel %u] please use MI_IPU_Invoke2 to invoke original model\n", u32ChnId);
        return E_IPU_ERR_MISMATCH_INVOKE_FUNC;
    }

    return _MI_IPU_Invoke2(u32ChnId, pstInvokeParam, pstRuntimeInfo, u32SubNetId);
}

MI_S32 MI_IPU_Invoke2(MI_IPU_CHN u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam, MI_IPU_RuntimeInfo_t *pstRuntimeInfo)
{
    return _MI_IPU_InvokeSubNet(u32ChnId, pstInvokeParam, pstRuntimeInfo, 0, TRUE);
}

MI_S32 MI_IPU_Invoke2Custom(MI_IPU_CHN u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam, MI_IPU_RuntimeInfo_t *pstRuntimeInfo)
{
    return _MI_IPU_InvokeSubNet(u32ChnId, pstInvokeParam, pstRuntimeInfo, 0, FALSE);
}

MI_S32 MI_IPU_SubNetInvoke(MI_IPU_CHN u32ChnId, MI_IPU_SubNetBatchInvokeParam_t *pstInvokeParam,
                           MI_IPU_RuntimeInfo_t *pstRuntimeInfo, MI_U32 u32SubNetId)
{
    if (pstInvokeParam == NULL)
    {
        CamOsPrintf("Error: pstInvokeParam is NULL\n");
        return E_IPU_ERR_NO_BATCH_PARAM;
    }

    return _MI_IPU_InvokeSubNet(u32ChnId, &pstInvokeParam->stInvokeParam, pstRuntimeInfo, u32SubNetId,
                                pstInvokeParam->eBatchMode != E_IPU_BATCH_ONE_BUF_MODE);
}

static MI_S32 _MI_IPU_GetSubNetStaticInfo(SerializedReadFunc pReadFunc, char *read_ctx, const sgs_img_hdr *pstModelHead,
                                          MI_IPU_OfflineModelStaticInfo_t *pStaticInfo)
{
    MI_S32 i;
    MI_U64 u64Size;
    SGS_AICommonMultiGraphInfo_t stMultiGraphInfo;
    SGS_AICommonExtSubInfo_t stExtSubGraphInfo;

    pStaticInfo->eIpuModelType = pstModelHead->u32ModelType;
    pStaticInfo->u32SubNetNum = 1;
    if (pstModelHead->u32ModelType != E_IPU_MODEL_TYPE_AICOMMON_MULTI_SUB_NET)
        return MI_SUCCESS;

    if (pReadFunc(&stMultiGraphInfo, pstModelHead->u64ModelPrivateOffset, sizeof(stMultiGraphInfo), read_ctx) != 0)
        goto ERR_READ;

    for (i = 0; i < stMultiGraphInfo.s32ExtGraphNum; i++)
    {
        if (pReadFunc(&stExtSubGraphInfo, stMultiGraphInfo.u64ExtGraphInfoOffset + i * sizeof(stExtSubGraphInfo),
                      sizeof(stExtSubGraphInfo), read_ctx)
            != 0)
            goto ERR_READ;

        u64Size = stExtSubGraphInfo.u64VariableBuffer0Size + stExtSubGraphInfo.u64VariableBuffer1Size;
        if (u64Size > pStaticInfo->u32VariableBufferSize)
            pStaticInfo->u32VariableBufferSize = u64Size;
    }
    pStaticInfo->u32SubNetNum += stMultiGraphInfo.s32ExtGraphNum;

    return MI_SUCCESS;

ERR_READ:
    CamOsPrintf("error: fail to read model file %s\n", read_ctx);

    return E_IPU_ERR_FILE_OPERATION;
}

static MI_S32 _MI_IPU_GetBatchStaticInfo(SerializedReadFunc pReadFunc, char *read_ctx, const sgs_img_hdr *pstModelHead,
                                         MI_IPU_OfflineModelStaticInfo_t *pStaticInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 i, u32MaxSuggestBatch = 0;
    SGS_ImgRuntimeContext_t *pstContext;

    pstContext = CamOsMemAlloc(sizeof(*pstContext));
    if (pstContext == NULL)
    {
        CamOsPrintf("fail to allocate memory for model runtime info\n");
        return E_IPU_ERR_NOMEM;
    }

    if (pReadFunc(pstContext, pstModelHead->u64RunTimeConfigOffset, sizeof(*pstContext), read_ctx) != 0)
    {
        CamOsPrintf("error: fail to read model runtime info %s\n", read_ctx);
        s32Ret = E_IPU_ERR_FILE_OPERATION;
        goto EXIT;
    }

    if (pstContext->u32NbatchCount > MI_IPU_MAX_BATCH_TYPE_NUM)
    {
        IPU_PRINT(MI_DBG_ERR, "Error: model's u32TotalBatchNumTypes exceed limit: %u, %u\n", pstContext->u32NbatchCount,
                  MI_IPU_MAX_BATCH_TYPE_NUM);
        s32Ret = E_IPU_ERR_FAILED;
        goto EXIT;
    }

    if (pstContext->u32BatchModel == 0)
    {
        for (i = 0; i < pstContext->u32NbatchCount; i++)
        {
            if (pstContext->au32NBatchNum[i] > u32MaxSuggestBatch)
                u32MaxSuggestBatch = pstContext->au32NBatchNum[i];
        }
        pStaticInfo->eBatchMode = E_IPU_BATCH_N_BUF_MODE;
        pStaticInfo->u32TotalBatchNumTypes = 2;
        pStaticInfo->au32BatchNumTypes[0] = pstModelHead->u32UserMaxBatchNum;
        pStaticInfo->au32BatchNumTypes[1] = u32MaxSuggestBatch;
    }
    else
    {
        pStaticInfo->eBatchMode = E_IPU_BATCH_ONE_BUF_MODE;
        pStaticInfo->u32TotalBatchNumTypes = pstContext->u32NbatchCount;
        for (i = 0; i < pstContext->u32NbatchCount; i++)
            pStaticInfo->au32BatchNumTypes[i] = pstContext->au32NBatchNum[i];
    }

EXIT:
    CamOsMemRelease(pstContext);

    return s32Ret;
}

MI_S32 MI_IPU_GetOfflineModeStaticInfo(SerializedReadFunc pReadFunc, char *pReadCtx, MI_IPU_OfflineModelStaticInfo_t *pStaticInfo)
{
    MI_S32 s32Ret;
    sgs_img_hdr *pstModelHead;

    if (pReadFunc == NULL)
        pReadFunc = _MI_IPU_DefaultReadFunc;
    if (pReadCtx == NULL)
    {
        CamOsPrintf("Error: offline model file path is empty!!!\n");
        return E_IPU_ERR_FAILED;
    }

    pstModelHead = CamOsMemAlloc(sizeof(sgs_img_hdr));
    if (pstModelHead == NULL)
    {
        CamOsPrintf("fail to allocate memory for model head\n");
        return E_IPU_ERR_NOMEM;
    }
    if (pReadFunc(pstModelHead, 0, sizeof(sgs_img_hdr), pReadCtx) != 0)
    {
        CamOsPrintf("error: fail to read model file %s\n", pReadCtx);
        s32Ret = E_IPU_ERR_FILE_OPERATION;
        goto EXIT;
    }

    memset(pStaticInfo, 0, sizeof(MI_IPU_OfflineModelStaticInfo_t));
    pStaticInfo->u32OfflineModelSize = pstModelHead->u64ImageSize;
    pStaticInfo->u32VariableBufferSize = pstModelHead->u64VariableBuffer0Size + pstModelHead->u64VariableBuffer1Size;
    if (!_MI_IPU_IsSGSModel(pstModelHead->au8Magic))
    {
        IPU_PRINT(MI_DBG_ERR, "Model not recognized!!! This model is not SGS offline model\n");
        s32Ret = E_IPU_ERR_MISMATCH_MODEL;
        goto EXIT;
    }

    s32Ret = _MI_IPU_GetSubNetStaticInfo(pReadFunc, pReadCtx, pstModelHead, pStaticInfo);
    if (s32Ret == MI_SUCCESS)
        s32Ret = _MI_IPU_GetBatchStaticInfo(pReadFunc, pReadCtx, pstModelHead, pStaticInfo);
    if (s32Ret != MI_SUCCESS)
        goto EXIT;

    pStaticInfo->eIpuWorkMode =
        pstModelHead->u32IPUWorkMode ? E_IPU_IPU_WORK_MODE_MULTICORE_SHARE : E_IPU_IPU_WORK_MODE_SINGLECORE_SHARE;
    if (pStaticInfo->eIpuModelType == E_IPU_MODEL_TYPE_AICOMMON
        || pStaticInfo->eIpuModelType == E_IPU_MODEL_TYPE_AICOMMON_MULTI_SUB_NET)
        pStaticInfo->eIpuWorkMode += pstModelHead->u32ModelProperty & 1;

EXIT:
    CamOsMemRelease(pstModelHead);

    return s32Ret;
}

MI_S32 MI_IPU_CancelInvoke(MI_U32 u32ThreadId, MI_IPU_CHN u32ChnId)
{
    MI_SYS_RunEnv_e eRunEnv;
    MI_IPU_CancelInvokeParam_t stCancelParam;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return E_IPU_ERR_NOT_SUPPORT_CANCELINVOKE;
    if (eRunEnv == E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE)
    {
        CamOsPrintf("Error: do not support Dual-OS\n");
        return E_IPU_ERR_NOT_SUPPORT_CANCELINVOKE;
    }

    if (_MI_IPU_OpenCores() == 0)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;
    if (_MI_IPU_ChnValidCheck(u32ChnId) == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    stCancelParam.u32ThreadId = u32ThreadId;
    stCancelParam.u32ChnId = u32ChnId;

    return MI_SYSCALL(0, MI_IPU_CANCEL_INVOKE, &stCancelParam);
}

MI_S32 MI_IPU_TestAiisp(MI_U32 u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam, MI_IPU_TestAiispParam_t *pstParam)
{
    MI_S32 s32Ret;
    MI_U32 i, u32Total;
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_TestAiispInfo_t stTest;

    pstCHN = _MI_IPU_ChnValidCheck(u32ChnId);
    if (pstCHN == NULL)
        return E_IPU_ERR_INVALID_CHNID;

    memset(&stTest, 0, sizeof(stTest));
    stTest.u32ChnId = u32ChnId;
    stTest.stTensor.u32InputTensorCount = pstCHN->pstChnSubGraph->stChnInOutDesc.u32InputTensorCount;
    stTest.stTensor.u32OutputTensorCount = pstCHN->pstChnSubGraph->stChnInOutDesc.u32OutputTensorCount;
    u32Total = stTest.stTensor.u32InputTensorCount + stTest.stTensor.u32OutputTensorCount;
    if (u32Total > MI_IPU_MAX_TENSOR_CNT)
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_PARAM;
    for (i = 0; i < u32Total; i++)
        stTest.stTensor.au64PhyAddr[i] = pstInvokeParam->astArrayTensors[i].phyTensorAddr[0];
    stTest.stParam = *pstParam;

    s32Ret = MI_SYSCALL(0, MI_IPU_TEST_AIISP, &stTest);
    *pstParam = stTest.stParam;

    return s32Ret;
}
