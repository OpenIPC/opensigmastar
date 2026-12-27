#ifndef _MHAL_RGN_INTERNAL_DATATYPE_H_
#define _MHAL_RGN_INTERNAL_DATATYPE_H_

typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;
typedef struct MHAL_RGN_CmdBuf_s MHAL_RGN_CmdBuf_t;
typedef struct MHAL_RGN_CmdqOps_s MHAL_RGN_CmdqOps_t;
typedef struct MHAL_RGN_Cmdq_s MHAL_RGN_Cmdq_t;
typedef struct MHAL_RGN_DevOps_s MHAL_RGN_DevOps_t;
typedef struct MHAL_RGN_Dev_s MHAL_RGN_Dev_t;
typedef struct MHAL_RGN_GopDev_s MHAL_RGN_GopDev_t;
typedef struct MHAL_RGN_GopOps_s MHAL_RGN_GopOps_t;
typedef struct MHAL_RGN_MffDev_s MHAL_RGN_MffDev_t;
typedef struct MHAL_RGN_MffOps_s MHAL_RGN_MffOps_t;
typedef struct MHAL_RGN_Mux_s MHAL_RGN_Mux_t;
typedef struct MHAL_RGN_ResolutionConfig_s MHAL_RGN_ResolutionConfig_t;

#include "mhal_common.h"
#include "mhal_rgn_datatype.h"
#include "mi_common_datatype.h"

typedef enum
{
    E_MHAL_RESET_MD_HW_INIT = 1,
    E_MHAL_RESET_MD_SW_INIT = 2,
    E_MHAL_RESET_MD_REG_SYNC = 4,
    E_MHAL_RESET_MD_SRAM_SYNC = 8,
    E_MHAL_RESET_MD_MAX = 15,
} MHAL_RGN_ResetMode_e;

typedef enum
{
    E_HAL_RGN_CMDQ_MD_NORMAL = 0,
    E_HAL_RGN_CMDQ_MD_MEM = 1,
    E_HAL_RGN_CMDQ_MD_MEM_X32 = 2,
    E_HAL_RGN_CMDQ_MD_MAX = 3,
} MHAL_RGN_CmdqModeType_e;

struct MHAL_RGN_CmdqOps_s
{
    void (*fpWrite2Byte)(const struct MHAL_RGN_Cmdq_s *, MS_U32, MS_U16);
    void (*fpWrite4Byte)(const struct MHAL_RGN_Cmdq_s *, MS_U32, MS_U32);
    void (*fpWrite2ByteMsk)(const struct MHAL_RGN_Cmdq_s *, MS_U32, MS_U16, MS_U16);
    void (*fpWrite4ByteMsk)(const struct MHAL_RGN_Cmdq_s *, MS_U32, MS_U32, MS_U32);
    MS_S32 (*fpRegUpdate)(const struct MHAL_RGN_Cmdq_s *);
    void (*fpPollRegEq)(const struct MHAL_RGN_Cmdq_s *, MS_U32, MS_U16, MS_U16);
};

typedef struct MHAL_RGN_CmdqOps_s MHAL_RGN_CmdqOps_t;

struct MHAL_RGN_Cmdq_s
{
    MHAL_RGN_CmdqModeType_e eCmdqType;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf;
    const MHAL_RGN_CmdqOps_t *pstOps;
};

typedef struct MHAL_RGN_Cmdq_s MHAL_RGN_Cmdq_t;

struct MHAL_RGN_Mux_s
{
    MHAL_RGN_TargetType_e eTargetType;
    MS_U32 u32Id;
    MS_U32 u32RefCnt;
};

typedef struct MHAL_RGN_Mux_s MHAL_RGN_Mux_t;

struct MHAL_RGN_DevOps_s
{
    MS_S32 (*fpReset)(const struct MHAL_RGN_Dev_s *, MHAL_RGN_ResetMode_e);
    MS_S32 (*fpProcess)(const struct MHAL_RGN_Dev_s *);
    MS_S32 (*fpActivate)(const struct MHAL_RGN_Dev_s *);
    MS_S32 (*fpDeactivate)(const struct MHAL_RGN_Dev_s *);
    MS_S32 (*fpSetResolution)(const struct MHAL_RGN_Dev_s *, const MHAL_RGN_ResolutionConfig_t *);
};

typedef struct MHAL_RGN_DevOps_s MHAL_RGN_DevOps_t;

struct MHAL_RGN_Dev_s
{
    MHAL_RGN_DevAttr_t stRgnDevAttr;
    const MHAL_RGN_DevOps_t *pstOps;
    MHAL_RGN_Cmdq_t *pstRgnCmdq;
    MHAL_RGN_Mux_t *pstRgnMux;
    MHAL_RGN_CmdBuf_t *pstCmdBuf;
};

typedef struct MHAL_RGN_Dev_s MHAL_RGN_Dev_t;

struct MHAL_RGN_GopOps_s
{
    MS_S32 (*fpSetPalette)(const struct MHAL_RGN_GopDev_s *, const MHAL_RGN_GopPaletteConfig_t *);
    MS_S32 (*fpSetPaletteTbl)(const struct MHAL_RGN_GopDev_s *, const MHAL_RGN_GopPaletteTblConfig_t *);
    MS_S32 (*fpSetBaseWindow)(const struct MHAL_RGN_GopDev_s *, const MHAL_RGN_GopStretchWinConfig_t *);
    MS_S32 (*fpSetColorKey)(const struct MHAL_RGN_GopDev_s *, const MHAL_RGN_GopColorKeyConfig_t *);
    MS_S32 (*fpSetAlphaZeroOpaque)(const struct MHAL_RGN_GopDev_s *, const MHAL_RGN_GopAlphaZeroOpaqueConfig_t *);
    MS_S32 (*fpSetOutputFormat)(const struct MHAL_RGN_GopDev_s *, const MHAL_RGN_GopOutputFmtConfig_t *);
    MS_S32 (*fpSetEncMode)(const struct MHAL_RGN_GopDev_s *, const MHAL_RGN_GopEncFormatConfig_t *);
    MS_S32 (*fpSetDest)(const struct MHAL_RGN_GopDev_s *, const MHAL_RGN_GopDestConfig_t *);
    MS_S32 (*fpGwinSetPixelFormat)(const struct MHAL_RGN_GopDev_s *, const MHAL_RGN_GopGwinPixelFmtConfig_t *);
    MS_S32 (*fpGwinSetPaletteIndex)(const struct MHAL_RGN_GopDev_s *, const MHAL_RGN_GopGwinPaletteIdxConfig_t *);
    MS_S32 (*fpGwinSetWindow)(const struct MHAL_RGN_GopDev_s *, const MHAL_RGN_GopGwinWinConfig_t *);
    MS_S32 (*fpGwinSetBuffer)(const struct MHAL_RGN_GopDev_s *, const MHAL_RGN_GopGwinBufferConfig_t *);
    MS_S32 (*fpGwinSetOnOff)(const struct MHAL_RGN_GopDev_s *, const MHAL_RGN_GopGwinOnOffConfig_t *);
    MS_S32 (*fpGwinSetAlphaType)(const struct MHAL_RGN_GopDev_s *, const MHAL_RGN_GopGwinAlphaConfig_t *);
    MS_S32 (*fpSetArgb1555AlphaVal)(const struct MHAL_RGN_GopDev_s *, const MHAL_RGN_GopGwinArgb1555AlphaConfig_t *);
    MS_S32 (*fpSetBlend)(const struct MHAL_RGN_GopDev_s *, const MHAL_RGN_GopBlendConfig_t *);
};

typedef struct MHAL_RGN_GopOps_s MHAL_RGN_GopOps_t;

struct MHAL_RGN_GopDev_s
{
    MHAL_RGN_Dev_t stRgnDev;
    const MHAL_RGN_GopOps_t *pstOps;
};

typedef struct MHAL_RGN_GopDev_s MHAL_RGN_GopDev_t;

struct MHAL_RGN_MffOps_s
{
    MS_S32 (*fpSetInputResolution)(const struct MHAL_RGN_MffDev_s *, const MHAL_RGN_ResolutionConfig_t *);
    MS_S32 (*fpSetPalette)(const struct MHAL_RGN_MffDev_s *, const MHAL_RGN_MffPaletteConfig_t *);
    MS_S32 (*fpSetWinBuffer)(const struct MHAL_RGN_MffDev_s *, const MHAL_RGN_BufferConfig_t *);
    MS_S32 (*fpSetCoverMap)(const struct MHAL_RGN_MffDev_s *, const MHAL_RGN_MffMapConfig_t *);
    MS_S32 (*fpSetWindow)(const struct MHAL_RGN_MffDev_s *, const MHAL_RGN_MffWindowConfig_t *);
    MS_S32 (*fpDisableAllWindow)(const struct MHAL_RGN_MffDev_s *, const MI_U8);
};

typedef struct MHAL_RGN_MffOps_s MHAL_RGN_MffOps_t;

struct MHAL_RGN_MffDev_s
{
    MHAL_RGN_Dev_t stRgnDev;
    const MHAL_RGN_MffOps_t *pstOps;
};

typedef struct MHAL_RGN_MffDev_s MHAL_RGN_MffDev_t;

#endif
