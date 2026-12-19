#define _HAL_DISP_MOP_C_

#include "../../../drv/disp/inc/drv_disp_os.h"
#include "../../pub/disp_debug.h"
#include "../inc/hal_disp_util.h"
#include "../../pub/hal_disp_st.h"
#include "../inc/hal_disp_mop.h"
#include "../pub/hal_disp.h"

#define REG_CLKGEN_BASE           0x103800UL
#define REG_DISP_TOP_0_BASE       0x115000UL
#define REG_DISP_TOP_1_BASE       0x116000UL
#define REG_DISP_MOPG_BK00_BASE   0x117000UL
#define REG_DISP_MOPG_BK01_BASE   0x117100UL
#define REG_DISP_MOPG_BK02_BASE   0x117200UL
#define REG_DISP_MOPS_BK0_BASE    0x117300UL
#define REG_DISP_MOP_ROT_BK0_BASE 0x117400UL
#define REG_DISP_MOPG_BK10_BASE   0x117500UL
#define REG_DISP_MOPG_BK11_BASE   0x117600UL
#define REG_DISP_MOPG_BK12_BASE   0x117700UL
#define REG_DISP_MOPS_BK1_BASE    0x117800UL
#define REG_DISP_MOP_ROT_BK1_BASE 0x117900UL
#define REG_DISP_MOPG_BK00_00_L   (REG_DISP_MOPG_BK00_BASE + 0x00)
#define REG_DISP_MOPG_BK00_01_L   (REG_DISP_MOPG_BK00_BASE + 0x02)
#define REG_DISP_MOPG_BK00_03_L   (REG_DISP_MOPG_BK00_BASE + 0x06)
#define REG_DISP_MOPG_BK00_04_L   (REG_DISP_MOPG_BK00_BASE + 0x08)
#define REG_DISP_MOPG_BK00_05_L   (REG_DISP_MOPG_BK00_BASE + 0x0A)
#define REG_DISP_MOPG_BK00_07_L   (REG_DISP_MOPG_BK00_BASE + 0x0E)
#define REG_DISP_MOPG_BK00_08_L   (REG_DISP_MOPG_BK00_BASE + 0x10)
#define REG_DISP_MOPG_BK00_15_L   (REG_DISP_MOPG_BK00_BASE + 0x2A)
#define REG_DISP_MOPG_BK00_52_L   (REG_DISP_MOPG_BK00_BASE + 0xA4)
#define REG_DISP_MOPG_BK00_7F_L   (REG_DISP_MOPG_BK00_BASE + 0xFE)
#define REG_DISP_MOPG_BK01_00_L   (REG_DISP_MOPG_BK01_BASE + 0x00)
#define REG_DISP_MOPG_BK01_01_L   (REG_DISP_MOPG_BK01_BASE + 0x02)
#define REG_DISP_MOPG_BK01_02_L   (REG_DISP_MOPG_BK01_BASE + 0x04)
#define REG_DISP_MOPG_BK01_03_L   (REG_DISP_MOPG_BK01_BASE + 0x06)
#define REG_DISP_MOPG_BK01_04_L   (REG_DISP_MOPG_BK01_BASE + 0x08)
#define REG_DISP_MOPG_BK01_05_L   (REG_DISP_MOPG_BK01_BASE + 0x0A)
#define REG_DISP_MOPG_BK01_06_L   (REG_DISP_MOPG_BK01_BASE + 0x0C)
#define REG_DISP_MOPG_BK01_07_L   (REG_DISP_MOPG_BK01_BASE + 0x0E)
#define REG_DISP_MOPG_BK01_08_L   (REG_DISP_MOPG_BK01_BASE + 0x10)
#define REG_DISP_MOPG_BK01_09_L   (REG_DISP_MOPG_BK01_BASE + 0x12)
#define REG_DISP_MOPG_BK01_0A_L   (REG_DISP_MOPG_BK01_BASE + 0x14)
#define REG_DISP_MOPG_BK01_0B_L   (REG_DISP_MOPG_BK01_BASE + 0x16)
#define REG_DISP_MOPG_BK01_0C_L   (REG_DISP_MOPG_BK01_BASE + 0x18)
#define REG_DISP_MOPG_BK01_0D_L   (REG_DISP_MOPG_BK01_BASE + 0x1A)
#define REG_DISP_MOPG_BK01_0E_L   (REG_DISP_MOPG_BK01_BASE + 0x1C)
#define REG_DISP_MOPG_BK02_00_L   (REG_DISP_MOPG_BK02_BASE + 0x00)
#define REG_DISP_MOPG_BK02_01_L   (REG_DISP_MOPG_BK02_BASE + 0x02)
#define REG_DISP_MOPG_BK02_02_L   (REG_DISP_MOPG_BK02_BASE + 0x04)
#define REG_DISP_MOPG_BK02_03_L   (REG_DISP_MOPG_BK02_BASE + 0x06)
#define REG_DISP_MOPG_BK02_04_L   (REG_DISP_MOPG_BK02_BASE + 0x08)
#define REG_DISP_MOPG_BK02_05_L   (REG_DISP_MOPG_BK02_BASE + 0x0A)
#define REG_DISP_MOPG_BK02_06_L   (REG_DISP_MOPG_BK02_BASE + 0x0C)
#define REG_DISP_MOPG_BK02_07_L   (REG_DISP_MOPG_BK02_BASE + 0x0E)
#define REG_DISP_MOPG_BK02_08_L   (REG_DISP_MOPG_BK02_BASE + 0x10)
#define REG_DISP_MOPG_BK02_09_L   (REG_DISP_MOPG_BK02_BASE + 0x12)
#define REG_DISP_MOPG_BK02_0A_L   (REG_DISP_MOPG_BK02_BASE + 0x14)
#define REG_DISP_MOPG_BK02_0B_L   (REG_DISP_MOPG_BK02_BASE + 0x16)
#define REG_DISP_MOPG_BK02_0C_L   (REG_DISP_MOPG_BK02_BASE + 0x18)
#define REG_DISP_MOPG_BK02_0D_L   (REG_DISP_MOPG_BK02_BASE + 0x1A)
#define REG_DISP_MOPG_BK02_0E_L   (REG_DISP_MOPG_BK02_BASE + 0x1C)
#define REG_DISP_MOPS_BK0_00_L    (REG_DISP_MOPS_BK0_BASE + 0x00)
#define REG_DISP_MOPS_BK0_01_L    (REG_DISP_MOPS_BK0_BASE + 0x02)
#define REG_DISP_MOPS_BK0_03_L    (REG_DISP_MOPS_BK0_BASE + 0x06)
#define REG_DISP_MOPS_BK0_04_L    (REG_DISP_MOPS_BK0_BASE + 0x08)
#define REG_DISP_MOPS_BK0_05_L    (REG_DISP_MOPS_BK0_BASE + 0x0A)
#define REG_DISP_MOPS_BK0_07_L    (REG_DISP_MOPS_BK0_BASE + 0x0E)
#define REG_DISP_MOPS_BK0_08_L    (REG_DISP_MOPS_BK0_BASE + 0x10)
#define REG_DISP_MOPS_BK0_0A_L    (REG_DISP_MOPS_BK0_BASE + 0x14)
#define REG_DISP_MOPS_BK0_15_L    (REG_DISP_MOPS_BK0_BASE + 0x2A)
#define REG_DISP_MOPS_BK0_20_L    (REG_DISP_MOPS_BK0_BASE + 0x40)
#define REG_DISP_MOPS_BK0_21_L    (REG_DISP_MOPS_BK0_BASE + 0x42)
#define REG_DISP_MOPS_BK0_22_L    (REG_DISP_MOPS_BK0_BASE + 0x44)
#define REG_DISP_MOPS_BK0_23_L    (REG_DISP_MOPS_BK0_BASE + 0x46)
#define REG_DISP_MOPS_BK0_24_L    (REG_DISP_MOPS_BK0_BASE + 0x48)
#define REG_DISP_MOPS_BK0_25_L    (REG_DISP_MOPS_BK0_BASE + 0x4A)
#define REG_DISP_MOPS_BK0_26_L    (REG_DISP_MOPS_BK0_BASE + 0x4C)
#define REG_DISP_MOPS_BK0_27_L    (REG_DISP_MOPS_BK0_BASE + 0x4E)
#define REG_DISP_MOPS_BK0_28_L    (REG_DISP_MOPS_BK0_BASE + 0x50)
#define REG_DISP_MOPS_BK0_29_L    (REG_DISP_MOPS_BK0_BASE + 0x52)
#define REG_DISP_MOPS_BK0_2A_L    (REG_DISP_MOPS_BK0_BASE + 0x54)
#define REG_DISP_MOPS_BK0_2B_L    (REG_DISP_MOPS_BK0_BASE + 0x56)
#define REG_DISP_MOPS_BK0_2C_L    (REG_DISP_MOPS_BK0_BASE + 0x58)
#define REG_DISP_MOPS_BK0_2D_L    (REG_DISP_MOPS_BK0_BASE + 0x5A)
#define REG_DISP_MOPS_BK0_2E_L    (REG_DISP_MOPS_BK0_BASE + 0x5C)
#define REG_DISP_MOPS_BK0_51_L    (REG_DISP_MOPS_BK0_BASE + 0xA2)
#define REG_DISP_MOPS_BK0_53_L    (REG_DISP_MOPS_BK0_BASE + 0xA6)
#define REG_DISP_MOPS_BK0_54_L    (REG_DISP_MOPS_BK0_BASE + 0xA8)
#define REG_DISP_MOPS_BK0_55_L    (REG_DISP_MOPS_BK0_BASE + 0xAA)
#define REG_DISP_MOP_ROT_BK0_01_L (REG_DISP_MOP_ROT_BK0_BASE + 0x02)
#define REG_DISP_MOP_ROT_BK0_10_L (REG_DISP_MOP_ROT_BK0_BASE + 0x20)
#define REG_DISP_MOP_ROT_BK0_11_L (REG_DISP_MOP_ROT_BK0_BASE + 0x22)
#define REG_DISP_MOP_ROT_BK0_14_L (REG_DISP_MOP_ROT_BK0_BASE + 0x28)
#define REG_DISP_MOP_ROT_BK0_15_L (REG_DISP_MOP_ROT_BK0_BASE + 0x2A)
#define REG_DISP_MOP_ROT_BK0_16_L (REG_DISP_MOP_ROT_BK0_BASE + 0x2C)
#define REG_DISP_MOP_ROT_BK0_17_L (REG_DISP_MOP_ROT_BK0_BASE + 0x2E)
#define REG_DISP_MOP_ROT_BK0_18_L (REG_DISP_MOP_ROT_BK0_BASE + 0x30)
#define REG_DISP_MOP_ROT_BK0_20_L (REG_DISP_MOP_ROT_BK0_BASE + 0x40)
#define REG_DISP_MOP_ROT_BK0_21_L (REG_DISP_MOP_ROT_BK0_BASE + 0x42)
#define REG_DISP_MOP_ROT_BK0_24_L (REG_DISP_MOP_ROT_BK0_BASE + 0x48)
#define REG_DISP_MOP_ROT_BK0_25_L (REG_DISP_MOP_ROT_BK0_BASE + 0x4A)
#define REG_DISP_MOP_ROT_BK0_26_L (REG_DISP_MOP_ROT_BK0_BASE + 0x4C)
#define REG_DISP_MOP_ROT_BK0_27_L (REG_DISP_MOP_ROT_BK0_BASE + 0x4E)
#define REG_DISP_MOP_ROT_BK0_28_L (REG_DISP_MOP_ROT_BK0_BASE + 0x50)
#define REG_DISP_MOP_ROT_BK0_29_L (REG_DISP_MOP_ROT_BK0_BASE + 0x52)
#define REG_DISP_MOP_ROT_BK0_2A_L (REG_DISP_MOP_ROT_BK0_BASE + 0x54)
#define REG_DISP_MOP_ROT_BK0_2B_L (REG_DISP_MOP_ROT_BK0_BASE + 0x56)
#define REG_DISP_MOP_ROT_BK0_2C_L (REG_DISP_MOP_ROT_BK0_BASE + 0x58)
#define REG_DISP_MOP_ROT_BK0_2D_L (REG_DISP_MOP_ROT_BK0_BASE + 0x5A)
#define REG_DISP_MOP_ROT_BK0_2E_L (REG_DISP_MOP_ROT_BK0_BASE + 0x5C)
#define REG_DISP_MOP_ROT_BK0_2F_L (REG_DISP_MOP_ROT_BK0_BASE + 0x5E)
#define REG_DISP_MOP_ROT_BK0_30_L (REG_DISP_MOP_ROT_BK0_BASE + 0x60)
#define REG_DISP_MOP_ROT_BK0_31_L (REG_DISP_MOP_ROT_BK0_BASE + 0x62)
#define REG_DISP_MOP_ROT_BK0_34_L (REG_DISP_MOP_ROT_BK0_BASE + 0x68)
#define REG_DISP_MOP_ROT_BK0_35_L (REG_DISP_MOP_ROT_BK0_BASE + 0x6A)
#define REG_DISP_MOP_ROT_BK0_36_L (REG_DISP_MOP_ROT_BK0_BASE + 0x6C)
#define REG_DISP_MOP_ROT_BK0_37_L (REG_DISP_MOP_ROT_BK0_BASE + 0x6E)
#define REG_DISP_MOP_ROT_BK0_38_L (REG_DISP_MOP_ROT_BK0_BASE + 0x70)
#define REG_DISP_MOP_ROT_BK0_40_L (REG_DISP_MOP_ROT_BK0_BASE + 0x80)
#define REG_DISP_MOP_ROT_BK0_41_L (REG_DISP_MOP_ROT_BK0_BASE + 0x82)
#define REG_DISP_MOP_ROT_BK0_44_L (REG_DISP_MOP_ROT_BK0_BASE + 0x88)
#define REG_DISP_MOP_ROT_BK0_45_L (REG_DISP_MOP_ROT_BK0_BASE + 0x8A)
#define REG_DISP_MOP_ROT_BK0_46_L (REG_DISP_MOP_ROT_BK0_BASE + 0x8C)
#define REG_DISP_MOP_ROT_BK0_47_L (REG_DISP_MOP_ROT_BK0_BASE + 0x8E)
#define REG_DISP_MOP_ROT_BK0_48_L (REG_DISP_MOP_ROT_BK0_BASE + 0x90)
#define REG_DISP_MOP_ROT_BK0_49_L (REG_DISP_MOP_ROT_BK0_BASE + 0x92)
#define REG_DISP_MOP_ROT_BK0_4A_L (REG_DISP_MOP_ROT_BK0_BASE + 0x94)
#define REG_DISP_MOP_ROT_BK0_4B_L (REG_DISP_MOP_ROT_BK0_BASE + 0x96)
#define REG_DISP_MOP_ROT_BK0_4C_L (REG_DISP_MOP_ROT_BK0_BASE + 0x98)
#define REG_DISP_MOP_ROT_BK0_4D_L (REG_DISP_MOP_ROT_BK0_BASE + 0x9A)
#define REG_DISP_MOP_ROT_BK0_4E_L (REG_DISP_MOP_ROT_BK0_BASE + 0x9C)
#define REG_DISP_MOP_ROT_BK0_4F_L (REG_DISP_MOP_ROT_BK0_BASE + 0x9E)
#define REG_DISP_MOPG_BK10_00_L   (REG_DISP_MOPG_BK10_BASE + 0x00)
#define REG_DISP_MOPG_BK10_01_L   (REG_DISP_MOPG_BK10_BASE + 0x02)
#define REG_DISP_MOPG_BK10_03_L   (REG_DISP_MOPG_BK10_BASE + 0x06)
#define REG_DISP_MOPG_BK10_04_L   (REG_DISP_MOPG_BK10_BASE + 0x08)
#define REG_DISP_MOPG_BK10_05_L   (REG_DISP_MOPG_BK10_BASE + 0x0A)
#define REG_DISP_MOPG_BK10_07_L   (REG_DISP_MOPG_BK10_BASE + 0x0E)
#define REG_DISP_MOPG_BK10_08_L   (REG_DISP_MOPG_BK10_BASE + 0x10)
#define REG_DISP_MOPG_BK10_15_L   (REG_DISP_MOPG_BK10_BASE + 0x2A)
#define REG_DISP_MOPG_BK10_52_L   (REG_DISP_MOPG_BK10_BASE + 0xA4)
#define REG_DISP_MOPG_BK10_7F_L   (REG_DISP_MOPG_BK10_BASE + 0xFE)
#define REG_DISP_MOPG_BK11_00_L   (REG_DISP_MOPG_BK11_BASE + 0x00)
#define REG_DISP_MOPG_BK11_01_L   (REG_DISP_MOPG_BK11_BASE + 0x02)
#define REG_DISP_MOPG_BK11_02_L   (REG_DISP_MOPG_BK11_BASE + 0x04)
#define REG_DISP_MOPG_BK11_03_L   (REG_DISP_MOPG_BK11_BASE + 0x06)
#define REG_DISP_MOPG_BK11_04_L   (REG_DISP_MOPG_BK11_BASE + 0x08)
#define REG_DISP_MOPG_BK11_05_L   (REG_DISP_MOPG_BK11_BASE + 0x0A)
#define REG_DISP_MOPG_BK11_06_L   (REG_DISP_MOPG_BK11_BASE + 0x0C)
#define REG_DISP_MOPG_BK11_07_L   (REG_DISP_MOPG_BK11_BASE + 0x0E)
#define REG_DISP_MOPG_BK11_08_L   (REG_DISP_MOPG_BK11_BASE + 0x10)
#define REG_DISP_MOPG_BK11_09_L   (REG_DISP_MOPG_BK11_BASE + 0x12)
#define REG_DISP_MOPG_BK11_0A_L   (REG_DISP_MOPG_BK11_BASE + 0x14)
#define REG_DISP_MOPG_BK11_0B_L   (REG_DISP_MOPG_BK11_BASE + 0x16)
#define REG_DISP_MOPG_BK11_0C_L   (REG_DISP_MOPG_BK11_BASE + 0x18)
#define REG_DISP_MOPG_BK11_0D_L   (REG_DISP_MOPG_BK11_BASE + 0x1A)
#define REG_DISP_MOPG_BK11_0E_L   (REG_DISP_MOPG_BK11_BASE + 0x1C)
#define REG_DISP_MOPG_BK12_00_L   (REG_DISP_MOPG_BK12_BASE + 0x00)
#define REG_DISP_MOPG_BK12_01_L   (REG_DISP_MOPG_BK12_BASE + 0x02)
#define REG_DISP_MOPG_BK12_02_L   (REG_DISP_MOPG_BK12_BASE + 0x04)
#define REG_DISP_MOPG_BK12_03_L   (REG_DISP_MOPG_BK12_BASE + 0x06)
#define REG_DISP_MOPG_BK12_04_L   (REG_DISP_MOPG_BK12_BASE + 0x08)
#define REG_DISP_MOPG_BK12_05_L   (REG_DISP_MOPG_BK12_BASE + 0x0A)
#define REG_DISP_MOPG_BK12_06_L   (REG_DISP_MOPG_BK12_BASE + 0x0C)
#define REG_DISP_MOPG_BK12_07_L   (REG_DISP_MOPG_BK12_BASE + 0x0E)
#define REG_DISP_MOPG_BK12_08_L   (REG_DISP_MOPG_BK12_BASE + 0x10)
#define REG_DISP_MOPG_BK12_09_L   (REG_DISP_MOPG_BK12_BASE + 0x12)
#define REG_DISP_MOPG_BK12_0A_L   (REG_DISP_MOPG_BK12_BASE + 0x14)
#define REG_DISP_MOPG_BK12_0B_L   (REG_DISP_MOPG_BK12_BASE + 0x16)
#define REG_DISP_MOPG_BK12_0C_L   (REG_DISP_MOPG_BK12_BASE + 0x18)
#define REG_DISP_MOPG_BK12_0D_L   (REG_DISP_MOPG_BK12_BASE + 0x1A)
#define REG_DISP_MOPG_BK12_0E_L   (REG_DISP_MOPG_BK12_BASE + 0x1C)
#define REG_DISP_MOPS_BK1_00_L    (REG_DISP_MOPS_BK1_BASE + 0x00)
#define REG_DISP_MOPS_BK1_01_L    (REG_DISP_MOPS_BK1_BASE + 0x02)
#define REG_DISP_MOPS_BK1_03_L    (REG_DISP_MOPS_BK1_BASE + 0x06)
#define REG_DISP_MOPS_BK1_04_L    (REG_DISP_MOPS_BK1_BASE + 0x08)
#define REG_DISP_MOPS_BK1_05_L    (REG_DISP_MOPS_BK1_BASE + 0x0A)
#define REG_DISP_MOPS_BK1_07_L    (REG_DISP_MOPS_BK1_BASE + 0x0E)
#define REG_DISP_MOPS_BK1_08_L    (REG_DISP_MOPS_BK1_BASE + 0x10)
#define REG_DISP_MOPS_BK1_0A_L    (REG_DISP_MOPS_BK1_BASE + 0x14)
#define REG_DISP_MOPS_BK1_15_L    (REG_DISP_MOPS_BK1_BASE + 0x2A)
#define REG_DISP_MOPS_BK1_20_L    (REG_DISP_MOPS_BK1_BASE + 0x40)
#define REG_DISP_MOPS_BK1_21_L    (REG_DISP_MOPS_BK1_BASE + 0x42)
#define REG_DISP_MOPS_BK1_22_L    (REG_DISP_MOPS_BK1_BASE + 0x44)
#define REG_DISP_MOPS_BK1_23_L    (REG_DISP_MOPS_BK1_BASE + 0x46)
#define REG_DISP_MOPS_BK1_24_L    (REG_DISP_MOPS_BK1_BASE + 0x48)
#define REG_DISP_MOPS_BK1_25_L    (REG_DISP_MOPS_BK1_BASE + 0x4A)
#define REG_DISP_MOPS_BK1_26_L    (REG_DISP_MOPS_BK1_BASE + 0x4C)
#define REG_DISP_MOPS_BK1_27_L    (REG_DISP_MOPS_BK1_BASE + 0x4E)
#define REG_DISP_MOPS_BK1_28_L    (REG_DISP_MOPS_BK1_BASE + 0x50)
#define REG_DISP_MOPS_BK1_29_L    (REG_DISP_MOPS_BK1_BASE + 0x52)
#define REG_DISP_MOPS_BK1_2A_L    (REG_DISP_MOPS_BK1_BASE + 0x54)
#define REG_DISP_MOPS_BK1_2B_L    (REG_DISP_MOPS_BK1_BASE + 0x56)
#define REG_DISP_MOPS_BK1_2C_L    (REG_DISP_MOPS_BK1_BASE + 0x58)
#define REG_DISP_MOPS_BK1_2D_L    (REG_DISP_MOPS_BK1_BASE + 0x5A)
#define REG_DISP_MOPS_BK1_2E_L    (REG_DISP_MOPS_BK1_BASE + 0x5C)
#define REG_DISP_MOPS_BK1_51_L    (REG_DISP_MOPS_BK1_BASE + 0xA2)
#define REG_DISP_MOPS_BK1_53_L    (REG_DISP_MOPS_BK1_BASE + 0xA6)
#define REG_DISP_MOPS_BK1_54_L    (REG_DISP_MOPS_BK1_BASE + 0xA8)
#define REG_DISP_MOPS_BK1_55_L    (REG_DISP_MOPS_BK1_BASE + 0xAA)
#define REG_DISP_MOP_ROT_BK1_01_L (REG_DISP_MOP_ROT_BK1_BASE + 0x02)
#define REG_DISP_MOP_ROT_BK1_10_L (REG_DISP_MOP_ROT_BK1_BASE + 0x20)
#define REG_DISP_MOP_ROT_BK1_11_L (REG_DISP_MOP_ROT_BK1_BASE + 0x22)
#define REG_DISP_MOP_ROT_BK1_14_L (REG_DISP_MOP_ROT_BK1_BASE + 0x28)
#define REG_DISP_MOP_ROT_BK1_15_L (REG_DISP_MOP_ROT_BK1_BASE + 0x2A)
#define REG_DISP_MOP_ROT_BK1_16_L (REG_DISP_MOP_ROT_BK1_BASE + 0x2C)
#define REG_DISP_MOP_ROT_BK1_17_L (REG_DISP_MOP_ROT_BK1_BASE + 0x2E)
#define REG_DISP_MOP_ROT_BK1_18_L (REG_DISP_MOP_ROT_BK1_BASE + 0x30)
#define REG_DISP_MOP_ROT_BK1_20_L (REG_DISP_MOP_ROT_BK1_BASE + 0x40)
#define REG_DISP_MOP_ROT_BK1_21_L (REG_DISP_MOP_ROT_BK1_BASE + 0x42)
#define REG_DISP_MOP_ROT_BK1_24_L (REG_DISP_MOP_ROT_BK1_BASE + 0x48)
#define REG_DISP_MOP_ROT_BK1_25_L (REG_DISP_MOP_ROT_BK1_BASE + 0x4A)
#define REG_DISP_MOP_ROT_BK1_26_L (REG_DISP_MOP_ROT_BK1_BASE + 0x4C)
#define REG_DISP_MOP_ROT_BK1_27_L (REG_DISP_MOP_ROT_BK1_BASE + 0x4E)
#define REG_DISP_MOP_ROT_BK1_28_L (REG_DISP_MOP_ROT_BK1_BASE + 0x50)
#define REG_DISP_MOP_ROT_BK1_29_L (REG_DISP_MOP_ROT_BK1_BASE + 0x52)
#define REG_DISP_MOP_ROT_BK1_2A_L (REG_DISP_MOP_ROT_BK1_BASE + 0x54)
#define REG_DISP_MOP_ROT_BK1_2B_L (REG_DISP_MOP_ROT_BK1_BASE + 0x56)
#define REG_DISP_MOP_ROT_BK1_2C_L (REG_DISP_MOP_ROT_BK1_BASE + 0x58)
#define REG_DISP_MOP_ROT_BK1_2D_L (REG_DISP_MOP_ROT_BK1_BASE + 0x5A)
#define REG_DISP_MOP_ROT_BK1_2E_L (REG_DISP_MOP_ROT_BK1_BASE + 0x5C)
#define REG_DISP_MOP_ROT_BK1_2F_L (REG_DISP_MOP_ROT_BK1_BASE + 0x5E)
#define REG_DISP_MOP_ROT_BK1_30_L (REG_DISP_MOP_ROT_BK1_BASE + 0x60)
#define REG_DISP_MOP_ROT_BK1_31_L (REG_DISP_MOP_ROT_BK1_BASE + 0x62)
#define REG_DISP_MOP_ROT_BK1_34_L (REG_DISP_MOP_ROT_BK1_BASE + 0x68)
#define REG_DISP_MOP_ROT_BK1_35_L (REG_DISP_MOP_ROT_BK1_BASE + 0x6A)
#define REG_DISP_MOP_ROT_BK1_36_L (REG_DISP_MOP_ROT_BK1_BASE + 0x6C)
#define REG_DISP_MOP_ROT_BK1_37_L (REG_DISP_MOP_ROT_BK1_BASE + 0x6E)
#define REG_DISP_MOP_ROT_BK1_38_L (REG_DISP_MOP_ROT_BK1_BASE + 0x70)
#define REG_DISP_MOP_ROT_BK1_40_L (REG_DISP_MOP_ROT_BK1_BASE + 0x80)
#define REG_DISP_MOP_ROT_BK1_41_L (REG_DISP_MOP_ROT_BK1_BASE + 0x82)
#define REG_DISP_MOP_ROT_BK1_44_L (REG_DISP_MOP_ROT_BK1_BASE + 0x88)
#define REG_DISP_MOP_ROT_BK1_45_L (REG_DISP_MOP_ROT_BK1_BASE + 0x8A)
#define REG_DISP_MOP_ROT_BK1_46_L (REG_DISP_MOP_ROT_BK1_BASE + 0x8C)
#define REG_DISP_MOP_ROT_BK1_47_L (REG_DISP_MOP_ROT_BK1_BASE + 0x8E)
#define REG_DISP_MOP_ROT_BK1_48_L (REG_DISP_MOP_ROT_BK1_BASE + 0x90)
#define REG_DISP_MOP_ROT_BK1_49_L (REG_DISP_MOP_ROT_BK1_BASE + 0x92)
#define REG_DISP_MOP_ROT_BK1_4A_L (REG_DISP_MOP_ROT_BK1_BASE + 0x94)
#define REG_DISP_MOP_ROT_BK1_4B_L (REG_DISP_MOP_ROT_BK1_BASE + 0x96)
#define REG_DISP_MOP_ROT_BK1_4C_L (REG_DISP_MOP_ROT_BK1_BASE + 0x98)
#define REG_DISP_MOP_ROT_BK1_4D_L (REG_DISP_MOP_ROT_BK1_BASE + 0x9A)
#define REG_DISP_MOP_ROT_BK1_4E_L (REG_DISP_MOP_ROT_BK1_BASE + 0x9C)
#define REG_DISP_MOP_ROT_BK1_4F_L (REG_DISP_MOP_ROT_BK1_BASE + 0x9E)
#define REG_CLKGEN_54_L           (REG_CLKGEN_BASE + 0xA8)

#ifndef TRUE
#define TRUE  1
#define FALSE 0
#endif

#define CLK_MHZ(x) (x * 1000000)

#define HAL_DISP_MOP_MIU_BUS 4

#define HAL_DISP_MOP_DBLBF_WRITE_MD 0
#define HAL_DISP_MOP_FORCE_WRITE_MD 1

#define HAL_DISP_MOP_WRITE_MD HAL_DISP_MOP_DBLBF_WRITE_MD

short unsigned int u16Mopg01SwShadowVal[8];
long unsigned int u16Mopg01SwShadowReg[8];

short unsigned int u16Mopg02SwShadowVal[8];
long unsigned int u16Mopg02SwShadowReg[8];

short unsigned int u16MopsSwShadowVal[1];
long unsigned int u16MopsSwShadowReg[1];

inline long unsigned int _HalDispMopgGwinRegBkMap(HalDispMopId_e eMopId, HalDispMopgGwinId_e eMopgId)
{
    long unsigned int u32RegBk;

    if(eMopId==E_HAL_DISP_MOPID_00)
    {
        switch(eMopgId)
        {
            case E_HAL_DISP_MOPG_ID_00:
            case E_HAL_DISP_MOPG_ID_01:
            case E_HAL_DISP_MOPG_ID_02:
            case E_HAL_DISP_MOPG_ID_03:
            case E_HAL_DISP_MOPG_ID_04:
            case E_HAL_DISP_MOPG_ID_05:
            case E_HAL_DISP_MOPG_ID_06:
            case E_HAL_DISP_MOPG_ID_07:
                u32RegBk = REG_DISP_MOPG_BK01_BASE;
                break;
            case E_HAL_DISP_MOPG_ID_08:
            case E_HAL_DISP_MOPG_ID_09:
            case E_HAL_DISP_MOPG_ID_10:
            case E_HAL_DISP_MOPG_ID_11:
            case E_HAL_DISP_MOPG_ID_12:
            case E_HAL_DISP_MOPG_ID_13:
            case E_HAL_DISP_MOPG_ID_14:
            case E_HAL_DISP_MOPG_ID_15:
                u32RegBk = REG_DISP_MOPG_BK02_BASE;
                break;
            default:
                DISP_ERR("[HALMOP]%s %d, Mopg ID %d not support\n", __FUNCTION__, 227,eMopgId);
                u32RegBk = REG_DISP_MOPG_BK01_BASE;
                break;
        }
    }
    else if(eMopId==E_HAL_DISP_MOPID_01)
    {
        switch(eMopgId)
        {
            case E_HAL_DISP_MOPG_ID_00:
            case E_HAL_DISP_MOPG_ID_01:
            case E_HAL_DISP_MOPG_ID_02:
            case E_HAL_DISP_MOPG_ID_03:
            case E_HAL_DISP_MOPG_ID_04:
            case E_HAL_DISP_MOPG_ID_05:
            case E_HAL_DISP_MOPG_ID_06:
            case E_HAL_DISP_MOPG_ID_07:
                u32RegBk = REG_DISP_MOPG_BK11_BASE;
                break;
            case E_HAL_DISP_MOPG_ID_08:
            case E_HAL_DISP_MOPG_ID_09:
            case E_HAL_DISP_MOPG_ID_10:
            case E_HAL_DISP_MOPG_ID_11:
            case E_HAL_DISP_MOPG_ID_12:
            case E_HAL_DISP_MOPG_ID_13:
            case E_HAL_DISP_MOPG_ID_14:
            case E_HAL_DISP_MOPG_ID_15:
                u32RegBk = REG_DISP_MOPG_BK12_BASE;
                break;
            default:
                DISP_ERR("[HALMOP]%s %d, Mopg ID %d not support\n", __FUNCTION__, 257,eMopgId);
                u32RegBk = REG_DISP_MOPG_BK01_BASE;
                break;
        }
    }
    else
    {
        DISP_ERR("[HALMOP]%s %d, Mop ID %d not support\n", __FUNCTION__, 264,eMopId);
        u32RegBk = REG_DISP_MOPG_BK01_BASE;
    }

    return u32RegBk;
}

inline long unsigned int _HalDispMopgGwinRegShiftMap(HalDispMopgGwinId_e eMopgId)
{
    long unsigned int u32GeinRegShift;

    switch(eMopgId)
    {
        case E_HAL_DISP_MOPG_ID_00:
        case E_HAL_DISP_MOPG_ID_08:
            u32GeinRegShift = 0x00;
            break;
        case E_HAL_DISP_MOPG_ID_01:
        case E_HAL_DISP_MOPG_ID_09:
            u32GeinRegShift = 0x20;
            break;
        case E_HAL_DISP_MOPG_ID_02:
        case E_HAL_DISP_MOPG_ID_10:
            u32GeinRegShift = 0x40;
            break;
        case E_HAL_DISP_MOPG_ID_03:
        case E_HAL_DISP_MOPG_ID_11:
            u32GeinRegShift = 0x60;
            break;
        case E_HAL_DISP_MOPG_ID_04:
        case E_HAL_DISP_MOPG_ID_12:
            u32GeinRegShift = 0x80;
            break;
        case E_HAL_DISP_MOPG_ID_05:
        case E_HAL_DISP_MOPG_ID_13:
            u32GeinRegShift = 0xA0;
            break;
        case E_HAL_DISP_MOPG_ID_06:
        case E_HAL_DISP_MOPG_ID_14:
            u32GeinRegShift = 0xC0;
            break;
        case E_HAL_DISP_MOPG_ID_07:
        case E_HAL_DISP_MOPG_ID_15:
            u32GeinRegShift = 0xE0;
            break;
        default:
            DISP_ERR("[HALMOP]%s %d, Mopg ID %d not support\n", __FUNCTION__, 310,eMopgId);
            u32GeinRegShift = 0x00;
            break;
    }
    return u32GeinRegShift;
}

void _HalDispMopRotDbBfWrWithoutCmdq(void *pCtx, HalDispMopId_e eMopId, HalDispMopRotId_e eMopRotId)
{
    short unsigned int u16RegVal;
    long unsigned int Mop_Reg_Base = 0;
    void *pCmdqCtx = NULL;

    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_01_L:
                                                     REG_DISP_MOP_ROT_BK0_01_L;

    u16RegVal = (eMopRotId == E_HAL_DISP_MOPROT_ROT0_ID) ? DISP_BIT2:
                (eMopRotId == E_HAL_DISP_MOPROT_ROT1_ID) ? DISP_BIT3:
                                                           DISP_BIT2;

    if(pCmdqCtx)
    {
        if(HAL_DISP_MOP_WRITE_MD == HAL_DISP_MOP_DBLBF_WRITE_MD)
        {
            HalDispUtilityW2BYTEMSKDirect(Mop_Reg_Base, u16RegVal, u16RegVal, pCmdqCtx);
            HalDispUtilityW2BYTEMSKDirect(Mop_Reg_Base, 0, u16RegVal, pCmdqCtx);
        }
    }
}

void HalDispMopgSwReset(HalDispMopId_e eMopId, void *pCmdq)
{
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Base = 0;
    Mopg_Gwin_Reg_BK = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPG_BK10_BASE:
                                                         REG_DISP_MOPG_BK00_BASE;
    Mopg_Gwin_Reg_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK10_BASE) ? REG_DISP_MOPG_BK10_00_L:
                                                                         REG_DISP_MOPG_BK00_00_L;
    HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_Base, 0x0001, 0x0001, pCmdq);
    HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_Base, 0x0000, 0x0001, pCmdq);
}

void HalDispMopgSetAutoStretchWinSizeEn(void *pCtx, HalDispMopId_e eMopId, unsigned char bEnAuto)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mopg_Gwin_Reg_BK = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPG_BK10_BASE:
                                                         REG_DISP_MOPG_BK00_BASE;
    Mopg_Gwin_Reg_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK10_BASE) ? REG_DISP_MOPG_BK10_01_L:
                                                                         REG_DISP_MOPG_BK00_01_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base, bEnAuto ? (DISP_BIT11|DISP_BIT10) : 0, (DISP_BIT11|DISP_BIT10), pCmdqCtx);
    }
}

void HalDispMopgSetStretchWinSize(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16Width, short unsigned int u16Height)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Base_gwh = 0;
    long unsigned int Mopg_Gwin_Reg_Base_gwv = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mopg_Gwin_Reg_BK = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPG_BK10_BASE:
                                                         REG_DISP_MOPG_BK00_BASE;
    Mopg_Gwin_Reg_Base_gwh = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK10_BASE) ? REG_DISP_MOPG_BK10_07_L:
                                                                             REG_DISP_MOPG_BK00_07_L;
    Mopg_Gwin_Reg_Base_gwv = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK10_BASE) ? REG_DISP_MOPG_BK10_08_L:
                                                                             REG_DISP_MOPG_BK00_08_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base_gwh, u16Width, 0x1FFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base_gwv, u16Height, 0x1FFF, pCmdqCtx);
    }
}

void HalDispMopgSetHextSize(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16Hext)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mopg_Gwin_Reg_BK = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPG_BK10_BASE:
                                                         REG_DISP_MOPG_BK00_BASE;
    Mopg_Gwin_Reg_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK10_BASE) ? REG_DISP_MOPG_BK10_15_L:
                                                                         REG_DISP_MOPG_BK00_15_L;

    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base, u16Hext, 0x1FFF, pCmdqCtx);
    }
}

void HalDispMopgSetPipeDelay(void *pCtx, HalDispMopId_e eMopId, unsigned char u8PipeDelay)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mopg_Gwin_Reg_BK = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPG_BK10_BASE:
                                                         REG_DISP_MOPG_BK00_BASE;
    Mopg_Gwin_Reg_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK10_BASE) ? REG_DISP_MOPG_BK10_03_L:
                                                                         REG_DISP_MOPG_BK00_03_L;

    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base, u8PipeDelay, 0x001F, pCmdqCtx);
    }
}

void HalDispMopgSetDmaYFifoThrd(void *pCtx, HalDispMopId_e eMopId, unsigned char u8YThread, unsigned char bDirect)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mopg_Gwin_Reg_BK = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPG_BK10_BASE:
                                                         REG_DISP_MOPG_BK00_BASE;
    Mopg_Gwin_Reg_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK10_BASE) ? REG_DISP_MOPG_BK10_04_L:
                                                                         REG_DISP_MOPG_BK00_04_L;

    if(bDirect)
    {
        HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_Base, u8YThread, 0x00FF, pCmdqCtx);
    }
    else if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base, u8YThread, 0x00FF, pCmdqCtx);
    }
}

void HalDispMopgSetDmaCFifoThrd(void *pCtx, HalDispMopId_e eMopId, unsigned char u8CThread, unsigned char bDirect)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mopg_Gwin_Reg_BK = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPG_BK10_BASE:
                                                         REG_DISP_MOPG_BK00_BASE;
    Mopg_Gwin_Reg_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK10_BASE) ? REG_DISP_MOPG_BK10_05_L:
                                                                         REG_DISP_MOPG_BK00_05_L;

    if(bDirect)
    {
        HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_Base, u8CThread, 0x00FF, pCmdqCtx);
    }
    else if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base, u8CThread, 0x00FF, pCmdqCtx);
    }
}

void HalDispMopgSetFf0DmaFifoThrd(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16Thread, unsigned char bDirect)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mopg_Gwin_Reg_BK = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPG_BK10_BASE:
                                                         REG_DISP_MOPG_BK00_BASE;
    Mopg_Gwin_Reg_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK10_BASE) ? REG_DISP_MOPG_BK10_52_L:
                                                                         REG_DISP_MOPG_BK00_52_L;

    if(bDirect)
    {
        HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_Base, u16Thread, 0xFFFF, pCmdqCtx);
    }
    else if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base, u16Thread, 0xFFFF, pCmdqCtx);
    }
}

void HalDispMopgInit(void *pCtx)
{
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    HalDispMopId_e eMopId;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    for(eMopId = E_HAL_DISP_MOPID_00; eMopId < E_HAL_DISP_MOP_NUM; eMopId++)
    {
        Mopg_Gwin_Reg_BK = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPG_BK10_BASE:
                                                             REG_DISP_MOPG_BK00_BASE;

        HalDispMopgSwReset(eMopId, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_BK + (0x01)*2, DISP_BIT8, DISP_BIT8, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_BK + (0x01)*2, DISP_BIT9, DISP_BIT9, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_BK + (0x01)*2, DISP_BIT10, DISP_BIT10, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_BK + (0x01)*2, DISP_BIT11, DISP_BIT11, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_BK + (0x03)*2, 0x0A, 0x001F, pCmdqCtx);

        HalDispMopgSetDmaYFifoThrd(pCtx, eMopId, 0x30, 1);
        HalDispMopgSetDmaCFifoThrd(pCtx, eMopId, 0x30, 1);
        HalDispMopgSetFf0DmaFifoThrd(pCtx, eMopId, 0x4040, 1);

        HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_BK + (0x06)*2, 0xF0, 0x00FF, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_BK + (0x0B)*2, 0xF0, 0x00FF, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_BK + (0x15)*2, 0x80, 0x1FFF, pCmdqCtx);

        HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_BK + (0x40)*2, 0x0689, 0x07FF, pCmdqCtx);

        if(HAL_DISP_MOP_WRITE_MD == HAL_DISP_MOP_FORCE_WRITE_MD)
        {
            HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_BK + (0x7F)*2, DISP_BIT9, DISP_BIT9, pCmdqCtx);
        }
        else
        {
            HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_BK + (0x7F)*2, DISP_BIT8, DISP_BIT8, pCmdqCtx);
            HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_BK + (0x7F)*2, DISP_BIT8, 0, pCmdqCtx);
        }
    }
}

void HalDispMopgGwinEn(void *pCtx, HalDispMopId_e eMopId, HalDispMopgGwinId_e eMopgId, unsigned char bEn)
{
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Shift = 0;
    long unsigned int Mopg_Gwin_Reg_Base = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mopg_Gwin_Reg_BK = _HalDispMopgGwinRegBkMap(eMopId, eMopgId);
    Mopg_Gwin_Reg_Shift = _HalDispMopgGwinRegShiftMap(eMopgId);
    Mopg_Gwin_Reg_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK02_BASE) ? REG_DISP_MOPG_BK02_00_L:
                         (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK11_BASE) ? REG_DISP_MOPG_BK11_00_L:
                         (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK12_BASE) ? REG_DISP_MOPG_BK12_00_L:
                                                                         REG_DISP_MOPG_BK01_00_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base + Mopg_Gwin_Reg_Shift, bEn ? DISP_BIT0 : 0, DISP_BIT0, pCmdqCtx);
    }
}

void HalDispMopgSetYAddr(void *pCtx, HalDispMopId_e eMopId, HalDispMopgGwinId_e eMopgId, long unsigned int u32PhyAddr)
{
    long unsigned int u32RegVal;
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Shift = 0;
    long unsigned int Mopg_Gwin_Reg_Base = 0;
    long unsigned int Mopg_Gwin_Reg_Base2 = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mopg_Gwin_Reg_BK = _HalDispMopgGwinRegBkMap(eMopId, eMopgId);
    Mopg_Gwin_Reg_Shift = _HalDispMopgGwinRegShiftMap(eMopgId);
    Mopg_Gwin_Reg_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK02_BASE) ? REG_DISP_MOPG_BK02_02_L:
                         (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK11_BASE) ? REG_DISP_MOPG_BK11_02_L:
                         (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK12_BASE) ? REG_DISP_MOPG_BK12_02_L:
                                                                         REG_DISP_MOPG_BK01_02_L;
    Mopg_Gwin_Reg_Base2 = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK02_BASE) ? REG_DISP_MOPG_BK02_03_L:
                          (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK11_BASE) ? REG_DISP_MOPG_BK11_03_L:
                          (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK12_BASE) ? REG_DISP_MOPG_BK12_03_L:
                                                                          REG_DISP_MOPG_BK01_03_L;
    u32RegVal = u32PhyAddr >> HAL_DISP_MOP_MIU_BUS;

    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base + Mopg_Gwin_Reg_Shift, (u32RegVal & 0xFFFF), 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base2 + Mopg_Gwin_Reg_Shift, ((u32RegVal>>16) & 0x0FFF), 0x0FFF, pCmdqCtx);
    }
}

void HalDispMopgSetAddr16Offset(void *pCtx, HalDispMopId_e eMopId, HalDispMopgGwinId_e eMopgId, unsigned char u8Offset)
{
    long unsigned int u32RegVal;
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Shift = 0;
    long unsigned int Mopg_Gwin_Reg_Base = 0;

    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mopg_Gwin_Reg_BK = _HalDispMopgGwinRegBkMap(eMopId, eMopgId);
    Mopg_Gwin_Reg_Shift = _HalDispMopgGwinRegShiftMap(eMopgId);
    Mopg_Gwin_Reg_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK02_BASE) ? REG_DISP_MOPG_BK02_01_L:
                         (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK11_BASE) ? REG_DISP_MOPG_BK11_01_L:
                         (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK12_BASE) ? REG_DISP_MOPG_BK12_01_L:
                                                                         REG_DISP_MOPG_BK01_01_L;
    u32RegVal = (u8Offset<<9);

    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base + Mopg_Gwin_Reg_Shift, (u32RegVal & 0x1E00), 0x1E00, pCmdqCtx);
    }
}

void HalDispMopgSetCAddr(void *pCtx, HalDispMopId_e eMopId, HalDispMopgGwinId_e eMopgId, long unsigned int u32PhyAddr)
{
    long unsigned int u32RegVal;
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Shift = 0;
    long unsigned int Mopg_Gwin_Reg_Base = 0;
    long unsigned int Mopg_Gwin_Reg_Base2 = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mopg_Gwin_Reg_BK = _HalDispMopgGwinRegBkMap(eMopId, eMopgId);
    Mopg_Gwin_Reg_Shift = _HalDispMopgGwinRegShiftMap(eMopgId);
    Mopg_Gwin_Reg_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK02_BASE) ? REG_DISP_MOPG_BK02_04_L:
                         (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK11_BASE) ? REG_DISP_MOPG_BK11_04_L:
                         (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK12_BASE) ? REG_DISP_MOPG_BK12_04_L:
                                                                         REG_DISP_MOPG_BK01_04_L;
    Mopg_Gwin_Reg_Base2 = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK02_BASE) ? REG_DISP_MOPG_BK02_05_L:
                          (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK11_BASE) ? REG_DISP_MOPG_BK11_05_L:
                          (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK12_BASE) ? REG_DISP_MOPG_BK12_05_L:
                                                                          REG_DISP_MOPG_BK01_05_L;
    u32RegVal = u32PhyAddr >> HAL_DISP_MOP_MIU_BUS;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base + Mopg_Gwin_Reg_Shift, (u32RegVal & 0xFFFF), 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base2 + Mopg_Gwin_Reg_Shift, ((u32RegVal>>16) & 0x0FFF), 0x0FFF, pCmdqCtx);
    }
}

void HalDispMopgSetGwinParam(void *pCtx, HalDispMopId_e eMopId, HalDispMopgGwinId_e eMopgId, short unsigned int u16Hst, short unsigned int u16Vst, short unsigned int u16Width, short unsigned int u16Height)
{
    short unsigned int u16Hend;
    short unsigned int u16Vend;
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Shift = 0;
    long unsigned int Mopg_Gwin_Reg_Hst_Base = 0;
    long unsigned int Mopg_Gwin_Reg_Hend_Base = 0;
    long unsigned int Mopg_Gwin_Reg_Vst_Base = 0;
    long unsigned int Mopg_Gwin_Reg_Vend_Base = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mopg_Gwin_Reg_BK = _HalDispMopgGwinRegBkMap(eMopId, eMopgId);
    Mopg_Gwin_Reg_Shift = _HalDispMopgGwinRegShiftMap(eMopgId);
    Mopg_Gwin_Reg_Hst_Base  = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK02_BASE) ? REG_DISP_MOPG_BK02_06_L:
                              (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK11_BASE) ? REG_DISP_MOPG_BK11_06_L:
                              (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK12_BASE) ? REG_DISP_MOPG_BK12_06_L:
                                                                              REG_DISP_MOPG_BK01_06_L;
    Mopg_Gwin_Reg_Hend_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK02_BASE) ? REG_DISP_MOPG_BK02_07_L:
                              (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK11_BASE) ? REG_DISP_MOPG_BK11_07_L:
                              (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK12_BASE) ? REG_DISP_MOPG_BK12_07_L:
                                                                              REG_DISP_MOPG_BK01_07_L;
    Mopg_Gwin_Reg_Vst_Base  = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK02_BASE) ? REG_DISP_MOPG_BK02_08_L:
                              (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK11_BASE) ? REG_DISP_MOPG_BK11_08_L:
                              (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK12_BASE) ? REG_DISP_MOPG_BK12_08_L:
                                                                              REG_DISP_MOPG_BK01_08_L;
    Mopg_Gwin_Reg_Vend_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK02_BASE) ? REG_DISP_MOPG_BK02_09_L:
                              (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK11_BASE) ? REG_DISP_MOPG_BK11_09_L:
                              (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK12_BASE) ? REG_DISP_MOPG_BK12_09_L:
                                                                              REG_DISP_MOPG_BK01_09_L;
    u16Hend = u16Hst + u16Width -1;
    u16Vend = u16Vst + u16Height -1;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Hst_Base  + Mopg_Gwin_Reg_Shift, u16Hst,  0x1FFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Hend_Base + Mopg_Gwin_Reg_Shift, u16Hend, 0x1FFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Vst_Base  + Mopg_Gwin_Reg_Shift, u16Vst,  0x1FFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Vend_Base + Mopg_Gwin_Reg_Shift, u16Vend, 0x1FFF, pCmdqCtx);
    }
}

void HalDispMopgSetPitch(void *pCtx, HalDispMopId_e eMopId, HalDispMopgGwinId_e eMopgId, short unsigned int u16Pitch)
{
    short unsigned int u16RegVal;
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Shift = 0;
    long unsigned int Mopg_Gwin_Reg_Base = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mopg_Gwin_Reg_BK = _HalDispMopgGwinRegBkMap(eMopId, eMopgId);
    Mopg_Gwin_Reg_Shift = _HalDispMopgGwinRegShiftMap(eMopgId);
    Mopg_Gwin_Reg_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK02_BASE) ? REG_DISP_MOPG_BK02_0A_L:
                         (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK11_BASE) ? REG_DISP_MOPG_BK11_0A_L:
                         (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK12_BASE) ? REG_DISP_MOPG_BK12_0A_L:
                                                                         REG_DISP_MOPG_BK01_0A_L;
    u16RegVal = u16Pitch >> HAL_DISP_MOP_MIU_BUS;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base + Mopg_Gwin_Reg_Shift, u16RegVal, 0x1FFF, pCmdqCtx);
    }
}

void HalDispMopgSetSourceParam(void *pCtx, HalDispMopId_e eMopId, HalDispMopgGwinId_e eMopgId, short unsigned int u16SrcWidth, short unsigned int u16SrcHeight)
{
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Shift = 0;
    long unsigned int Mopg_Gwin_Reg_SrcWidth_Base = 0;
    long unsigned int Mopg_Gwin_Reg_SrcHeight_Base = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mopg_Gwin_Reg_BK = _HalDispMopgGwinRegBkMap(eMopId, eMopgId);
    Mopg_Gwin_Reg_Shift = _HalDispMopgGwinRegShiftMap(eMopgId);
    Mopg_Gwin_Reg_SrcWidth_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK02_BASE) ? REG_DISP_MOPG_BK02_0B_L:
                                  (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK11_BASE) ? REG_DISP_MOPG_BK11_0B_L:
                                  (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK12_BASE) ? REG_DISP_MOPG_BK12_0B_L:
                                                                                  REG_DISP_MOPG_BK01_0B_L;
    Mopg_Gwin_Reg_SrcHeight_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK02_BASE) ? REG_DISP_MOPG_BK02_0C_L:
                                   (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK11_BASE) ? REG_DISP_MOPG_BK11_0C_L:
                                   (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK12_BASE) ? REG_DISP_MOPG_BK12_0C_L:
                                                                                   REG_DISP_MOPG_BK01_0C_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_SrcWidth_Base  + Mopg_Gwin_Reg_Shift, (u16SrcWidth-1),  0x1FFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_SrcHeight_Base + Mopg_Gwin_Reg_Shift, (u16SrcHeight-1), 0x1FFF, pCmdqCtx);
    }
}

void HalDispMopgSetHScaleFac(void *pCtx, HalDispMopId_e eMopId, HalDispMopgGwinId_e eMopgId, short unsigned int u16HRatio)
{
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Shift = 0;
    long unsigned int Mopg_Gwin_Reg_Base = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mopg_Gwin_Reg_BK = _HalDispMopgGwinRegBkMap(eMopId, eMopgId);
    Mopg_Gwin_Reg_Shift = _HalDispMopgGwinRegShiftMap(eMopgId);
    Mopg_Gwin_Reg_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK02_BASE) ? REG_DISP_MOPG_BK02_0D_L:
                         (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK11_BASE) ? REG_DISP_MOPG_BK11_0D_L:
                         (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK12_BASE) ? REG_DISP_MOPG_BK12_0D_L:
                                                                         REG_DISP_MOPG_BK01_0D_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base + Mopg_Gwin_Reg_Shift, u16HRatio,  0x1FFF, pCmdqCtx);
    }
}

void HalDispMopgSetVScaleFac(void *pCtx, HalDispMopId_e eMopId, HalDispMopgGwinId_e eMopgId, short unsigned int u16VRatio)
{
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Shift = 0;
    long unsigned int Mopg_Gwin_Reg_Base = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mopg_Gwin_Reg_BK = _HalDispMopgGwinRegBkMap(eMopId, eMopgId);
    Mopg_Gwin_Reg_Shift = _HalDispMopgGwinRegShiftMap(eMopgId);
    Mopg_Gwin_Reg_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK02_BASE) ? REG_DISP_MOPG_BK02_0E_L:
                         (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK11_BASE) ? REG_DISP_MOPG_BK11_0E_L:
                         (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK12_BASE) ? REG_DISP_MOPG_BK12_0E_L:
                                                                         REG_DISP_MOPG_BK01_0E_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base + Mopg_Gwin_Reg_Shift, u16VRatio,  0x1FFF, pCmdqCtx);
    }
}

void HalDispMopgSetLineBufStr(void *pCtx, HalDispMopId_e eMopId, HalDispMopgGwinId_e eMopgId, short unsigned int u16GwinHstr, unsigned char u8WinPri)
{
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Shift = 0;
    long unsigned int Mopg_Gwin_Reg_Base = 0;
    short unsigned int u16RegVal = 0;

    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mopg_Gwin_Reg_BK = _HalDispMopgGwinRegBkMap(eMopId, eMopgId);
    Mopg_Gwin_Reg_Shift = _HalDispMopgGwinRegShiftMap(eMopgId);
    Mopg_Gwin_Reg_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK02_BASE) ? REG_DISP_MOPG_BK02_01_L:
                         (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK11_BASE) ? REG_DISP_MOPG_BK11_01_L:
                         (Mopg_Gwin_Reg_BK == REG_DISP_MOPG_BK12_BASE) ? REG_DISP_MOPG_BK12_01_L:
                                                                         REG_DISP_MOPG_BK01_01_L;

    if(u8WinPri==0)
    {
        u16RegVal=0;
    }
    else
    {
        u16RegVal = ((u16GwinHstr>>3) + 2*u8WinPri) & 0x1FF;
    }

    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base + Mopg_Gwin_Reg_Shift, u16RegVal,  0x01FF, pCmdqCtx);
    }
}

void HalDispMopsSwReset(HalDispMopId_e eMopId, void *pCmdq)
{
    long unsigned int Mops_Gwin_Reg_BK = 0;
    long unsigned int Mops_Gwin_Reg_Base = 0;
    Mops_Gwin_Reg_BK = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_BASE:
                                                         REG_DISP_MOPS_BK0_BASE;
    Mops_Gwin_Reg_Base = (Mops_Gwin_Reg_BK == REG_DISP_MOPS_BK1_BASE) ? REG_DISP_MOPS_BK1_00_L:
                                                                        REG_DISP_MOPS_BK0_00_L;
    HalDispUtilityW2BYTEMSKDirect(Mops_Gwin_Reg_Base, 0x0001, 0x0001, pCmdq);
    HalDispUtilityW2BYTEMSKDirect(Mops_Gwin_Reg_Base, 0x0000, 0x0001, pCmdq);
}

void HalDispMopsSetAutoStretchWinSizeEn(void *pCtx, HalDispMopId_e eMopId, unsigned char bEnAuto)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mops_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mops_Gwin_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_01_L:
                                                           REG_DISP_MOPS_BK0_01_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Base, bEnAuto ? (DISP_BIT11|DISP_BIT10) : 0, (DISP_BIT11|DISP_BIT10), pCmdqCtx);
    }
}

void HalDispMopsSetStretchWinSize(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16Width, short unsigned int u16Height)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mops_Gwin_Width_Reg_Base = 0;
    long unsigned int Mops_Gwin_Height_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mops_Gwin_Width_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_07_L:
                                                                 REG_DISP_MOPS_BK0_07_L;

    Mops_Gwin_Height_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_08_L:
                                                                  REG_DISP_MOPS_BK0_08_L;

    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Width_Reg_Base, u16Width, 0x1FFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Height_Reg_Base, u16Height, 0x1FFF, pCmdqCtx);
    }
}

void HalDispMopsSetHextSize(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16Hext)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mops_Gwin_Width_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mops_Gwin_Width_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_15_L:
                                                                 REG_DISP_MOPS_BK0_15_L;

    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Width_Reg_Base, u16Hext, 0x1FFF, pCmdqCtx);
    }
}

void HalDispMopsSetPipeDelay(void *pCtx, HalDispMopId_e eMopId, unsigned char u8PipeDelay)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mops_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mops_Gwin_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_03_L:
                                                           REG_DISP_MOPS_BK0_03_L;

    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Base, u8PipeDelay, 0x001F, pCmdqCtx);
    }
}

void HalDispMopsSetDmaYFifoThrd(void *pCtx, HalDispMopId_e eMopId, unsigned char u8YThread, unsigned char bDirect)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mopg_Gwin_Reg_BK = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_BASE:
                                                         REG_DISP_MOPS_BK0_BASE;
    Mopg_Gwin_Reg_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPS_BK1_BASE) ? REG_DISP_MOPS_BK1_04_L:
                                                                        REG_DISP_MOPS_BK0_04_L;

    if(bDirect)
    {
        HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_Base, u8YThread, 0x00FF, pCmdqCtx);
    }
    else if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base, u8YThread, 0x00FF, pCmdqCtx);
    }
}

void HalDispMopsSetDmaCFifoThrd(void *pCtx, HalDispMopId_e eMopId, unsigned char u8CThread, unsigned char bDirect)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mopg_Gwin_Reg_BK = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_BASE:
                                                         REG_DISP_MOPS_BK0_BASE;
    Mopg_Gwin_Reg_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPS_BK1_BASE) ? REG_DISP_MOPS_BK1_05_L:
                                                                        REG_DISP_MOPS_BK0_05_L;

    if(bDirect)
    {
        HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_Base, u8CThread, 0x00FF, pCmdqCtx);
    }
    else if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base, u8CThread, 0x00FF, pCmdqCtx);
    }
}

void HalDispMopsSetFf0DmaFifoThrd(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16Thread, unsigned char bDirect)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mopg_Gwin_Reg_BK = 0;
    long unsigned int Mopg_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mopg_Gwin_Reg_BK = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_BASE:
                                                         REG_DISP_MOPS_BK0_BASE;
    Mopg_Gwin_Reg_Base = (Mopg_Gwin_Reg_BK == REG_DISP_MOPS_BK1_BASE) ? REG_DISP_MOPS_BK1_53_L:
                                                                        REG_DISP_MOPS_BK0_53_L;

    if(bDirect)
    {
        HalDispUtilityW2BYTEMSKDirect(Mopg_Gwin_Reg_Base, u16Thread, 0xFFFF, pCmdqCtx);
    }
    else if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mopg_Gwin_Reg_Base, u16Thread, 0xFFFF, pCmdqCtx);
    }
}

void HalDispMopsInit(void *pCtx)
{
    long unsigned int Mops_Gwin_Reg_BK = 0;
    HalDispMopId_e eMopId;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    for(eMopId = E_HAL_DISP_MOPID_00; eMopId < E_HAL_DISP_MOP_NUM; eMopId++)
    {
        Mops_Gwin_Reg_BK = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_BASE:
                                                             REG_DISP_MOPS_BK0_BASE;

        HalDispMopsSwReset(eMopId, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mops_Gwin_Reg_BK + (0x01)*2, DISP_BIT8, DISP_BIT8, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mops_Gwin_Reg_BK + (0x01)*2, DISP_BIT9, DISP_BIT9, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mops_Gwin_Reg_BK + (0x01)*2, DISP_BIT10, DISP_BIT10, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mops_Gwin_Reg_BK + (0x01)*2, DISP_BIT11, DISP_BIT11, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mops_Gwin_Reg_BK + (0x03)*2, 0x0A, 0x001F, pCmdqCtx);

        HalDispMopsSetDmaYFifoThrd(pCtx, eMopId, 0x30, 1);
        HalDispMopsSetDmaCFifoThrd(pCtx, eMopId, 0x30, 1);
        HalDispMopsSetFf0DmaFifoThrd(pCtx, eMopId, 0x4040, 1);

        HalDispUtilityW2BYTEMSKDirect(Mops_Gwin_Reg_BK + (0x06)*2, 0xF0, 0x00FF, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mops_Gwin_Reg_BK + (0x0B)*2, 0xF0, 0x00FF, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mops_Gwin_Reg_BK + (0x15)*2, 0x80, 0x1FFF, pCmdqCtx);

        HalDispUtilityW2BYTEMSKDirect(Mops_Gwin_Reg_BK + (0x40)*2, 0x0689, 0x07FF, pCmdqCtx);

        if(HAL_DISP_MOP_WRITE_MD == HAL_DISP_MOP_FORCE_WRITE_MD)
        {
            HalDispUtilityW2BYTEMSKDirect(Mops_Gwin_Reg_BK + (0x7F)*2, DISP_BIT9, DISP_BIT9, pCmdqCtx);
        }
        else
        {
            HalDispUtilityW2BYTEMSKDirect(Mops_Gwin_Reg_BK + (0x7F)*2, DISP_BIT8, DISP_BIT8, pCmdqCtx);
            HalDispUtilityW2BYTEMSKDirect(Mops_Gwin_Reg_BK + (0x7F)*2, DISP_BIT8, 0, pCmdqCtx);
        }
    }
}

void HalDispMopsGwinEn(void *pCtx, HalDispMopId_e eMopId, unsigned char bEn)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mops_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mops_Gwin_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_20_L:
                                                           REG_DISP_MOPS_BK0_20_L;

    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Base, bEn ? DISP_BIT0 : 0, DISP_BIT0, pCmdqCtx);
    }
}

void HalDispMopsSetYAddr(void *pCtx, HalDispMopId_e eMopId, long unsigned int u32PhyAddr)
{
    long unsigned int u32RegVal;
    void *pCmdqCtx = NULL;
    long unsigned int Mops_Gwin_Reg_Base = 0;
    long unsigned int Mops_Gwin_Reg_Base2 = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mops_Gwin_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_22_L:
                                                           REG_DISP_MOPS_BK0_22_L;
    Mops_Gwin_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_23_L:
                                                            REG_DISP_MOPS_BK0_23_L;
    u32RegVal = u32PhyAddr >> HAL_DISP_MOP_MIU_BUS;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Base, (u32RegVal & 0xFFFF), 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Base2, ((u32RegVal>>16) & 0x0FFF), 0x0FFF, pCmdqCtx);
    }
}

void HalDispMopsSetAddr16Offset(void *pCtx, HalDispMopId_e eMopId, unsigned char u8Offset)
{
    long unsigned int u32RegVal;
    void *pCmdqCtx = NULL;
    long unsigned int Mops_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mops_Gwin_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_21_L:
                                                           REG_DISP_MOPS_BK0_21_L;

    u32RegVal = (u8Offset<<9);
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Base, (u32RegVal & 0x1E00), 0x1E00, pCmdqCtx);
    }
}

void HalDispMopsSetCAddr(void *pCtx, HalDispMopId_e eMopId, long unsigned int u32PhyAddr)
{
    long unsigned int u32RegVal;
    void *pCmdqCtx = NULL;
    long unsigned int Mops_Gwin_Reg_Base = 0;
    long unsigned int Mops_Gwin_Reg_Base2 = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mops_Gwin_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_24_L:
                                                           REG_DISP_MOPS_BK0_24_L;
    Mops_Gwin_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_25_L:
                                                            REG_DISP_MOPS_BK0_25_L;
    u32RegVal = u32PhyAddr >> HAL_DISP_MOP_MIU_BUS;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Base, (u32RegVal & 0xFFFF), 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Base2, ((u32RegVal>>16) & 0x0FFF), 0x0FFF, pCmdqCtx);
    }
}

void HalDispMopsSetGwinParam(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16Hst, short unsigned int u16Vst, short unsigned int u16Width, short unsigned int u16Height)
{
    short unsigned int u16Hend;
    short unsigned int u16Vend;
    void *pCmdqCtx = NULL;
    long unsigned int Mops_Gwin_Reg_Hst_Base = 0;
    long unsigned int Mops_Gwin_Reg_Hend_Base = 0;
    long unsigned int Mops_Gwin_Reg_Vst_Base = 0;
    long unsigned int Mops_Gwin_Reg_Vend_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mops_Gwin_Reg_Hst_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_26_L:
                                                               REG_DISP_MOPS_BK0_26_L;
    Mops_Gwin_Reg_Hend_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_27_L:
                                                                REG_DISP_MOPS_BK0_27_L;
    Mops_Gwin_Reg_Vst_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_28_L:
                                                               REG_DISP_MOPS_BK0_28_L;
    Mops_Gwin_Reg_Vend_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_29_L:
                                                                REG_DISP_MOPS_BK0_29_L;
    u16Hend = u16Hst + u16Width -1;
    u16Vend = u16Vst + u16Height -1;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Hst_Base, u16Hst,  0x1FFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Hend_Base, u16Hend, 0x1FFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Vst_Base, u16Vst,  0x1FFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Vend_Base, u16Vend, 0x1FFF, pCmdqCtx);
    }
}

void HalDispMopsSetPitch(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16Pitch)
{
    short unsigned int u16RegVal;
    void *pCmdqCtx = NULL;
    long unsigned int Mops_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mops_Gwin_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_2A_L:
                                                           REG_DISP_MOPS_BK0_2A_L;
    u16RegVal = u16Pitch >> HAL_DISP_MOP_MIU_BUS;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Base, u16RegVal, 0x1FFF, pCmdqCtx);
    }
}

void HalDispMopsSetSourceParam(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16SrcWidth, short unsigned int u16SrcHeight)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mops_Gwin_Reg_Width_Base = 0;
    long unsigned int Mops_Gwin_Reg_Height_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mops_Gwin_Reg_Width_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_2B_L:
                                                                 REG_DISP_MOPS_BK0_2B_L;
    Mops_Gwin_Reg_Height_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_2C_L:
                                                                  REG_DISP_MOPS_BK0_2C_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Width_Base, (u16SrcWidth-1),  0x1FFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Height_Base, (u16SrcHeight-1), 0x1FFF, pCmdqCtx);
    }
}

void HalDispMopsSetHScaleFac(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16HRatio)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mops_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mops_Gwin_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_2D_L:
                                                           REG_DISP_MOPS_BK0_2D_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Base, u16HRatio,  0x1FFF, pCmdqCtx);
    }
}

void HalDispMopsSetVScaleFac(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16VRatio)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mops_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mops_Gwin_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_2E_L:
                                                           REG_DISP_MOPS_BK0_2E_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Base, u16VRatio,  0x1FFF, pCmdqCtx);
    }
}

void HalDispMopsSetRingEn(void *pCtx, HalDispMopId_e eMopId, unsigned char bEn)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mops_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mops_Gwin_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_54_L:
                                                           REG_DISP_MOPS_BK0_54_L;

    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Base, bEn ? DISP_BIT15 : 0, DISP_BIT15, pCmdqCtx);
    }
}

void HalDispMopsSetRingSrc(void *pCtx, HalDispMopId_e eMopId, unsigned char bImi)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mops_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mops_Gwin_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_54_L:
                                                           REG_DISP_MOPS_BK0_54_L;

    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Base, bImi ? DISP_BIT14 : 0, DISP_BIT14, pCmdqCtx);
    }
}

void HalDispMopsSetRingBuffHeight(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16RingBufHeight)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mops_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mops_Gwin_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_54_L:
                                                           REG_DISP_MOPS_BK0_54_L;

    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Base, u16RingBufHeight, 0x1FFF, pCmdqCtx);
    }
}

void HalDispMopsSetBuffStartLine(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16RingBufStartLine)
{
    void *pCmdqCtx = NULL;
    long unsigned int Mops_Gwin_Reg_Base = 0;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    Mops_Gwin_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_55_L:
                                                           REG_DISP_MOPS_BK0_55_L;

    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mops_Gwin_Reg_Base, u16RingBufStartLine, 0x1FFF, pCmdqCtx);
    }
}

void HalDispMopSetClk(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16RegVal;

    u16RegVal = (u32ClkRate <= CLK_MHZ(288)) ? (0x02 << 2) :
                (u32ClkRate <= CLK_MHZ(320)) ? (0x00 << 2) :
                (u32ClkRate <= CLK_MHZ(384)) ? (0x01 << 2) :
                                               (0x03 << 2);

    u16RegVal |= bEn ? 0x0000 : 0x0001;

    W2BYTEMSK(REG_CLKGEN_54_L, u16RegVal, 0x000F);
}

void HalDispMopGetClk(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16RegVal;

    u16RegVal = R2BYTE(REG_CLKGEN_54_L);

    *pbEn = u16RegVal & 0x0001 ? 0 : 1;

    *pu32ClkRate = ((u16RegVal & 0x0C) >> 2) == 0x00 ? CLK_MHZ(320) :
                   ((u16RegVal & 0x0C) >> 2) == 0x01 ? CLK_MHZ(384) :
                   ((u16RegVal & 0x0C) >> 2) == 0x02 ? CLK_MHZ(288) :
                                                       0;
}

void HalDispMopDbBfWr(void *pCtx, HalDispMopId_e eMopId)
{
    long unsigned int Mop_Reg_Base = 0;
    void *pCmdqCtx = NULL;

    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPG_BK10_7F_L:
                                                     REG_DISP_MOPG_BK00_7F_L;
    if(pCmdqCtx)
    {
        if(HAL_DISP_MOP_WRITE_MD == HAL_DISP_MOP_DBLBF_WRITE_MD)
        {
            HalDispUtilityW2BYTEMSK(Mop_Reg_Base, DISP_BIT8, DISP_BIT8, pCmdqCtx);
            HalDispUtilityW2BYTEMSK(Mop_Reg_Base, 0, DISP_BIT8, pCmdqCtx);
        }
    }
}

void HalDispMopRotDbBfWr(void *pCtx, HalDispMopId_e eMopId, HalDispMopRotId_e eMopRotId)
{
    short unsigned int u16RegVal;
    long unsigned int Mop_Reg_Base = 0;
    void *pCmdqCtx = NULL;

    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_01_L:
                                                     REG_DISP_MOP_ROT_BK0_01_L;

    u16RegVal = (eMopRotId == E_HAL_DISP_MOPROT_ROT0_ID) ? DISP_BIT2:
                (eMopRotId == E_HAL_DISP_MOPROT_ROT1_ID) ? DISP_BIT3:
                                                           DISP_BIT2;

    if(pCmdqCtx)
    {
        if(HAL_DISP_MOP_WRITE_MD == HAL_DISP_MOP_DBLBF_WRITE_MD)
        {
            HalDispUtilityW2BYTEMSK(Mop_Reg_Base, u16RegVal, u16RegVal, pCmdqCtx);
            HalDispUtilityW2BYTEMSK(Mop_Reg_Base, 0, u16RegVal, pCmdqCtx);
        }
    }
}

void HalDispMopRot0DbfEn(HalDispMopId_e eMopId, unsigned char bEn, void *pCmdq)
{
    long unsigned int Mop_Reg_Base = 0;
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_01_L:
                                                     REG_DISP_MOP_ROT_BK0_01_L;
    HalDispUtilityW2BYTEMSKDirect(Mop_Reg_Base, bEn ? DISP_BIT0 : 0, DISP_BIT0, pCmdq);
}

void HalDispMopRot1DbfEn(HalDispMopId_e eMopId, unsigned char bEn, void *pCmdq)
{
    long unsigned int Mop_Reg_Base = 0;
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_01_L:
                                                     REG_DISP_MOP_ROT_BK0_01_L;
    HalDispUtilityW2BYTEMSKDirect(Mop_Reg_Base, bEn ? DISP_BIT1 : 0, DISP_BIT1, pCmdq);
}

void HalDispMopRot0En(void *pCtx, HalDispMopId_e eMopId, unsigned char bEn)
{
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;
    long unsigned int Mop_ROT_TOP_Reg_Base = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_0A_L:
                                                     REG_DISP_MOPS_BK0_0A_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_01_L:
                                                      REG_DISP_MOP_ROT_BK0_01_L;
    Mop_ROT_TOP_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_TOP_1_BASE:
                                                             REG_DISP_TOP_0_BASE;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, bEn ? DISP_BIT0 : 0, DISP_BIT0, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, bEn ? DISP_BIT14 : 0, DISP_BIT14, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mop_ROT_TOP_Reg_Base + (0x20)*2, bEn ? DISP_BIT14 : 0, DISP_BIT14, pCmdqCtx);
    }
}

void HalDispMopRot1En(void *pCtx, HalDispMopId_e eMopId, unsigned char bEn)
{
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;
    long unsigned int Mop_ROT_TOP_Reg_Base = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_51_L:
                                                     REG_DISP_MOPS_BK0_51_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_01_L:
                                                      REG_DISP_MOP_ROT_BK0_01_L;
    Mop_ROT_TOP_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_TOP_1_BASE:
                                                             REG_DISP_TOP_0_BASE;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, bEn ? DISP_BIT0 : 0, DISP_BIT0, pCmdqCtx);

        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, bEn ? DISP_BIT15 : 0, DISP_BIT15, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mop_ROT_TOP_Reg_Base + (0x20)*2, bEn ? DISP_BIT15 : 0, DISP_BIT15, pCmdqCtx);
    }
}

void HalDispMopRot0BlkNum(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16pitch)
{
    long unsigned int Mop_Reg_BlkNum_Base = 0;
    long unsigned int u32BlkNum = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_BlkNum_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_29_L:
                                                            REG_DISP_MOP_ROT_BK0_29_L;
    u32BlkNum = u16pitch/128;
    if(u16pitch%128)
    {
        u32BlkNum++;
    }
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_BlkNum_Base, u32BlkNum,  0x03FF, pCmdqCtx);
    }
}
void HalDispMopRot1BlkNum(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16pitch)
{
    long unsigned int Mop_Reg_BlkNum_Base = 0;
    long unsigned int u32BlkNum = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_BlkNum_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_49_L:
                                                            REG_DISP_MOP_ROT_BK0_49_L;
    u32BlkNum = u16pitch/128;
    if(u16pitch%128)
    {
        u32BlkNum++;
    }
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_BlkNum_Base, u32BlkNum,  0x03FF, pCmdqCtx);
    }
}

void HalDispMopRot0SourceWidth(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16inputWidth)
{
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;

    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_10_L:
                                                     REG_DISP_MOP_ROT_BK0_10_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_20_L:
                                                      REG_DISP_MOP_ROT_BK0_20_L;

    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, u16inputWidth,  0x07FF, pCmdqCtx);

        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, (u16inputWidth>>1),  0x07FF, pCmdqCtx);
    }
}

void HalDispMopRot0SourceHeight(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16inputHeight)
{
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_11_L:
                                                     REG_DISP_MOP_ROT_BK0_11_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_21_L:
                                                      REG_DISP_MOP_ROT_BK0_21_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, u16inputHeight, 0x07FF, pCmdqCtx);

        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, (u16inputHeight>>1), 0x07FF, pCmdqCtx);
    }
}

void HalDispMopRot1SourceWidth(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16inputWidth)
{
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;

    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_30_L:
                                                     REG_DISP_MOP_ROT_BK0_30_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_40_L:
                                                      REG_DISP_MOP_ROT_BK0_40_L;

    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, u16inputWidth,  0x07FF, pCmdqCtx);

        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, (u16inputWidth>>1),  0x07FF, pCmdqCtx);
    }
}

void HalDispMopRot1SourceHeight(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16inputHeight)
{
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_31_L:
                                                     REG_DISP_MOP_ROT_BK0_31_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_41_L:
                                                      REG_DISP_MOP_ROT_BK0_41_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, u16inputHeight, 0x07FF, pCmdqCtx);

        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, (u16inputHeight>>1), 0x07FF, pCmdqCtx);
    }
}

void HalDispMopRot0SetReadYAddr(void *pCtx, HalDispMopId_e eMopId, long unsigned int u32PhyAddr)
{
    long unsigned int u32RegVal;
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_14_L:
                                                     REG_DISP_MOP_ROT_BK0_14_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_15_L:
                                                      REG_DISP_MOP_ROT_BK0_15_L;

    u32RegVal = u32PhyAddr >> HAL_DISP_MOP_MIU_BUS;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, (u32RegVal & 0xFFFF), 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, ((u32RegVal>>16) & 0x0FFF), 0x0FFF, pCmdqCtx);
    }
}

void HalDispMopRot0SetReadCAddr(void *pCtx, HalDispMopId_e eMopId, long unsigned int u32PhyAddr)
{
    long unsigned int u32RegVal;
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_24_L:
                                                     REG_DISP_MOP_ROT_BK0_24_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_25_L:
                                                      REG_DISP_MOP_ROT_BK0_25_L;

    u32RegVal = u32PhyAddr >> HAL_DISP_MOP_MIU_BUS;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, (u32RegVal & 0xFFFF), 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, ((u32RegVal>>16) & 0x0FFF), 0x0FFF, pCmdqCtx);
    }
}

void HalDispMopRot1SetReadYAddr(void *pCtx, HalDispMopId_e eMopId, long unsigned int u32PhyAddr)
{
    long unsigned int u32RegVal;
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_34_L:
                                                     REG_DISP_MOP_ROT_BK0_34_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_35_L:
                                                      REG_DISP_MOP_ROT_BK0_35_L;

    u32RegVal = u32PhyAddr >> HAL_DISP_MOP_MIU_BUS;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, (u32RegVal & 0xFFFF), 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, ((u32RegVal>>16) & 0x0FFF), 0x0FFF, pCmdqCtx);
    }
}

void HalDispMopRot1SetReadCAddr(void *pCtx, HalDispMopId_e eMopId, long unsigned int u32PhyAddr)
{
    long unsigned int u32RegVal;
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_44_L:
                                                     REG_DISP_MOP_ROT_BK0_44_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_45_L:
                                                      REG_DISP_MOP_ROT_BK0_45_L;

    u32RegVal = u32PhyAddr >> HAL_DISP_MOP_MIU_BUS;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, (u32RegVal & 0xFFFF), 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, ((u32RegVal>>16) & 0x0FFF), 0x0FFF, pCmdqCtx);
    }
}

void HalDispMopRot0SetWriteYAddr(void *pCtx, HalDispMopId_e eMopId, long unsigned int u32PhyAddr)
{
    long unsigned int u32RegVal;
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_17_L:
                                                     REG_DISP_MOP_ROT_BK0_17_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_18_L:
                                                      REG_DISP_MOP_ROT_BK0_18_L;

    u32RegVal = u32PhyAddr >> HAL_DISP_MOP_MIU_BUS;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, (u32RegVal & 0xFFFF), 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, ((u32RegVal>>16) & 0x0FFF), 0x0FFF, pCmdqCtx);
    }
}

void HalDispMopRot0SetWriteCAddr(void *pCtx, HalDispMopId_e eMopId, long unsigned int u32PhyAddr)
{
    long unsigned int u32RegVal;
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_27_L:
                                                     REG_DISP_MOP_ROT_BK0_27_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_28_L:
                                                      REG_DISP_MOP_ROT_BK0_28_L;

    u32RegVal = u32PhyAddr >> HAL_DISP_MOP_MIU_BUS;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, (u32RegVal & 0xFFFF), 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, ((u32RegVal>>16) & 0x0FFF), 0x0FFF, pCmdqCtx);
    }
}

void HalDispMopRot1SetWriteYAddr(void *pCtx, HalDispMopId_e eMopId, long unsigned int u32PhyAddr)
{
    long unsigned int u32RegVal;
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_37_L:
                                                     REG_DISP_MOP_ROT_BK0_37_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_38_L:
                                                      REG_DISP_MOP_ROT_BK0_38_L;

    u32RegVal = u32PhyAddr >> HAL_DISP_MOP_MIU_BUS;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, (u32RegVal & 0xFFFF), 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, ((u32RegVal>>16) & 0x0FFF), 0x0FFF, pCmdqCtx);
    }
}

void HalDispMopRot1SetWriteCAddr(void *pCtx, HalDispMopId_e eMopId, long unsigned int u32PhyAddr)
{
    long unsigned int u32RegVal;
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_47_L:
                                                     REG_DISP_MOP_ROT_BK0_47_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_48_L:
                                                      REG_DISP_MOP_ROT_BK0_48_L;

    u32RegVal = u32PhyAddr >> HAL_DISP_MOP_MIU_BUS;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, (u32RegVal & 0xFFFF), 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, ((u32RegVal>>16) & 0x0FFF), 0x0FFF, pCmdqCtx);
    }
}

inline void HalDispMopRot0SetRotateMode(void *pCtx, HalDispMopId_e eMopId, HalDispRotateMode_e eRotAng)
{
    long unsigned int Mop_Reg_Base = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_51_L:
                                                     REG_DISP_MOPS_BK0_51_L;
    if((eRotAng==E_HAL_DISP_ROTATE_90)||
       (eRotAng==E_HAL_DISP_ROTATE_270)||
       (eRotAng==E_HAL_DISP_ROTATE_NONE))
    {
        if(pCmdqCtx)
        {
            HalDispUtilityW2BYTEMSK(Mop_Reg_Base, (eRotAng == E_HAL_DISP_ROTATE_270)? DISP_BIT1 : 0,  DISP_BIT1, pCmdqCtx);
        }
    }
    else
    {
        DISP_ERR("[HALMOP]%s %d, Rotate ID %d not support\n", __FUNCTION__, 1725,eRotAng);
    }
}

inline void HalDispMopRot1SetRotateMode(void *pCtx, HalDispMopId_e eMopId, HalDispRotateMode_e eRotAng)
{
    long unsigned int Mop_Reg_Base = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPS_BK1_51_L:
                                                     REG_DISP_MOPS_BK0_51_L;
    if((eRotAng==E_HAL_DISP_ROTATE_90)||
       (eRotAng==E_HAL_DISP_ROTATE_270)||
       (eRotAng==E_HAL_DISP_ROTATE_NONE))
    {
        if(pCmdqCtx)
        {
          HalDispUtilityW2BYTEMSK(Mop_Reg_Base, (eRotAng == E_HAL_DISP_ROTATE_270)? DISP_BIT2 : 0,  DISP_BIT2, pCmdqCtx);
        }
    }
    else
    {
        DISP_ERR("[HALMOP]%s %d, Rotate ID %d not support\n", __FUNCTION__, 1748,eRotAng);
    }
}

void HalDispMopRot0SetPixDummy(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16DummyPix)
{
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_16_L:
                                                     REG_DISP_MOP_ROT_BK0_16_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_26_L:
                                                      REG_DISP_MOP_ROT_BK0_26_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, (u16DummyPix<<12), 0xF000, pCmdqCtx);

        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, ((u16DummyPix/2)<<12), 0x7000, pCmdqCtx);
    }
}

void HalDispMopRot1SetPixDummy(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16DummyPix)
{
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_36_L:
                                                     REG_DISP_MOP_ROT_BK0_36_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_46_L:
                                                      REG_DISP_MOP_ROT_BK0_46_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, (u16DummyPix<<12), 0xF000, pCmdqCtx);

        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, ((u16DummyPix/2)<<12), 0x7000, pCmdqCtx);
    }
}

void HalDispMopRot0SetRotateCropXEn(void *pCtx, HalDispMopId_e eMopId, unsigned char bEn)
{
    long unsigned int Mop_Reg_Base = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_2A_L:
                                                     REG_DISP_MOP_ROT_BK0_2A_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, (bEn<<15), 0x8000, pCmdqCtx);
    }
}
void HalDispMopRot0SetRotateCropYEn(void *pCtx, HalDispMopId_e eMopId, unsigned char bEn)
{
    long unsigned int Mop_Reg_Base = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_2A_L:
                                                     REG_DISP_MOP_ROT_BK0_2A_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, (bEn<<14), 0x4000, pCmdqCtx);
    }
}

void HalDispMopRot1SetRotateCropXEn(void *pCtx, HalDispMopId_e eMopId, unsigned char bEn)
{
    long unsigned int Mop_Reg_Base = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_4A_L:
                                                     REG_DISP_MOP_ROT_BK0_4A_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, (bEn<<15), 0x8000, pCmdqCtx);
    }
}
void HalDispMopRot1SetRotateCropYEn(void *pCtx, HalDispMopId_e eMopId, unsigned char bEn)
{
    long unsigned int Mop_Reg_Base = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_4A_L:
                                                     REG_DISP_MOP_ROT_BK0_4A_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, (bEn<<14), 0x4000, pCmdqCtx);
    }
}

void HalDispMopRot0SetRotateCropXClipNum(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16ClipNum, short unsigned int u16ClipNumCmp)
{
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_2A_L:
                                                     REG_DISP_MOP_ROT_BK0_2A_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_2B_L:
                                                      REG_DISP_MOP_ROT_BK0_2B_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, (u16ClipNum>>4), 0x0FFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, (u16ClipNumCmp>>4), 0x0FFF, pCmdqCtx);
    }
}

void HalDispMopRot1SetRotateCropXClipNum(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16ClipNum, short unsigned int u16ClipNumCmp)
{
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_4A_L:
                                                     REG_DISP_MOP_ROT_BK0_4A_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_4B_L:
                                                      REG_DISP_MOP_ROT_BK0_4B_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, (u16ClipNum>>4), 0x0FFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, (u16ClipNumCmp>>4), 0x0FFF, pCmdqCtx);
    }
}

void HalDispMopRot0SetRotateCropYClipNum(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16ClipNum, short unsigned int u16ClipNumCmp)
{
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;
    long unsigned int Mop_Reg_Base3 = 0;
    long unsigned int Mop_Reg_Base4 = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_2C_L:
                                                     REG_DISP_MOP_ROT_BK0_2C_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_2D_L:
                                                      REG_DISP_MOP_ROT_BK0_2D_L;
    Mop_Reg_Base3 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_2E_L:
                                                      REG_DISP_MOP_ROT_BK0_2E_L;
    Mop_Reg_Base4 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_2F_L:
                                                      REG_DISP_MOP_ROT_BK0_2F_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, u16ClipNum, 0xFFFF, pCmdqCtx);

        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, (u16ClipNum/2), 0xFFFF, pCmdqCtx);

        HalDispUtilityW2BYTEMSK(Mop_Reg_Base3, u16ClipNumCmp, 0xFFFF, pCmdqCtx);

        HalDispUtilityW2BYTEMSK(Mop_Reg_Base4, (u16ClipNumCmp/2), 0xFFFF, pCmdqCtx);
    }
}

void HalDispMopRot1SetRotateCropYClipNum(void *pCtx, HalDispMopId_e eMopId, short unsigned int u16ClipNum, short unsigned int u16ClipNumCmp)
{
    long unsigned int Mop_Reg_Base = 0;
    long unsigned int Mop_Reg_Base2 = 0;
    long unsigned int Mop_Reg_Base3 = 0;
    long unsigned int Mop_Reg_Base4 = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_4C_L:
                                                     REG_DISP_MOP_ROT_BK0_4C_L;
    Mop_Reg_Base2 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_4D_L:
                                                      REG_DISP_MOP_ROT_BK0_4D_L;
    Mop_Reg_Base3 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_4E_L:
                                                      REG_DISP_MOP_ROT_BK0_4E_L;
    Mop_Reg_Base4 = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_4F_L:
                                                      REG_DISP_MOP_ROT_BK0_4F_L;
    if(pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(Mop_Reg_Base, u16ClipNum, 0xFFFF, pCmdqCtx);

        HalDispUtilityW2BYTEMSK(Mop_Reg_Base2, (u16ClipNum/2), 0xFFFF, pCmdqCtx);

        HalDispUtilityW2BYTEMSK(Mop_Reg_Base3, u16ClipNumCmp, 0xFFFF, pCmdqCtx);

        HalDispUtilityW2BYTEMSK(Mop_Reg_Base4, (u16ClipNumCmp/2), 0xFFFF, pCmdqCtx);
    }
}

void HalDispMopRotInit(void *pCtx)
{
    HalDispMopId_e eMopId = 0;
    long unsigned int Mop_Rot_Reg_Base = 0;
    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);

    for(eMopId = E_HAL_DISP_MOPID_00; eMopId < E_HAL_DISP_MOP_NUM; eMopId++)
    {
        Mop_Rot_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOP_ROT_BK1_BASE:
                                                             REG_DISP_MOP_ROT_BK0_BASE;

        HalDispUtilityW2BYTEMSKDirect(Mop_Rot_Reg_Base + (0x12)*2, 0x0820, 0x3F3F, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mop_Rot_Reg_Base + (0x13)*2, 0xA01F, 0xBFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mop_Rot_Reg_Base + (0x16)*2, 0x0800, 0x0F07, pCmdqCtx);

        HalDispUtilityW2BYTEMSKDirect(Mop_Rot_Reg_Base + (0x22)*2, 0x0820, 0x3F3F, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mop_Rot_Reg_Base + (0x23)*2, 0xA01F, 0xBFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mop_Rot_Reg_Base + (0x26)*2, 0x0800, 0x0F07, pCmdqCtx);

        HalDispUtilityW2BYTEMSKDirect(Mop_Rot_Reg_Base + (0x32)*2, 0x0820, 0x3F3F, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mop_Rot_Reg_Base + (0x33)*2, 0xA01F, 0xBFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mop_Rot_Reg_Base + (0x36)*2, 0x0800, 0x0F07, pCmdqCtx);

        HalDispUtilityW2BYTEMSKDirect(Mop_Rot_Reg_Base + (0x42)*2, 0x0820, 0x3F3F, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mop_Rot_Reg_Base + (0x43)*2, 0xA01F, 0xBFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSKDirect(Mop_Rot_Reg_Base + (0x46)*2, 0x0800, 0x0F07, pCmdqCtx);

        if(HAL_DISP_MOP_WRITE_MD == HAL_DISP_MOP_DBLBF_WRITE_MD)
        {
            HalDispMopRot0DbfEn(eMopId, TRUE, pCmdqCtx);
            _HalDispMopRotDbBfWrWithoutCmdq(pCtx, eMopId, E_HAL_DISP_MOPROT_ROT0_ID);
            HalDispMopRot1DbfEn(eMopId, TRUE, pCmdqCtx);
            _HalDispMopRotDbBfWrWithoutCmdq(pCtx, eMopId, E_HAL_DISP_MOPROT_ROT1_ID);
        }
        else
        {
            HalDispMopRot0DbfEn(eMopId, FALSE, pCmdqCtx);
            HalDispMopRot1DbfEn(eMopId, FALSE, pCmdqCtx);
        }
    }
}

void HalDispMopSetForceWrite(void *pCtx, HalDispMopId_e eMopId, unsigned char bEn)
{
#if (HAL_DISP_MOP_WRITE_MD == HAL_DISP_MOP_DBLBF_WRITE_MD)
    long unsigned int Mop_Reg_Base = 0;

    void *pCmdqCtx = NULL;
    HalDispGetCmdqByCtx(pCtx, &pCmdqCtx);
    Mop_Reg_Base = (eMopId == E_HAL_DISP_MOPID_01) ? REG_DISP_MOPG_BK10_7F_L:
                                                     REG_DISP_MOPG_BK00_7F_L;

    HalDispUtilityW2BYTEMSKDirect(Mop_Reg_Base, bEn ? DISP_BIT9 : 0, DISP_BIT9, pCmdqCtx);
#endif
}
