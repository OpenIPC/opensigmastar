#ifndef _CHIP_COMMON_GE_DRV_SRC_DRV_INCLUDE_DRVGE_PRIVATE_H_
#define _CHIP_COMMON_GE_DRV_SRC_DRV_INCLUDE_DRVGE_PRIVATE_H_

#include "../../../../../common/mhal_common.h"
#include "../../../../hal/mercury6/include/halGE.h"
#include "drvGE.h"

typedef struct
{
    GE_BlendOp eBldCoef;
    GE_AlphaSrc eABLSrc;
    MS_U32 u32ABLConstCoef;
} GE_ABLINFO;

typedef struct
{
    MS_U8 u8X0;
    MS_U8 u8Width;
    MS_U8 u8Y0;
    MS_U8 u8Height;
} GE_GlyphBbox;

typedef struct
{
    MS_PHY addr;
    MS_U32 len;
    MS_BOOL inUsed;
    MS_U32 width;
    MS_U32 pitch;
    MS_U32 height;
    GE_BufFmt fmt;
} GE_BitmapInfo;

typedef struct
{
    MS_PHY addr;
    MS_U32 len;
    MS_BOOL inUsed;
    MS_U32 width;
    MS_U32 pitch;
    MS_U32 height;
    MS_U32 offset;
    GE_GlyphBbox *pBBox;
    GE_BufFmt fmt;
} GE_FontInfo;

typedef struct
{
    GE_CTX_HAL_SHARED halSharedCtx;
    MS_U32 u32GEClientAllocator;
    MS_U32 u32LstGEClientId;
    MS_U32 u32LstGEPaletteClientId;
    MS_BOOL bNotFirstInit;
    MS_U32 u32HWSemaphoreCnt;
    MS_U32 u32VCmdQSize;
    MS_PHY PhyVCmdQAddr;
    MS_BOOL bIsHK;
    MS_BOOL bIsCompt;
    MS_BOOL bInit;
} __attribute__((packed)) GE_CTX_SHARED;

typedef struct
{
    GE_Context ctxHeader;
    GE_CTX_SHARED *pSharedCtx;
    GE_CTX_HAL_LOCAL halLocalCtx;
    MS_U16 u16ClipL;
    MS_U16 u16ClipR;
    MS_U16 u16ClipT;
    MS_U16 u16ClipB;
    MS_S32 s32GEMutex;
    MS_S32 s32GELock;
    MS_S32 s32GE_Recursive_Lock_Cnt;
    MS_U32 u32GEClientId;
    MS_U32 u32GESEMID;
    MS_U16 u16GEPrevSEMID;
    MS_BOOL bIsComp;
    MS_U32 u32CTXInitMagic;
    MS_BOOL bSrcPaletteOn;
    MS_BOOL bDstPaletteOn;
    MS_PHY PhySrcAddr;
    MS_PHY PhyDstAddr;
    MS_PHY PhyVcmdqAddr;
    MS_U16 u16VcmdqMiuMsb;
    MS_U16 u16VcmdqSize;
    MS_U16 u16RegCfg;
} GE_CTX_LOCAL;

typedef struct
{
    MS_U32 u32dbglvl;
    void (*fpGetBMP)(MS_S16, GE_BitmapInfo *);
    void (*fpGetFont)(MS_S8, GE_FontInfo *);
    MS_U8 _angle;
    MS_BOOL _bNearest;
    MS_BOOL _bPatchMode;
    MS_BOOL _bMirrorH;
    MS_BOOL _bMirrorV;
    MS_BOOL _bDstMirrorH;
    MS_BOOL _bDstMirrorV;
    MS_BOOL _bItalic;
    MS_BOOL _line_enable;
    MS_U8 _line_pattern;
    MS_U8 _line_factor;
    MS_BOOL bDither;
    GE_Context *g_pGEContext;
    GE_CHIP_PROPERTY *pGeChipProperty;
    GE_ABLINFO pABLInfo;
    MS_U32 u32LockStatus;
    MS_BOOL _bInit;
    MS_U32 u32geRgbColor;
} GFX_API_LOCAL;

struct _GFX_Resource_PRIVATE
{
};

typedef struct _GFX_Resource_PRIVATE GFX_Resource_PRIVATE;

struct _GFX_INSTANT_PRIVATE
{
    GFX_Resource_PRIVATE *pResource;
    GFX_API_LOCAL GFXPrivate_g_apiGFXLocal;
    GE_CTX_LOCAL GFXPrivate_g_drvGECtxLocal;
};

typedef struct _GFX_INSTANT_PRIVATE GFX_INSTANT_PRIVATE;

#endif
