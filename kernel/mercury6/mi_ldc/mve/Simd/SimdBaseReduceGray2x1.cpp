#include "Simd/SimdMemory.h"
#include "Simd/SimdBase.h"

namespace Simd
{
    namespace Base
    {
        void ReduceGray2x1(const uint8_t *src, size_t srcWidth, size_t srcHeight, size_t srcStride,
            uint8_t *dst, size_t dstWidth, size_t dstHeight, size_t dstStride)
        {
            assert((srcWidth + 1) / 2 == dstWidth);

            size_t evenWidth = AlignLo(srcWidth, 2);
            for (size_t row = 0; row < srcHeight; ++row)
            {
                const uint8_t *s = src;
                const uint8_t *end = src + evenWidth;
                uint8_t *d = dst;
                for (; s < end; s += 2, d += 1)
                {
                    d[0] = Average(s[0], s[1]);
                }
                if (evenWidth != srcWidth)
                {
                    d[0] = s[0];
                }
                src += srcStride;
                dst += dstStride;
            }
        }
    }
}
