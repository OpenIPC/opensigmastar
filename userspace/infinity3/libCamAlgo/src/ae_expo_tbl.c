#include "ae_expo_tbl.h"

AE_EXPO_TBL *CusGetExpoTbl(void);

static AE_EXPO_TBL gPvTbl60Hz = {
	.u4NumPoints = 4,
	.ExpoTbl = {
		{
			.u4FNumx10 = 28,
			.u4USec = 122,
			.u4TotalGain = 1024,
			.u4SensorGain = 1024,
		},
		{
			.u4FNumx10 = 28,
			.u4USec = 16666,
			.u4TotalGain = 2048,
			.u4SensorGain = 2048,
		},
		{
			.u4FNumx10 = 28,
			.u4USec = 16666,
			.u4TotalGain = 4096,
			.u4SensorGain = 4096,
		},
		{
			.u4FNumx10 = 28,
			.u4USec = 33332,
			.u4TotalGain = 8192,
			.u4SensorGain = 8192,
		},
	},
};

AE_EXPO_TBL *CusGetExpoTbl(void)
{
	return &gPvTbl60Hz;
}
