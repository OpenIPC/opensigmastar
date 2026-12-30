#ifndef _INCLUDE_VPE_MHAL_VPE_COMMON_H_
#define _INCLUDE_VPE_MHAL_VPE_COMMON_H_

#include "../../chip_common/common/mhal_common.h"

typedef enum
{
    E_MHAL_ISP_ROTATION_Off = 0,
    E_MHAL_ISP_ROTATION_90 = 1,
    E_MHAL_ISP_ROTATION_180 = 2,
    E_MHAL_ISP_ROTATION_270 = 3,
    E_MHAL_ISP_MIRROR = 4,
    E_MHAL_ISP_FLIP = 5,
    E_MHAL_ISP_ROTATION_90_MIRROR = 6,
    E_MHAL_ISP_ROTATION_270_MIRROR = 7,
    E_MHAL_ISP_ROTATION_TYPE = 8,
} MHalVpeIspRotationType_e;

typedef struct
{
    MHalVpeIspRotationType_e enRotType;
} MHalVpeIspRotationConfig_t;

typedef enum
{
    E_MHAL_SCL_ROTATION_Off = 0,
    E_MHAL_SCL_ROTATION_90 = 1,
    E_MHAL_SCL_ROTATION_180 = 2,
    E_MHAL_SCL_ROTATION_270 = 3,
    E_MHAL_SCL_MIRROR = 4,
    E_MHAL_SCL_FLIP = 5,
    E_MHAL_SCL_ROTATION_TYPE = 6,
} MHalVpeSclRotationType_e;

typedef enum
{
    E_MHAL_VPE_INPUT_MODE_INVALID = 0,
    E_MHAL_VPE_INPUT_MODE_FRAMEBUF_DVR_MODE = 1,
    E_MHAL_VPE_INPUT_MODE_FRAMEBUF_CAM_MODE = 2,
    E_MHAL_VPE_INPUT_MODE_REALTIME_CAM_MODE = 3,
} MHalVpeTopInputMode_e;

typedef struct
{
    MHalVpeSclRotationType_e enRotType;
} MHalVpeSclRotationConfig_t;

typedef struct
{
    MS_U16 u16X;
    MS_U16 u16Y;
    MS_U16 u16Width;
    MS_U16 u16Height;
} MHalSclCropWindowConfig_t;

typedef struct
{
    MS_BOOL bCropEn;
    MHalSclCropWindowConfig_t stCropWin;
} MHalVpeSclCropConfig_t;

struct HalVideoBuffer_s
{
    MS_U64 u64PhyAddr[3];
    MS_U32 u32Stride[3];
    MS_U64 u64MetaInfo;
    MS_U64 u64PhyEndAddr[3];
    MS_U64 u64PhyRingStartAddr[3];
    MS_U16 u16RingBufHeight;
    MS_U16 u16FrameIdx;
    MS_U16 u16RingBufStartLine;
};

typedef struct HalVideoBuffer_s MHalVideoBufferInfo_t;

typedef struct
{
    MS_S32 (*alloc)(MS_U8 *, MS_U32, MS_PHYADDR *);
    MS_S32 (*free)(MS_PHYADDR);
    void *(*map)(MS_PHYADDR, MS_U32, MS_BOOL);
    void (*unmap)(void *);
    MS_S32 (*flush_cache)(void *, MS_U32);
} MHalAllocPhyMem_t;

#endif
