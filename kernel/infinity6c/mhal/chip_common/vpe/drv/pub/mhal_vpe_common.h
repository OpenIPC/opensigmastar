#ifndef _MHAL_VPE_COMMON_H_
#define _MHAL_VPE_COMMON_H_

#include "../../../../include/common/mhal_common.h"
#include "mi_common_datatype.h"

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

typedef struct
{
    MHalVpeSclRotationType_e enRotType;
} MHalVpeSclRotationConfig_t;

typedef struct
{
    MI_U64 u64TblAddr[3];
} MHalVpeSclMapConfig_t;

typedef struct
{
    MI_U16 u16X;
    MI_U16 u16Y;
    MI_U16 u16Width;
    MI_U16 u16Height;
} MHalSclCropWindowConfig_t;

typedef struct
{
    MI_BOOL bCropEn;
    MHalSclCropWindowConfig_t stCropWin;
} MHalVpeSclCropConfig_t;

struct HalVideoBuffer_s
{
    MI_U64 u64PhyAddr[3];
    MI_U32 u32Stride[3];
    MI_U64 u64PhyEndAddr[3];
    MI_U64 u64PhyRingStartAddr[3];
    MI_U16 u16RingBufHeight;
    MI_U16 u16FrameIdx;
    MI_U16 u16RingBufStartLine;
    MI_U64 u64HeaderBaseAddr[3];
    MI_U64 u64HeaderSize[3];
    MI_U16 u16ChnIdx;
};

typedef struct HalVideoBuffer_s MHalVideoBufferInfo_t;

typedef struct
{
    MI_S32 (*alloc)(MI_U8 *, MI_U32, MS_PHYADDR *);
    MI_S32 (*free)(MS_PHYADDR);
    void *(*map)(MS_PHYADDR, MI_U32, MI_BOOL);
    void (*unmap)(void *);
    MI_S32 (*flush_cache)(void *, MI_U32);
} MHalAllocPhyMem_t;

#endif
