#ifndef _CHIP_COMMON_DIVP_HAL_COMMON_V02_HAL_DIVP_COMMON_H_
#define _CHIP_COMMON_DIVP_HAL_COMMON_V02_HAL_DIVP_COMMON_H_

#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../../../include/common/mhal_common.h"

typedef enum
{
    E_HAL_DIVP_Dev0 = 0,
    E_HAL_DIVP_Dev1 = 1,
    E_HAL_DIVP_Dev2 = 2,
} HAL_DIVP_DevId_e;

typedef enum
{
    E_HAL_DIVP_ROTATE_NONE = 0,
    E_HAL_DIVP_ROTATE_90 = 1,
    E_HAL_DIVP_ROTATE_180 = 2,
    E_HAL_DIVP_ROTATE_270 = 3,
    E_HAL_DIVP_ROTATE_NUM = 4,
} HAL_DIVP_Rotate_e;

typedef enum
{
    E_HAL_DIVP_TNR_LEVEL_OFF = 0,
    E_HAL_DIVP_TNR_LEVEL_LOW = 1,
    E_HAL_DIVP_TNR_LEVEL_MIDDLE = 2,
    E_HAL_DIVP_TNR_LEVEL_HIGH = 3,
    E_HAL_DIVP_TNR_LEVEL_NUM = 4,
} HAL_DIVP_TnrLevel_e;

typedef enum
{
    E_HAL_DIVP_DI_TYPE_OFF = 0,
    E_HAL_DIVP_DI_TYPE_2D = 1,
    E_HAL_DIVP_DI_TYPE_3D = 2,
    E_HAL_DIVP_DI_TYPE_MED = 3,
    E_HAL_DIVP_DI_TYPE_3DDI = 4,
    E_HAL_DIVP_DI_TYPE_NUM = 5,
} HAL_DIVP_DiType_e;

typedef enum
{
    E_HAL_DIVP_INPUT_SRC_DRAM = 0,
    E_HAL_DIVP_INPUT_SRC_SCL = 1,
    E_HAL_DIVP_INPUT_SRC_SCL_RDMA = 2,
    E_HAL_DIVP_INPUT_SRC_SCL_VIF = 3,
    E_HAL_DIVP_INPUT_SRC_TYPE = 4,
} HAL_DIVP_InputSrc_e;

typedef enum
{
    E_HAL_DIVP_FMT_YUV422_YUYV = 0,
    E_HAL_DIVP_FMT_YUV422_YVYU = 1,
    E_HAL_DIVP_FMT_YUV422_UYVY = 2,
    E_HAL_DIVP_FMT_YUV422_VYUY = 3,
    E_HAL_DIVP_FMT_RGB565 = 4,
    E_HAL_DIVP_FMT_ARGB8888 = 5,
    E_HAL_DIVP_FMT_ABGR8888 = 6,
    E_HAL_DIVP_FMT_YUV420_SP = 7,
    E_HAL_DIVP_FMT_YUV420_SP_VU = 8,
    E_HAL_DIVP_FMT_YUV422_SP = 9,
    E_HAL_DIVP_FMT_YUV422_SP_VU = 10,
    E_HAL_DIVP_FMT_YUV422_PLN = 11,
    E_HAL_DIVP_FMT_YUV420_PLN = 12,
    E_HAL_DIVP_FMT_YUV420_TILE = 13,
    E_HAL_DIVP_FMT_MAX = 14,
} HAL_DIVP_Format_e;

typedef enum
{
    E_HAL_DIVP_HVSP_SRAM_COLOR_Y = 0,
    E_HAL_DIVP_HVSP_SRAM_COLOR_C = 1,
} HAL_DIVP_HvspSramColor_e;

typedef enum
{
    E_HAL_DIVP_HVSP_SRAM_TYPE_V = 0,
    E_HAL_DIVP_HVSP_SRAM_TYPE_H = 1,
} HAL_DIVP_HvspSramType_e;

typedef enum
{
    E_HAL_DIVP_HVSP_FILTER_BYPASS = 0,
    E_HAL_DIVP_HVSP_FILTER_BILINEAR = 1,
    E_HAL_DIVP_HVSP_FILTER_SRAM0 = 2,
    E_HAL_DIVP_HVSP_FILTER_SRAM1 = 3,
} HAL_DIVP_HvspFilterMode_e;

typedef struct
{
    MS_U16 u16Width;
    MS_U16 u16Height;
    MS_U16 u16Pitch;
    MS_U32 u32YAddr;
    MS_U32 u32UAddr;
    MS_U32 u32VAddr;
    HAL_DIVP_Format_e eFmt;
} HAL_DIVP_PROPERTY_t;

typedef struct
{
    MS_BOOL bEn;
    HAL_DIVP_Rotate_e eType;
} HAL_DIVP_Rotate_t;

typedef struct
{
    MS_BOOL bEn;
    MS_U16 u16X;
    MS_U16 u16Y;
    MS_U16 u16Width;
    MS_U16 u16Height;
} HAL_DIVP_Crop_t;

typedef struct
{
    MS_BOOL bH;
    MS_U64 u64HRatio;
    MS_BOOL bV;
    MS_U64 u64VRatio;
    MS_U16 u16InWidth;
    MS_U16 u16InHeight;
    MS_U16 u16OutWidth;
    MS_U16 u16OutHeight;
    MS_U64 u64RatioThd;
    MS_BOOL bLbMd;
    HAL_DIVP_HvspFilterMode_e eYHoMd;
    HAL_DIVP_HvspFilterMode_e eCHoMd;
    HAL_DIVP_HvspFilterMode_e eYVeMd;
    HAL_DIVP_HvspFilterMode_e eCVeMd;
} HAL_DIVP_Hvsp_t;

typedef struct
{
    MS_BOOL bH;
    MS_BOOL bV;
} HAL_DIVP_Mirror_t;

typedef struct
{
    MS_U32 u32SramId;
    MS_U8 *pu8SramTbl;
    HAL_DIVP_HvspSramType_e eType;
    HAL_DIVP_HvspSramColor_e eColor;
} HAL_DIVP_HvspSram_t;

typedef struct
{
    MS_BOOL bActive;
    MS_BOOL bIrqEn;
    HAL_DIVP_Rotate_t stRot;
    HAL_DIVP_Crop_t stCrop;
    HAL_DIVP_Hvsp_t stDda;
    HAL_DIVP_Hvsp_t stHvsp;
    HAL_DIVP_Mirror_t stMir;
    HAL_DIVP_TnrLevel_e eTnrLevel;
    HAL_DIVP_DiType_e eDiType;
    HAL_DIVP_InputSrc_e eInputSrc;
    HAL_DIVP_PROPERTY_t stDiprInfo;
    HAL_DIVP_PROPERTY_t stDipwInfo;
    MHAL_CMDQ_CmdqInterface_t *pstCmdq;
    MS_U16 u16FrameCnt;
} HAL_DIVP_InstInfo_t;

MS_BOOL HAL_DIVP_CheckDevId(HAL_DIVP_DevId_e eDevId);

MS_BOOL HAL_DIVP_Init(void);

MS_BOOL HAL_DIVP_DeInit(void);

MS_BOOL HAL_DIVP_CheckLimitation(HAL_DIVP_InstInfo_t *pDivpInst);

MS_BOOL HAL_DIVP_Process(HAL_DIVP_InstInfo_t *pDivpInst);

MS_BOOL HAL_DIVP_CleanFrameDoneIsr(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);

MS_BOOL HAL_DIVP_HvspInit(void);

MS_BOOL HAL_DIVP_ForceDipr(void);

#endif
