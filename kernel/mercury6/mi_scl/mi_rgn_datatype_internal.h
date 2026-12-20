#ifndef _MI_RGN_DATATYPE_INTERNAL_H_
#define _MI_RGN_DATATYPE_INTERNAL_H_

#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"

typedef enum
{
    E_MI_RGN_MIRFLIP_NONE = 0,
    E_MI_RGN_MIRFLIP_MIRROR = 1,
    E_MI_RGN_MIRFLIP_FLIP = 2,
    E_MI_RGN_MIRFLIP_MIRROR_FLIP = 3,
    E_MI_RGN_MIRFLIP_MAX = 4,
} mi_rgn_MirFlip_e;

typedef enum
{
    E_MI_RGN_SCL0 = 0,
    E_MI_RGN_SCL1 = 1,
    E_MI_RGN_SCL2 = 2,
    E_MI_RGN_SCL3 = 3,
    E_MI_RGN_SCL4 = 4,
    E_MI_RGN_SCL5 = 5,
    E_MI_RGN_SCL6 = 6,
    E_MI_RGN_SCL7 = 7,
    E_MI_RGN_SCL8 = 8,
    E_MI_RGN_SCL_MAX = 9,
} mi_rgn_ProcessSclId;

typedef enum
{
    E_MI_RGN_SRC_TYPE_SCL = 0,
    E_MI_RGN_SRC_TYPE_LDC = 1,
    E_MI_RGN_SRC_TYPE_DISP_CUSR = 2,
    E_MI_RGN_SRC_TYPE_DISP_UI = 3,
    E_MI_RGN_SRC_TYPE_VENC = 4,
    E_MI_RGN_SRC_TYPE_JPE = 5,
    E_MI_RGN_SRC_TYPE_MAX = 6,
} mi_rgn_ProcessSourceType_e;

struct mi_rgn_CmdPortAttr_s
{
    MI_BOOL bEnable;
    MI_BOOL bPpBuf;
    MI_U8 u8ProcessQNum;
    MI_RGN_Size_t stSize;
    MI_RGN_Point_t stPoint;
    mi_rgn_MirFlip_e eMirFlipMode;
    mi_rgn_ProcessSourceType_e enType;
    MI_S32 s32ProcessSourceId;
};

typedef struct mi_rgn_CmdPortAttr_s mi_rgn_CmdPortAttr_t;

struct mi_rgn_ProcessCmdInfo_s
{
    MI_RGN_ChnPort_t stChnPort;
    mi_rgn_CmdPortAttr_t stChnPortAttr;
};

typedef struct mi_rgn_ProcessCmdInfo_s mi_rgn_ProcessCmdInfo_t;

#endif
