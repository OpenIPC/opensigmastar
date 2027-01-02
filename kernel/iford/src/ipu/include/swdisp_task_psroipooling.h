#ifndef _INTERFACE_INCLUDE_IPU_SWDISP_TASK_PSROIPOOLING_H_
#define _INTERFACE_INCLUDE_IPU_SWDISP_TASK_PSROIPOOLING_H_

#include "swdisp_task_datatype.h"

typedef struct
{
    SGS_U16 u16FmapHeight;
    SGS_U16 u16FmapWidth;
    SGS_U16 u16OutputWidth;
    SGS_U16 u16OutputHeight;
    SGS_U16 u16Scale;
    SGS_U8 u8Rcshift;
    SGS_S32 s32ZeroPoint;
    SGS_U8 sr32BufIdRoiCoordOffset;
    SGS_U8 br32BufIdRoiCoordBase;
    SGS_U8 sr256BufIdResult;
    SGS_U8 sr8BufIdBatchOnC;
    SGS_U8 sr8OutputPosIdx;
    SGS_U8 sr8ProcessPolicy;
    SGS_U8 sr16RegionIndex;
    SGS_U8 u8DataFormat;
    SGS_U8 sr8WorkCoreCount;
} ST_Swdisp_PsRoiPoolingParam_t;

#endif
