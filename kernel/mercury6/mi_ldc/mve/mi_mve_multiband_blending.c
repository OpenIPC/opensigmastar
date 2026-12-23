#include "cam_os_wrapper.h"
#include "mi_mve_internal.h"

#include <arm_neon.h>

#define MVE_MULTIBAND_BOX_SHIFT 4
#define MVE_MULTIBAND_BOX (1 << MVE_MULTIBAND_BOX_SHIFT)
#define MVE_MULTIBAND_COEF_ONE 2048.0f

typedef struct
{
    uint8_t *pu8Src1;
    uint8_t *pu8Src2;
    int16_t *ps16Src1;
    int16_t *ps16Src2;
    int16_t *ps16Blend;
    uint16_t *pu16Ofs;
    int16_t *ps16Coef;
} MVE_MULTIBAND_WORK_S;

static uint32_t MVE_MultibandCoarse(uint32_t u32Size)
{
    return (u32Size + MVE_MULTIBAND_BOX - 1) >> MVE_MULTIBAND_BOX_SHIFT;
}

uint32_t MI_MVE_MultibandWorkSize(uint16_t u16Width, uint16_t u16Height)
{
    uint32_t u32CoarseW = MVE_MultibandCoarse(u16Width);
    uint32_t u32CoarseH = MVE_MultibandCoarse(u16Height);

    return 2 * u32CoarseW * u32CoarseH + 3 * u16Width * u32CoarseH * sizeof(int16_t) + 3 * u16Width * sizeof(int16_t) + 64;
}

static void MVE_MultibandMapWork(MVE_MULTIBAND_WORK_S *pstWork, uint8_t *pu8Buf, uint32_t u32Width, uint32_t u32CoarseW,
                                 uint32_t u32CoarseH)
{
    pstWork->ps16Src1 = (int16_t *)(((uintptr_t)pu8Buf + 15) & ~(uintptr_t)15);
    pstWork->ps16Src2 = pstWork->ps16Src1 + u32Width * u32CoarseH;
    pstWork->ps16Blend = pstWork->ps16Src2 + u32Width * u32CoarseH;
    pstWork->ps16Coef = pstWork->ps16Blend + u32Width * u32CoarseH;
    pstWork->pu16Ofs = (uint16_t *)(pstWork->ps16Coef + 2 * u32Width);
    pstWork->pu8Src1 = (uint8_t *)(pstWork->pu16Ofs + u32Width);
    pstWork->pu8Src2 = pstWork->pu8Src1 + u32CoarseW * u32CoarseH;
}

static void MVE_MultibandCoef(uint32_t u32Pos, uint32_t u32SrcSize, uint32_t u32DstSize, uint32_t *pu32Ofs, int16_t *ps16Coef)
{
    float fPos = (float)((u32Pos + 0.5) * ((double)u32SrcSize / u32DstSize) - 0.5);
    int s32Ofs = (int)fPos;

    fPos -= s32Ofs;
    if (fPos < 0.0f)
        fPos = 0.0f;
    if (s32Ofs >= (int)u32SrcSize - 1)
    {
        s32Ofs = u32SrcSize - 2;
        fPos = 1.0f;
    }

    *pu32Ofs = s32Ofs;
    ps16Coef[0] = (int16_t)((1.0f - fPos) * MVE_MULTIBAND_COEF_ONE + 0.5f);
    ps16Coef[1] = (int16_t)(fPos * MVE_MULTIBAND_COEF_ONE + 0.5f);
}

static void MVE_MultibandReduce(const uint8_t *pu8Src, uint32_t u32Stride, uint32_t u32Width, uint32_t u32Height, uint8_t *pu8Dst)
{
    uint32_t x, y, i;

    for (y = 0; y < u32Height; y += MVE_MULTIBAND_BOX)
    {
        uint32_t u32Rows = u32Height - y < MVE_MULTIBAND_BOX ? u32Height - y : MVE_MULTIBAND_BOX;

        for (x = 0; x < u32Width; x += MVE_MULTIBAND_BOX)
        {
            const uint8_t *pu8Row = pu8Src + y * u32Stride + x;
            uint16x8_t u16Sum = vdupq_n_u16(0);
            uint64x2_t u64Sum;

            for (i = 0; i < u32Rows; i++, pu8Row += u32Stride)
                u16Sum = vpadalq_u8(u16Sum, vld1q_u8(pu8Row));
            u64Sum = vpaddlq_u32(vpaddlq_u16(u16Sum));
            *pu8Dst++ = (uint32_t)(vgetq_lane_u64(u64Sum, 0) + vgetq_lane_u64(u64Sum, 1)) / (u32Rows * MVE_MULTIBAND_BOX);
        }
    }
}

static void MVE_MultibandExpandRows(const uint8_t *pu8Src, uint32_t u32CoarseW, uint32_t u32CoarseH, int16_t *ps16Dst, uint32_t u32Width,
                                    const MVE_MULTIBAND_WORK_S *pstWork)
{
    uint32_t x, y;

    for (y = 0; y < u32CoarseH; y++, pu8Src += u32CoarseW, ps16Dst += u32Width)
        for (x = 0; x < u32Width; x++)
            ps16Dst[x] = (pu8Src[pstWork->pu16Ofs[x]] * pstWork->ps16Coef[2 * x]
                          + pu8Src[pstWork->pu16Ofs[x] + 1] * pstWork->ps16Coef[2 * x + 1]) >> 4;
}

static inline uint8x16_t MVE_MultibandExpand(const int16_t *ps16Row, uint32_t u32Width, const int16_t *ps16Coef)
{
    const int16_t *ps16Next = ps16Row + u32Width;
    uint16x4_t au16Out[4];
    int i;

    for (i = 0; i < 4; i++)
    {
        int32x4_t s32Acc = vdupq_n_s32(2);

        s32Acc = vsraq_n_s32(s32Acc, vmull_n_s16(vld1_s16(ps16Row + 4 * i), ps16Coef[0]), 16);
        s32Acc = vsraq_n_s32(s32Acc, vmull_n_s16(vld1_s16(ps16Next + 4 * i), ps16Coef[1]), 16);
        au16Out[i] = vreinterpret_u16_s16(vshrn_n_s32(s32Acc, 2));
    }

    return vcombine_u8(vqmovn_u16(vcombine_u16(au16Out[0], au16Out[1])), vqmovn_u16(vcombine_u16(au16Out[2], au16Out[3])));
}

static inline uint8x8_t MVE_MultibandBlend8(uint8x8_t u8Src1, uint8x8_t u8Src2, uint8x8_t u8Alpha)
{
    uint16x8_t u16Sum = vmlal_u8(vmull_u8(u8Src1, u8Alpha), u8Src2, vmvn_u8(u8Alpha));

    return vshrn_n_u16(vsraq_n_u16(vaddq_u16(u16Sum, vdupq_n_u16(1)), u16Sum, 8), 8);
}

static inline uint8x16_t MVE_MultibandBlend(uint8x16_t u8Src1, uint8x16_t u8Src2, uint8x16_t u8Alpha)
{
    return vcombine_u8(MVE_MultibandBlend8(vget_low_u8(u8Src1), vget_low_u8(u8Src2), vget_low_u8(u8Alpha)),
                       MVE_MultibandBlend8(vget_high_u8(u8Src1), vget_high_u8(u8Src2), vget_high_u8(u8Alpha)));
}

static inline void MVE_MultibandSplit(uint8x16_t u8Img, uint8x16_t u8Low, uint8x16_t *pu8Pos, uint8x16_t *pu8Neg)
{
    int8x16_t s8Diff = vreinterpretq_s8_u8(vhsubq_u8(u8Img, u8Low));
    uint8x16_t u8Sign = vcltq_s8(s8Diff, vdupq_n_s8(0));
    uint8x16_t u8Abs = vreinterpretq_u8_s8(vabsq_s8(s8Diff));

    u8Abs = vqaddq_u8(u8Abs, u8Abs);
    *pu8Pos = vbicq_u8(u8Abs, u8Sign);
    *pu8Neg = vandq_u8(u8Abs, u8Sign);
}

static uint32_t MVE_MultibandBlendCoarse(uint32_t u32Src1, uint32_t u32Src2, uint32_t u32Alpha)
{
    uint32_t u32Sum = u32Src1 * u32Alpha + u32Src2 * (255 - u32Alpha);

    return (u32Sum + 1 + (u32Sum >> 8)) >> 8;
}

MI_MVE_RET MI_MVE_MultibandBlending(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc1, MVE_SRC_IMAGE_S *pstSrc2, MVE_SRC_IMAGE_S *pstAlpha,
                                    MVE_SRC_IMAGE_S *pstAlphaLow, MVE_DST_IMAGE_S *pstDst, void *pWorkBuf)
{
    MVE_MULTIBAND_WORK_S stWork;
    uint32_t u32Width = pstSrc1->u16Width;
    uint32_t u32Height = pstSrc1->u16Height;
    uint32_t u32CoarseW = MVE_MultibandCoarse(u32Width);
    uint32_t u32CoarseH = MVE_MultibandCoarse(u32Height);
    uint32_t x, y, u32Ofs;
    int16_t as16Coef[2];

    MVE_HANDLE_CHECK(pMveHandle);

    if (pstSrc1->enType != MVE_IMAGE_TYPE_YUV420SP || pstSrc2->enType != MVE_IMAGE_TYPE_YUV420SP
        || pstAlpha->enType != MVE_IMAGE_TYPE_YUV420SP || pstDst->enType != MVE_IMAGE_TYPE_YUV420SP
        || pstAlphaLow->enType != MVE_IMAGE_TYPE_U8C1 || (u32Width & (MVE_MULTIBAND_BOX - 1)) || u32CoarseW < 2 || u32CoarseH < 2
        || pstSrc2->u16Width != u32Width || pstAlpha->u16Width != u32Width || pstDst->u16Width != u32Width
        || pstSrc2->u16Height != u32Height || pstAlpha->u16Height != u32Height || pstDst->u16Height != u32Height
        || pstAlphaLow->u16Width != u32CoarseW || pstAlphaLow->u16Height != u32CoarseH)
        return MI_MVE_RET_INVALID_PARAMETER;

    MVE_MultibandMapWork(&stWork, pWorkBuf, u32Width, u32CoarseW, u32CoarseH);
    for (x = 0; x < u32Width; x++)
    {
        MVE_MultibandCoef(x, u32CoarseW, u32Width, &u32Ofs, &stWork.ps16Coef[2 * x]);
        stWork.pu16Ofs[x] = u32Ofs;
    }

    MVE_MultibandReduce(pstSrc1->pu8Addr[0], pstSrc1->u16Stride[0], u32Width, u32Height, stWork.pu8Src1);
    MVE_MultibandReduce(pstSrc2->pu8Addr[0], pstSrc2->u16Stride[0], u32Width, u32Height, stWork.pu8Src2);
    MVE_MultibandExpandRows(stWork.pu8Src1, u32CoarseW, u32CoarseH, stWork.ps16Src1, u32Width, &stWork);
    MVE_MultibandExpandRows(stWork.pu8Src2, u32CoarseW, u32CoarseH, stWork.ps16Src2, u32Width, &stWork);
    for (y = 0; y < u32CoarseH; y++)
        for (x = 0; x < u32CoarseW; x++)
            stWork.pu8Src2[y * u32CoarseW + x] = MVE_MultibandBlendCoarse(stWork.pu8Src1[y * u32CoarseW + x], stWork.pu8Src2[y * u32CoarseW + x],
                                                                          pstAlphaLow->pu8Addr[0][y * pstAlphaLow->u16Stride[0] + x]);
    MVE_MultibandExpandRows(stWork.pu8Src2, u32CoarseW, u32CoarseH, stWork.ps16Blend, u32Width, &stWork);

    for (y = 0; y < u32Height; y++)
    {
        const uint8_t *pu8Src1 = pstSrc1->pu8Addr[0] + y * pstSrc1->u16Stride[0];
        const uint8_t *pu8Src2 = pstSrc2->pu8Addr[0] + y * pstSrc2->u16Stride[0];
        const uint8_t *pu8Alpha = pstAlpha->pu8Addr[0] + y * pstAlpha->u16Stride[0];
        uint8_t *pu8Dst = pstDst->pu8Addr[0] + y * pstDst->u16Stride[0];

        MVE_MultibandCoef(y, u32CoarseH, u32Height, &u32Ofs, as16Coef);
        u32Ofs *= u32Width;
        for (x = 0; x < u32Width; x += 16)
        {
            uint8x16_t u8Alpha = vld1q_u8(pu8Alpha + x);
            uint8x16_t u8Pos1, u8Neg1, u8Pos2, u8Neg2, u8Sum;

            MVE_MultibandSplit(vld1q_u8(pu8Src1 + x), MVE_MultibandExpand(stWork.ps16Src1 + u32Ofs + x, u32Width, as16Coef), &u8Pos1, &u8Neg1);
            MVE_MultibandSplit(vld1q_u8(pu8Src2 + x), MVE_MultibandExpand(stWork.ps16Src2 + u32Ofs + x, u32Width, as16Coef), &u8Pos2, &u8Neg2);
            u8Sum = vrhaddq_u8(MVE_MultibandExpand(stWork.ps16Blend + u32Ofs + x, u32Width, as16Coef),
                               MVE_MultibandBlend(u8Pos1, u8Pos2, u8Alpha));
            u8Sum = vqaddq_u8(u8Sum, u8Sum);
            vst1q_u8(pu8Dst + x, vabdq_u8(u8Sum, MVE_MultibandBlend(u8Neg1, u8Neg2, u8Alpha)));
        }
    }

    for (y = 0; y < u32Height / 2; y++)
    {
        const uint8_t *pu8Src1 = pstSrc1->pu8Addr[1] + y * pstSrc1->u16Stride[1];
        const uint8_t *pu8Src2 = pstSrc2->pu8Addr[1] + y * pstSrc2->u16Stride[1];
        const uint8_t *pu8Alpha = pstAlpha->pu8Addr[1] + y * pstAlpha->u16Stride[1];
        uint8_t *pu8Dst = pstDst->pu8Addr[1] + y * pstDst->u16Stride[1];

        for (x = 0; x < u32Width; x += 16)
            vst1q_u8(pu8Dst + x, MVE_MultibandBlend(vld1q_u8(pu8Src1 + x), vld1q_u8(pu8Src2 + x), vld1q_u8(pu8Alpha + x)));
    }

    return MI_MVE_RET_SUCCESS;
}
