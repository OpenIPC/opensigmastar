#include "Simd/SimdMemory.h"
#include "Simd/SimdStore.h"

#include "mi_mve_debug.h"

namespace Simd
{
#ifdef SIMD_NEON_ENABLE
    namespace Neon
    {
        static int s_s32PixelCount;

        void ReduceGrayNxN(const uint8_t *src, size_t srcWidth, size_t srcHeight, size_t srcStride,
            uint8_t *dst, size_t dstWidth, size_t dstHeight, size_t dstStride, int ratio)
        {
            assert(dstWidth == (srcWidth + ratio / 2) / ratio && dstHeight == (srcHeight + ratio / 2) / ratio);

            int shift;
            switch (ratio)
            {
            case 4:
                shift = 2;
                break;
            case 8:
                shift = 3;
                break;
            case 16:
                shift = 4;
                break;
            case 32:
                shift = 5;
                break;
            case 64:
                shift = 6;
                break;
            case 128:
                shift = 7;
                break;
            case 256:
                shift = 8;
                break;
            case 512:
                shift = 9;
                break;
            default:
                ALGO_PRINT(ALGO_MSG_ERR, "reduce size ratio should be power of 2 and up to 512!!\n");
                assert(0);
            }

            size_t alignedWidth = srcWidth & ~(ratio - 1);
            size_t offset[ratio];
            const uint8_t * rows[ratio];
            for (int i = 0; i < ratio; i++)
                offset[i] = i * srcStride;

            int round = 1 << (2 * shift - 1);
            for (size_t row = 0; row < srcHeight; row += ratio)
            {
                for (int i = 0; i < ratio; i++)
                    rows[i] = src + offset[i];
                if (row >= srcHeight + 1 - ratio)
                {
                    for (int k = ratio - 1; k > 0; k--)
                    {
                        if (srcHeight - k == row)
                        {
                            for (int i = k; i < ratio; i++)
                                rows[i] = rows[k - 1];
                            break;
                        }
                    }
                }

                uint8_t * pd = dst;
                while (rows[0] < src + alignedWidth)
                {
                    int sum = 0;
                    for (int i = 0; i < ratio; i += 4)
                    {
                        const uint8_t * r0 = rows[i + 0];
                        const uint8_t * r1 = rows[i + 1];
                        const uint8_t * r2 = rows[i + 2];
                        const uint8_t * r3 = rows[i + 3];
                        for (int j = 0; j < ratio; j += 4)
                        {
                            sum += r0[j + 0] + r0[j + 1] + r0[j + 2] + r0[j + 3];
                            sum += r1[j + 0] + r1[j + 1] + r1[j + 2] + r1[j + 3];
                            sum += r2[j + 0] + r2[j + 1] + r2[j + 2] + r2[j + 3];
                            sum += r3[j + 0] + r3[j + 1] + r3[j + 2] + r3[j + 3];
                        }
                    }
                    *pd++ = (sum + round) >> (2 * shift);
                    s_s32PixelCount++;
                    for (int i = 0; i < ratio; i++)
                        rows[i] += ratio;
                }

                if (alignedWidth != srcWidth)
                {
                    int tail = (int)(srcWidth - alignedWidth);
                    int sum = 0;
                    for (int j = 0; j < tail; j++)
                    {
                        for (int i = 0; i < ratio; i += 4)
                            sum += rows[i + 0][j] + rows[i + 1][j] + rows[i + 2][j] + rows[i + 3][j];
                    }
                    *pd = sum / (tail << shift);
                }

                src += srcStride * ratio;
                dst += dstStride;
            }
        }
    }
#endif// SIMD_NEON_ENABLE
}
