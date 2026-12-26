#ifndef _INTERFACE_INCLUDE_IPU_SWDISP_TASK_ROIPOOLING_H_
#define _INTERFACE_INCLUDE_IPU_SWDISP_TASK_ROIPOOLING_H_

#include "swdisp_task_datatype.h"

typedef struct
{
    SGS_U16 u16FmapHeight;
    SGS_U16 u16FmapWidth;
    SGS_U16 u16OutputWidth;
    SGS_U16 u16OutputHeight;
    SGS_U16 u16Scale;
    SGS_U8 u8Rcshift;
    SGS_U8 sr32BufIdRoiCoordOffset;
    SGS_U8 br32BufIdRoiCoordBase;
    SGS_U8 sr256BufIdResult;
    SGS_U8 sr8BufIdBatchOnC;
    SGS_U8 u8DataFormat;
} ST_Swdisp_RoiPoolingParam_t;

#endif
