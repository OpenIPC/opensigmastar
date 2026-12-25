#ifndef _SGS_IMG_SHA256_H_
#define _SGS_IMG_SHA256_H_

#include "sgs_img_hdr.h"

typedef struct
{
    uint8_t *pInTensorData;
    uint32_t u32InTensorDataBytes;
    uint8_t *pAllInTensorName;
    uint32_t u32AllInTensorNameBytes;
    uint8_t *pOutTensorData;
    uint32_t u32OutTensorDataBytes;
    uint8_t *pAllOutTensorName;
    uint32_t u32AllOutTensorNameBytes;
} SGS_TensorInfoForSha256_t;

void GenImgSha256ByContiguousMemory(sgs_img_hdr *pstHdr, uint32_t *u32Hash);

#endif
