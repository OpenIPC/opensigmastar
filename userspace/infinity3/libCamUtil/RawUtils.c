#include <arm_neon.h>
#include <stdio.h>
#include <string.h>
#include "RawUtils.h"

void RawAlignToLSBorMSB(bool bAlignLSB, unsigned int uShiftBits, unsigned int u4DataSize, unsigned short *pData)
{
	uint16x8_t vec128;
	unsigned int u4Items = u4DataSize / 2;

	if (uShiftBits == 0)
		return;
	if (bAlignLSB) {
		unsigned short *i;

		for (i = pData; i < pData + u4Items; i += 8) {
			uint16x8_t temp128 = vdupq_n_u16(0);

			vec128 = vld1q_u16(i);
			switch (uShiftBits) {
			case 4:
				temp128 = vshrq_n_u16(vec128, 4);
				break;
			case 6:
				temp128 = vshrq_n_u16(vec128, 6);
				break;
			}
			vst1q_u16(i, temp128);
		}
	} else {
		unsigned short *i;

		for (i = pData; i < pData + u4Items; i += 8) {
			uint16x8_t temp128 = vdupq_n_u16(0);

			vec128 = vld1q_u16(i);
			switch (uShiftBits) {
			case 4:
				temp128 = vshlq_n_u16(vec128, 4);
				break;
			case 6:
				temp128 = vshlq_n_u16(vec128, 6);
				break;
			}
			vst1q_u16(i, temp128);
		}
	}
}

int IntpU8(u8 *p1, u8 *p2, u8 *pOut, u32 u4Width, u32 u4Heigh, u32 u4W1, u32 u4W2, bool bRowLimited)
{
	u32 u4Total = u4W1 + u4W2;
	u8 uW1 = (u4W1 * 255 + (u4Total >> 1)) / u4Total;
	u8 uW2 = 255 - uW1;
	u32 u4Lines = bRowLimited ? u4Heigh : 1;
	u32 u4LineIdx;
	u32 u4Length = bRowLimited ? u4Width : u4Width * u4Heigh;
	u32 u4L16Cnt = u4Length / 16;
	u32 u4L8Cnt = u4Length % 16 / 8;
	u32 u4L1Cnt = u4Length % 8;
	uint8x16_t vI1_8x16, vI2_8x16;
	uint8x8_t vI1High, vI1Low, vI2High, vI2Low;
	uint16x8_t vHigh, vLow;
	uint8x8_t vW1 = vdup_n_u8(uW1);
	uint8x8_t vW2 = vdup_n_u8(uW2);
	u32 i;

	for (u4LineIdx = 0; u4LineIdx < u4Lines; u4LineIdx++) {
		u32 u4L16Offset = u4LineIdx * u4Length;
		u32 u4L8Offset = u4L16Offset + u4L16Cnt * 16;
		u32 u4L1Offset = u4L8Offset + u4L8Cnt * 8;

		for (i = 0; i < u4L16Cnt; i++) {
			vI1_8x16 = vld1q_u8(p1 + u4L16Offset + i * 16);
			vI2_8x16 = vld1q_u8(p2 + u4L16Offset + i * 16);
			vI1High = vget_high_u8(vI1_8x16);
			vI1Low = vget_low_u8(vI1_8x16);
			vI2High = vget_high_u8(vI2_8x16);
			vI2Low = vget_low_u8(vI2_8x16);
			vHigh = vmull_u8(vI1High, vW1);
			vLow = vmull_u8(vI1Low, vW1);
			vHigh = vmlal_u8(vHigh, vI2High, vW2);
			vLow = vmlal_u8(vLow, vI2Low, vW2);
			vI1High = vrshrn_n_u16(vHigh, 8);
			vI1Low = vrshrn_n_u16(vLow, 8);
			vst1q_u8(pOut + u4L16Offset + i * 16, vcombine_u8(vI1Low, vI1High));
		}
		for (i = 0; i < u4L8Cnt; i++) {
			vI1Low = vld1_u8(p1 + u4L8Offset + i * 8);
			vI2Low = vld1_u8(p2 + u4L8Offset + i * 8);
			vLow = vmull_u8(vI1Low, vW1);
			vLow = vmlal_u8(vLow, vI2Low, vW2);
			vst1_u8(pOut + u4L8Offset + i * 8, vrshrn_n_u16(vLow, 8));
		}
		for (i = 0; i < u4L1Cnt; i++)
			pOut[u4L1Offset + i] = (p1[u4L1Offset + i] * uW1 + p2[u4L1Offset + i] * uW2 + ((uW1 + uW2) >> 1)) /
					       (uW1 + uW2);
	}
	return 0;
}

int IntpU16(u16 *p1, u16 *p2, u16 *pOut, u32 u4Width, u32 u4Heigh, u32 u4W1, u32 u4W2, bool bRowLimited)
{
	u32 u4Total = u4W1 + u4W2;
	u8 uW1 = (u4W1 * 255 + (u4Total >> 1)) / u4Total;
	u8 uW2 = 255 - uW1;
	u32 u4Lines = bRowLimited ? u4Heigh : 1;
	u32 u4LineIdx;
	u32 u4Length = bRowLimited ? u4Width : u4Width * u4Heigh;
	u32 u4L8Cnt = u4Length / 8;
	u32 u4L4Cnt = u4Length % 8 / 4;
	u32 u4L1Cnt = u4Length % 4;
	uint16x8_t vI1_16x8, vI2_16x8;
	uint16x4_t vI1High, vI1Low, vI2High, vI2Low;
	uint32x4_t vHigh, vLow;
	uint16x4_t vW1 = vdup_n_u16(uW1);
	uint16x4_t vW2 = vdup_n_u16(uW2);
	u32 i;

	for (u4LineIdx = 0; u4LineIdx < u4Lines; u4LineIdx++) {
		u32 u4L8Offset = u4LineIdx * u4Length;
		u32 u4L4Offset = u4L8Offset + u4L8Cnt * 8;
		u32 u4L1Offset = u4L4Offset + u4L4Cnt * 4;

		for (i = 0; i < u4L8Cnt; i++) {
			vI1_16x8 = vld1q_u16(p1 + u4L8Offset + i * 8);
			vI2_16x8 = vld1q_u16(p2 + u4L8Offset + i * 8);
			vI1High = vget_high_u16(vI1_16x8);
			vI1Low = vget_low_u16(vI1_16x8);
			vI2High = vget_high_u16(vI2_16x8);
			vI2Low = vget_low_u16(vI2_16x8);
			vHigh = vmull_u16(vI1High, vW1);
			vLow = vmull_u16(vI1Low, vW1);
			vHigh = vmlal_u16(vHigh, vI2High, vW2);
			vLow = vmlal_u16(vLow, vI2Low, vW2);
			vI1High = vrshrn_n_u32(vHigh, 8);
			vI1Low = vrshrn_n_u32(vLow, 8);
			vst1q_u16(pOut + u4L8Offset + i * 8, vcombine_u16(vI1Low, vI1High));
		}
		for (i = 0; i < u4L4Cnt; i++) {
			vI1Low = vld1_u16(p1 + u4L4Offset + i * 4);
			vI2Low = vld1_u16(p2 + u4L4Offset + i * 4);
			vLow = vmull_u16(vI1Low, vW1);
			vLow = vmlal_u16(vLow, vI2Low, vW2);
			vst1_u16(pOut + u4L4Offset + i * 4, vrshrn_n_u32(vLow, 8));
		}
		for (i = 0; i < u4L1Cnt; i++)
			pOut[u4L1Offset + i] = (p1[u4L1Offset + i] * uW1 + p2[u4L1Offset + i] * uW2 + ((uW1 + uW2) >> 1)) /
					       (uW1 + uW2);
	}
	return 0;
}

int IntpU32(u32 *p1, u32 *p2, u32 *pOut, u32 u4Width, u32 u4Heigh, u32 u4W1, u32 u4W2, bool bRowLimited)
{
	u32 u4Total = u4W1 + u4W2;
	u8 uW1 = (u4W1 * 255 + (u4Total >> 1)) / u4Total;
	u8 uW2 = 255 - uW1;
	u32 u4Lines = bRowLimited ? u4Heigh : 1;
	u32 u4LineIdx;
	u32 u4Length = bRowLimited ? u4Width : u4Width * u4Heigh;
	u32 u4L4Cnt = u4Length / 4;
	u32 u4L2Cnt = u4Length % 4 / 2;
	u32 u4L1Cnt = u4Length % 2;
	uint32x4_t vI1_32x4, vI2_32x4;
	uint32x2_t vI1High, vI1Low, vI2High, vI2Low;
	uint64x2_t vHigh, vLow;
	uint32x2_t vW1 = vdup_n_u32(uW1);
	uint32x2_t vW2 = vdup_n_u32(uW2);
	u32 i;

	for (u4LineIdx = 0; u4LineIdx < u4Lines; u4LineIdx++) {
		u32 u4L4Offset = u4LineIdx * u4Length;
		u32 u4L2Offset = u4L4Offset + u4L4Cnt * 4;
		u32 u4L1Offset = u4L2Offset + u4L2Cnt * 2;

		for (i = 0; i < u4L4Cnt; i++) {
			vI1_32x4 = vld1q_u32(p1 + u4L4Offset + i * 4);
			vI2_32x4 = vld1q_u32(p2 + u4L4Offset + i * 4);
			vI1High = vget_high_u32(vI1_32x4);
			vI1Low = vget_low_u32(vI1_32x4);
			vI2High = vget_high_u32(vI2_32x4);
			vI2Low = vget_low_u32(vI2_32x4);
			vHigh = vmull_u32(vI1High, vW1);
			vLow = vmull_u32(vI1Low, vW1);
			vHigh = vmlal_u32(vHigh, vI2High, vW2);
			vLow = vmlal_u32(vLow, vI2Low, vW2);
			vI1High = vrshrn_n_u64(vHigh, 8);
			vI1Low = vrshrn_n_u64(vLow, 8);
			vst1q_u32(pOut + u4L4Offset + i * 4, vcombine_u32(vI1Low, vI1High));
		}
		for (i = 0; i < u4L2Cnt; i++) {
			vI1Low = vld1_u32(p1 + u4L2Offset + i * 2);
			vI2Low = vld1_u32(p2 + u4L2Offset + i * 2);
			vLow = vmull_u32(vI1Low, vW1);
			vLow = vmlal_u32(vLow, vI2Low, vW2);
			vst1_u32(pOut + u4L2Offset + i * 2, vrshrn_n_u64(vLow, 8));
		}
		for (i = 0; i < u4L1Cnt; i++)
			pOut[u4L1Offset + i] = (p1[u4L1Offset + i] * uW1 + p2[u4L1Offset + i] * uW2 + ((uW1 + uW2) >> 1)) /
					       (uW1 + uW2);
	}
	return 0;
}

int RawGetBayerID(u32 u4HWID, char *sID)
{
	switch (u4HWID) {
	case 0:
		strcpy(sID, "rg");
		return 0;
	case 1:
		strcpy(sID, "gr");
		return 1;
	case 2:
		strcpy(sID, "bg");
		return 2;
	case 3:
		strcpy(sID, "gb");
		return 3;
	}
	return 0;
}
