#ifndef _IMPL_SCL_HAL_COMMON_IFORD_HAL_SCL_UTILITY_H_
#define _IMPL_SCL_HAL_COMMON_IFORD_HAL_SCL_UTILITY_H_

#include "mi_common_datatype.h"

typedef enum
{
    E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF = 0,
    E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF = 1,
    E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU = 2,
    E_HAL_SCL_UTILITY_REG_MODE_SRAM_TBL_BUF_0 = 3,
    E_HAL_SCL_UTILITY_REG_MODE_SRAM_TBL_BUF_1 = 4,
    E_HAL_SCL_UTILITY_REG_MODE_SRAM_TBL_BUF_2 = 5,
    E_HAL_SCL_UTILITY_REG_MODE_SRAM_TBL_BUF_3 = 6,
    E_HAL_SCL_UTILITY_REG_MODE_MAX = 7,
} HAL_SCL_UTILITY_RegModeType_e;

#define HAL_SCL_UTILITY_RIU_BASE     0xFD000000
#define HAL_SCL_UTILITY_RIU(u32Reg) (*(volatile MI_U16 *)(HAL_SCL_UTILITY_RIU_BASE + ((u32Reg) << 1)))

#define HAL_SCL_DBG_LV_FLOW 0x1
#define HAL_SCL_DBG_LV_CFG  0x2
#define HAL_SCL_DBG_LV_BUF  0x4
#define HAL_SCL_DBG_LV_IRQ  0x8

#define HAL_SCL_DBG(lv, line, fmt, args...)                                                                     \
    do                                                                                                          \
    {                                                                                                           \
        if (gp_stSclModDbgParams->pstModuleDbgAttr->u32DbgMsgLv & (lv))                                         \
        {                                                                                                       \
            MI_SYS_Proc_Print(4, 0, "\001" "c" "\001" "7", NULL, "[%s]:[%d]" fmt, IS_PRINT_MATCH_scl, "", "", "", \
                              __FUNCTION__, line, ##args);                                                      \
        }                                                                                                       \
    } while (0)

typedef struct
{
    MI_U32 u32Addr;
    MI_U16 u16Data;
    MI_U16 u16Mask;
} HAL_SCL_UTILITY_CmdReg_t;

void HAL_SCL_UTILITY_W2BMsk(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_UTILITY_RegFire(void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

MI_BOOL HAL_SCL_UTILITY_PollWait(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, MI_U32 u32MsTime);

MI_U64 HAL_SCL_UTILITY_GetTimeStamp(void);

void HAL_SCL_UTILITY_Init(void);

void HAL_SCL_UTILITY_Deinit(void);

#endif
