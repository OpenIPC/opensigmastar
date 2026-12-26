#ifndef _IMPL_RGN_HAL_COMMON_IFADO_HAL_RGN_GEOMETRY_H_
#define _IMPL_RGN_HAL_COMMON_IFADO_HAL_RGN_GEOMETRY_H_

#include "../../../common/hal_common/mhal_common.h"
#include "../mhal_rgn_datatype.h"

typedef struct HAL_RGN_CFF_Coord_s
{
    MS_U8 u8Rotate;
    MS_S16 s16SinVal;
    MS_S16 s16CosVal;
    MS_U16 u16XStart;
    MS_U16 u16YStart;
    MS_U16 u16XEnd;
    MS_U16 u16YEnd;
} HAL_RGN_CFF_Coord_t;

void ALG_GE_GetRectCoords(const MHAL_RGN_WindowLineConfig_t *pstLine, MHAL_RGN_PointS16_t *pastCoord);

MS_S32 HAL_RGN_CFF_ConvertCoordAlg(const MHAL_RGN_PointS16_t *pastCoord, HAL_RGN_CFF_Coord_t *pstOut);

#endif
