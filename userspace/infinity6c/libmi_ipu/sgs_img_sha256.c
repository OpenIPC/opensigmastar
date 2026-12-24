#include "sha256.h"
#include "sgs_img_sha256.h"

static void GenImgSha256(sgs_img_hdr *hdr, void *model_data, void **offline_cmd_dat, void **mmu_data, void *lfw_data,
                         SGS_TensorInfoForSha256_t *pstTensorInfo, uint32_t *au32Hash)
{
    sha256_context ctx;
    uint32_t u32NbatchCount;
    uint32_t i;

    sha256_init(&ctx);
    sha256_hash(&ctx, (uint8_t *)model_data, hdr->u32ModelSize);
    sha256_hash(&ctx, (uint8_t *)&hdr->u32ModelSize, sizeof(hdr->u32ModelSize));
    if (hdr->u32OfflineCount & 0xffff0000)
    {
        u32NbatchCount = hdr->u32OfflineCount >> 16;
    }
    else
    {
        u32NbatchCount = hdr->u32OfflineCount;
    }

    for (i = 0; i < u32NbatchCount; i++)
    {
        sha256_hash(&ctx, (uint8_t *)offline_cmd_dat[i], hdr->u32OfflineCmdSize[i]);
        sha256_hash(&ctx, (uint8_t *)&hdr->u32OfflineCmdSize[i], sizeof(hdr->u32OfflineCmdSize[i]));
        sha256_hash(&ctx, (uint8_t *)mmu_data[i], hdr->u32MMUCFGSize[i]);
        sha256_hash(&ctx, (uint8_t *)&hdr->u32MMUCFGSize[i], sizeof(hdr->u32MMUCFGSize[i]));
    }

    if (pstTensorInfo->u32InTensorDataBytes != 0)
    {
        sha256_hash(&ctx, pstTensorInfo->pInTensorData, pstTensorInfo->u32InTensorDataBytes);
        sha256_hash(&ctx, (uint8_t *)&pstTensorInfo->u32InTensorDataBytes, sizeof(pstTensorInfo->u32InTensorDataBytes));
    }

    if (pstTensorInfo->u32AllInTensorNameBytes != 0)
    {
        sha256_hash(&ctx, pstTensorInfo->pAllInTensorName, pstTensorInfo->u32AllInTensorNameBytes);
    }

    if (hdr->u32OutputLength != 0)
    {
        sha256_hash(&ctx, pstTensorInfo->pOutTensorData, pstTensorInfo->u32OutTensorDataBytes);
        sha256_hash(&ctx, (uint8_t *)&pstTensorInfo->u32OutTensorDataBytes, sizeof(pstTensorInfo->u32OutTensorDataBytes));
    }

    if (pstTensorInfo->u32AllOutTensorNameBytes != 0)
    {
        sha256_hash(&ctx, pstTensorInfo->pAllOutTensorName, pstTensorInfo->u32AllOutTensorNameBytes);
    }

    sha256_done(&ctx, (uint8_t *)au32Hash);
}

void GenImgSha256ByContiguousMemory(sgs_img_hdr *pstHdr, uint32_t *u32Hash)
{
    uint8_t *pModelData = (uint8_t *)pstHdr + pstHdr->u32ModelOffset;
    uint32_t u32NbatchCount;

    void *ppOfflineCmdData[SGS_MAX_BATCH_TYPE_NUM];
    void *ppMmuCfgData[SGS_MAX_BATCH_TYPE_NUM];
    uint8_t *pLfwData = (uint8_t *)pstHdr + pstHdr->u32LfwOffset;
    void *pstInTensorData;
    void *pstOutTensorData;
    uint32_t u32InTensorNameTotalLen = 0;
    uint8_t *pInTensorNameStart = NULL;
    uint32_t u32OutTensorNameTotalLen = 0;
    uint8_t *pOutTensorNameStart = NULL;
    SGS_TensorInfoForSha256_t stTensorInfo;

    if (pstHdr->u32OfflineCount & 0xffff0000)
    {
        u32NbatchCount = pstHdr->u32OfflineCount >> 16;
    }
    else
    {
        u32NbatchCount = pstHdr->u32OfflineCount;
    }

    for (uint32_t u32I = 0; u32I < SGS_MAX_BATCH_TYPE_NUM; u32I++)
    {
        ppOfflineCmdData[u32I] = NULL;
        ppMmuCfgData[u32I] = NULL;
    }

    for (uint32_t u32I = 0; u32I < u32NbatchCount; u32I++)
    {
        ppOfflineCmdData[u32I] = (uint8_t *)pstHdr + pstHdr->u32OfflineOffset[u32I];
        ppMmuCfgData[u32I] = (uint8_t *)pstHdr + pstHdr->u32MMUCFGOffset[u32I];
    }

    pstInTensorData = (uint8_t *)pstHdr + pstHdr->u32InputOffset;
    pstOutTensorData = (uint8_t *)pstHdr + pstHdr->u32OutputOffset;

    for (int32_t s32I = 0; s32I < pstHdr->s32InputNum; s32I++)
    {
        SGS_Tensor_t *pstInTensor = (SGS_Tensor_t *)pstInTensorData + s32I;
        if (s32I == 0)
        {
            pInTensorNameStart = (uint8_t *)pstHdr + pstInTensor->u32TensorNameOffset;
        }
        u32InTensorNameTotalLen += pstInTensor->u32TensorNameLength;
    }

    for (int32_t s32I = 0; s32I < pstHdr->s32OutputNum; s32I++)
    {
        SGS_Tensor_t *pstOutTensor = (SGS_Tensor_t *)pstOutTensorData + s32I;
        if (s32I == 0)
        {
            pOutTensorNameStart = (uint8_t *)pstHdr + pstOutTensor->u32TensorNameOffset;
        }
        u32OutTensorNameTotalLen += pstOutTensor->u32TensorNameLength;
    }

    stTensorInfo.pInTensorData = pstInTensorData;
    stTensorInfo.u32InTensorDataBytes = pstHdr->u32InputLength;
    stTensorInfo.pAllInTensorName = pInTensorNameStart;
    stTensorInfo.u32AllInTensorNameBytes = u32InTensorNameTotalLen;
    stTensorInfo.pOutTensorData = pstOutTensorData;
    stTensorInfo.u32OutTensorDataBytes = pstHdr->u32OutputLength;
    stTensorInfo.pAllOutTensorName = pOutTensorNameStart;
    stTensorInfo.u32AllOutTensorNameBytes = u32OutTensorNameTotalLen;

    GenImgSha256(pstHdr, pModelData, ppOfflineCmdData, ppMmuCfgData, pLfwData, &stTensorInfo, u32Hash);
}
