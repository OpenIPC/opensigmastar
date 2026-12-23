#ifndef _MHAL_CHIP_COMMON_VPE_DRV_INC_HAL_SCL_COMMON_H_
#define _MHAL_CHIP_COMMON_VPE_DRV_INC_HAL_SCL_COMMON_H_

#include "mi_common_datatype.h"

typedef enum
{
    E_HAL_SCL_COMMON_INMODE_ISP = 0,
    E_HAL_SCL_COMMON_INMODE_VIF = 1,
    E_HAL_SCL_COMMON_INMODE_RDMA = 2,
    E_HAL_SCL_COMMON_INMODE_RDMA1 = 3,
    E_HAL_SCL_COMMON_INMODE_MAX = 4,
} HAL_SCL_COMMON_InModeType_e;

typedef enum
{
    E_HAL_SCL_COMMON_FUNC_RESET = 0,
    E_HAL_SCL_COMMON_FUNC_JPE2SC_RDY = 1,
    E_HAL_SCL_COMMON_FUNC_VEN2SC_RDY = 2,
    E_HAL_SCL_COMMON_FUNC_DDA_EN = 3,
    E_HAL_SCL_COMMON_FUNC_DDA_HTH_MULT = 4,
    E_HAL_SCL_COMMON_FUNC_DDA_HTH_DIV = 5,
    E_HAL_SCL_COMMON_FUNC_DDA_VTH_MULT = 6,
    E_HAL_SCL_COMMON_FUNC_DDA_VTH_DIV = 7,
    E_HAL_SCL_COMMON_FUNC_MAX = 8,
} HAL_SCL_COMMON_FuncType_e;

typedef struct
{
    MI_U16 u16DdaInW;
    MI_U16 u16DdaInH;
    MI_U16 u16DdaOutW;
    MI_U16 u16DdaOutH;
    MI_BOOL bHvspHEn;
    MI_U32 u32HvspHRatio;
    MI_BOOL bHvspVEn;
    MI_U32 u32HvspVRatio;
    MI_BOOL bHvspHFixedTblEn;
    MI_U8 u8HvspHFixedTblId;
    MI_BOOL bHvspVFixedTblEn;
    MI_U8 u8HvspVFixedTblId;
    MI_BOOL bHvspHBicubicEn;
    MI_BOOL bHvspVBicubicEn;
    MI_BOOL bLineBufMd;
    MI_BOOL bHvspBypassEn;
} HAL_SCL_COMMON_SetSizeConfig_t;

typedef struct
{
    MI_BOOL bEn;
    MI_U16 u16Val[3];
} HAL_SCL_COMMON_LineOffsetConfig_t;

#define HAL_SCL_COMMON_RIU(reg) (*(volatile MI_U16 *)(0xFD000000 + ((reg) << 1)))

#define HAL_SCL_COMMON_GET_INMODE(enMode, enDev)                                                             \
    (((enMode) == E_MHAL_SCL_INPUT_MODE_ISP)                                                                 \
         ? (((enDev) == E_MHAL_SCL_INPUT_DEVICE_0) ? E_HAL_SCL_COMMON_INMODE_ISP : E_HAL_SCL_COMMON_INMODE_MAX)   \
     : ((enMode) == E_MHAL_SCL_INPUT_MODE_VIF)                                                               \
         ? (((enDev) == E_MHAL_SCL_INPUT_DEVICE_0) ? E_HAL_SCL_COMMON_INMODE_VIF : E_HAL_SCL_COMMON_INMODE_MAX)   \
     : ((enMode) == E_MHAL_SCL_INPUT_MODE_RDMA)                                                              \
         ? (((enDev) == E_MHAL_SCL_INPUT_DEVICE_0)   ? E_HAL_SCL_COMMON_INMODE_RDMA                          \
            : ((enDev) == E_MHAL_SCL_INPUT_DEVICE_1) ? E_HAL_SCL_COMMON_INMODE_RDMA1                         \
                                                     : E_HAL_SCL_COMMON_INMODE_MAX)                          \
         : E_HAL_SCL_COMMON_INMODE_MAX)

#define HAL_SCL_COMMON_FENCE_REG(enHalInMode)                     \
    (((enHalInMode) == E_HAL_SCL_COMMON_INMODE_ISP)     ? 0x121EB0 \
     : ((enHalInMode) == E_HAL_SCL_COMMON_INMODE_VIF)   ? 0x121FB0 \
     : ((enHalInMode) == E_HAL_SCL_COMMON_INMODE_RDMA)  ? 0x1220B0 \
     : ((enHalInMode) == E_HAL_SCL_COMMON_INMODE_RDMA1) ? 0x1221B0 \
                                                        : 0)

#endif
