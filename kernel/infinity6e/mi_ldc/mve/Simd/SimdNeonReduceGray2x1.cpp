#include "Simd/SimdMemory.h"
#include "Simd/SimdStore.h"

namespace Simd
{
#ifdef SIMD_NEON_ENABLE
    namespace Neon
    {
        SIMD_INLINE uint8x8_t Average(const uint8x16_t & s)
        {
            return vshrn_n_u16(vaddq_u16(vpaddlq_u8(s), vdupq_n_u16(1)), 1);
        }

        template <bool align> SIMD_INLINE void ReduceGray2x1(const uint8_t * src, uint8_t * dst)
        {
            uint8x8x2_t _dst;
            _dst.val[0] = Average(Load<align>(src + 0));
            _dst.val[1] = Average(Load<align>(src + A));
            Store<align>(dst, *(uint8x16_t*)&_dst);
        }

        template <bool align> SIMD_INLINE void ReduceGray2x1(const uint8_t * src, size_t size, uint8_t * dst)
        {
            for (size_t i = 0; i < size; i += DA, src += DA, dst += A)
                ReduceGray2x1<align>(src, dst);
        }

        template <bool align> void ReduceGray2x1(
            const uint8_t * src, size_t srcWidth, size_t srcHeight, size_t srcStride,
            uint8_t * dst, size_t dstWidth, size_t dstHeight, size_t dstStride)
        {
            assert((srcWidth + 1) / 2 == dstWidth && srcWidth >= DA);
            if (align)
            {
                assert(Aligned(src) && Aligned(srcStride));
                assert(Aligned(dst) && Aligned(dstStride));
            }

            size_t alignedWidth = AlignLo(srcWidth, DA);
            size_t evenWidth = AlignLo(srcWidth, 2);
            for (size_t row = 0; row < srcHeight; ++row)
            {
                ReduceGray2x1<align>(src, alignedWidth, dst);
                if (alignedWidth != srcWidth)
                {
                    size_t dstOffset = dstWidth - A - (evenWidth != srcWidth ? 1 : 0);
                    size_t srcOffset = evenWidth - DA;
                    ReduceGray2x1<false>(src + srcOffset, dst + dstOffset);
                    if (evenWidth != srcWidth)
                        dst[dstWidth - 1] = src[evenWidth];
                }
                src += srcStride;
                dst += dstStride;
            }
        }

        void ReduceGray2x1(const uint8_t * src, size_t srcWidth, size_t srcHeight, size_t srcStride,
            uint8_t * dst, size_t dstWidth, size_t dstHeight, size_t dstStride)
        {
            if (Aligned(src) && Aligned(srcStride) && Aligned(dst) && Aligned(dstStride))
                ReduceGray2x1<true>(src, srcWidth, srcHeight, srcStride, dst, dstWidth, dstHeight, dstStride);
            else
                ReduceGray2x1<false>(src, srcWidth, srcHeight, srcStride, dst, dstWidth, dstHeight, dstStride);
        }
    }
#endif// SIMD_NEON_ENABLE
}
