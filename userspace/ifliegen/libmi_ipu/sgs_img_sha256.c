#include "sgs_img_sha256.h"
#include "sha256.h"

static void HashTensors(sha256_context *ctx, sgs_img_hdr *pstHdr, uint64_t u64Offset, int32_t s32Count, int bAlways)
{
    SGS_Tensor_t *pstTensor = (SGS_Tensor_t *)((uint8_t *)pstHdr + u64Offset);
    uint32_t u32DataBytes = s32Count * sizeof(SGS_Tensor_t);
    uint32_t u32NameBytes = 0;
    int32_t i;

    if (u32DataBytes != 0 || bAlways)
    {
        sha256_hash(ctx, (uint8_t *)pstTensor, u32DataBytes);
        sha256_hash(ctx, (uint8_t *)&u32DataBytes, sizeof(u32DataBytes));
    }

    for (i = 0; i < s32Count; i++)
        u32NameBytes += pstTensor[i].u64TensorNameLength;
    if (u32NameBytes != 0)
        sha256_hash(ctx, (uint8_t *)pstHdr + pstTensor[0].u64TensorNameOffset, u32NameBytes);
}

void GenImgSha256ByContiguousMemory(sgs_img_hdr *pstHdr, uint32_t *u32Hash)
{
    SGS_ImgRuntimeContext_t *pstContext = (SGS_ImgRuntimeContext_t *)((uint8_t *)pstHdr + pstHdr->u64RunTimeConfigOffset);
    sha256_context ctx;
    uint32_t i;

    sha256_init(&ctx);
    sha256_hash(&ctx, (uint8_t *)pstHdr + pstHdr->u64ConstBufOffset, pstHdr->u64ConstBufSize);
    sha256_hash(&ctx, (uint8_t *)&pstHdr->u64ConstBufSize, sizeof(pstHdr->u64ConstBufSize));

    for (i = 0; i < pstContext->u32NbatchCount && i < SGS_MAX_BATCH_TYPE_NUM; i++)
    {
        sha256_hash(&ctx, (uint8_t *)pstHdr + pstContext->au64NBatchInstOffset[i], pstContext->au32OfflineInstSize[i]);
        sha256_hash(&ctx, (uint8_t *)&pstContext->au32OfflineInstSize[i], sizeof(pstContext->au32OfflineInstSize[i]));
        sha256_hash(&ctx, (uint8_t *)pstHdr + pstContext->au64MMUCFGOffset[i], pstContext->au32MMUCFGSize[i]);
        sha256_hash(&ctx, (uint8_t *)&pstContext->au32MMUCFGSize[i], sizeof(pstContext->au32MMUCFGSize[i]));
    }

    HashTensors(&ctx, pstHdr, pstHdr->u64InputOffset, pstHdr->s32InputNum, 0);
    HashTensors(&ctx, pstHdr, pstHdr->u64OutputOffset, pstHdr->s32OutputNum, 1);
    sha256_done(&ctx, (uint8_t *)u32Hash);
}
