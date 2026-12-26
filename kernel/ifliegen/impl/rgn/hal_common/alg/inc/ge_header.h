#ifndef _GE_HEADER_H_
#define _GE_HEADER_H_

typedef struct MHAL_RGN_OutCoordInfo_s MHAL_RGN_OutCoordInfo_t;
typedef struct MHAL_RGN_PointS16_s MHAL_RGN_PointS16_t;
typedef struct MHAL_RGN_WindowLineConfig_s MHAL_RGN_WindowLineConfig_t;

#include "mhal_common.h"

MS_S32 GE_HEADER_CffConvertCoordAlg(MHAL_RGN_PointS16_t *pstCoord, MHAL_RGN_OutCoordInfo_t *pstOutCoord);

void GE_HEADER_GetRectCoords(const MHAL_RGN_WindowLineConfig_t *pstLine, MHAL_RGN_PointS16_t *pastPoint);

#endif
