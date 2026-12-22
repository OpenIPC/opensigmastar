#include "cam_os_wrapper.h"
#include "../../../common/inc/hal_scl_common_all.h"
#include "../../../../drv/scl/inc/scl_dbg.h"
#include "../../../common/inc/hal_scl_enum.h"
#include "../inc/hal_scl_st.h"
#include "../inc/hal_utility.h"
#include "../../../../drv/scl/inc/linux/drv_scl_os.h"

unsigned char MST_SRAM1_Main[][320] = {
    {
        0x08, 0x1f, 0x82, 0xc0, 0x00, 0x09, 0x1f, 0x72, 0xc0, 0x00, 0x0a, 0x1d, 0x52, 0xc0, 0x00, 0x0c,
        0x1d, 0x32, 0xc0, 0x00, 0x0d, 0x1d, 0x22, 0xc0, 0x00, 0x0e, 0x1d, 0x12, 0xc0, 0x00, 0x0f, 0x1b,
        0x12, 0x80, 0x00, 0x10, 0x1b, 0x22, 0x80, 0x00, 0x11, 0x19, 0x42, 0x80, 0x00, 0x12, 0x17, 0x62,
        0x80, 0x00, 0x13, 0x17, 0x72, 0x80, 0x00, 0x13, 0x15, 0x82, 0x80, 0x00, 0x14, 0x13, 0xa2, 0x80,
        0x00, 0x15, 0x11, 0xd2, 0x00, 0x00, 0x16, 0x0f, 0xf2, 0x00, 0x00, 0x16, 0x0d, 0x02, 0x01, 0x00,
        0x17, 0x0b, 0x22, 0x01, 0x00, 0x18, 0x09, 0x42, 0x01, 0x00, 0x18, 0x05, 0x62, 0x01, 0x00, 0x19,
        0x03, 0x92, 0x81, 0x80, 0x19, 0xff, 0xb1, 0x81, 0x80, 0x1a, 0xfd, 0xd1, 0x81, 0x80, 0x1a, 0xf9,
        0xf1, 0x81, 0x80, 0x1a, 0xf7, 0x11, 0x02, 0x81, 0x1b, 0xf3, 0x41, 0x02, 0x81, 0x1b, 0xef, 0x61,
        0x02, 0x81, 0x1b, 0xeb, 0x81, 0x02, 0x81, 0x1b, 0xe9, 0xa1, 0x82, 0x81, 0x1c, 0xe5, 0xd1, 0x82,
        0x81, 0x1c, 0xe1, 0xf1, 0x82, 0x81, 0x1c, 0xdd, 0x21, 0x03, 0x82, 0x1c, 0xd9, 0x41, 0x03, 0x82,
        0x1c, 0xd3, 0x71, 0x03, 0x82, 0x1c, 0xcf, 0xa1, 0x83, 0x82, 0x1c, 0xcb, 0xc1, 0x83, 0x82, 0x1c,
        0xc7, 0xf1, 0x03, 0x83, 0x1c, 0xc1, 0x21, 0x04, 0x83, 0x1c, 0xbd, 0x41, 0x04, 0x83, 0x1c, 0xb9,
        0x71, 0x84, 0x83, 0x1c, 0xb3, 0xa1, 0x84, 0x83, 0x1b, 0xaf, 0xc1, 0x04, 0x84, 0x1b, 0xa9, 0xf1,
        0x04, 0x84, 0x1b, 0xa5, 0x11, 0x05, 0x84, 0x1b, 0x9f, 0x51, 0x85, 0x84, 0x1b, 0x99, 0x81, 0x85,
        0x84, 0x1a, 0x95, 0xa1, 0x05, 0x85, 0x1a, 0x8f, 0xd1, 0x05, 0x85, 0x1a, 0x89, 0x11, 0x86, 0x85,
        0x1a, 0x85, 0x31, 0x86, 0x85, 0x19, 0x7f, 0x61, 0x06, 0x86, 0x19, 0x79, 0x91, 0x06, 0x86, 0x19,
        0x73, 0xd1, 0x86, 0x86, 0x18, 0x6d, 0xf1, 0x86, 0x86, 0x18, 0x67, 0x31, 0x07, 0x87, 0x17, 0x63,
        0x41, 0x07, 0x87, 0x17, 0x5d, 0x81, 0x87, 0x87, 0x17, 0x57, 0xb1, 0x87, 0x87, 0x16, 0x51, 0xe1,
        0x07, 0x88, 0x16, 0x4b, 0x11, 0x08, 0x88, 0x15, 0x45, 0x41, 0x88, 0x88, 0x15, 0x3f, 0x71, 0x88,
        0x88, 0x14, 0x39, 0xa1, 0x08, 0x89, 0x14, 0x33, 0xd1, 0x08, 0x89, 0x13, 0x2d, 0xf1, 0x08, 0x89,
    },
    {
        0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40,
        0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00,
        0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01,
        0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04,
        0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00,
        0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40,
        0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00,
        0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01,
        0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04,
        0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00,
        0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40,
        0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00,
        0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01,
        0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04,
        0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00,
        0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40,
        0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00,
        0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01,
        0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04,
        0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00, 0x40, 0x00, 0x01, 0x04, 0x00
    },
};
unsigned char MST_SRAM2_Main[][320] = {
    {
        0x3a, 0x18, 0xb1, 0x83, 0x80, 0x39, 0x18, 0xc1, 0x83, 0x80, 0x38, 0x18, 0xd1, 0x83, 0x80, 0x37,
        0x18, 0xe1, 0x83, 0x80, 0x37, 0x18, 0xd1, 0x03, 0x00, 0x36, 0x18, 0xe1, 0x03, 0x00, 0x35, 0x18,
        0xf1, 0x03, 0x00, 0x34, 0x18, 0x01, 0x04, 0x00, 0x33, 0x18, 0x11, 0x04, 0x00, 0x32, 0x18, 0x21,
        0x04, 0x00, 0x31, 0x18, 0x31, 0x04, 0x00, 0x31, 0x18, 0x31, 0x04, 0x00, 0x30, 0x16, 0x51, 0x04,
        0x00, 0x2f, 0x16, 0x61, 0x04, 0x00, 0x2e, 0x16, 0x71, 0x04, 0x00, 0x2d, 0x16, 0x81, 0x04, 0x00,
        0x2c, 0x16, 0x91, 0x04, 0x00, 0x2c, 0x14, 0xa1, 0x04, 0x00, 0x2b, 0x14, 0xb1, 0x04, 0x00, 0x2a,
        0x14, 0xb1, 0x84, 0x00, 0x29, 0x14, 0xc1, 0x84, 0x00, 0x29, 0x12, 0xd1, 0x84, 0x00, 0x28, 0x12,
        0xe1, 0x84, 0x00, 0x27, 0x12, 0xf1, 0x84, 0x00, 0x26, 0x12, 0x01, 0x85, 0x00, 0x25, 0x10, 0x21,
        0x85, 0x00, 0x25, 0x10, 0x11, 0x05, 0x01, 0x24, 0x10, 0x21, 0x05, 0x01, 0x23, 0x0e, 0x41, 0x05,
        0x01, 0x22, 0x0e, 0x51, 0x05, 0x01, 0x22, 0x0c, 0x61, 0x05, 0x01, 0x21, 0x0c, 0x61, 0x85, 0x01,
        0x20, 0x0c, 0x71, 0x85, 0x01, 0x20, 0x0a, 0x81, 0x85, 0x01, 0x1f, 0x0a, 0x91, 0x85, 0x01, 0x1e,
        0x08, 0xb1, 0x85, 0x01, 0x1e, 0x08, 0xa1, 0x05, 0x02, 0x1d, 0x06, 0xc1, 0x05, 0x02, 0x1c, 0x06,
        0xd1, 0x05, 0x02, 0x1c, 0x04, 0xe1, 0x05, 0x02, 0x1b, 0x04, 0xe1, 0x85, 0x02, 0x1a, 0x02, 0x01,
        0x86, 0x02, 0x1a, 0x02, 0x01, 0x86, 0x02, 0x19, 0x00, 0x11, 0x06, 0x03, 0x18, 0x00, 0x21, 0x06,
        0x03, 0x18, 0xfe, 0x30, 0x06, 0x03, 0x17, 0xfe, 0x40, 0x06, 0x03, 0x17, 0xfc, 0x40, 0x86, 0x03,
        0x16, 0xfa, 0x60, 0x86, 0x03, 0x15, 0xfa, 0x70, 0x86, 0x03, 0x15, 0xf8, 0x70, 0x06, 0x04, 0x14,
        0xf8, 0x80, 0x06, 0x04, 0x14, 0xf6, 0x80, 0x86, 0x04, 0x13, 0xf4, 0xa0, 0x86, 0x04, 0x13, 0xf4,
        0xa0, 0x86, 0x04, 0x12, 0xf2, 0xb0, 0x06, 0x05, 0x11, 0xf0, 0xd0, 0x06, 0x05, 0x11, 0xf0, 0xd0,
        0x06, 0x05, 0x10, 0xee, 0xe0, 0x86, 0x05, 0x10, 0xec, 0xf0, 0x86, 0x05, 0x0f, 0xea, 0x00, 0x07,
        0x06, 0x0f, 0xea, 0x00, 0x07, 0x06, 0x0e, 0xe8, 0x10, 0x87, 0x06, 0x0e, 0xe6, 0x20, 0x87, 0x06,
    },
    {
        0x3a, 0xac, 0x10, 0x84, 0x17, 0x3a, 0xac, 0x10, 0x84, 0x17, 0x3a, 0xac, 0x20, 0x04, 0x17, 0x3a,
        0xae, 0x10, 0x04, 0x17, 0x3a, 0xae, 0x30, 0x04, 0x16, 0x39, 0xb0, 0x30, 0x04, 0x16, 0x3a, 0xb0,
        0x20, 0x04, 0x16, 0x3a, 0xb0, 0x30, 0x84, 0x15, 0x39, 0xb0, 0x40, 0x84, 0x15, 0x39, 0xb2, 0x40,
        0x04, 0x15, 0x39, 0xb2, 0x40, 0x04, 0x15, 0x39, 0xb2, 0x40, 0x04, 0x15, 0x38, 0xb2, 0x60, 0x84,
        0x14, 0x38, 0xb2, 0x60, 0x84, 0x14, 0x38, 0xb2, 0x60, 0x84, 0x14, 0x38, 0xb2, 0x60, 0x84, 0x14,
        0x37, 0xb2, 0x70, 0x84, 0x14, 0x37, 0xb2, 0x70, 0x84, 0x14, 0x37, 0xb2, 0x70, 0x84, 0x14, 0x36,
        0xb2, 0x80, 0x84, 0x14, 0x36, 0xb2, 0x80, 0x84, 0x14, 0x36, 0xb2, 0x80, 0x84, 0x14, 0x36, 0xb2,
        0x80, 0x84, 0x14, 0x35, 0xb2, 0x90, 0x84, 0x14, 0x35, 0xb2, 0x80, 0x04, 0x15, 0x35, 0xb2, 0x80,
        0x04, 0x15, 0x34, 0xb2, 0x90, 0x04, 0x15, 0x34, 0xb2, 0x90, 0x04, 0x15, 0x34, 0xb2, 0x90, 0x04,
        0x15, 0x33, 0xb0, 0xb0, 0x04, 0x15, 0x33, 0xb0, 0xb0, 0x04, 0x15, 0x32, 0xb0, 0xc0, 0x04, 0x15,
        0x32, 0xb0, 0xb0, 0x84, 0x15, 0x32, 0xb0, 0xb0, 0x84, 0x15, 0x31, 0xb0, 0xc0, 0x84, 0x15, 0x31,
        0xb0, 0xc0, 0x84, 0x15, 0x31, 0xb0, 0xb0, 0x04, 0x16, 0x30, 0xae, 0xd0, 0x04, 0x16, 0x30, 0xae,
        0xd0, 0x04, 0x16, 0x2f, 0xae, 0xe0, 0x04, 0x16, 0x2f, 0xae, 0xd0, 0x84, 0x16, 0x2f, 0xae, 0xd0,
        0x84, 0x16, 0x2f, 0xae, 0xd0, 0x84, 0x16, 0x2e, 0xac, 0xf0, 0x84, 0x16, 0x2e, 0xac, 0xf0, 0x84,
        0x16, 0x2d, 0xac, 0xf0, 0x04, 0x17, 0x2d, 0xac, 0xf0, 0x04, 0x17, 0x2d, 0xac, 0xe0, 0x84, 0x17,
        0x2c, 0xac, 0xf0, 0x84, 0x17, 0x2c, 0xaa, 0x00, 0x85, 0x17, 0x2b, 0xaa, 0x10, 0x85, 0x17, 0x2b,
        0xaa, 0x00, 0x05, 0x18, 0x2b, 0xaa, 0x00, 0x05, 0x18, 0x2b, 0xaa, 0x00, 0x05, 0x18, 0x2a, 0xa8,
        0x10, 0x85, 0x18, 0x2a, 0xa8, 0x10, 0x85, 0x18, 0x29, 0xa8, 0x20, 0x85, 0x18, 0x29, 0xa8, 0x10,
        0x05, 0x19, 0x29, 0xa8, 0x10, 0x05, 0x19, 0x28, 0xa6, 0x30, 0x05, 0x19, 0x28, 0xa6, 0x30, 0x05,
        0x19, 0x28, 0xa6, 0x20, 0x85, 0x19, 0x27, 0xa6, 0x30, 0x85, 0x19, 0x27, 0xa4, 0x30, 0x05, 0x1a,
    },
};

unsigned char MST_SRAM_LPF[4][5] = {
    {0x40, 0x00, 0x01, 0x04, 0x00},
    {0x38, 0x20, 0x81, 0x03, 0x00},
    {0x30, 0x40, 0x01, 0x03, 0x00},
    {0x20, 0x80, 0x01, 0x02, 0x00},
};

extern unsigned short gbHvspLpfSetting;

#define HAL_SCL_DBG_LV_HVSP()   (gbDbgMessageLv[8] & 0x80)
#define HAL_SCL_DBG_LV_FLIP()   (gbDbgMessageLv[8] & 0x04)

#define HAL_SCL_DBG(_lv, _fmt, _args...)                   \
    do                                                     \
    {                                                      \
        if (_lv)                                           \
        {                                                  \
            if (gbDbgMessageLv[6])                         \
            {                                              \
                CamOsPrintf(KERN_WARNING _fmt, ##_args);   \
            }                                              \
            else                                           \
            {                                              \
                CamOsPrintf(KERN_DEBUG _fmt, ##_args);     \
            }                                              \
        }                                                  \
    } while (0)

#define HAL_SCL_INFO(_fmt, _args...) CamOsPrintf(KERN_DEBUG _fmt, ##_args)
#define HAL_SCL_ERR(_fmt, _args...)  CamOsPrintf(KERN_WARNING "\x1b[1;31m" _fmt "\x1b[m", ##_args)

#define HAL_SCL_LOCK_RETRY  0x10000

typedef struct
{
    void *pCtx;
    HalVpeDmaPort_e enPortId;
    unsigned int u32Val1;
    unsigned int u32Val2;
} HalSetHwConfig_t;

typedef struct
{
    unsigned int u32ClkSpeed;
    unsigned int u32ClkIdx;
} HalSclClk_t;

extern void *gpvHvspFilterTbl[12];

static inline void _HalSclSetBindMux(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclSetBindRotMux(HalSetHwConfig_t *pstHwCfg, HalSclWriteRegModeType_e enType);
static inline void _HalSclHvspSetCropConfig(HalSclHandlerConfig_t *pCtx, HalSetSizeConfig_t *pstSizeCfg);
void _HalSclHvspSetBypassEn(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetScalingVeEn(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetScalingVeFactor(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetScalingHoEn(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetScalingHoFacotr(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetModeYHo(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetModeYVe(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetModeCHo(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetModeCVe(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetHspFixFilterY(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetVspFixFilterY(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetHspCoringEnC(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetHspCoringEnY(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetVspCoringEnC(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetVspCoringEnY(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetHorizotnalScalingConfig(HalSetHwConfig_t *pstHwCfg, unsigned int u32Ratio);
static inline void _HalSclHvspSetVerticalScalingConfig(HalSetHwConfig_t *pstHwCfg, unsigned int u32Ratio);
static inline void _HalSclHvspSetHVSPInputSize(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetHVSPOutputSize(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetDdaHorizotnalScalingConfig(HalSetHwConfig_t *pstHwCfg, unsigned int u32Ratio);
static inline void _HalSclHvspSetDdaVerticalScalingConfig(HalSetHwConfig_t *pstHwCfg, unsigned int u32Ratio);
static inline void _HalSclHvspSetDdaInputSize(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetDdaOutputSize(HalSetHwConfig_t *pstHwCfg);
static inline unsigned int _HalSclHvspGetQpHistogram(HalVpeDmaPort_e enHalPortId);
short unsigned int _HalSclHvspGetSramDumpVal(HalSclHvspSramDumpType_e enDump, unsigned int u32Sram, short unsigned int u16tcount);
static inline void _HalSclHvspFreeSramDumpBuffer(HalSclHvspSramDumpType_e enDump);
static inline HalSclCtxCMDBufType_e _HalSclHvspSRAMGetType(unsigned int u32Sram, HalSclHvspSramDumpType_e enDump);
static void _HalSclHvspSRAMDumpHVSP(unsigned int u32Sram, unsigned int u32Reg, HalSclHvspSramDumpType_e enDump, HalSclHandlerConfig_t *pCtx);
static inline void _HalSclHvspSetTestPatMux(HalSetHwConfig_t *pstHwCfg);
static void _HalSclHvspSetPatTgEn(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetTestPatSize(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetPatTgVsyncSt(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetPatTgVsyncEnd(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetPatTgVfdeSt(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetPatTgVfdeEnd(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetPatTgVdeSt(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetPatTgVdeEnd(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetPatTgVtt(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetPatTgHsyncSt(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetPatTgHsyncEnd(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetPatTgHfdeSt(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetPatTgHfdeEnd(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetPatTgHdeSt(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetPatTgHdeEnd(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHvspSetPatTgHtt(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetReqLen(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetReqLenC(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetMaxLength(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetReqTh(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetReqThC(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclDmaSetFrameDoneIntDependOnTrigSync(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclDmaSetOneTrigModeRefVsync(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclDmaSetOneTrigModeEn(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclDmaSetWDMATrigger(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclDmaSetRDMATrigger(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclDmaSetRotTrigger(HalSetHwConfig_t *pstHwCfg);
void _HalSclDmaSetRDMASWReset(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclDmaSetDoubleBufHwAuto(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclDmaSetHandshakeForceAuto(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetHandshakeForce(HalSetHwConfig_t *pstHwCfg, HalSclWriteRegModeType_e u16RegWriteMode);
static void _HalSclDmaSetCheckFrmEndSignal(HalSetHwConfig_t *pstHwCfg, HalSclWriteRegModeType_e u16RegWriteMode);
static void _HalSclDmaSetRDMAEn(HalSetHwConfig_t *pstHwCfg, HalSclWriteRegModeType_e u16RegWriteMode);
static void _HalSclSetPortClkEn(HalSetHwConfig_t *pstHwCfg, HalSclWriteRegModeType_e u16RegWriteMode);
static inline void _HalSclSetRotClkEn(HalSetHwConfig_t *pstHwCfg, HalSclWriteRegModeType_e u16RegWriteMode);
static void _HalSclDmaSetWDMAEn(HalSetHwConfig_t *pstHwCfg, HalSclWriteRegModeType_e u16RegWriteMode);
static void _HalSclDmaSetIMIEn(HalSetHwConfig_t *pstHwCfg, HalSclWriteRegModeType_e u16RegWriteMode);
static inline void _HalSclDmaSetCscY2RMatrix(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclDmaSetCscY2RMode(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetCscY2RPortEn(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclDmaSetRdmaCscY2RMatrix(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetRdmaCscY2RPortEn(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclDmaSetBufferConfig(HalSetHwConfig_t *pstHwCfg, HalSetProcessConfig_t *pstBufCfg);
static inline void _HalSclDmaSetJpdHandShakeConfig(HalSetHwConfig_t *pstHwCfg, HalSetProcessConfig_t *pstBufCfg);
static inline void _HalSclDmaSetJpeHandShakeConfig(HalSetHwConfig_t *pstHwCfg, HalSetProcessConfig_t *pstBufCfg);
static inline void _HalSclDmaSetVencHandShakeConfig(HalSetHwConfig_t *pstHwCfg, HalSetProcessConfig_t *pstBufCfg);
static inline void _HalSclDmaSetRdmaConfig(HalSetHwConfig_t *pstHwCfg, HalSetDmaConfig_t *pstDmaCfg);
static inline void _HalSclDmaSetWdmaConfig(HalSetHwConfig_t *pstHwCfg, HalSetDmaConfig_t *pstDmaCfg);
static inline void _HalSclDmaSetRot(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetMirror(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclDmaSetFlip(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclDmaSetSize(HalSetHwConfig_t *pstHwCfg, HalSetSizeConfig_t *pstSizeCfg);
static inline unsigned char _HalSclDmaSetOutputMatchline(HalSetHwConfig_t *pstHwCfg, HalSetDmaConfig_t *pstDmaCfg);
static inline void _HalSclDmaSetRegenVSyncStartPoint(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclDmaSetRegenVSyncMode(HalSetHwConfig_t *pstHwCfg);
static inline void _HalSclHwInitDma(HalSclHandlerConfig_t *pCtx);
static inline void _HalSclHwSetDmaBind(HalSclHandlerConfig_t *pCtx);
void HalSclHwSetHvspSRAMTbl(unsigned int u32Sram, HalSclHandlerConfig_t *pCtx);
static inline void _HalSclHwSetHvspSRAMDump(HalSclHvspSramDumpType_e enDump, unsigned int u32Sram, HalSclHandlerConfig_t *pCtx);
static inline unsigned int _HalSclHvspGetFilter(unsigned int u32Ratio, unsigned char u8UseLPF);
static void _HalSclHvspSetFilterDynamic(HalSetHwConfig_t *pstHwCfg, unsigned char u8UseLPF);
static inline void _HalSclHwSetHvspConfig(HalSetHwConfig_t *pstHwCfg, HalSetSizeConfig_t *pstSizeCfg);
static inline void _HalSclHvspSetDdaConfig(HalSetHwConfig_t *pstHwCfg, HalSetSizeConfig_t *pstSizeCfg);
static void _HalSclHwSetPatGen(HalSetHwConfig_t *pstHwCfg, HalSetInputConfig_t *pstInputCfg);
static inline void _HalSclHwRegFlipWriteDummyBeforeFire(HalSclHandlerConfig_t *pCtx);
static inline void _HalSclHwRegFlipOpenCmdqIntMsk(HalSclHandlerConfig_t *pCtx);
static inline void _HalSclHwRegFlipWaitDoneEvent(HalSclHandlerConfig_t *pCtx);
static inline void _HalSclHwRegFlipThenWaitDoneGet(HalSclHandlerConfig_t *pCtx);
static inline void _HalSclHwRegFlipSetDoneDummy(HalSclHandlerConfig_t *pCtx);
static inline short unsigned int _HalSclHwCalPollingTime(HalSclHandlerConfig_t *pCtx);
static inline void _HalSclHwSetDelayToFlipNextFrame(HalSclHandlerConfig_t *pCtx);
static inline void _HalSclHwUpdateHvspTbl(HalSclHandlerConfig_t *pCtx, HalSetRegFilpConfig_t *pstRegFlipCfg);
void HalSclHwSetFclk1Clock(unsigned int u32Clk);
unsigned int HalSclHwGetDefaultFclk1Clock(unsigned int u32IsOD, unsigned int *pu32DefClkIdx);
unsigned int HalSclHwGetFclk1ClockRateByIdx(unsigned int u32Idx);
unsigned int HalSclHwGetSupportFclk1ClockNum(void);
void HalSclHwShowAllFclk1Clock(void);
inline unsigned char HalSclHwSetJpeLock(HalSclHandlerConfig_t *pCtx, HalVpeDmaPort_e enPortId, unsigned char u8bLock);
inline unsigned char HalSclHwGetJpeLock(MhalSclHandleConfig_t *pvSclMhalCtx, HalVpeDmaPort_e enPortId);
unsigned char HalSclHwSetJpdLock(HalSclHandlerConfig_t *pCtx, unsigned char u8bLock);
unsigned char HalSclHwGetJpdLock(MhalSclHandleConfig_t *pvSclMhalCtx);
inline unsigned char HalSclHwSetVencLock(HalSclHandlerConfig_t *pCtx, HalVpeDmaPort_e enPortId, unsigned char u8bLock);
inline unsigned char HalSclHwGetVencLock(MhalSclHandleConfig_t *pvSclMhalCtx, HalVpeDmaPort_e enPortId);
void HalSclHwInit(void);
void _HalSclSetSwReset(HalSclInputPortMode_e enMode, unsigned char bTotalReset);
void HalSclForceCmdqIrq(HalSclHandlerConfig_t *pCtx, HalSclCmdqForceType_e eType);
void HalSclHwDeInit(void);
void HalSclHwChanOpen(HalSclHandlerConfig_t *pCtx);
void HalSclHwClose(HalSclHandlerConfig_t *pCtx);
void HalSclHwGetQpHistogram(HalSclHandlerConfig_t *pCtx, HalSetQpHistogramConfig_t *pstQpCfg);
void HalSclHwSetInputConfig(HalSclHandlerConfig_t *pCtx, HalSetInputConfig_t *pstInputCfg);
void HalSclHwSetPatGenConfig(HalSclHandlerConfig_t *pCtx, HalSetInputConfig_t *pstInputCfg);
void HalSclLpfFilterInit(void)
{
    unsigned int i;

    if (gbHvspLpfSetting >= 1 && gbHvspLpfSetting <= 3)
    {
        for (i = 0; i < 320; i++)
        {
            MST_SRAM1_Main[1][i] = MST_SRAM_LPF[gbHvspLpfSetting][i % 5];
        }
    }
}

void HalSclHwSetSizeConfig(HalSclHandlerConfig_t *pCtx, HalSetSizeConfig_t *pstSizeCfg);
void HalSclHwSetDmaRot(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg);
void HalSclHwSetDmaMirror(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg);
void HalSclHwSetDmaFlip(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg);
void HalSclHwSetDmaConfig(HalSclHandlerConfig_t *pCtx, HalSetDmaConfig_t *pstDmaCfg);
void HalSclHwSetDmaBufConfig(HalSclHandlerConfig_t *pCtx, HalSetProcessConfig_t *pstProcessCfg);
void HalSclHwRegFlip(HalSclHandlerConfig_t *pCtx, HalSetRegFilpConfig_t *pstRegFlipCfg);
void HalSclHwWaitDone(HalSclHandlerConfig_t *pCtx, HalSclWaitDoneType_e enWait);
unsigned int HalSclClkGetCID(unsigned char u8ClkNum);
void HalSclHwSwReset(HalSetSwResetConfig_t *pstReset);

static HalSclClk_t m_stSclClkOptionTbl[8] =
{
    {480000000, 0},
    {432000000, 1},
    {384000000, 2},
    {320000000, 3},
    {288000000, 4},
    {240000000, 5},
    {172800000, 6},
    {123400000, 7},
};

unsigned int gbSram[12] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};

unsigned char gbHvspSramInit;

unsigned char gbForceSram[12];

unsigned char gbForceUp[12];

unsigned char gbFunc[14] = {1, 1, 1, 0, 0, 1, 1, 2, 1, 2, 1, 0, 0, 0};

static inline void _HalSclSetBindMux(HalSetHwConfig_t *pstHwCfg)
{
    short unsigned int u16RegValueWrite;
    HalSclHandlerConfig_t *pCtx = pstHwCfg->pCtx;
    HalSclHwCtxConfig_t *psthalCtx = pCtx ? pCtx->pvSclHalHwCtx : NULL;
    MhalSclHandleConfig_t *pstMhalCtx = pCtx ? pCtx->pvSclMhalCtx : NULL;
    HalVpeDmaPort_e enPortId;
    HalSclInputPortMode_e eInMode = pstMhalCtx ? pstMhalCtx->eInMode : E_HAL_SCL_INPUT_MODE_ISP;

    for (enPortId = E_HAL_SCL_OUTPUT_PORT0; enPortId < E_HAL_SCL_OUTPUT_PORT_NUM; enPortId++)
    {
        if (psthalCtx->stPortCfg[enPortId].bBind)
        {
            if (eInMode == E_HAL_SCL_INPUT_MODE_ISP)
            {
                u16RegValueWrite = 0;
            }
            else if (eInMode == E_HAL_SCL_INPUT_MODE_VIF)
            {
                u16RegValueWrite = 0x1 << (enPortId * 2);
            }
            else if (eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
            {
                u16RegValueWrite = 0x2 << (enPortId * 2);
            }
            else if (eInMode == E_HAL_SCL_INPUT_MODE_DIP || eInMode == E_HAL_SCL_INPUT_MODE_ROT)
            {
                u16RegValueWrite = 0x3 << (enPortId * 2);
            }
            else
            {
                u16RegValueWrite = 0;
            }
            HAL_SCL_INFO("[%s] [%s @ %d] Port [%d] Reg:[%hx]\n", "HAL_SCL", __FUNCTION__, 479, enPortId, u16RegValueWrite);
            HalUtilityW2BYTEMSK(0x12100C, u16RegValueWrite, 0x3 << (enPortId * 2), pCtx);
        }
    }
}

static inline void _HalSclSetBindRotMux(HalSetHwConfig_t *pstHwCfg, HalSclWriteRegModeType_e enType)
{
    short unsigned int u16RegValueWrite;
    HalSclHandlerConfig_t *pCtx = pstHwCfg->pCtx;
    MhalSclHandleConfig_t *pstMhalCtx = pCtx ? pCtx->pvSclMhalCtx : NULL;
    HalVpeDmaPort_e enPortId = E_HAL_SCL_OUTPUT_PORT0;
    HalSclInputPortMode_e eInMode = pstMhalCtx ? pstMhalCtx->eInMode : E_HAL_SCL_INPUT_MODE_ISP;

    if (eInMode == E_HAL_SCL_INPUT_MODE_ROT || enType == E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU)
    {
        u16RegValueWrite = pstHwCfg->u32Val1 ? 0x8000 : 0;
        HalUtilityW2BYTEMSKByType(0x12100C, u16RegValueWrite, 0x8000, pCtx, enType);
        HAL_SCL_DBG(HAL_SCL_DBG_LV_HVSP(), "[%s] [%s @ %d] Port [%d] Reg:[%hx]\n", "HAL_SCL", __FUNCTION__, 500, enPortId, u16RegValueWrite);
    }
}

static inline void _HalSclHvspSetCropConfig(HalSclHandlerConfig_t *pCtx, HalSetSizeConfig_t *pstSizeCfg)
{
    unsigned int u32RegIdx;
    HalVpeDmaPort_e enPortId = pstSizeCfg->pstInQ->enPortId;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x121420 + u32RegIdx, pstSizeCfg->stPreCropCfg.bCropEn ? 1 : 0, 0x1, pCtx);
    HalUtilityW2BYTEMSK(0x121422 + u32RegIdx, pstSizeCfg->stSrcSizeCfg.u16Width, 0xFFFF, pCtx);
    HalUtilityW2BYTEMSK(0x121424 + u32RegIdx, pstSizeCfg->stSrcSizeCfg.u16Height, 0xFFFF, pCtx);
    HalUtilityW2BYTEMSK(0x121426 + u32RegIdx, pstSizeCfg->stPreCropCfg.stCropWin.u16X, 0xFFFF, pCtx);
    HalUtilityW2BYTEMSK(0x121428 + u32RegIdx, pstSizeCfg->stPreCropCfg.stCropWin.u16Width, 0xFFFF, pCtx);
    HalUtilityW2BYTEMSK(0x12142A + u32RegIdx, pstSizeCfg->stPreCropCfg.stCropWin.u16Y, 0xFFFF, pCtx);
    HalUtilityW2BYTEMSK(0x12142C + u32RegIdx, pstSizeCfg->stPreCropCfg.stCropWin.u16Height, 0xFFFF, pCtx);
}

void _HalSclHvspSetBypassEn(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x121A10 + u32RegIdx, pstHwCfg->u32Val1 ? 0x8000 : 0, 0x8000, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetScalingVeEn(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x121A14 + u32RegIdx, pstHwCfg->u32Val1 ? 0x100 : 0, 0x100, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetScalingVeFactor(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    if (pstHwCfg->u32Val2 && (pstHwCfg->u32Val1 + (((pstHwCfg->u32Val1 >> 1) - 0x80000) & 0xFFFFFF)) >= 0xFFFFFF)
    {
        HAL_SCL_ERR("[%s] [%s @ %d] Scale Ratio [0x%x] Overflow\n", "HAL_SCL", __FUNCTION__, 596, pstHwCfg->u32Val1);
    }
    HalUtilityW2BYTEMSK(0x121A12 + u32RegIdx, pstHwCfg->u32Val1 & 0xFFFF, 0xFFFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121A14 + u32RegIdx, (pstHwCfg->u32Val1 >> 16) & 0xFF, 0xFF, pstHwCfg->pCtx);
    if ((((pstHwCfg->u32Val1 >> 1) - 0x80000) & 0xFF000000) || pstHwCfg->u32Val1 == 0)
    {
        HalUtilityW2BYTEMSK(0x121A06 + u32RegIdx, 0, 0xFFFF, pstHwCfg->pCtx);
        HalUtilityW2BYTEMSK(0x121A08 + u32RegIdx, 0, 0xFF, pstHwCfg->pCtx);
    }
    else
    {
        HalUtilityW2BYTEMSK(0x121A06 + u32RegIdx, ((pstHwCfg->u32Val1 >> 1) - 0x80000) & 0xFFFF, 0xFFFF, pstHwCfg->pCtx);
        HalUtilityW2BYTEMSK(0x121A08 + u32RegIdx, (((pstHwCfg->u32Val1 >> 1) - 0x80000) >> 16) & 0xFF, 0xFF, pstHwCfg->pCtx);
    }
}

static inline void _HalSclHvspSetScalingHoEn(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x121A10 + u32RegIdx, pstHwCfg->u32Val1 ? 0x100 : 0, 0x100, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetScalingHoFacotr(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    if (pstHwCfg->u32Val2 && (pstHwCfg->u32Val1 + (((pstHwCfg->u32Val1 >> 1) - 0x80000) & 0xFFFFFF)) >= 0xFFFFFF)
    {
        HAL_SCL_ERR("[%s] [%s @ %d] Scale Ratio [0x%x] Overflow\n", "HAL_SCL", __FUNCTION__, 652, pstHwCfg->u32Val1);
    }
    HalUtilityW2BYTEMSK(0x121A0E + u32RegIdx, pstHwCfg->u32Val1 & 0xFFFF, 0xFFFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121A10 + u32RegIdx, (pstHwCfg->u32Val1 >> 16) & 0xFF, 0xFF, pstHwCfg->pCtx);
    if ((((pstHwCfg->u32Val1 >> 1) - 0x80000) & 0xFF000000) || pstHwCfg->u32Val1 == 0)
    {
        HalUtilityW2BYTEMSK(0x121A02 + u32RegIdx, 0, 0xFFFF, pstHwCfg->pCtx);
        HalUtilityW2BYTEMSK(0x121A04 + u32RegIdx, 0, 0xFF, pstHwCfg->pCtx);
    }
    else
    {
        HalUtilityW2BYTEMSK(0x121A02 + u32RegIdx, ((pstHwCfg->u32Val1 >> 1) - 0x80000) & 0xFFFF, 0xFFFF, pstHwCfg->pCtx);
        HalUtilityW2BYTEMSK(0x121A04 + u32RegIdx, (((pstHwCfg->u32Val1 >> 1) - 0x80000) >> 16) & 0xFF, 0xFF, pstHwCfg->pCtx);
    }
}

static inline void _HalSclHvspSetModeYHo(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x121A16 + u32RegIdx, pstHwCfg->u32Val1 ? 0x1 : 0, 0x1, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121A16 + u32RegIdx,
                        pstHwCfg->u32Val1 ? ((pstHwCfg->u32Val2 == E_HAL_SCL_FILTER_BILINEAR) ? 0 : 0x40) : 0, 0x40,
                        pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121A16 + u32RegIdx, 0, 0x80, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetModeYVe(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x121A16 + u32RegIdx, pstHwCfg->u32Val1 ? 0x100 : 0, 0x100, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121A16 + u32RegIdx,
                        pstHwCfg->u32Val1 ? ((pstHwCfg->u32Val2 == E_HAL_SCL_FILTER_BILINEAR) ? 0 : 0x4000) : 0, 0x4000,
                        pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121A16 + u32RegIdx, 0, 0x8000, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetModeCHo(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x121A16 + u32RegIdx, pstHwCfg->u32Val1 ? 0x2 : 0, 0xE, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121A16 + u32RegIdx, 0, 0x10, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121A16 + u32RegIdx, 0, 0x20, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetModeCVe(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x121A16 + u32RegIdx, pstHwCfg->u32Val1 ? 0x200 : 0, 0x600, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121A16 + u32RegIdx, 0, 0x1000, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121A16 + u32RegIdx, 0, 0x2000, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetHspFixFilterY(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x121A18 + u32RegIdx, (pstHwCfg->u32Val2 > 0x155555) ? 0x40 : 0, 0x40, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121A18 + u32RegIdx, pstHwCfg->u32Val1 ? 0x80 : 0, 0x80, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetVspFixFilterY(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x121A18 + u32RegIdx, (pstHwCfg->u32Val2 > 0x155555) ? 0x4000 : 0, 0x4000, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121A18 + u32RegIdx, pstHwCfg->u32Val1 ? 0x8000 : 0, 0x8000, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetHspCoringEnC(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x121A18 + u32RegIdx, pstHwCfg->u32Val1 ? 0x100 : 0, 0x100, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetHspCoringEnY(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x121A18 + u32RegIdx, pstHwCfg->u32Val1 ? 0x200 : 0, 0x200, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetVspCoringEnC(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x121A18 + u32RegIdx, pstHwCfg->u32Val1 ? 0x400 : 0, 0x400, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetVspCoringEnY(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x121A18 + u32RegIdx, pstHwCfg->u32Val1 ? 0x800 : 0, 0x800, pstHwCfg->pCtx);
}

static inline unsigned char _HalSclHvspGetEnFixedFilter(HalSetHwConfig_t *pstHwCfg, unsigned int u32Ratio)
{
    if (gbForceSram[pstHwCfg->enPortId])
    {
        if (gbForceUp[pstHwCfg->enPortId])
        {
            return (u32Ratio > 0x100000) ? 1 : 0;
        }
        return (u32Ratio < 0x100000) ? 1 : 0;
    }
    return (pstHwCfg->u32Val2 != E_HAL_SCL_FILTER_SELFDEFINED && u32Ratio >= 0xCCCCC && u32Ratio <= 0x12D2D2 && u32Ratio != 0x100000) ? 1 : 0;
}

static inline unsigned char _HalSclGetEnScaling(HalSetHwConfig_t *pstHwCfg, HalSetSizeConfig_t *pstSizeCfg, unsigned char u8bH)
{
    unsigned int u32Ratio = u8bH ? pstSizeCfg->u32HspRatio : pstSizeCfg->u32VspRatio;
    unsigned char u8UseLpf = u8bH ? pstSizeCfg->bUseHLpf : pstSizeCfg->bUseVLpf;

    if (pstSizeCfg->stFilterCfg.enType >= E_HAL_SCL_FILTER_BICUBIC || u32Ratio || u8UseLpf)
    {
        return 1;
    }
    return gbForceSram[pstHwCfg->enPortId] ? 1 : 0;
}

static inline void _HalSclHvspSetHorizotnalScalingConfig(HalSetHwConfig_t *pstHwCfg, unsigned int u32Ratio)
{
    if (u32Ratio <= 0x80000 && pstHwCfg->u32Val2 == E_HAL_SCL_FILTER_AUTO)
    {
        if (gbForceSram[pstHwCfg->enPortId])
        {
            pstHwCfg->u32Val2 = (gbForceUp[pstHwCfg->enPortId] == 1) ? E_HAL_SCL_FILTER_AUTO : E_HAL_SCL_FILTER_BILINEAR;
        }
        else
        {
            pstHwCfg->u32Val2 = E_HAL_SCL_FILTER_BILINEAR;
        }
    }
    _HalSclHvspSetModeYHo(pstHwCfg);
    _HalSclHvspSetModeCHo(pstHwCfg);
    _HalSclHvspSetHspCoringEnC(pstHwCfg);
    _HalSclHvspSetHspCoringEnY(pstHwCfg);
    pstHwCfg->u32Val1 = _HalSclHvspGetEnFixedFilter(pstHwCfg, u32Ratio);
    pstHwCfg->u32Val2 = 0;
    _HalSclHvspSetHspFixFilterY(pstHwCfg);
    pstHwCfg->u32Val1 = u32Ratio;
    pstHwCfg->u32Val2 = (u32Ratio > 0x100000) ? 1 : 0;
    _HalSclHvspSetScalingHoFacotr(pstHwCfg);
}

static inline void _HalSclHvspSetVerticalScalingConfig(HalSetHwConfig_t *pstHwCfg, unsigned int u32Ratio)
{
    if (u32Ratio <= 0x80000 && pstHwCfg->u32Val2 == E_HAL_SCL_FILTER_AUTO)
    {
        if (gbForceSram[pstHwCfg->enPortId])
        {
            pstHwCfg->u32Val2 = (gbForceUp[pstHwCfg->enPortId] == 1) ? E_HAL_SCL_FILTER_AUTO : E_HAL_SCL_FILTER_BILINEAR;
        }
        else
        {
            pstHwCfg->u32Val2 = E_HAL_SCL_FILTER_BILINEAR;
        }
    }
    _HalSclHvspSetModeYVe(pstHwCfg);
    _HalSclHvspSetModeCVe(pstHwCfg);
    _HalSclHvspSetVspCoringEnC(pstHwCfg);
    _HalSclHvspSetVspCoringEnY(pstHwCfg);
    pstHwCfg->u32Val1 = _HalSclHvspGetEnFixedFilter(pstHwCfg, u32Ratio);
    pstHwCfg->u32Val2 = 0;
    _HalSclHvspSetVspFixFilterY(pstHwCfg);
    pstHwCfg->u32Val1 = u32Ratio;
    pstHwCfg->u32Val2 = (u32Ratio > 0x100000) ? 1 : 0;
    _HalSclHvspSetScalingVeFactor(pstHwCfg);
}

static inline void _HalSclHvspSetHVSPInputSize(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;
    unsigned int u32linebuffer;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    if (enPortId <= E_HAL_SCL_OUTPUT_PORT1)
    {
        u32linebuffer = 4096;
    }
    else if (enPortId == E_HAL_SCL_OUTPUT_PORT5)
    {
        u32linebuffer = 2048;
    }
    else
    {
        u32linebuffer = 1920;
    }
    HalUtilityW2BYTEMSK(0x121A16 + u32RegIdx, (pstHwCfg->u32Val1 > u32linebuffer) ? 0x800 : 0, 0x800, pstHwCfg->pCtx);
    if (pstHwCfg->u32Val1 > u32linebuffer)
    {
        HalUtilityW2BYTEMSK(0x121A16 + u32RegIdx, 0, 0x4000, pstHwCfg->pCtx);
    }
    HalUtilityW2BYTEMSK(0x121A40 + u32RegIdx, pstHwCfg->u32Val1, 0xFFFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121A42 + u32RegIdx, pstHwCfg->u32Val2, 0xFFFF, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetHVSPOutputSize(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x121A44 + u32RegIdx, pstHwCfg->u32Val1, 0xFFFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121A46 + u32RegIdx, pstHwCfg->u32Val2, 0xFFFF, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetDdaHorizotnalScalingConfig(HalSetHwConfig_t *pstHwCfg, unsigned int u32Ratio)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x121AC0 + u32RegIdx, pstHwCfg->u32Val1 ? 0x8000 : 0, 0x8000, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121AC0 + u32RegIdx, u32Ratio, 0x1FFF, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetDdaVerticalScalingConfig(HalSetHwConfig_t *pstHwCfg, unsigned int u32Ratio)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x121AC2 + u32RegIdx, pstHwCfg->u32Val1 ? 0x8000 : 0, 0x8000, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121AC2 + u32RegIdx, u32Ratio, 0x1FFF, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetDdaInputSize(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x121AC4 + u32RegIdx, pstHwCfg->u32Val1, 0xFFFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121AC6 + u32RegIdx, pstHwCfg->u32Val2, 0xFFFF, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetDdaOutputSize(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x121AC8 + u32RegIdx, pstHwCfg->u32Val1, 0xFFFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121ACA + u32RegIdx, pstHwCfg->u32Val2, 0xFFFF, pstHwCfg->pCtx);
}

static inline unsigned int _HalSclHvspGetQpHistogram(HalVpeDmaPort_e enHalPortId)
{
    unsigned int u32RegIdx;

    if (enHalPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return 0;
    }
    u32RegIdx = enHalPortId * 0x100;
    return HalUtilityR4BYTEDirect(0x121AA4 + u32RegIdx);
}

short unsigned int _HalSclHvspGetSramDumpVal(HalSclHvspSramDumpType_e enDump, unsigned int u32Sram, short unsigned int u16tcount)
{
    short unsigned int u16tvalue;
    unsigned char u8SramTbl;

    if (gbForceSram[enDump] && gpvHvspFilterTbl[enDump])
    {
        u16tvalue = ((unsigned char *)gpvHvspFilterTbl[enDump])[u16tcount];
    }
    else
    {
        u8SramTbl = (u32Sram & 0xFF) >> 4;
        if (u32Sram & 0x1)
        {
            u16tvalue = MST_SRAM1_Main[u8SramTbl][u16tcount];
        }
        else
        {
            u16tvalue = MST_SRAM2_Main[u8SramTbl][u16tcount];
        }
    }
    return u16tvalue;
}

static inline void _HalSclHvspFreeSramDumpBuffer(HalSclHvspSramDumpType_e enDump)
{
    if (gbForceSram[enDump] && gpvHvspFilterTbl[enDump])
    {
        CamOsMemRelease(gpvHvspFilterTbl[enDump]);
        gpvHvspFilterTbl[enDump] = NULL;
    }
}

static inline HalSclCtxCMDBufType_e _HalSclHvspSRAMGetType(unsigned int u32Sram, HalSclHvspSramDumpType_e enDump)
{
    HalSclCtxCMDBufType_e enType;

    switch (u32Sram)
    {
        case 0x00:
            enType = E_HAL_SCL_CTX_CMDBUF_HVSPSRAM_DOWN_0_V;
            break;
        case 0x01:
            enType = E_HAL_SCL_CTX_CMDBUF_HVSPSRAM_UP_0_V;
            break;
        case 0x10:
            enType = E_HAL_SCL_CTX_CMDBUF_HVSPSRAM_DOWN_1_V;
            break;
        case 0x11:
            enType = E_HAL_SCL_CTX_CMDBUF_HVSPSRAM_UP_1_V;
            break;
        default:
            enType = E_HAL_SCL_CTX_CMDBUF_NUM;
            break;
    }
    if (enDump >= E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H)
    {
        enType = enType + (E_HAL_SCL_CTX_CMDBUF_HVSPSRAM_UP_0_H - E_HAL_SCL_CTX_CMDBUF_HVSPSRAM_UP_0_V);
    }
    return enType;
}

static void _HalSclHvspSRAMDumpHVSP(unsigned int u32Sram, unsigned int u32Reg, HalSclHvspSramDumpType_e enDump, HalSclHandlerConfig_t *pCtx)
{
    short unsigned int u16Addr;
    short unsigned int u16tvalue;
    short unsigned int u16tcount;
    short unsigned int u16AddrReal;
    HalSclCtxCMDBufType_e enType;

    u16AddrReal = (enDump < E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H) ? 0 : 64;
    enType = _HalSclHvspSRAMGetType(u32Sram, enDump);
    HalUtilityW2BYTETbl(u32Reg, 0x1, 0x1, pCtx, enType);
    for (u16Addr = 0, u16tcount = 0; u16tcount < 320; u16Addr++, u16tcount += 5)
    {
        HalUtilityW2BYTETbl(u32Reg + 2, u16AddrReal + u16Addr, 0xFF, pCtx, enType);
        u16tvalue = _HalSclHvspGetSramDumpVal(enDump, u32Sram, u16tcount)
                    | (_HalSclHvspGetSramDumpVal(enDump, u32Sram, u16tcount + 1) << 8);
        HalUtilityW2BYTETbl(u32Reg + 4, u16tvalue, 0xFFFF, pCtx, enType);
        u16tvalue = _HalSclHvspGetSramDumpVal(enDump, u32Sram, u16tcount + 2)
                    | (_HalSclHvspGetSramDumpVal(enDump, u32Sram, u16tcount + 3) << 8);
        HalUtilityW2BYTETbl(u32Reg + 6, u16tvalue, 0xFFFF, pCtx, enType);
        u16tvalue = _HalSclHvspGetSramDumpVal(enDump, u32Sram, u16tcount + 4);
        HalUtilityW2BYTETbl(u32Reg + 8, u16tvalue, 0xFF, pCtx, enType);
        HalUtilityW2BYTETbl(u32Reg, 0x301, 0x301, pCtx, enType);
    }
    HalUtilityW2BYTETbl(u32Reg, 0x0, 0x1, pCtx, enType);
}

static inline void _HalSclHvspSetTestPatMux(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x121060, pstHwCfg->u32Val1 ? 0x4 : 0, 0x4, pstHwCfg->pCtx);
}

static void _HalSclHvspSetPatTgEn(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x121030, pstHwCfg->u32Val1 ? 0x1 : 0, 0x1, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121030, pstHwCfg->u32Val1 ? 0x2 : 0, 0x2, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121030, pstHwCfg->u32Val1 ? 0x8000 : 0, 0x8000, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121030, pstHwCfg->u32Val1 ? 0x10 : 0, 0x10, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121030, (pstHwCfg->u32Val2 << 1) & 0x4, 0x4, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121060, pstHwCfg->u32Val2 & 0x1, 0x1, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121060, (pstHwCfg->u32Val2 << 1) & 0x2, 0x2, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121038, pstHwCfg->u32Val1 ? 0x1 : 0, 0x1, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetTestPatSize(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x121034, pstHwCfg->u32Val1, 0xFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121034, pstHwCfg->u32Val2 << 8, 0xFF00, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetPatTgVsyncSt(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x121062, pstHwCfg->u32Val1, 0xFFFF, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetPatTgVsyncEnd(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x121064, pstHwCfg->u32Val1, 0xFFFF, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetPatTgVfdeSt(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x121066, pstHwCfg->u32Val1, 0xFFFF, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetPatTgVfdeEnd(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x121068, pstHwCfg->u32Val1, 0xFFFF, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetPatTgVdeSt(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x12106A, pstHwCfg->u32Val1, 0xFFFF, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetPatTgVdeEnd(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x12106C, pstHwCfg->u32Val1, 0xFFFF, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetPatTgVtt(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x12106E, pstHwCfg->u32Val1, 0xFFFF, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetPatTgHsyncSt(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x121072, pstHwCfg->u32Val1, 0xFFFF, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetPatTgHsyncEnd(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x121074, pstHwCfg->u32Val1, 0xFFFF, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetPatTgHfdeSt(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x121076, pstHwCfg->u32Val1, 0xFFFF, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetPatTgHfdeEnd(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x121078, pstHwCfg->u32Val1, 0xFFFF, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetPatTgHdeSt(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x12107A, pstHwCfg->u32Val1, 0xFFFF, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetPatTgHdeEnd(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x12107C, pstHwCfg->u32Val1, 0xFFFF, pstHwCfg->pCtx);
}

static inline void _HalSclHvspSetPatTgHtt(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x12107E, pstHwCfg->u32Val1, 0xFFFF, pstHwCfg->pCtx);
}

static void _HalSclDmaSetReqLen(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;
    unsigned int u32Reg;
    HalSclHandlerConfig_t *pCtx = pstHwCfg->pCtx;
    MhalSclHandleConfig_t *pstMhalCtx = pCtx ? pCtx->pvSclMhalCtx : NULL;

    if (enPortId > E_HAL_ROT_OUTPUT_PORT)
    {
        return;
    }
    if (enPortId < E_HAL_SCL_INPUT_PORT)
    {
        u32RegIdx = enPortId * 0x100;
        u32Reg = 0x122042 + u32RegIdx;
    }
    else if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        u32Reg = 0x121242;
    }
    else if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP)
    {
        u32Reg = 0x121342;
    }
    else
    {
        HalUtilityW2BYTEMSK(0x121342, pstHwCfg->u32Val1 << 8, 0xFF00, pstHwCfg->pCtx);
        u32Reg = 0x121242;
    }
    if (!gbFunc[E_HAL_SCL_FUNC_DMA_REQ])
    {
        HalUtilityW2BYTEMSK(u32Reg, pstHwCfg->u32Val1 << 8, 0xFF00, pstHwCfg->pCtx);
    }
}

static void _HalSclDmaSetReqLenC(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;
    unsigned int u32Reg;
    HalSclHandlerConfig_t *pCtx = pstHwCfg->pCtx;
    MhalSclHandleConfig_t *pstMhalCtx = pCtx ? pCtx->pvSclMhalCtx : NULL;

    if (enPortId > E_HAL_ROT_OUTPUT_PORT)
    {
        return;
    }
    if (enPortId < E_HAL_SCL_INPUT_PORT)
    {
        u32RegIdx = enPortId * 0x100;
        u32Reg = 0x122044 + u32RegIdx;
    }
    else if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        u32Reg = 0x121244;
    }
    else if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP)
    {
        u32Reg = 0x121344;
    }
    else
    {
        HalUtilityW2BYTEMSK(0x121344, pstHwCfg->u32Val1 << 8, 0xFF00, pstHwCfg->pCtx);
        u32Reg = 0x121244;
    }
    if (!gbFunc[E_HAL_SCL_FUNC_DMA_REQ])
    {
        HalUtilityW2BYTEMSK(u32Reg, pstHwCfg->u32Val1 << 8, 0xFF00, pstHwCfg->pCtx);
    }
}

static void _HalSclDmaSetMaxLength(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;
    unsigned int u32RegR0;
    unsigned int u32RegR1;
    HalSclHandlerConfig_t *pCtx = pstHwCfg->pCtx;
    MhalSclHandleConfig_t *pstMhalCtx = pCtx ? pCtx->pvSclMhalCtx : NULL;

    if (enPortId > E_HAL_ROT_OUTPUT_PORT)
    {
        return;
    }
    if (enPortId < E_HAL_SCL_INPUT_PORT)
    {
        u32RegIdx = enPortId * 0x100;
        u32RegR0 = 0x122046 + u32RegIdx;
        u32RegR1 = 0x122048 + u32RegIdx;
    }
    else if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        u32RegR0 = 0x121246;
        u32RegR1 = 0x121248;
    }
    else if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP)
    {
        u32RegR0 = 0x121346;
        u32RegR1 = 0x121348;
    }
    else
    {
        HalUtilityW2BYTEMSK(0x121346, pstHwCfg->u32Val1, 0xFF, pstHwCfg->pCtx);
        HalUtilityW2BYTEMSK(0x121346, pstHwCfg->u32Val1 << 8, 0xFF00, pstHwCfg->pCtx);
        HalUtilityW2BYTEMSK(0x121348, pstHwCfg->u32Val1 << 1, 0xFF, pstHwCfg->pCtx);
        u32RegR0 = 0x121246;
        u32RegR1 = 0x121248;
    }
    HalUtilityW2BYTEMSK(u32RegR0, pstHwCfg->u32Val1, 0xFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(u32RegR0, pstHwCfg->u32Val1 << 8, 0xFF00, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(u32RegR1, pstHwCfg->u32Val1 << 1, 0xFF, pstHwCfg->pCtx);
}

static void _HalSclDmaSetReqTh(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;
    unsigned int u32Reg;
    HalSclHandlerConfig_t *pCtx = pstHwCfg->pCtx;
    MhalSclHandleConfig_t *pstMhalCtx = pCtx ? pCtx->pvSclMhalCtx : NULL;

    if (enPortId > E_HAL_ROT_OUTPUT_PORT)
    {
        return;
    }
    if (enPortId < E_HAL_SCL_INPUT_PORT)
    {
        u32RegIdx = enPortId * 0x100;
        u32Reg = 0x122042 + u32RegIdx;
    }
    else if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        u32Reg = 0x121242;
    }
    else if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP)
    {
        u32Reg = 0x121342;
    }
    else
    {
        HalUtilityW2BYTEMSK(0x121342, pstHwCfg->u32Val1, 0xFF, pstHwCfg->pCtx);
        u32Reg = 0x121242;
    }
    if (!gbFunc[E_HAL_SCL_FUNC_DMA_TH])
    {
        HalUtilityW2BYTEMSK(u32Reg, pstHwCfg->u32Val1, 0xFF, pstHwCfg->pCtx);
    }
}

static void _HalSclDmaSetReqThC(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;
    unsigned int u32Reg;
    HalSclHandlerConfig_t *pCtx = pstHwCfg->pCtx;
    MhalSclHandleConfig_t *pstMhalCtx = pCtx ? pCtx->pvSclMhalCtx : NULL;

    if (enPortId > E_HAL_ROT_OUTPUT_PORT)
    {
        return;
    }
    if (enPortId < E_HAL_SCL_INPUT_PORT)
    {
        u32RegIdx = enPortId * 0x100;
        u32Reg = 0x122044 + u32RegIdx;
    }
    else if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        u32Reg = 0x121244;
    }
    else if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP)
    {
        u32Reg = 0x121344;
    }
    else
    {
        HalUtilityW2BYTEMSK(0x121344, pstHwCfg->u32Val1, 0xFF, pstHwCfg->pCtx);
        u32Reg = 0x121244;
    }
    if (!gbFunc[E_HAL_SCL_FUNC_DMA_TH])
    {
        HalUtilityW2BYTEMSK(u32Reg, pstHwCfg->u32Val1, 0xFF, pstHwCfg->pCtx);
    }
}

static inline void _HalSclDmaSetFrameDoneIntDependOnTrigSync(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x122002 + u32RegIdx, pstHwCfg->u32Val1 ? 0x4 : 0, 0x4, pstHwCfg->pCtx);
}

static inline void _HalSclDmaSetOneTrigModeRefVsync(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x122002 + u32RegIdx, pstHwCfg->u32Val1 ? 0x2 : 0, 0x2, pstHwCfg->pCtx);
}

static inline void _HalSclDmaSetOneTrigModeEn(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x122002 + u32RegIdx, pstHwCfg->u32Val1 ? 0x8 : 0, 0x8, pstHwCfg->pCtx);
}

static inline void _HalSclDmaSetWDMATrigger(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSKDirectCmdq(pstHwCfg->pCtx, 0x122002 + u32RegIdx, pstHwCfg->u32Val1 ? 0x1 : 0, 0x1);
}

static inline void _HalSclDmaSetRDMATrigger(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32Reg;
    HalSclHandlerConfig_t *pCtx = pstHwCfg->pCtx;
    MhalSclHandleConfig_t *pstMhalCtx = pCtx ? pCtx->pvSclMhalCtx : NULL;

    if (enPortId != E_HAL_SCL_INPUT_PORT || pstMhalCtx == NULL)
    {
        return;
    }
    if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        u32Reg = 0x121020;
    }
    else if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP)
    {
        u32Reg = 0x121026;
    }
    else
    {
        return;
    }
    HalUtilityW2BYTEMSKDirectCmdq(pstHwCfg->pCtx, u32Reg, pstHwCfg->u32Val1 ? 0x1 : 0, 0x1);
}

static inline void _HalSclDmaSetRotTrigger(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;

    if (enPortId != E_HAL_ROT_OUTPUT_PORT)
    {
        return;
    }
    HalUtilityW2BYTEMSKDirectCmdq(pstHwCfg->pCtx, 0x121002, pstHwCfg->u32Val1 ? 0xC000 : 0, 0xC000);
    HalUtilityW2BYTEMSKDirectCmdq(pstHwCfg->pCtx, 0x121002, 0, 0xC000);
    HalUtilityW2BYTEMSKDirectCmdq(pstHwCfg->pCtx, 0x122600, pstHwCfg->u32Val1 ? 0x1 : 0, 0x1);
}

void _HalSclDmaSetRDMASWReset(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;
    unsigned int u32Reg = 0x121002;
    HalSclHandlerConfig_t *pCtx = pstHwCfg->pCtx;
    MhalSclHandleConfig_t *pstMhalCtx;

    if (pCtx == NULL || enPortId != E_HAL_SCL_INPUT_PORT)
    {
        return;
    }
    pstMhalCtx = pCtx->pvSclMhalCtx;
    if (pstMhalCtx == NULL)
    {
        return;
    }
    if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        u32RegIdx = 0x1008;
    }
    else if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP)
    {
        u32RegIdx = 0x2010;
    }
    else
    {
        return;
    }
    HalUtilityW2BYTEMSK(u32Reg, (short unsigned int)pstHwCfg->u32Val1 ? u32RegIdx : 0, u32RegIdx, pCtx);
    HalUtilityW2BYTEMSK(u32Reg, 0, u32RegIdx, pstHwCfg->pCtx);
}

static inline void _HalSclDmaSetDoubleBufHwAuto(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x12100A, pstHwCfg->u32Val1 ? 0x4 : 0, 0x4, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x12100A, pstHwCfg->u32Val1 ? 0x1 : 0, 0x1, pstHwCfg->pCtx);
}

static inline void _HalSclDmaSetHandshakeForceAuto(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x12100E, pstHwCfg->u32Val1 ? 0x3F00 : 0, 0x3F00, pstHwCfg->pCtx);
}

static void _HalSclDmaSetHandshakeForce(HalSetHwConfig_t *pstHwCfg, HalSclWriteRegModeType_e u16RegWriteMode)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    short unsigned int u32HkVal;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32HkVal = 0x1 << enPortId;
    HalUtilityW2BYTEMSKByType(0x12100E, pstHwCfg->u32Val1 ? 0 : u32HkVal, u32HkVal, pstHwCfg->pCtx, u16RegWriteMode);
}

static void _HalSclDmaSetCheckFrmEndSignal(HalSetHwConfig_t *pstHwCfg, HalSclWriteRegModeType_e u16RegWriteMode)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    short unsigned int u32HkVal;
    short unsigned int u32Off;
    unsigned int u32Reg;

    switch (pstHwCfg->u32Val2)
    {
        case E_HAL_SCL_INPUT_MODE_ISP:
            u32Reg = 0x121004;
            u32Off = 0;
            break;
        case E_HAL_SCL_INPUT_MODE_VIF:
            u32Reg = 0x121004;
            u32Off = 8;
            break;
        case E_HAL_SCL_INPUT_MODE_RDMA:
            u32Reg = 0x121006;
            u32Off = 0;
            break;
        case E_HAL_SCL_INPUT_MODE_DIP:
            u32Reg = 0x121006;
            u32Off = 8;
            break;
        default:
            return;
    }
    u32HkVal = 0x1 << (enPortId + u32Off);
    HalUtilityW2BYTEMSKByType(u32Reg, pstHwCfg->u32Val1 ? u32HkVal : 0, u32HkVal, pstHwCfg->pCtx, u16RegWriteMode);
}

static void _HalSclDmaSetRDMAEn(HalSetHwConfig_t *pstHwCfg, HalSclWriteRegModeType_e u16RegWriteMode)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32Reg;
    HalSclHandlerConfig_t *pCtx = pstHwCfg->pCtx;
    MhalSclHandleConfig_t *pstMhalCtx;

    if (pCtx == NULL || enPortId != E_HAL_SCL_INPUT_PORT)
    {
        return;
    }
    pstMhalCtx = pCtx->pvSclMhalCtx;
    if (pstMhalCtx == NULL)
    {
        return;
    }
    if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        u32Reg = 0x121202;
    }
    else if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP)
    {
        u32Reg = 0x121302;
    }
    else
    {
        return;
    }
    HalUtilityW2BYTEMSKByType(u32Reg, pstHwCfg->u32Val1 ? 0x8000 : 0, 0x8000, pCtx, u16RegWriteMode);
}

static void _HalSclSetPortClkEn(HalSetHwConfig_t *pstHwCfg, HalSclWriteRegModeType_e u16RegWriteMode)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSKByType(0x121404 + u32RegIdx, pstHwCfg->u32Val1 ? 0 : 0x1, 0x1, pstHwCfg->pCtx, u16RegWriteMode);
}

static inline void _HalSclSetRotClkEn(HalSetHwConfig_t *pstHwCfg, HalSclWriteRegModeType_e u16RegWriteMode)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;

    if (enPortId != E_HAL_ROT_OUTPUT_PORT)
    {
        return;
    }
    HalUtilityW2BYTEMSKByType(0x122600, pstHwCfg->u32Val1 ? 0x100 : 0, 0x100, pstHwCfg->pCtx, u16RegWriteMode);
}

static void _HalSclDmaSetWDMAEn(HalSetHwConfig_t *pstHwCfg, HalSclWriteRegModeType_e u16RegWriteMode)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSKByType(0x122002 + u32RegIdx, pstHwCfg->u32Val1 ? 0x8000 : 0, 0x8000, pstHwCfg->pCtx, u16RegWriteMode);
}

static void _HalSclDmaSetIMIEn(HalSetHwConfig_t *pstHwCfg, HalSclWriteRegModeType_e u16RegWriteMode)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;
    unsigned int u32Reg;
    HalSclHandlerConfig_t *pCtx = pstHwCfg->pCtx;
    MhalSclHandleConfig_t *pstMhalCtx = pCtx ? pCtx->pvSclMhalCtx : NULL;

    if (enPortId <= E_HAL_SCL_OUTPUT_PORT5)
    {
        u32RegIdx = enPortId * 0x100;
        u32Reg = 0x12206E + u32RegIdx;
    }
    else if (enPortId == E_HAL_SCL_INPUT_PORT && pstMhalCtx)
    {
        if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
        {
            u32Reg = 0x12126E;
        }
        else if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP)
        {
            u32Reg = 0x12136E;
        }
        else
        {
            return;
        }
    }
    else
    {
        return;
    }
    HalUtilityW2BYTEMSKByType(u32Reg, pstHwCfg->u32Val1 ? 0x1 : 0, 0x1, pstHwCfg->pCtx, u16RegWriteMode);
}

static inline void _HalSclDmaSetCscY2RMatrix(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x121104, 0, 0xFF00, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121106, 0x8000, 0xFF00, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121106, 0x0080, 0x00FF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121102, 0x8000, 0x8000, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121108, 0x0B37, 0x3FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x12110A, 0x0800, 0x3FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x12110C, 0x0000, 0x3FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x12110E, 0x39AA, 0x3FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121110, 0x0800, 0x3FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121112, 0x3D40, 0x3FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121114, 0x0000, 0x3FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121116, 0x0800, 0x3FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121118, 0x0E2D, 0x3FFF, pstHwCfg->pCtx);
}

static inline void _HalSclDmaSetCscY2RMode(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    short unsigned int u16Y2RModeBit;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u16Y2RModeBit = 0x100 << enPortId;
    HalUtilityW2BYTEMSK(0x121102, 0, u16Y2RModeBit, pstHwCfg->pCtx);
}

static void _HalSclDmaSetCscY2RPortEn(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    short unsigned int u16Y2RModeBit;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u16Y2RModeBit = 0x1 << enPortId;
    HalUtilityW2BYTEMSK(0x121102, pstHwCfg->u32Val1 ? u16Y2RModeBit : 0, u16Y2RModeBit, pstHwCfg->pCtx);
}

static inline void _HalSclDmaSetRdmaCscY2RMatrix(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x1213AA, 0x0200, 0x1FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1213AC, 0x1E53, 0x1FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1213AE, 0x1FAD, 0x1FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1213B0, 0x0132, 0x1FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1213B2, 0x0259, 0x1FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1213B4, 0x0075, 0x1FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1213B6, 0x1F53, 0x1FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1213B8, 0x1EAD, 0x1FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1213BA, 0x0200, 0x1FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1212AA, 0x0200, 0x1FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1212AC, 0x1E53, 0x1FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1212AE, 0x1FAD, 0x1FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1212B0, 0x0132, 0x1FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1212B2, 0x0259, 0x1FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1212B4, 0x0075, 0x1FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1212B6, 0x1F53, 0x1FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1212B8, 0x1EAD, 0x1FFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1212BA, 0x0200, 0x1FFF, pstHwCfg->pCtx);
}

static void _HalSclDmaSetRdmaCscY2RPortEn(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;
    HalSclHandlerConfig_t *pCtx = pstHwCfg->pCtx;
    MhalSclHandleConfig_t *pstMhalCtx;

    if (pCtx == NULL)
    {
        return;
    }
    pstMhalCtx = pCtx->pvSclMhalCtx;
    if (pstMhalCtx == NULL)
    {
        return;
    }
    if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        u32RegIdx = 0;
    }
    else if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP)
    {
        u32RegIdx = 0x100;
    }
    else
    {
        return;
    }
    if (enPortId != E_HAL_SCL_INPUT_PORT)
    {
        return;
    }
    HalUtilityW2BYTEMSK(0x1212A0 + u32RegIdx, pstHwCfg->u32Val1 ? 0x1 : 0, 0x1, pCtx);
    HalUtilityW2BYTEMSK(0x1212A4 + u32RegIdx, pstHwCfg->u32Val1 ? 0x1 : 0, 0x1, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1212A6 + u32RegIdx, pstHwCfg->u32Val1 ? 0x1 : 0, 0x1, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1212A6 + u32RegIdx, pstHwCfg->u32Val1 ? 0x10 : 0, 0x10, pstHwCfg->pCtx);
}

static inline void _HalSclDmaSetBufferConfig(HalSetHwConfig_t *pstHwCfg, HalSetProcessConfig_t *pstBufCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    short unsigned int u16FrameIdx;
    unsigned int u32RegBaseY, u32RegBaseC, u32RegBaseV;
    unsigned int u32RegBaseY2, u32RegBaseC2, u32RegBaseV2;
    unsigned int u32RegLineOffsetEn, u32RegLineOffsetY, u32RegLineOffsetC;
    unsigned int u32RegIdx;
    HalSclHandlerConfig_t *pCtx = pstHwCfg->pCtx;
    MhalSclHandleConfig_t *pstMhalCtx = pCtx ? pCtx->pvSclMhalCtx : NULL;

    if (enPortId <= E_HAL_SCL_OUTPUT_PORT5)
    {
        u32RegIdx = enPortId * 0x100;
        u32RegBaseY = 0x122010 + u32RegIdx;
        u32RegBaseC = 0x122020 + u32RegIdx;
        u32RegBaseV = 0x122030 + u32RegIdx;
        u32RegLineOffsetY = 0x122060 + u32RegIdx;
        u32RegLineOffsetC = 0x122062 + u32RegIdx;
        u32RegLineOffsetEn = 0x122064 + u32RegIdx;
    }
    else if (pstMhalCtx && (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP))
    {
        u32RegIdx = (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA) ? 0 : 0x100;
        HalUtilityW2BYTEMSK(0x121204 + u32RegIdx, (pstBufCfg->u32Area && pstBufCfg->enPortFormat != E_HAL_SCLDMA_COLOR_YUVSep422
                             && pstBufCfg->enPortFormat != E_HAL_SCLDMA_COLOR_YUVSep420) ? 0x8000 : 0, 0x8000, pCtx);
        HalUtilityW4BYTE(0x121250 + u32RegIdx, pstBufCfg->stDmaBufCfg.u64PhyAddr[0] >> 4, pstHwCfg->pCtx);
        HalUtilityW4BYTE(0x121254 + u32RegIdx, (pstBufCfg->stDmaBufCfg.u64PhyAddr[0] - 1 + pstBufCfg->u32Area) >> 4,
                         pstHwCfg->pCtx);
        HalUtilityW4BYTE(0x121258 + u32RegIdx, pstBufCfg->stDmaBufCfg.u64PhyAddr[1] >> 4, pstHwCfg->pCtx);
        HalUtilityW4BYTE(0x12125C + u32RegIdx, (pstBufCfg->stDmaBufCfg.u64PhyAddr[1] - 1 + (pstBufCfg->u32Area >> 1)) >> 4,
                         pstHwCfg->pCtx);
        if (enPortId > E_HAL_ROT_OUTPUT_PORT)
        {
            return;
        }
        u32RegBaseY = 0x121210 + u32RegIdx;
        u32RegBaseC = 0x121220 + u32RegIdx;
        u32RegBaseV = 0x121230 + u32RegIdx;
        u32RegLineOffsetY = 0x121260 + u32RegIdx;
        u32RegLineOffsetC = 0x121262 + u32RegIdx;
        u32RegLineOffsetEn = 0x121264 + u32RegIdx;
    }
    else if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT)
    {
        if (enPortId == E_HAL_SCL_INPUT_PORT)
        {
            HalUtilityW2BYTE(0x122608, pstBufCfg->stDmaBufCfg.u32Stride[0], pCtx);
            HalUtilityW2BYTE(0x12260A, pstBufCfg->stDmaBufCfg.u32Stride[1], pstHwCfg->pCtx);
            HalUtilityW4BYTE(0x122610, pstBufCfg->stDmaBufCfg.u64PhyAddr[0], pstHwCfg->pCtx);
            HalUtilityW4BYTE(0x122614, pstBufCfg->stDmaBufCfg.u64PhyAddr[1], pstHwCfg->pCtx);
            HalUtilityW4BYTE(0x122618, pstBufCfg->stDmaBufCfg.u64PhyAddr[2], pstHwCfg->pCtx);
        }
        else
        {
            HalUtilityW2BYTE(0x12260C, pstBufCfg->stDmaBufCfg.u32Stride[0], pCtx);
            HalUtilityW2BYTE(0x12260E, pstBufCfg->stDmaBufCfg.u32Stride[1], pstHwCfg->pCtx);
            HalUtilityW4BYTE(0x122620, pstBufCfg->stDmaBufCfg.u64PhyAddr[0], pstHwCfg->pCtx);
            HalUtilityW4BYTE(0x122624, pstBufCfg->stDmaBufCfg.u64PhyAddr[1], pstHwCfg->pCtx);
            HalUtilityW4BYTE(0x122628, pstBufCfg->stDmaBufCfg.u64PhyAddr[2], pstHwCfg->pCtx);
        }
        return;
    }
    else
    {
        return;
    }

    if (pstBufCfg->enWdmaType >= E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI && pstBufCfg->enWdmaType <= E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI)
    {
        u16FrameIdx = pstBufCfg->stDmaBufCfg.stJpeHkInfo.u16FrameIdx & 0x3;
    }
    else if (pstBufCfg->enWdmaType == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL || pstBufCfg->enWdmaType == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING)
    {
        u16FrameIdx = pstBufCfg->stDmaBufCfg.stVencHkInfo.u16FrameIdx & 0x3;
    }
    else
    {
        u16FrameIdx = 0;
    }
    u32RegBaseY2 = u32RegBaseY + u16FrameIdx * 4;
    u32RegBaseC2 = u32RegBaseC + u16FrameIdx * 4;
    u32RegBaseV2 = u32RegBaseV + u16FrameIdx * 4;
    if (u32RegBaseY2 != u32RegBaseY)
    {
        HalUtilityW4BYTE(u32RegBaseY, pstBufCfg->stDmaBufCfg.u64PhyAddr[0] >> 4, pstHwCfg->pCtx);
        HalUtilityW4BYTE(u32RegBaseC, pstBufCfg->stDmaBufCfg.u64PhyAddr[1] >> 4, pstHwCfg->pCtx);
        HalUtilityW4BYTE(u32RegBaseV, pstBufCfg->stDmaBufCfg.u64PhyAddr[2] >> 4, pstHwCfg->pCtx);
    }
    HalUtilityW4BYTE(u32RegBaseY2, pstBufCfg->stDmaBufCfg.u64PhyAddr[0] >> 4, pstHwCfg->pCtx);
    HalUtilityW4BYTE(u32RegBaseC2, pstBufCfg->stDmaBufCfg.u64PhyAddr[1] >> 4, pstHwCfg->pCtx);
    HalUtilityW4BYTE(u32RegBaseV2, pstBufCfg->stDmaBufCfg.u64PhyAddr[2] >> 4, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(u32RegLineOffsetEn, pstBufCfg->bLineOffset ? 0x1 : 0, 0x1, pstHwCfg->pCtx);
    HalUtilityW2BYTE(u32RegLineOffsetY, pstBufCfg->stDmaBufCfg.u32Stride[0], pstHwCfg->pCtx);
    HalUtilityW2BYTE(u32RegLineOffsetC, pstBufCfg->stDmaBufCfg.u32Stride[1], pstHwCfg->pCtx);
    pstHwCfg->u32Val1 = (pstBufCfg->enWdmaType >= E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI
                         && pstBufCfg->enWdmaType <= E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI) ? 1 : 0;
    _HalSclDmaSetIMIEn(pstHwCfg, E_HAL_SCL_WRITE_REG_MODE_INQUIRE_BUF);
}

static inline void _HalSclDmaSetJpdHandShakeConfig(HalSetHwConfig_t *pstHwCfg, HalSetProcessConfig_t *pstBufCfg)
{
    HalSclDmaOutputJpdHandShakeConfig_t *pstJpdHkCfg = &pstBufCfg->stDmaBufCfg.stJpdHkInfo;
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegImiOffsetY;
    unsigned int u32YOffset = 0;
    unsigned int u32RegIdx;
    static unsigned char bEnJpd = 1;
    HalSclHandlerConfig_t *pCtx = pstHwCfg->pCtx;
    MhalSclHandleConfig_t *pstMhalCtx;

    if (pCtx == NULL)
    {
        return;
    }
    pstMhalCtx = pCtx->pvSclMhalCtx;
    if (pstMhalCtx == NULL)
    {
        return;
    }
    if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        u32RegIdx = 0;
    }
    else if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP)
    {
        u32RegIdx = 0x100;
    }
    else
    {
        return;
    }
    if (enPortId != E_HAL_SCL_INPUT_PORT)
    {
        return;
    }
    u32RegImiOffsetY = 0x121270 + u32RegIdx;
    pstHwCfg->u32Val1 = 0;
    if (pstJpdHkCfg->bJpeHkEn)
    {
        if (pstJpdHkCfg->u16RingBufHeight > 16)
        {
            u32YOffset = pstBufCfg->stDmaBufCfg.u32Stride[0] * pstJpdHkCfg->u16RingBufHeight;
        }
        else
        {
            u32YOffset = pstBufCfg->stDmaBufCfg.u32Stride[0] * 16;
        }
        u32YOffset = (u32YOffset >> 3) - 1;
        pstHwCfg->u32Val1 = 1;
        bEnJpd = 1;
    }
    else
    {
        if (!bEnJpd)
        {
            return;
        }
        bEnJpd = 0;
    }
    HalUtilityW2BYTEMSKDirectCmdq(pstHwCfg->pCtx, 0x121120, u32RegIdx ? 0x4000 : 0, 0x4000);
    HalUtilityW2BYTEMSKDirectCmdq(pstHwCfg->pCtx, 0x121120,
                                  pstJpdHkCfg->bJpeHkEn ? (pstJpdHkCfg->bEmi ? 0 : 0x8000) : 0, 0x8000);
    HalUtilityW4BYTEDirectCmdq(pstHwCfg->pCtx, u32RegImiOffsetY, u32YOffset);
    HalUtilityW2BYTEMSKDirectCmdqWrite(pstHwCfg->pCtx);
}

static inline void _HalSclDmaSetJpeHandShakeConfig(HalSetHwConfig_t *pstHwCfg, HalSetProcessConfig_t *pstBufCfg)
{
    HalSclDmaOutputJpeHandShakeConfig_t *pstJpeHkCfg = &pstBufCfg->stDmaBufCfg.stJpeHkInfo;
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegImiOffsetY, u32RegImiOffsetC;
    unsigned int u32RegRingBufStY, u32RegRingBufStC;
    unsigned int u32YOffset = 0, u32COffset = 0;
    unsigned int u32RingYStart = 0, u32RingYEnd = 0;
    unsigned int u32RingCStart = 0, u32RingCEnd = 0;
    unsigned int u32RegIdx;
    HalSclHandlerConfig_t *pCtx = pstHwCfg->pCtx;
    MhalSclHandleConfig_t *pstMhalCtx = pCtx ? pCtx->pvSclMhalCtx : NULL;
    static unsigned char bEnJpe = 1;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    u32RegRingBufStY = 0x122070 + u32RegIdx;
    u32RegRingBufStC = 0x122074 + u32RegIdx;
    u32RegImiOffsetY = 0x122078 + u32RegIdx;
    u32RegImiOffsetC = 0x12207C + u32RegIdx;
    if (enPortId != pstJpeHkCfg->enPortId)
    {
        return;
    }
    pstHwCfg->u32Val1 = 0;
    if (pstJpeHkCfg->bJpeHkEn)
    {
        if (pstJpeHkCfg->bRingEn)
        {
            u32RingYStart = pstJpeHkCfg->u64PhyRingStartAddr[0] >> 4;
            u32RingCStart = pstJpeHkCfg->u64PhyRingStartAddr[1] >> 4;
            u32RingYEnd = (pstJpeHkCfg->u64PhyEndAddr[0] >> 4) - 1;
            u32RingCEnd = (pstJpeHkCfg->u64PhyEndAddr[1] >> 4) - 1;
        }
        else if (pstJpeHkCfg->u16RingBufHeight)
        {
            u32YOffset = pstBufCfg->stDmaBufCfg.u32Stride[0] * pstJpeHkCfg->u16RingBufHeight;
            if (pstMhalCtx && pstMhalCtx->stCtx.enPortFormat[enPortId] <= E_HAL_SCLDMA_COLOR_VYUY422)
            {
                u32YOffset = u32YOffset >> 3;
            }
            else
            {
                u32YOffset = u32YOffset >> 4;
            }
            u32YOffset = u32YOffset - 1;
            u32COffset = ((pstBufCfg->stDmaBufCfg.u32Stride[1] * (pstJpeHkCfg->u16RingBufHeight >> 1)) >> 4) - 1;
        }
        else
        {
            u32YOffset = ((pstBufCfg->stDmaBufCfg.u32Stride[0] * 32) >> 4) - 1;
            u32COffset = ((pstBufCfg->stDmaBufCfg.u32Stride[1] * 16) >> 4) - 1;
        }
        bEnJpe = 1;
        pstHwCfg->u32Val1 = 1;
    }
    else
    {
        if (!bEnJpe)
        {
            return;
        }
        bEnJpe = 0;
    }
    HalUtilityW2BYTEMSKDirectCmdq(pstHwCfg->pCtx, 0x121120, pstJpeHkCfg->bJpeHkEn ? (pstJpeHkCfg->enPortId << 8) : 0, 0x700);
    HalUtilityW2BYTEMSKDirectCmdq(pstHwCfg->pCtx, 0x121120, pstJpeHkCfg->bJpeHkEn ? 0x800 : 0, 0x800);
    HalUtilityW2BYTEMSKDirectCmdq(pstHwCfg->pCtx, 0x121120,
                                  pstJpeHkCfg->bJpeHkEn ? (pstJpeHkCfg->bEmi ? 0 : 0x1000) : 0, 0x1000);
    HalUtilityW2BYTEMSK(0x12206E + u32RegIdx, pstJpeHkCfg->u16FrameIdx << 12, 0xF000, pstHwCfg->pCtx);
    if (pstJpeHkCfg->bRingEn)
    {
        HalUtilityW4BYTEDirectCmdq(pstHwCfg->pCtx, u32RegRingBufStY, u32RingYStart);
        HalUtilityW4BYTEDirectCmdq(pstHwCfg->pCtx, u32RegImiOffsetY, u32RingYEnd);
        HalUtilityW4BYTEDirectCmdq(pstHwCfg->pCtx, u32RegRingBufStC, u32RingCStart);
        HalUtilityW4BYTEDirectCmdq(pstHwCfg->pCtx, u32RegImiOffsetC, u32RingCEnd);
    }
    else
    {
        HalUtilityW4BYTEDirectCmdq(pstHwCfg->pCtx, u32RegImiOffsetY, u32YOffset);
        HalUtilityW4BYTEDirectCmdq(pstHwCfg->pCtx, u32RegImiOffsetC, u32COffset);
    }
    HalUtilityW2BYTEMSKDirectCmdqWrite(pstHwCfg->pCtx);
}

static inline void _HalSclDmaSetVencHandShakeConfig(HalSetHwConfig_t *pstHwCfg, HalSetProcessConfig_t *pstBufCfg)
{
    HalSclDmaOutputVencHandShakeCofig_t *pstVencHkCfg = &pstBufCfg->stDmaBufCfg.stVencHkInfo;
    unsigned int u32RingYStart = 0, u32RingYEnd = 0;
    unsigned int u32RingCStart = 0, u32RingCEnd = 0;
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;
    static unsigned char bEnVenc = 1;
    unsigned char bUpdate;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5 || enPortId != pstVencHkCfg->enPortId)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    if (pstVencHkCfg->bHkRing || pstVencHkCfg->bHkDual)
    {
        u32RingYStart = pstVencHkCfg->u64PhyRingStartAddr[0] >> 4;
        u32RingCStart = pstVencHkCfg->u64PhyRingStartAddr[1] >> 4;
        u32RingYEnd = (pstVencHkCfg->u64PhyEndAddr[0] >> 4) - 1;
        u32RingCEnd = (pstVencHkCfg->u64PhyEndAddr[1] >> 4) - 1;
        bEnVenc = 1;
        bUpdate = 1;
    }
    else
    {
        bUpdate = bEnVenc;
        bEnVenc = 0;
    }
    if (!bUpdate)
    {
        return;
    }
    HalUtilityW2BYTEMSKDirectCmdq(pstHwCfg->pCtx, 0x121120,
                                  (pstVencHkCfg->bHkRing || pstVencHkCfg->bHkDual) ? enPortId : 0x7, 0x7);
    HalUtilityW2BYTEMSKDirectCmdq(pstHwCfg->pCtx, 0x121120,
                                  (pstVencHkCfg->bHkRing || pstVencHkCfg->bHkDual) ? 0x8 : 0, 0x8);
    HalUtilityW2BYTEMSKDirectCmdq(pstHwCfg->pCtx, 0x121120,
                                  pstVencHkCfg->bHkDual ? 0x10 : (pstVencHkCfg->bHkRing ? 0x20 : 0), 0x30);
    HalUtilityW2BYTEMSK(0x12206E + u32RegIdx, pstVencHkCfg->u16FrameIdx << 12, 0xF000, pstHwCfg->pCtx);
    HalUtilityW4BYTEDirectCmdq(pstHwCfg->pCtx, 0x121122, u32RingYStart);
    HalUtilityW4BYTEDirectCmdq(pstHwCfg->pCtx, 0x121126, u32RingYEnd);
    HalUtilityW4BYTEDirectCmdq(pstHwCfg->pCtx, 0x12112A, u32RingCStart);
    HalUtilityW4BYTEDirectCmdq(pstHwCfg->pCtx, 0x12112E, u32RingCEnd);
    HalUtilityW2BYTEMSKDirectCmdqWrite(pstHwCfg->pCtx);
}

static inline void _HalSclDmaSetRdmaConfig(HalSetHwConfig_t *pstHwCfg, HalSetDmaConfig_t *pstDmaCfg)
{
    unsigned int u32RegIdx;
    short unsigned int u16IdxMd;
    short unsigned int u16PortId;
    unsigned char u8bExt32;
    unsigned char u8b420;
    unsigned char u8b444;
    unsigned char u8buvswap;
    unsigned char u8bycswap;
    HalSetHwConfig_t stHwCfg;
    short unsigned int u16RLocation, u16GLocation, u16BLocation;
    HalSclHandlerConfig_t *pCtx = pstHwCfg->pCtx;
    MhalSclHandleConfig_t *pstMhalCtx;

    if (pCtx == NULL)
    {
        return;
    }
    pstMhalCtx = pCtx->pvSclMhalCtx;
    if (pstMhalCtx == NULL)
    {
        return;
    }
    if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        u32RegIdx = 0;
    }
    else if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP)
    {
        u32RegIdx = 0x100;
    }
    else if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT)
    {
        switch (pstDmaCfg->enPortFormat)
        {
            case E_HAL_SCLDMA_COLOR_ARGB:
                u16IdxMd = 0;
                break;
            case E_HAL_SCLDMA_COLOR_RGB565:
                u16IdxMd = 1;
                break;
            case E_HAL_SCLDMA_COLOR_YUYV422:
            case E_HAL_SCLDMA_COLOR_UYVY422:
                u16IdxMd = 4;
                break;
            case E_HAL_SCLDMA_COLOR_YCSep422:
                u16IdxMd = 5;
                break;
            case E_HAL_SCLDMA_COLOR_YUVSep422:
                u16IdxMd = 6;
                break;
            case E_HAL_SCLDMA_COLOR_NV12:
                u16IdxMd = 8;
                break;
            case E_HAL_SCLDMA_COLOR_YUVSep420:
                u16IdxMd = 9;
                break;
            default:
                u16IdxMd = 0;
                break;
        }
        HalUtilityW2BYTEMSK(0x122602, u16IdxMd, 0xF, pCtx);
        return;
    }
    else
    {
        return;
    }
    stHwCfg.pCtx = pCtx;
    stHwCfg.enPortId = E_HAL_SCL_INPUT_PORT;
    u8buvswap = (pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_YVYU422 || pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_VYUY422
                 || pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_NV21) ? 1 : 0;
    u8bycswap = (pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_UYVY422 || pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_VYUY422) ? 1 : 0;
    u8b444 = (pstDmaCfg->enPortFormat >= E_HAL_SCLDMA_COLOR_ARGB && pstDmaCfg->enPortFormat <= E_HAL_SCLDMA_COLOR_BGRA) ? 1 : 0;
    u8bExt32 = (pstDmaCfg->enPortFormat <= E_HAL_SCLDMA_COLOR_VYUY422 || u8b444) ? 1 : 0;
    u8b420 = ((pstDmaCfg->enPortFormat >= E_HAL_SCLDMA_COLOR_NV12 && pstDmaCfg->enPortFormat <= E_HAL_SCLDMA_COLOR_SP420_TILE)
              || pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_YUVSep420) ? 1 : 0;
    if (u8b444)
    {
        pstHwCfg->u32Val1 = 1;
        _HalSclDmaSetRdmaCscY2RPortEn(pstHwCfg);
        if (pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_ARGB)
        {
            u16RLocation = 2;
            u16GLocation = 3;
            u16BLocation = 1;
        }
        else if (pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_ABGR)
        {
            u16RLocation = 2;
            u16GLocation = 1;
            u16BLocation = 3;
        }
        else if (pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_RGBA)
        {
            u16RLocation = 1;
            u16GLocation = 2;
            u16BLocation = 0;
        }
        else
        {
            u16RLocation = 1;
            u16GLocation = 0;
            u16BLocation = 2;
        }
    }
    else
    {
        pstHwCfg->u32Val1 = 0;
        _HalSclDmaSetRdmaCscY2RPortEn(pstHwCfg);
        u16RLocation = 0;
        u16GLocation = 0;
        u16BLocation = 0;
    }
    stHwCfg.u32Val1 = u8bExt32 ? 64 : 32;
    _HalSclDmaSetReqLen(&stHwCfg);
    _HalSclDmaSetMaxLength(&stHwCfg);
    stHwCfg.u32Val1 = u8bExt32 ? 64 : 32;
    _HalSclDmaSetReqTh(&stHwCfg);
    HalUtilityW2BYTEMSK(0x121204 + u32RegIdx, u8bExt32 << 10, 0x400, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121204 + u32RegIdx, u8bExt32 << 11, 0x800, pstHwCfg->pCtx);
    for (u16PortId = 0; u16PortId < E_HAL_SCL_OUTPUT_PORT_NUM; u16PortId++)
    {
        if (pstMhalCtx->eOutMode & (0x1 << u16PortId))
        {
            HalUtilityW2BYTEMSK(0x121AAA + u16PortId * 0x100, u8buvswap << 3, 0x8, pstHwCfg->pCtx);
        }
    }
    HalUtilityW2BYTEMSK(0x121204 + u32RegIdx, u8bycswap ? 0x1000 : 0, 0x1000, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x12126E + u32RegIdx, 0, 0x700, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121206 + u32RegIdx, u16RLocation << 8, 0x300, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121206 + u32RegIdx, u16GLocation << 10, 0xC00, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121206 + u32RegIdx, u16BLocation << 12, 0x3000, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121206 + u32RegIdx, u8b444 ? 0x8000 : 0, 0x8000, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121204 + u32RegIdx, u8b444 ? 0 : 0x200, 0x300, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121204 + u32RegIdx, u8b420 << 2, 0x4, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121204 + u32RegIdx, (pstDmaCfg->enPortFormat < E_HAL_SCLDMA_COLOR_NV12) ? 0x80 : 0, 0x80, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121204 + u32RegIdx, (pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_YCSep422) ? 0x20 : 0, 0x20, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121204 + u32RegIdx, (pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_YUVSep422) ? 0x40 : 0, 0x40, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121204 + u32RegIdx, (pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_YUVSep420) ? 0x8 : 0, 0x8, pstHwCfg->pCtx);
}

static inline void _HalSclDmaSetWdmaConfig(HalSetHwConfig_t *pstHwCfg, HalSetDmaConfig_t *pstDmaCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegMaxId;
    unsigned int u32Reg420Md;
    unsigned int u32RegSep;
    short unsigned int u16IdxMd;
    short unsigned int u16Yuv420Md;
    short unsigned int u16DataMd;
    short unsigned int u16W422Packet;
    short unsigned int u16RLocation, u16GLocation, u16BLocation;
    short unsigned int u16AlphaVal;
    short unsigned int u16ArgbMd;
    short unsigned int u16Yuv444Md;
    unsigned int u32RegIdx;
    unsigned char u8bExt32;
    unsigned char u8buvswap;
    unsigned char u8bycswap;
    unsigned char u8bTile;
    HalSetHwConfig_t stHwCfg;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    if (enPortId == E_HAL_SCL_OUTPUT_PORT5)
    {
        u8bTile = (pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_SP420_TILE) ? 1 : 0;
        HalUtilityW2BYTEMSK(0x121906, u8bTile, 0x1, pstHwCfg->pCtx);
    }
    u32Reg420Md = 0x122004 + u32RegIdx;
    u32RegSep = 0x122006 + u32RegIdx;
    u32RegMaxId = 0x12206E + u32RegIdx;
    u8bycswap = (pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_UYVY422 || pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_VYUY422) ? 1 : 0;
    u8buvswap = (pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_YVYU422 || pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_VYUY422
                 || pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_NV21) ? 1 : 0;
    if (pstDmaCfg->enWdmaType == E_HAL_VPE_WDMA_TYPE_NORMAL || pstDmaCfg->enWdmaType == E_HAL_VPE_WDMA_TYPE_LOW_LATENCY)
    {
        u16IdxMd = 0;
    }
    else
    {
        u16IdxMd = 0x400;
    }
    u16Yuv420Md = (pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_NV12 || pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_NV21
                   || pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_SP420_TILE
                   || pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_YUVSep420) ? 0x8 : 0;
    if (pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_YUVSep420)
    {
        u16DataMd = 0x10;
    }
    else if (pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_YCSep422)
    {
        u16DataMd = 0x20;
    }
    else if (pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_YUVSep422)
    {
        u16DataMd = 0x40;
    }
    else
    {
        u16DataMd = 0;
    }
    u8bExt32 = (pstDmaCfg->enPortFormat <= E_HAL_SCLDMA_COLOR_VYUY422
                || (pstDmaCfg->enPortFormat >= E_HAL_SCLDMA_COLOR_ARGB && pstDmaCfg->enPortFormat <= E_HAL_SCLDMA_COLOR_BGRA)) ? 1 : 0;
    u16AlphaVal = 0;
    if (pstDmaCfg->enPortFormat >= E_HAL_SCLDMA_COLOR_ARGB && pstDmaCfg->enPortFormat <= E_HAL_SCLDMA_COLOR_BGRA)
    {
        pstHwCfg->u32Val1 = 1;
        _HalSclDmaSetCscY2RMode(pstHwCfg);
        u16Yuv444Md = 0x8000;
        _HalSclDmaSetCscY2RPortEn(pstHwCfg);
        u16ArgbMd = 0x4000;
        u16W422Packet = 0;
        if (pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_ARGB)
        {
            u16RLocation = 2;
            u16GLocation = 3;
            u16BLocation = 1;
        }
        else if (pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_ABGR)
        {
            u16RLocation = 2;
            u16GLocation = 1;
            u16BLocation = 3;
        }
        else if (pstDmaCfg->enPortFormat == E_HAL_SCLDMA_COLOR_RGBA)
        {
            u16RLocation = 1;
            u16GLocation = 2;
            u16BLocation = 0;
        }
        else
        {
            u16RLocation = 1;
            u16GLocation = 0;
            u16BLocation = 2;
        }
    }
    else
    {
        u16Yuv444Md = 0;
        pstHwCfg->u32Val1 = 0;
        u16W422Packet = (pstDmaCfg->enPortFormat < E_HAL_SCLDMA_COLOR_NV12) ? 0x80 : 0;
        _HalSclDmaSetCscY2RPortEn(pstHwCfg);
        u16ArgbMd = 0;
        u16RLocation = 0;
        u16GLocation = 0;
        u16BLocation = 0;
    }
    stHwCfg.enPortId = enPortId;
    stHwCfg.pCtx = pstHwCfg->pCtx;
    stHwCfg.u32Val1 = u8bExt32 ? 126 : 48;
    _HalSclDmaSetReqLen(&stHwCfg);
    _HalSclDmaSetMaxLength(&stHwCfg);
    _HalSclDmaSetReqTh(&stHwCfg);
    HalUtilityW2BYTEMSK(u32Reg420Md, u8bExt32 << 8, 0x100, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg420Md, u8bExt32 << 9, 0x200, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(u32RegMaxId, u16IdxMd, 0x700, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg420Md, u16Yuv420Md, 0x8, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg420Md, 0x4 | (u8bycswap ? 0x2 : 0) | u8buvswap, 0x7, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg420Md, u16W422Packet, 0x80, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg420Md, u16DataMd, 0x20, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg420Md, u16DataMd, 0x40, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg420Md, u16DataMd, 0x10, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(u32RegSep, u16RLocation << 8, 0x300, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(u32RegSep, u16GLocation << 10, 0xC00, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(u32RegSep, u16BLocation << 12, 0x3000, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(u32RegSep, u16AlphaVal, 0xFF, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg420Md, u16ArgbMd, 0x4000, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(u32RegSep, u16Yuv444Md, 0x8000, pstHwCfg->pCtx);
}

static inline void _HalSclDmaSetRot(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    short unsigned int u16Val;

    switch (pstHwCfg->u32Val1)
    {
        case E_HAL_SCL_ROTATION_90:
            u16Val = 0x10;
            break;
        case E_HAL_SCL_ROTATION_180:
            u16Val = 0x20;
            break;
        case E_HAL_SCL_ROTATION_270:
            u16Val = 0x30;
            break;
        default:
            u16Val = 0;
            break;
    }
    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        HalUtilityW2BYTEMSK(0x122602, u16Val, 0x30, pstHwCfg->pCtx);
    }
}

static void _HalSclDmaSetMirror(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x122004 + u32RegIdx, pstHwCfg->u32Val1 ? 0x2000 : 0, 0x2000, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x122004 + u32RegIdx, pstHwCfg->u32Val2 ? 0x400 : 0, 0x400, pstHwCfg->pCtx);
}

static inline void _HalSclDmaSetFlip(HalSetHwConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSK(0x122004 + u32RegIdx, pstHwCfg->u32Val1 ? 0x1000 : 0, 0x1000, pstHwCfg->pCtx);
}

static inline void _HalSclDmaSetSize(HalSetHwConfig_t *pstHwCfg, HalSetSizeConfig_t *pstSizeCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;
    unsigned int u32RegW;
    unsigned int u32RegH;
    HalSclHandlerConfig_t *pCtx = pstHwCfg->pCtx;
    MhalSclHandleConfig_t *pstMhalCtx = pCtx ? pCtx->pvSclMhalCtx : NULL;

    if (enPortId == E_HAL_SCL_INPUT_PORT)
    {
        if (pstMhalCtx == NULL)
        {
            return;
        }
        if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT)
        {
            u32RegW = 0x122604;
            u32RegH = 0x122606;
        }
        else
        {
            if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
            {
                u32RegIdx = 0;
            }
            else if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP)
            {
                u32RegIdx = 0x100;
            }
            else
            {
                return;
            }
            u32RegW = 0x121208 + u32RegIdx;
            u32RegH = 0x12120A + u32RegIdx;
        }
    }
    else if (enPortId < E_HAL_SCL_INPUT_PORT)
    {
        u32RegIdx = enPortId * 0x100;
        u32RegW = 0x122008 + u32RegIdx;
        u32RegH = 0x12200A + u32RegIdx;
    }
    else
    {
        return;
    }
    HalUtilityW2BYTE(u32RegW, pstSizeCfg->stHvspOutputSizeCfg.u16Width, pstHwCfg->pCtx);
    HalUtilityW2BYTE(u32RegH, pstSizeCfg->stHvspOutputSizeCfg.u16Height, pstHwCfg->pCtx);
}

static inline unsigned char _HalSclDmaSetOutputMatchline(HalSetHwConfig_t *pstHwCfg, HalSetDmaConfig_t *pstDmaCfg)
{
    HalVpeDmaPort_e enPortId = pstHwCfg->enPortId;
    unsigned int u32RegIdx;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5 || pstDmaCfg->enWdmaType != E_HAL_VPE_WDMA_TYPE_LOW_LATENCY)
    {
        return 0;
    }
    u32RegIdx = enPortId * 0x100;
    HalUtilityW2BYTEMSKDirect(0x12103A, 0x1 << enPortId, 0xFF);
    HalUtilityW2BYTEDirect(0x122084 + u32RegIdx, pstDmaCfg->u16MatchLine, pstHwCfg->pCtx);
    return 1;
}

static inline void _HalSclDmaSetRegenVSyncStartPoint(HalSetHwConfig_t *pstHwCfg)
{
    unsigned int u32Reg;

    switch (pstHwCfg->u32Val1)
    {
        case 0:
            u32Reg = 0x121016;
            break;
        case 1:
            u32Reg = 0x12101C;
            break;
        case 2:
            u32Reg = 0x121022;
            break;
        case 3:
            u32Reg = 0x121028;
            break;
        default:
            return;
    }
    HalUtilityW2BYTE(u32Reg, pstHwCfg->u32Val2, pstHwCfg->pCtx);
}

static inline void _HalSclDmaSetRegenVSyncMode(HalSetHwConfig_t *pstHwCfg)
{
    short unsigned int u16Val;
    short unsigned int u16Mask = 0x6;
    unsigned int u32Reg;

    switch (pstHwCfg->u32Val1)
    {
        case 0:
            u32Reg = 0x121014;
            break;
        case 1:
            u32Reg = 0x12101A;
            break;
        case 2:
            u32Reg = 0x121020;
            break;
        case 3:
            u32Reg = 0x121026;
            break;
        default:
            return;
    }
    if (pstHwCfg->u32Val2 == 2)
    {
        u16Val = 0x4;
    }
    else if (pstHwCfg->u32Val1 == 1)
    {
        u16Val = 0x2;
    }
    else
    {
        u16Val = 0;
    }
    HalUtilityW2BYTEMSK(u32Reg, u16Val, u16Mask, pstHwCfg->pCtx);
}

static inline void _HalSclHwInitDma(HalSclHandlerConfig_t *pCtx)
{
    HalVpeDmaPort_e enPortId;
    HalSetHwConfig_t stHwCfg;

    stHwCfg.pCtx = pCtx;
    stHwCfg.u32Val1 = 1;
    _HalSclDmaSetHandshakeForceAuto(&stHwCfg);
    _HalSclDmaSetDoubleBufHwAuto(&stHwCfg);
    stHwCfg.u32Val1 = 1;
    stHwCfg.u32Val2 = 0;
    _HalSclDmaSetRegenVSyncMode(&stHwCfg);
    stHwCfg.u32Val1 = 0;
    stHwCfg.u32Val2 = 0;
    _HalSclDmaSetRegenVSyncMode(&stHwCfg);
    stHwCfg.u32Val1 = 2;
    stHwCfg.u32Val2 = 2;
    _HalSclDmaSetRegenVSyncMode(&stHwCfg);
    stHwCfg.u32Val2 = 0x700;
    _HalSclDmaSetRegenVSyncStartPoint(&stHwCfg);
    stHwCfg.u32Val1 = 3;
    stHwCfg.u32Val2 = 2;
    _HalSclDmaSetRegenVSyncMode(&stHwCfg);
    stHwCfg.u32Val2 = 0x700;
    _HalSclDmaSetRegenVSyncStartPoint(&stHwCfg);
    stHwCfg.u32Val1 = 0;
    _HalSclDmaSetCscY2RMatrix(&stHwCfg);
    _HalSclDmaSetRdmaCscY2RMatrix(&stHwCfg);
    for (enPortId = E_HAL_SCL_OUTPUT_PORT0; enPortId < E_HAL_SCL_OUTPUT_PORT_NUM; enPortId++)
    {
        stHwCfg.enPortId = enPortId;
        stHwCfg.u32Val1 = 48;
        _HalSclDmaSetReqLen(&stHwCfg);
        _HalSclDmaSetMaxLength(&stHwCfg);
        stHwCfg.u32Val1 = 48;
        _HalSclDmaSetReqTh(&stHwCfg);
        stHwCfg.u32Val1 = 24;
        _HalSclDmaSetReqLenC(&stHwCfg);
        _HalSclDmaSetReqThC(&stHwCfg);
        stHwCfg.u32Val1 = 1;
        _HalSclDmaSetOneTrigModeEn(&stHwCfg);
        _HalSclDmaSetOneTrigModeRefVsync(&stHwCfg);
        _HalSclDmaSetFrameDoneIntDependOnTrigSync(&stHwCfg);
    }
    stHwCfg.enPortId = E_HAL_SCL_INPUT_PORT;
    stHwCfg.u32Val1 = 32;
    _HalSclDmaSetReqLen(&stHwCfg);
    _HalSclDmaSetMaxLength(&stHwCfg);
    stHwCfg.u32Val1 = 32;
    _HalSclDmaSetReqTh(&stHwCfg);
    stHwCfg.u32Val1 = 16;
    _HalSclDmaSetReqLenC(&stHwCfg);
    stHwCfg.u32Val1 = 16;
    _HalSclDmaSetReqThC(&stHwCfg);
}

static inline void _HalSclHwSetDmaBind(HalSclHandlerConfig_t *pCtx)
{
    HalVpeDmaPort_e enPortId;
    HalSclHwCtxConfig_t *pstHalHwCtx = pCtx->pvSclHalHwCtx;
    MhalSclHandleConfig_t *pstMhalCtx = pCtx->pvSclMhalCtx;
    HalSetHwConfig_t stHwCfg;

    stHwCfg.pCtx = pCtx;
    _HalSclSetBindMux(&stHwCfg);
    stHwCfg.u32Val2 = pstMhalCtx ? pstMhalCtx->eInMode : E_HAL_SCL_INPUT_MODE_ISP;
    for (enPortId = E_HAL_SCL_OUTPUT_PORT0; enPortId < E_HAL_SCL_OUTPUT_PORT_NUM; enPortId++)
    {
        if (pstHalHwCtx->stPortCfg[enPortId].bBind)
        {
            pstHalHwCtx->stPortCfg[enPortId].u8HspTbl = gbSram[E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H + enPortId];
            pstHalHwCtx->stPortCfg[enPortId].u8VspTbl = gbSram[E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_V + enPortId];
            stHwCfg.enPortId = enPortId;
            stHwCfg.u32Val1 = pstHalHwCtx->stPortCfg[enPortId].bDmaEn;
            _HalSclSetPortClkEn(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_INQUIRE_BUF);
            _HalSclDmaSetOneTrigModeEn(&stHwCfg);
            _HalSclDmaSetOneTrigModeRefVsync(&stHwCfg);
            _HalSclDmaSetFrameDoneIntDependOnTrigSync(&stHwCfg);
            _HalSclDmaSetHandshakeForce(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_INQUIRE_BUF);
            _HalSclDmaSetWDMAEn(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_INQUIRE_BUF);
            _HalSclDmaSetCheckFrmEndSignal(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_INQUIRE_BUF);
        }
    }
    if (pstMhalCtx == NULL)
    {
        return;
    }
    if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP)
    {
        if (pstHalHwCtx->stPortCfg[E_HAL_SCL_INPUT_PORT].bBind)
        {
            stHwCfg.pCtx = pCtx;
            stHwCfg.enPortId = E_HAL_SCL_INPUT_PORT;
            stHwCfg.u32Val1 = 1;
            stHwCfg.u32Val2 = pstMhalCtx->eInMode;
            _HalSclDmaSetCheckFrmEndSignal(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_INQUIRE_BUF);
            _HalSclDmaSetRDMAEn(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_INQUIRE_BUF);
        }
    }
    if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT)
    {
        if (pstHalHwCtx->stPortCfg[E_HAL_SCL_INPUT_PORT].bBind)
        {
            stHwCfg.pCtx = pCtx;
            stHwCfg.enPortId = E_HAL_SCL_INPUT_PORT;
            stHwCfg.u32Val1 = 1;
            _HalSclSetBindRotMux(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_INQUIRE_BUF);
            stHwCfg.pCtx = pCtx;
            stHwCfg.enPortId = E_HAL_SCL_OUTPUT_PORT5;
            stHwCfg.u32Val1 = 1;
            _HalSclSetPortClkEn(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_INQUIRE_BUF);
        }
        if (pstHalHwCtx->stPortCfg[E_HAL_ROT_OUTPUT_PORT].bBind)
        {
            stHwCfg.pCtx = pCtx;
            stHwCfg.enPortId = E_HAL_ROT_OUTPUT_PORT;
            stHwCfg.u32Val1 = 1;
            _HalSclSetRotClkEn(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_INQUIRE_BUF);
        }
    }
}

void HalSclHwSetHvspSRAMTbl(unsigned int u32Sram, HalSclHandlerConfig_t *pCtx)
{
    unsigned int u32Reg = 0x121A82;

    _HalSclHvspSRAMDumpHVSP(u32Sram, u32Reg, E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_V, pCtx);
    _HalSclHvspSRAMDumpHVSP(u32Sram, u32Reg, E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H, pCtx);
}

static inline void _HalSclHwSetHvspSRAMDump(HalSclHvspSramDumpType_e enDump, unsigned int u32Sram, HalSclHandlerConfig_t *pCtx)
{
    unsigned int u32Reg;

    switch (enDump)
    {
        case E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_V:
        case E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H:
            u32Reg = 0x121A82;
            break;
        case E_HAL_SCL_HVSP_SRAM_DUMP_HVSP1_V:
        case E_HAL_SCL_HVSP_SRAM_DUMP_HVSP1_H:
            u32Reg = 0x121B82;
            break;
        case E_HAL_SCL_HVSP_SRAM_DUMP_HVSP2_V:
        case E_HAL_SCL_HVSP_SRAM_DUMP_HVSP2_H:
            u32Reg = 0x121C82;
            break;
        case E_HAL_SCL_HVSP_SRAM_DUMP_HVSP3_V:
        case E_HAL_SCL_HVSP_SRAM_DUMP_HVSP3_H:
            u32Reg = 0x121D82;
            break;
        case E_HAL_SCL_HVSP_SRAM_DUMP_HVSP4_V:
        case E_HAL_SCL_HVSP_SRAM_DUMP_HVSP4_H:
            u32Reg = 0x121E82;
            break;
        case E_HAL_SCL_HVSP_SRAM_DUMP_HVSP5_V:
        case E_HAL_SCL_HVSP_SRAM_DUMP_HVSP5_H:
            u32Reg = 0x121F82;
            break;
        default:
            return;
    }
    if (!gbForceSram[enDump] || gpvHvspFilterTbl[enDump] || !gbHvspSramInit)
    {
        _HalSclHvspSRAMDumpHVSP(u32Sram, u32Reg, enDump, pCtx);
        _HalSclHvspFreeSramDumpBuffer(enDump);
    }
}

static inline unsigned int _HalSclHvspGetFilter(unsigned int u32Ratio, unsigned char u8UseLPF)
{
    unsigned int u32Sram;

    if (u32Ratio == 0 || u32Ratio == 0x100000)
    {
        u32Sram = u8UseLPF ? 0x11 : 0x04;
    }
    else if (u32Ratio < 0x100000)
    {
        if (u32Ratio > 0x80000 && u32Ratio < 0xCCCCC)
        {
            u32Sram = 0x01;
        }
        else
        {
            u32Sram = 0x04;
        }
    }
    else if (u32Ratio > 0x1AAAAA)
    {
        u32Sram = 0x10;
    }
    else if (u32Ratio > 0x12D2D2)
    {
        u32Sram = 0x00;
    }
    else
    {
        u32Sram = 0x04;
    }
    return u32Sram;
}

static void _HalSclHvspSetFilterDynamic(HalSetHwConfig_t *pstHwCfg, unsigned char u8UseLPF)
{
    HalSclHvspSramDumpType_e enDump;
    unsigned int u32Sram;
    HalSclHandlerConfig_t *pCtx;
    HalSclHwCtxConfig_t *pstHalHwCtx;

    enDump = ((pstHwCfg->u32Val1 == 1) ? E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H : E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_V) + pstHwCfg->enPortId;
    if (gbForceSram[enDump])
    {
        return;
    }
    u32Sram = _HalSclHvspGetFilter(pstHwCfg->u32Val2, u8UseLPF);
    pCtx = pstHwCfg->pCtx;
    if (pCtx)
    {
        pstHalHwCtx = pCtx->pvSclHalHwCtx;
        if (pstHwCfg->u32Val1 == 1)
        {
            pstHalHwCtx->stPortCfg[pstHwCfg->enPortId].u8HspTbl = u32Sram;
        }
        else
        {
            pstHalHwCtx->stPortCfg[pstHwCfg->enPortId].u8VspTbl = u32Sram;
        }
    }
    HAL_SCL_DBG(HAL_SCL_DBG_LV_HVSP(), "[%s] [%s @ %d] PortId=%d SramDump=%d Tbl=%x HwTbl=%x Ctx:0x%p\n", "HAL_SCL_IF",
                __FUNCTION__, 2988, pstHwCfg->enPortId, enDump, u32Sram, gbSram[enDump], pCtx);
}

static inline void _HalSclHwSetHvspConfig(HalSetHwConfig_t *pstHwCfg, HalSetSizeConfig_t *pstSizeCfg)
{
    unsigned int u32Width;

    pstHwCfg->u32Val1 = _HalSclGetEnScaling(pstHwCfg, pstSizeCfg, 1);
    pstHwCfg->u32Val2 = pstSizeCfg->stFilterCfg.enType;
    _HalSclHvspSetScalingHoEn(pstHwCfg);
    _HalSclHvspSetHorizotnalScalingConfig(pstHwCfg, pstSizeCfg->u32HspRatio ? pstSizeCfg->u32HspRatio : 0x100000);
    if (pstSizeCfg->stFilterCfg.enType == E_HAL_SCL_FILTER_AUTO || pstSizeCfg->stFilterCfg.enType == E_HAL_SCL_FILTER_BICUBIC)
    {
        pstHwCfg->u32Val1 = 1;
        pstHwCfg->u32Val2 = pstSizeCfg->u32HspRatio;
        _HalSclHvspSetFilterDynamic(pstHwCfg, pstSizeCfg->bUseHLpf);
    }
    pstHwCfg->u32Val1 = _HalSclGetEnScaling(pstHwCfg, pstSizeCfg, 0);
    pstHwCfg->u32Val2 = pstSizeCfg->stFilterCfg.enType;
    _HalSclHvspSetScalingVeEn(pstHwCfg);
    _HalSclHvspSetVerticalScalingConfig(pstHwCfg, pstSizeCfg->u32VspRatio ? pstSizeCfg->u32VspRatio : 0x100000);
    if (pstSizeCfg->stFilterCfg.enType == E_HAL_SCL_FILTER_AUTO || pstSizeCfg->stFilterCfg.enType == E_HAL_SCL_FILTER_BICUBIC)
    {
        pstHwCfg->u32Val1 = 0;
        pstHwCfg->u32Val2 = pstSizeCfg->u32VspRatio;
        _HalSclHvspSetFilterDynamic(pstHwCfg, pstSizeCfg->bUseVLpf);
    }
    if (pstSizeCfg->u32HspRatio == 0 && pstSizeCfg->u32VspRatio == 0)
    {
        pstHwCfg->u32Val1 = 1;
        if (pstHwCfg->enPortId <= E_HAL_SCL_OUTPUT_PORT1)
        {
            u32Width = 0x2000;
        }
        else if (pstHwCfg->enPortId <= E_HAL_SCL_OUTPUT_PORT4)
        {
            u32Width = 3840;
        }
        else if (pstHwCfg->enPortId == E_HAL_SCL_OUTPUT_PORT5)
        {
            u32Width = 4096;
        }
        else
        {
            u32Width = 0;
        }
        if (pstSizeCfg->stDdaOutputSizeCfg.u16Width <= u32Width)
        {
            pstHwCfg->u32Val1 = 0;
        }
    }
    else
    {
        pstHwCfg->u32Val1 = 0;
    }
    _HalSclHvspSetBypassEn(pstHwCfg);
    pstHwCfg->u32Val1 = pstSizeCfg->stDdaOutputSizeCfg.u16Width;
    pstHwCfg->u32Val2 = pstSizeCfg->stDdaOutputSizeCfg.u16Height;
    _HalSclHvspSetHVSPInputSize(pstHwCfg);
    pstHwCfg->u32Val1 = pstSizeCfg->stHvspOutputSizeCfg.u16Width;
    pstHwCfg->u32Val2 = pstSizeCfg->stHvspOutputSizeCfg.u16Height;
    _HalSclHvspSetHVSPOutputSize(pstHwCfg);
}

static inline void _HalSclHvspSetDdaConfig(HalSetHwConfig_t *pstHwCfg, HalSetSizeConfig_t *pstSizeCfg)
{
    pstHwCfg->u32Val1 = pstSizeCfg->u32DdaHspRatio ? 1 : 0;
    if (pstSizeCfg->u32DdaHspRatio == 0 && pstSizeCfg->u32DdaVspRatio)
    {
        pstHwCfg->u32Val1 = 1;
        pstSizeCfg->u32DdaHspRatio = 4096;
    }
    _HalSclHvspSetDdaHorizotnalScalingConfig(pstHwCfg, pstSizeCfg->u32DdaHspRatio);
    pstHwCfg->u32Val1 = pstSizeCfg->u32DdaVspRatio ? 1 : 0;
    _HalSclHvspSetDdaVerticalScalingConfig(pstHwCfg, pstSizeCfg->u32DdaVspRatio);
    pstHwCfg->u32Val1 = pstSizeCfg->stPreCropCfg.bCropEn ? pstSizeCfg->stPreCropCfg.stCropWin.u16Width : pstSizeCfg->stSrcSizeCfg.u16Width;
    pstHwCfg->u32Val2 = pstSizeCfg->stPreCropCfg.bCropEn ? pstSizeCfg->stPreCropCfg.stCropWin.u16Height : pstSizeCfg->stSrcSizeCfg.u16Height;
    _HalSclHvspSetDdaInputSize(pstHwCfg);
    pstHwCfg->u32Val1 = pstSizeCfg->stDdaOutputSizeCfg.u16Width;
    pstHwCfg->u32Val2 = pstSizeCfg->stDdaOutputSizeCfg.u16Height;
    _HalSclHvspSetDdaOutputSize(pstHwCfg);
}

static void _HalSclHwSetPatGen(HalSetHwConfig_t *pstHwCfg, HalSetInputConfig_t *pstInputCfg)
{
    short unsigned int u16HFrontPorch, u16VFrontPorch;
    short unsigned int u16VSync_St, u16HSync_St, u16VSyncWidth, u16HSyncWidth, u16HActive, u16VActive;
    short unsigned int u16VBackPorch, u16HBackPorch, u16Htt, u16Vtt;
    unsigned char u8PatWidth, u8PatHeight;
    unsigned int u32bEn;
    unsigned int u32bSelf;

    u32bEn = pstHwCfg->u32Val1;
    u32bSelf = pstHwCfg->u32Val2;
    if (u32bEn)
    {
        u16HActive = pstInputCfg->stSrcSizeCfg.u16Width;
        u16VActive = pstInputCfg->stSrcSizeCfg.u16Height;
        u16Htt = u16HActive * 13 / 10;
        u16Vtt = u16VActive * 13 / 10;
        u16VSync_St = 1;
        u16HSync_St = 4;
        u16VSyncWidth = 5;
        u16HSyncWidth = 44;
        u16VBackPorch = (u16Vtt - u16VActive - u16VSyncWidth) / 2;
        u16HBackPorch = (u16Htt - u16HActive - u16HSyncWidth) / 2;
        u16VFrontPorch = u16Vtt - u16VActive - u16VSyncWidth - u16VBackPorch;
        u16HFrontPorch = u16Htt - u16HActive - u16HSyncWidth - u16HBackPorch;
        if ((u16VSync_St + u16VSyncWidth + u16VBackPorch + u16VActive - 1) <= 1124)
        {
            pstHwCfg->u32Val1 = 0xFFFF;
            _HalSclHvspSetPatTgVtt(pstHwCfg);
        }
        pstHwCfg->u32Val1 = u16Vtt;
        _HalSclHvspSetPatTgVtt(pstHwCfg);
        pstHwCfg->u32Val1 = u16VSync_St;
        _HalSclHvspSetPatTgVsyncSt(pstHwCfg);
        pstHwCfg->u32Val1 = u16VSync_St + u16VSyncWidth - 1;
        _HalSclHvspSetPatTgVsyncEnd(pstHwCfg);
        pstHwCfg->u32Val1 = u16VSync_St + u16VSyncWidth + u16VBackPorch;
        _HalSclHvspSetPatTgVdeSt(pstHwCfg);
        pstHwCfg->u32Val1 = u16VSync_St + u16VSyncWidth + u16VBackPorch + u16VActive - 1;
        _HalSclHvspSetPatTgVdeEnd(pstHwCfg);
        pstHwCfg->u32Val1 = u16VSync_St + u16VSyncWidth + u16VBackPorch;
        _HalSclHvspSetPatTgVfdeSt(pstHwCfg);
        pstHwCfg->u32Val1 = u16VSync_St + u16VSyncWidth + u16VBackPorch + u16VActive - 1;
        _HalSclHvspSetPatTgVfdeEnd(pstHwCfg);
        pstHwCfg->u32Val1 = u16Htt;
        _HalSclHvspSetPatTgHtt(pstHwCfg);
        pstHwCfg->u32Val1 = u16HSync_St;
        _HalSclHvspSetPatTgHsyncSt(pstHwCfg);
        pstHwCfg->u32Val1 = u16HSync_St + u16HSyncWidth - 1;
        _HalSclHvspSetPatTgHsyncEnd(pstHwCfg);
        pstHwCfg->u32Val1 = u16HSync_St + u16HSyncWidth + u16HBackPorch;
        _HalSclHvspSetPatTgHdeSt(pstHwCfg);
        pstHwCfg->u32Val1 = u16HSync_St + u16HSyncWidth + u16HBackPorch + u16HActive - 1;
        _HalSclHvspSetPatTgHdeEnd(pstHwCfg);
        pstHwCfg->u32Val1 = u16HSync_St + u16HSyncWidth + u16HBackPorch;
        _HalSclHvspSetPatTgHfdeSt(pstHwCfg);
        pstHwCfg->u32Val1 = u16HSync_St + u16HSyncWidth + u16HBackPorch + u16HActive - 1;
        _HalSclHvspSetPatTgHfdeEnd(pstHwCfg);
        if (u16HActive < 0x800)
        {
            u8PatWidth = u16HActive >> 3;
        }
        else if (u16HActive < 0x1000)
        {
            u8PatWidth = u16HActive >> 4;
        }
        else if (u16HActive < 0x2000)
        {
            u8PatWidth = u16HActive >> 5;
        }
        else
        {
            u8PatWidth = u16HActive >> 6;
        }
        if (u16VActive < 0x800)
        {
            u8PatHeight = u16VActive >> 3;
        }
        else if (u16VActive < 0x1000)
        {
            u8PatHeight = u16VActive >> 4;
        }
        else if (u16HActive < 0x2000)
        {
            u8PatHeight = u16VActive >> 5;
        }
        else
        {
            u8PatHeight = u16VActive >> 6;
        }
        pstHwCfg->u32Val1 = u8PatWidth;
        pstHwCfg->u32Val2 = u8PatHeight;
        _HalSclHvspSetTestPatSize(pstHwCfg);
        pstHwCfg->u32Val1 = (pstInputCfg->enPortIPMux == E_HAL_SCL_IP_MUX_PAT_TGEN_YUV) ? 1 : 0;
        _HalSclHvspSetTestPatMux(pstHwCfg);
        pstHwCfg->u32Val1 = u32bEn;
        pstHwCfg->u32Val2 = u32bSelf;
    }
    else
    {
        pstHwCfg->u32Val2 = 0;
    }
    _HalSclHvspSetPatTgEn(pstHwCfg);
}

static inline void _HalSclHwRegFlipWriteDummyBeforeFire(HalSclHandlerConfig_t *pCtx)
{
    MhalSclHandleConfig_t *pstMhalCtx = pCtx->pvSclMhalCtx;
    unsigned int u32Reg;

    if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_VIF)
    {
        u32Reg = 0x121DB0;
    }
    else if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        u32Reg = 0x1214C2;
    }
    else if (pstMhalCtx && (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT))
    {
        u32Reg = 0x122480;
    }
    else
    {
        u32Reg = 0x121AB0;
    }
    HalUtilityW2BYTEMSKDirectCmdq(pCtx, u32Reg, 0, 0x1);
    if (pstMhalCtx)
    {
        switch (pstMhalCtx->eInMode)
        {
            case E_HAL_SCL_INPUT_MODE_ISP:
                HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121AB4, pstMhalCtx->stCtx.u16FenceId, 0xFFFF);
                HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121AB2, 0, 0x2);
                break;
            case E_HAL_SCL_INPUT_MODE_VIF:
                HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121DB4, pstMhalCtx->stCtx.u16FenceId, 0xFFFF);
                HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121DB2, 0, 0x2);
                break;
            case E_HAL_SCL_INPUT_MODE_RDMA:
                HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121FB0, pstMhalCtx->stCtx.u16FenceId, 0xFFFF);
                break;
            case E_HAL_SCL_INPUT_MODE_DIP:
            case E_HAL_SCL_INPUT_MODE_ROT:
                HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121FB4, pstMhalCtx->stCtx.u16FenceId, 0xFFFF);
                break;
            default:
                break;
        }
    }
    HalUtilityW2BYTEMSKDirectCmdqWrite(pCtx);
}

static inline void _HalSclHwRegFlipOpenCmdqIntMsk(HalSclHandlerConfig_t *pCtx)
{
    MhalSclHandleConfig_t *pstMhalCtx = pCtx->pvSclMhalCtx;
    short unsigned int u16BitPos;
    unsigned int u32RegMsk;
    unsigned int u32RegClr;
    HalSclInputPortMode_e eInMode = pstMhalCtx->eInMode;

    if (pstMhalCtx && eInMode == E_HAL_SCL_INPUT_MODE_ROT)
    {
        u16BitPos = 0x8000;
    }
    else if (eInMode == E_HAL_SCL_INPUT_MODE_ISP)
    {
        u16BitPos = 0x100;
    }
    else if (eInMode == E_HAL_SCL_INPUT_MODE_VIF)
    {
        u16BitPos = 0x200;
    }
    else if (eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        u16BitPos = 0x400;
    }
    else if (eInMode == E_HAL_SCL_INPUT_MODE_DIP || eInMode == E_HAL_SCL_INPUT_MODE_ROT)
    {
        u16BitPos = 0x800;
    }
    else
    {
        u16BitPos = 0x100;
    }
    if (eInMode == E_HAL_SCL_INPUT_MODE_VIF)
    {
        u32RegMsk = 0x121048;
        u32RegClr = 0x12104E;
    }
    else if (eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        u32RegMsk = 0x121050;
        u32RegClr = 0x121056;
    }
    else if (eInMode == E_HAL_SCL_INPUT_MODE_DIP || eInMode == E_HAL_SCL_INPUT_MODE_ROT)
    {
        u32RegMsk = 0x121058;
        u32RegClr = 0x12105E;
    }
    else
    {
        u32RegMsk = 0x121040;
        u32RegClr = 0x121046;
    }
    HalUtilityW2BYTEMSKDirectCmdq(pCtx, u32RegMsk, ~u16BitPos, u16BitPos);
    HalUtilityW2BYTEMSKDirectCmdq(pCtx, u32RegClr, u16BitPos, u16BitPos);
}

static inline void _HalSclHwRegFlipWaitDoneEvent(HalSclHandlerConfig_t *pCtx)
{
    HalUtilityAddWaitCmd(pCtx);
}

static inline void _HalSclHwRegFlipThenWaitDoneGet(HalSclHandlerConfig_t *pCtx)
{
    MhalSclHandleConfig_t *pstMhalCtx = pCtx->pvSclMhalCtx;
    short unsigned int u16BitPos;
    unsigned int u32RegClr;
    HalSetHwConfig_t stHwCfg;
    unsigned int u32Reg;

    switch (pstMhalCtx->eInMode)
    {
        case E_HAL_SCL_INPUT_MODE_VIF:
            u32RegClr = 0x12104E;
            break;
        case E_HAL_SCL_INPUT_MODE_RDMA:
            u32RegClr = 0x121056;
            break;
        case E_HAL_SCL_INPUT_MODE_DIP:
        case E_HAL_SCL_INPUT_MODE_ROT:
            u32RegClr = 0x12105E;
            break;
        default:
            u32RegClr = 0x121046;
            break;
    }
    if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT)
    {
        u16BitPos = 0x8000;
        stHwCfg.pCtx = pCtx;
        stHwCfg.enPortId = E_HAL_SCL_INPUT_PORT;
        stHwCfg.u32Val1 = 0;
        _HalSclSetBindRotMux(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_CMDQ_BUF);
        HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x12263C, 0x300, 0x300);
    }
    else if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ISP)
    {
        u16BitPos = 0x100;
    }
    else if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_VIF)
    {
        u16BitPos = 0x200;
    }
    else if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        u16BitPos = 0x400;
    }
    else if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT)
    {
        u16BitPos = 0x800;
    }
    else
    {
        u16BitPos = 0x100;
    }
    if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_VIF)
    {
        u32Reg = 0x121DB0;
    }
    else if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        u32Reg = 0x1214C2;
    }
    else if (pstMhalCtx && (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT))
    {
        u32Reg = 0x122480;
    }
    else
    {
        u32Reg = 0x121AB0;
    }
    HalUtilityW2BYTEMSKDirectCmdq(pCtx, u32Reg, 0x1, 0x1);
    if (pstMhalCtx)
    {
        switch (pstMhalCtx->eInMode)
        {
            case E_HAL_SCL_INPUT_MODE_ISP:
                HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121AB6, pstMhalCtx->stCtx.u16FenceId, 0xFFFF);
                break;
            case E_HAL_SCL_INPUT_MODE_VIF:
                HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121DB6, pstMhalCtx->stCtx.u16FenceId, 0xFFFF);
                break;
            case E_HAL_SCL_INPUT_MODE_RDMA:
                HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121FB2, pstMhalCtx->stCtx.u16FenceId, 0xFFFF);
                break;
            case E_HAL_SCL_INPUT_MODE_DIP:
            case E_HAL_SCL_INPUT_MODE_ROT:
                HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121FB6, pstMhalCtx->stCtx.u16FenceId, 0xFFFF);
                break;
            default:
                break;
        }
    }
    HalUtilityW2BYTEMSKDirectCmdq(pCtx, u32RegClr, u16BitPos, u16BitPos);
    HalUtilityW2BYTEMSKDirectCmdqWrite(pCtx);
}

static inline void _HalSclHwRegFlipSetDoneDummy(HalSclHandlerConfig_t *pCtx)
{
    MhalSclHandleConfig_t *pstMhalCtx = pCtx->pvSclMhalCtx;
    HalSclHwCtxConfig_t *pstHalHwCtx = pCtx->pvSclHalHwCtx;
    short unsigned int u16PortId;
    short unsigned int u16Dummy;

    HAL_SCL_DBG(HAL_SCL_DBG_LV_FLIP(), "[%s] [%s @ %d] InPort:%d Ctx:0x%p CMDQ:0x%p FC=%hu\n", "HAL_SCL", __FUNCTION__, 3278,
                pstMhalCtx->eInMode, pCtx, pstMhalCtx->CmdqHandler, pstMhalCtx->stCtx.u16FenceId);
    if (gbHistints)
    {
        u16Dummy = 0;
        for (u16PortId = 0; u16PortId < E_HAL_SCL_OUTPUT_PORT_NUM; u16PortId++)
        {
            if (pstHalHwCtx->stPortCfg[u16PortId].bBind && pstMhalCtx->stCtx.bEn[u16PortId])
            {
                u16Dummy |= (0x1 << u16PortId);
            }
        }
        if (pstMhalCtx)
        {
            switch (pstMhalCtx->eInMode)
            {
                case E_HAL_SCL_INPUT_MODE_ISP:
                    HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121BB0, u16Dummy, 0xFF);
                    HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121BB2, 0, u16Dummy);
                    break;
                case E_HAL_SCL_INPUT_MODE_VIF:
                    HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121EB0, u16Dummy, 0xFF);
                    HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121EB2, 0, u16Dummy);
                    break;
                case E_HAL_SCL_INPUT_MODE_RDMA:
                    HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121BB4, u16Dummy, 0xFF);
                    HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121BB6, 0, u16Dummy);
                    break;
                case E_HAL_SCL_INPUT_MODE_DIP:
                    HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121EB4, u16Dummy, 0xFF);
                    HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121EB6, 0, u16Dummy);
                    break;
                case E_HAL_SCL_INPUT_MODE_ROT:
                    HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121EB4, 0x80, 0xFF);
                    HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121EB6, 0, u16Dummy);
                    break;
                default:
                    break;
            }
        }
    }
    if (pstMhalCtx)
    {
        if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ISP)
        {
            HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121AB2, 0x2, 0x2);
        }
        else if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_VIF)
        {
            HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x121DB2, 0x2, 0x2);
        }
    }
    HalUtilityW2BYTEMSKDirectCmdqWrite(pCtx);
}

static inline short unsigned int _HalSclHwCalPollingTime(HalSclHandlerConfig_t *pCtx)
{
    MhalSclHandleConfig_t *pstMhalCtx = pCtx->pvSclMhalCtx;
    HalSclHwCtxConfig_t *pstHalHwCtx = pCtx->pvSclHalHwCtx;
    short unsigned int u16PollingTime = 0;
    short unsigned int u16MaxSize = 0;
    short unsigned int u16PortId;

    for (u16PortId = 0; u16PortId < E_HAL_SCL_OUTPUT_PORT_NUM; u16PortId++)
    {
        if (pstHalHwCtx->stPortCfg[u16PortId].bBind && pstMhalCtx->stCtx.bEn[u16PortId])
        {
            if (u16MaxSize < pstMhalCtx->stCtx.stPortSizeCfg[u16PortId].u16Height)
            {
                u16MaxSize = pstMhalCtx->stCtx.stPortSizeCfg[u16PortId].u16Height;
            }
        }
    }
    if (u16MaxSize && pstMhalCtx->stCtx.stInputCfg.u16Height)
    {
        u16PollingTime = (pstMhalCtx->stCtx.stInputCfg.u16Height / u16MaxSize) * (33000 / pstMhalCtx->stCtx.stInputCfg.u16Height);
    }
    return u16PollingTime;
}

static inline void _HalSclHwSetDelayToFlipNextFrame(HalSclHandlerConfig_t *pCtx)
{
    MhalSclHandleConfig_t *pstMhalCtx = pCtx->pvSclMhalCtx;
    short unsigned int u16PollingTime;

    if (pstMhalCtx && (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ISP || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_VIF))
    {
        u16PollingTime = _HalSclHwCalPollingTime(pCtx);
        if (u16PollingTime > 1000)
        {
            u16PollingTime = 1000;
        }
        if (u16PollingTime == 0)
        {
            u16PollingTime = 1;
        }
        HalUtilityAddDelayCmd(pCtx, u16PollingTime);
    }
}

static inline void _HalSclHwUpdateHvspTbl(HalSclHandlerConfig_t *pCtx, HalSetRegFilpConfig_t *pstRegFlipCfg)
{
    HalVpeDmaPort_e enPortId;
    HalSclHwCtxConfig_t *pstHalHwCtx = pCtx->pvSclHalHwCtx;
    HalSclCtxCMDBufType_e enType;
    void *pvBuf;
    unsigned int u32Cnt = 0;

    for (enPortId = E_HAL_SCL_OUTPUT_PORT0; enPortId < E_HAL_SCL_OUTPUT_PORT_NUM; enPortId++)
    {
        if (!pstHalHwCtx->stPortCfg[enPortId].bBind || !pstRegFlipCfg->bTrigEn[enPortId])
        {
            continue;
        }
        if (pstHalHwCtx->stPortCfg[enPortId].u8HspTbl != 0x04
            && pstHalHwCtx->stPortCfg[enPortId].u8HspTbl != gbSram[E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H + enPortId])
        {
            enType = _HalSclHvspSRAMGetType(pstHalHwCtx->stPortCfg[enPortId].u8HspTbl, E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H + enPortId);
            pvBuf = HalUtilityPrepareSRAMTbl(enPortId, enType, &u32Cnt);
            HAL_SCL_DBG(HAL_SCL_DBG_LV_HVSP(), "[%s] [%s @ %d] PortId=%d SramType=%d HspTbl=%x HwHspTbl=%x @:0x%p Ctx:0x%p\n",
                        "HAL_SCL_IF", __FUNCTION__, 3402, enPortId, enType, pstHalHwCtx->stPortCfg[enPortId].u8HspTbl,
                        gbSram[E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H + enPortId], pvBuf, pCtx);
            if (pvBuf)
            {
                HalUtilityW2BYTEMSKTblWrite(pCtx, pvBuf, u32Cnt);
                gbSram[E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H + enPortId] = pstHalHwCtx->stPortCfg[enPortId].u8HspTbl;
            }
        }
        if (pstHalHwCtx->stPortCfg[enPortId].u8VspTbl != 0x04
            && pstHalHwCtx->stPortCfg[enPortId].u8VspTbl != gbSram[E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_V + enPortId])
        {
            enType = _HalSclHvspSRAMGetType(pstHalHwCtx->stPortCfg[enPortId].u8VspTbl, E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_V + enPortId);
            pvBuf = HalUtilityPrepareSRAMTbl(enPortId, enType, &u32Cnt);
            HAL_SCL_DBG(HAL_SCL_DBG_LV_HVSP(), "[%s] [%s @ %d] PortId=%d SramType=%d VspTbl=%x HwVspTbl=%x @:0x%p Ctx:0x%p\n",
                        "HAL_SCL_IF", __FUNCTION__, 3418, enPortId, enType, pstHalHwCtx->stPortCfg[enPortId].u8VspTbl,
                        gbSram[E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_V + enPortId], pvBuf, pCtx);
            if (pvBuf)
            {
                HalUtilityW2BYTEMSKTblWrite(pCtx, pvBuf, u32Cnt);
                gbSram[E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_V + enPortId] = pstHalHwCtx->stPortCfg[enPortId].u8VspTbl;
            }
        }
    }
}

void HalSclHwSetFclk1Clock(unsigned int u32Clk)
{
    short unsigned int u16Val;

    switch (u32Clk)
    {
        case 0:
            u16Val = 0x01;
            break;
        case 480000000:
            u16Val = 0x00;
            break;
        case 432000000:
            u16Val = 0x04;
            break;
        case 384000000:
            u16Val = 0x08;
            break;
        case 320000000:
            u16Val = 0x0C;
            break;
        case 288000000:
            u16Val = 0x10;
            break;
        case 240000000:
            u16Val = 0x14;
            break;
        case 172800000:
            u16Val = 0x18;
            break;
        case 123400000:
            u16Val = 0x1C;
            break;
        default:
            u16Val = 0x00;
            break;
    }
    HalUtilityW2BYTEMSKDirect(0x1038C8, u16Val, 0x1F);
}

unsigned int HalSclHwGetDefaultFclk1Clock(unsigned int u32IsOD, unsigned int *pu32DefClkIdx)
{
    unsigned int u32DefClkVal;

    if (u32IsOD)
    {
        u32DefClkVal = m_stSclClkOptionTbl[0].u32ClkSpeed;
        *pu32DefClkIdx = m_stSclClkOptionTbl[0].u32ClkIdx;
    }
    else
    {
        u32DefClkVal = m_stSclClkOptionTbl[1].u32ClkSpeed;
        *pu32DefClkIdx = m_stSclClkOptionTbl[1].u32ClkIdx;
    }
    return u32DefClkVal;
}

unsigned int HalSclHwGetFclk1ClockRateByIdx(unsigned int u32Idx)
{
    return m_stSclClkOptionTbl[u32Idx].u32ClkSpeed;
}

unsigned int HalSclHwGetSupportFclk1ClockNum(void)
{
    return sizeof(m_stSclClkOptionTbl) / sizeof(HalSclClk_t);
}

void HalSclHwShowAllFclk1Clock(void)
{
    unsigned int u32Idx;

    for (u32Idx = 0; u32Idx < sizeof(m_stSclClkOptionTbl) / sizeof(HalSclClk_t); u32Idx++)
    {
        HAL_SCL_INFO("[%s] Clock Idx [%d] Val [%d]\r\n ", "HAL_SCL", u32Idx, m_stSclClkOptionTbl[u32Idx].u32ClkSpeed);
    }
}

inline unsigned char HalSclHwSetJpeLock(HalSclHandlerConfig_t *pCtx, HalVpeDmaPort_e enPortId, unsigned char u8bLock)
{
    unsigned int u32Cnt = 0;
    short unsigned int u16Dummy;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return 0;
    }
    while (HalUtilityR2BYTEDirect(0x10030A) != 0x1)
    {
        HalUtilityW2BYTEMSKDirect(0x10030A, 0x1, 0x3);
        u32Cnt++;
        if (u32Cnt > HAL_SCL_LOCK_RETRY)
        {
            HAL_SCL_ERR("[%s] [%s @ %d] Can't get Lock\n", "HAL_SCL", __FUNCTION__, 3506);
            return 0;
        }
    }
    u16Dummy = HalUtilityR2BYTEDirect(0x122180);
    if (u16Dummy == 0)
    {
        if (u8bLock)
        {
            HalUtilityW2BYTEMSKDirect(0x122180, 0xBE10 | enPortId, 0xFFFF);
        }
    }
    else if ((u16Dummy & 0xBE10) == 0xBE10 && (u16Dummy & 0xF) == enPortId && !u8bLock)
    {
        HalUtilityW2BYTEMSKDirect(0x122180, 0, 0xFFFF);
    }
    HalUtilityW2BYTEMSKDirect(0x10030A, 0, 0x3);
    return 0;
}

inline unsigned char HalSclHwGetJpeLock(MhalSclHandleConfig_t *pvSclMhalCtx, HalVpeDmaPort_e enPortId)
{
    unsigned char bRet;
    volatile HalVpeDmaPort_e enPort;
    unsigned int u32Cnt = 0;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return 0;
    }
    while (HalUtilityR2BYTEDirect(0x10030A) != 0x1)
    {
        HalUtilityW2BYTEMSKDirect(0x10030A, 0x1, 0x3);
        u32Cnt++;
        if (u32Cnt > HAL_SCL_LOCK_RETRY)
        {
            HAL_SCL_ERR("[%s] [%s @ %d] Can't get Lock\n", "HAL_SCL", __FUNCTION__, 3543);
            return 0;
        }
    }
    enPort = HalUtilityR2BYTEMaskDirect(0x122180, 0xFFFF);
    if ((enPort & 0xBE10) == 0xBE10 && (enPort & 0xF) == enPortId)
    {
        bRet = 1;
    }
    else if (enPort == 0)
    {
        HAL_SCL_DBG(HAL_SCL_DBG_LV_HVSP(), "[%s] [%s @ %d] W/O Locked Jpe\n", "HAL_SCL", __FUNCTION__, 3582);
        bRet = 2;
    }
    else
    {
        bRet = 0;
    }
    HalUtilityW2BYTEMSKDirect(0x10030A, 0, 0x3);
    return bRet;
}

unsigned char HalSclHwSetJpdLock(HalSclHandlerConfig_t *pCtx, unsigned char u8bLock)
{
    MhalSclHandleConfig_t *pvSclMhalCtx = pCtx->pvSclMhalCtx;
    unsigned int u32Cnt = 0;
    short unsigned int u16Dummy;

    while (HalUtilityR2BYTEDirect(0x10030A) != 0x1)
    {
        HalUtilityW2BYTEMSKDirect(0x10030A, 0x1, 0x3);
        u32Cnt++;
        if (u32Cnt > HAL_SCL_LOCK_RETRY)
        {
            HAL_SCL_ERR("[%s] [%s @ %d] Can't get Lock\n", "HAL_SCL", __FUNCTION__, 3598);
            return 0;
        }
    }
    u16Dummy = HalUtilityR2BYTEDirect(0x122280);
    if (u16Dummy == 0)
    {
        if (u8bLock)
        {
            HalUtilityW2BYTEMSKDirect(0x122280, 0xBE10 | pvSclMhalCtx->eInMode, 0xFFFF);
        }
    }
    else if ((u16Dummy & 0xBE10) == 0xBE10 && (u16Dummy & 0xF) == pvSclMhalCtx->eInMode && !u8bLock)
    {
        HalUtilityW2BYTEMSKDirect(0x122280, 0, 0xFFFF);
    }
    HalUtilityW2BYTEMSKDirect(0x10030A, 0, 0x3);
    return 0;
}

unsigned char HalSclHwGetJpdLock(MhalSclHandleConfig_t *pvSclMhalCtx)
{
    unsigned char bRet;
    volatile HalSclInputPortMode_e enPort;
    unsigned int u32Cnt = 0;

    while (HalUtilityR2BYTEDirect(0x10030A) != 0x1)
    {
        HalUtilityW2BYTEMSKDirect(0x10030A, 0x1, 0x3);
        u32Cnt++;
        if (u32Cnt > HAL_SCL_LOCK_RETRY)
        {
            HAL_SCL_ERR("[%s] [%s @ %d] Can't get Lock\n", "HAL_SCL", __FUNCTION__, 3626);
            return 0;
        }
    }
    enPort = HalUtilityR2BYTEMaskDirect(0x122280, 0xFFFF);
    if ((enPort & 0xBE10) == 0xBE10 && (enPort & 0xF) == pvSclMhalCtx->eInMode)
    {
        bRet = 1;
    }
    else if (enPort == 0)
    {
        HAL_SCL_DBG(HAL_SCL_DBG_LV_HVSP(), "[%s] [%s @ %d] W/O Locked Jpd\n", "HAL_SCL", __FUNCTION__, 3639);
        bRet = 2;
    }
    else
    {
        bRet = 0;
    }
    HalUtilityW2BYTEMSKDirect(0x10030A, 0, 0x3);
    return bRet;
}

inline unsigned char HalSclHwSetVencLock(HalSclHandlerConfig_t *pCtx, HalVpeDmaPort_e enPortId, unsigned char u8bLock)
{
    unsigned int u32Cnt = 0;
    short unsigned int u16Dummy;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return 0;
    }
    while (HalUtilityR2BYTEDirect(0x10030A) != 0x1)
    {
        HalUtilityW2BYTEMSKDirect(0x10030A, 0x1, 0x3);
        u32Cnt++;
        if (u32Cnt > HAL_SCL_LOCK_RETRY)
        {
            HAL_SCL_ERR("[%s] [%s @ %d] Can't get Lock\n", "HAL_SCL", __FUNCTION__, 3658);
            return 0;
        }
    }
    u16Dummy = HalUtilityR2BYTEDirect(0x122380);
    if (u16Dummy == 0)
    {
        if (u8bLock)
        {
            HalUtilityW2BYTEMSKDirect(0x122380, 0xBE10 | enPortId, 0xFFFF);
        }
    }
    else if ((u16Dummy & 0xBE10) == 0xBE10 && (u16Dummy & 0xF) == enPortId && !u8bLock)
    {
        HalUtilityW2BYTEMSKDirect(0x122380, 0, 0xFFFF);
    }
    HalUtilityW2BYTEMSKDirect(0x10030A, 0, 0x3);
    return 0;
}

inline unsigned char HalSclHwGetVencLock(MhalSclHandleConfig_t *pvSclMhalCtx, HalVpeDmaPort_e enPortId)
{
    unsigned char bRet;
    volatile HalVpeDmaPort_e enPort;
    unsigned int u32Cnt = 0;

    if (enPortId > E_HAL_SCL_OUTPUT_PORT5)
    {
        return 0;
    }
    while (HalUtilityR2BYTEDirect(0x10030A) != 0x1)
    {
        HalUtilityW2BYTEMSKDirect(0x10030A, 0x1, 0x3);
        u32Cnt++;
        if (u32Cnt > HAL_SCL_LOCK_RETRY)
        {
            HAL_SCL_ERR("[%s] [%s @ %d] Can't get Lock\n", "HAL_SCL", __FUNCTION__, 3695);
            return 0;
        }
    }
    enPort = HalUtilityR2BYTEMaskDirect(0x122380, 0xFFFF);
    if ((enPort & 0xBE10) == 0xBE10 && (enPort & 0xF) == enPortId)
    {
        bRet = 1;
    }
    else if (enPort == 0)
    {
        HAL_SCL_DBG(HAL_SCL_DBG_LV_HVSP(), "[%s] [%s @ %d] W/O Locked Venc\n", "HAL_SCL", __FUNCTION__, 3733);
        bRet = 2;
    }
    else
    {
        bRet = 0;
    }
    HalUtilityW2BYTEMSKDirect(0x10030A, 0, 0x3);
    return bRet;
}

void HalSclHwInit(void)
{
    HalSetHwConfig_t stHwCfg;
    unsigned int idx;
    void *pCtx = NULL;

    if (HalUtilityR2BYTEDirect(0x121CB6) & 0x1)
    {
        return;
    }
    if (CamOsChipRevision() == 2)
    {
        for (idx = 0; idx < E_HAL_SCL_OUTPUT_PORT_NUM; idx++)
        {
            HalUtilityW2BYTEMSKDirect(0x1214C0 + idx * 0x100, 0x1, 0xFFFF);
        }
    }
    HalUtilityW2BYTEMSKDirect(0x121010, 0x80, 0x80);
    HalUtilityW2BYTEMSKDirect(0x121024, 0xFF, 0xFFFF);
    HalUtilityW2BYTEMSKDirect(0x121034, 0x1000, 0xFF00);
    HalUtilityW2BYTEMSKDirect(0x121034, 0x10, 0xFF);
    HalUtilityW2BYTEMSKDirect(0x121036, 0x8, 0xFF);
    HalUtilityW2BYTEMSKDirect(0x121038, 0, 0x1);
    HalUtilityW2BYTEMSKDirect(0x121038, 0, 0xE);
    HalUtilityW2BYTEMSKDirect(0x121038, 0xC00, 0xFF00);
    HalUtilityW2BYTEMSKDirect(0x121060, 0, 0x2);
    for (idx = 0; idx < E_HAL_SCL_OUTPUT_PORT_NUM; idx++)
    {
        HalUtilityW2BYTEMSKDirect(0x121420 + idx * 0x100, 0x80, 0x80);
    }
    for (idx = 0; idx < E_HAL_SCL_OUTPUT_PORT_NUM; idx++)
    {
        HalUtilityW2BYTEMSKDirect(0x121AA2 + idx * 0x100, 0x8, 0x8);
    }
    _HalSclHwInitDma(pCtx);
    stHwCfg.pCtx = pCtx;
    stHwCfg.enPortId = E_HAL_SCL_INPUT_PORT;
    stHwCfg.u32Val1 = 0;
    _HalSclSetBindRotMux(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
    for (idx = 0; idx < E_HAL_SCL_OUTPUT_PORT_NUM; idx++)
    {
        stHwCfg.pCtx = pCtx;
        stHwCfg.enPortId = idx;
        stHwCfg.u32Val1 = 0;
        stHwCfg.u32Val2 = E_HAL_SCL_INPUT_MODE_ISP;
        _HalSclDmaSetCheckFrmEndSignal(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
        stHwCfg.pCtx = pCtx;
        stHwCfg.enPortId = idx;
        stHwCfg.u32Val1 = 0;
        stHwCfg.u32Val2 = E_HAL_SCL_INPUT_MODE_VIF;
        _HalSclDmaSetCheckFrmEndSignal(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
        stHwCfg.pCtx = pCtx;
        stHwCfg.enPortId = idx;
        stHwCfg.u32Val1 = 0;
        stHwCfg.u32Val2 = E_HAL_SCL_INPUT_MODE_RDMA;
        _HalSclDmaSetCheckFrmEndSignal(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
        stHwCfg.pCtx = pCtx;
        stHwCfg.enPortId = idx;
        stHwCfg.u32Val1 = 0;
        stHwCfg.u32Val2 = E_HAL_SCL_INPUT_MODE_DIP;
        _HalSclDmaSetCheckFrmEndSignal(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
        stHwCfg.pCtx = pCtx;
        stHwCfg.enPortId = idx;
        stHwCfg.u32Val1 = 0;
        _HalSclDmaSetHandshakeForce(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
        stHwCfg.pCtx = pCtx;
        stHwCfg.enPortId = idx;
        stHwCfg.u32Val1 = 1;
        _HalSclSetPortClkEn(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
        HalUtilityW2BYTEMSKDirect(0x121420 + idx * 0x100, 0x30, 0x30);
    }
    for (idx = 0; idx < E_HAL_SCL_OUTPUT_PORT_NUM; idx++)
    {
        _HalSclHwSetHvspSRAMDump(E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_V + idx, gbSram[E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_V + idx], pCtx);
        _HalSclHwSetHvspSRAMDump(E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H + idx, gbSram[E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H + idx], pCtx);
    }
    for (idx = 0; idx < E_HAL_SCL_OUTPUT_PORT_NUM; idx++)
    {
        stHwCfg.pCtx = pCtx;
        stHwCfg.enPortId = idx;
        stHwCfg.u32Val1 = 0;
        _HalSclSetPortClkEn(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
    }
    gbHvspSramInit = 1;
    HalUtilityW2BYTEMSKDirect(0x121CB6, 0x1, 0x1);
    HalUtilityW2BYTEMSKDirect(0x122580, 0, 0x1);
}

void _HalSclSetSwReset(HalSclInputPortMode_e enMode, unsigned char bTotalReset)
{
    if (bTotalReset)
    {
        HalUtilityW2BYTEMSKDirect(0x121002, 0x1, 0xFFFF);
    }
    else if (enMode == E_HAL_SCL_INPUT_MODE_ISP)
    {
        HalUtilityW2BYTEMSKDirect(0x121002, 0x2, 0xFFFF);
    }
    else if (enMode == E_HAL_SCL_INPUT_MODE_VIF)
    {
        HalUtilityW2BYTEMSKDirect(0x121002, 0x4, 0xFFFF);
    }
    else if (enMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        HalUtilityW2BYTEMSKDirect(0x121002, 0x8, 0xFFFF);
    }
    else if (enMode == E_HAL_SCL_INPUT_MODE_DIP || enMode == E_HAL_SCL_INPUT_MODE_ROT)
    {
        HalUtilityW2BYTEMSKDirect(0x121002, 0x10, 0xFFFF);
        HalUtilityW2BYTEMSKDirect(0x121002, 0x4000, 0xFFFF);
        HalUtilityW2BYTEMSKDirect(0x121002, 0x8000, 0xFFFF);
    }
    HalUtilityW2BYTEMSKDirect(0x121002, 0, 0xFFFF);
}

void HalSclForceCmdqIrq(HalSclHandlerConfig_t *pCtx, HalSclCmdqForceType_e eType)
{
    unsigned int u32Reg;
    unsigned int u32RegMsk;
    unsigned int u32RegClr;
    unsigned int u32RegFlg;
    short unsigned int u16Msk;
    short unsigned int u16Flag;
    MhalSclHandleConfig_t *pstMhalCtx = pCtx->pvSclMhalCtx;

    if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_VIF)
    {
        u32RegMsk = 0x121048;
        u32Reg = 0x12104A;
        u32RegFlg = 0x12104C;
        u32RegClr = 0x12104E;
    }
    else if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        u32RegMsk = 0x121050;
        u32Reg = 0x121052;
        u32RegFlg = 0x121054;
        u32RegClr = 0x121056;
    }
    else if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT)
    {
        u32RegMsk = 0x121058;
        u32Reg = 0x12105A;
        u32RegFlg = 0x12105C;
        u32RegClr = 0x12105E;
    }
    else
    {
        u32RegMsk = 0x121040;
        u32Reg = 0x121042;
        u32RegFlg = 0x121044;
        u32RegClr = 0x121046;
    }
    if (eType == E_HAL_SCL_CMDQ_FORCE_TOGGLE)
    {
        u16Flag = HalUtilityR2BYTEDirect(u32RegFlg);
        u16Msk = HalUtilityR2BYTEDirect(u32RegMsk);
        if ((u16Flag & ~u16Msk) == 0)
        {
            HalUtilityW2BYTEMSKDirect(u32RegMsk, 0xFFFF, 0xFFFF);
            HalUtilityW2BYTEMSKDirect(u32Reg, ~u16Msk, 0xFFFF);
            HalUtilityW2BYTEMSKDirect(u32Reg, 0, 0xFFFF);
            _HalSclSetSwReset(pstMhalCtx->eInMode, 0);
            HalUtilityW2BYTEMSKDirect(u32RegMsk, u16Msk, 0xFFFF);
            HAL_SCL_ERR("[%s] [%s @ %d] Inst[%d] Force Going\r\n", "HAL_SCL_UTI", __FUNCTION__, 3865, pstMhalCtx->eInst);
        }
        HalUtilityW2BYTEMSKDirect(u32Reg, 0, 0xFFFF);
    }
    else
    {
        HalUtilityW2BYTEMSKDirect(u32Reg, (eType == E_HAL_SCL_CMDQ_FORCE_OPEN) ? 0xFFFF : 0, 0xFFFF);
    }
    if (eType == E_HAL_SCL_CMDQ_FORCE_CLOSE)
    {
        HalUtilityW2BYTEMSKDirect(u32RegClr, 0xFFFF, 0xFFFF);
        HalUtilityW2BYTEMSKDirect(u32RegClr, 0, 0xFFFF);
    }
}

void HalSclHwDeInit(void)
{
    HalSetHwConfig_t stHwCfg;
    unsigned int idx;
    void *pCtx = NULL;

    if (HalUtilityR2BYTEDirect(0x121CB6) & 0x1)
    {
        stHwCfg.pCtx = pCtx;
        stHwCfg.enPortId = E_HAL_SCL_INPUT_PORT;
        stHwCfg.u32Val1 = 0;
        _HalSclSetBindRotMux(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
        for (idx = 0; idx < E_HAL_SCL_OUTPUT_PORT_NUM; idx++)
        {
            stHwCfg.pCtx = pCtx;
            stHwCfg.enPortId = idx;
            stHwCfg.u32Val1 = 0;
            stHwCfg.u32Val2 = E_HAL_SCL_INPUT_MODE_ISP;
            _HalSclDmaSetCheckFrmEndSignal(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
            stHwCfg.pCtx = pCtx;
            stHwCfg.enPortId = idx;
            stHwCfg.u32Val1 = 0;
            stHwCfg.u32Val2 = E_HAL_SCL_INPUT_MODE_VIF;
            _HalSclDmaSetCheckFrmEndSignal(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
            stHwCfg.pCtx = pCtx;
            stHwCfg.enPortId = idx;
            stHwCfg.u32Val1 = 0;
            stHwCfg.u32Val2 = E_HAL_SCL_INPUT_MODE_RDMA;
            _HalSclDmaSetCheckFrmEndSignal(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
            stHwCfg.pCtx = pCtx;
            stHwCfg.enPortId = idx;
            stHwCfg.u32Val1 = 0;
            stHwCfg.u32Val2 = E_HAL_SCL_INPUT_MODE_DIP;
            _HalSclDmaSetCheckFrmEndSignal(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
            stHwCfg.pCtx = pCtx;
            stHwCfg.enPortId = idx;
            stHwCfg.u32Val1 = 0;
            _HalSclDmaSetHandshakeForce(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
            stHwCfg.pCtx = pCtx;
            stHwCfg.enPortId = idx;
            stHwCfg.u32Val1 = 0;
            _HalSclSetPortClkEn(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
        }
        HalUtilityW2BYTEMSKDirect(0x121120, 0x700, 0x700);
        HalUtilityW2BYTEMSKDirect(0x121120, 0, 0x800);
        HalUtilityW2BYTEMSKDirect(0x121120, 0, 0x1000);
        HalUtilityW2BYTEMSKDirect(0x121120, 0, 0x4000);
        HalUtilityW2BYTEMSKDirect(0x121120, 0, 0x8000);
        HalUtilityW2BYTEMSKDirect(0x121120, 0x7, 0x7);
        HalUtilityW2BYTEMSKDirect(0x121120, 0, 0x8);
        HalUtilityW2BYTEMSKDirect(0x121120, 0, 0x30);
        stHwCfg.pCtx = pCtx;
        stHwCfg.enPortId = E_HAL_ROT_OUTPUT_PORT;
        stHwCfg.u32Val1 = 0;
        _HalSclSetRotClkEn(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
        HalUtilityW2BYTEMSKDirect(0x121CB6, 0, 0x1);
    }
    gbHvspSramInit = 0;
}

void HalSclHwChanOpen(HalSclHandlerConfig_t *pCtx)
{
    _HalSclHwSetDmaBind(pCtx);
}

void HalSclHwClose(HalSclHandlerConfig_t *pCtx)
{
    HalSclHwCtxConfig_t *pstHalHwCtx = pCtx->pvSclHalHwCtx;
    HalVpeDmaPort_e enPort;
    unsigned int u32RegIdx;
    HalSetHwConfig_t stHwCfg;
    MhalSclHandleConfig_t *pstMhalCtx = pCtx ? pCtx->pvSclMhalCtx : NULL;

    for (enPort = E_HAL_SCL_OUTPUT_PORT0; enPort < E_HAL_SCL_OUTPUT_PORT_NUM; enPort++)
    {
        if (!pstHalHwCtx->stPortCfg[enPort].bBind)
        {
            continue;
        }
        u32RegIdx = enPort * 0x100;
        stHwCfg.pCtx = pCtx;
        stHwCfg.enPortId = enPort;
        stHwCfg.u32Val1 = 0;
        _HalSclDmaSetHandshakeForce(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
        stHwCfg.pCtx = pCtx;
        stHwCfg.enPortId = enPort;
        stHwCfg.u32Val1 = 0;
        _HalSclDmaSetWDMAEn(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
        HalUtilityW2BYTEMSKDirect(0x121AC4 + u32RegIdx, 0, 0xFFFF);
        HalUtilityW2BYTEMSKDirect(0x121AC8 + u32RegIdx, 0, 0xFFFF);
        HalUtilityW2BYTEMSKDirect(0x121AC0 + u32RegIdx, 0, 0x8000);
        HalSclHwSetVencLock(pCtx, enPort, 0);
        HalSclHwSetJpeLock(pCtx, enPort, 0);
        if (pstMhalCtx)
        {
            stHwCfg.pCtx = pCtx;
            stHwCfg.enPortId = enPort;
            stHwCfg.u32Val1 = 0;
            stHwCfg.u32Val2 = pstMhalCtx->eInMode;
            _HalSclDmaSetCheckFrmEndSignal(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
            _HalSclDmaSetIMIEn(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
        }
        if (enPort != E_HAL_SCL_OUTPUT_PORT5)
        {
            stHwCfg.pCtx = pCtx;
            stHwCfg.enPortId = enPort;
            stHwCfg.u32Val1 = 0;
            _HalSclSetPortClkEn(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
        }
    }
    if (pstHalHwCtx->stPortCfg[E_HAL_SCL_INPUT_PORT].bBind && pstMhalCtx
        && (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP))
    {
        stHwCfg.pCtx = pCtx;
        stHwCfg.enPortId = E_HAL_SCL_INPUT_PORT;
        stHwCfg.u32Val1 = 0;
        stHwCfg.u32Val2 = pstMhalCtx->eInMode;
        _HalSclDmaSetCheckFrmEndSignal(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
        _HalSclDmaSetRDMAEn(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
        _HalSclDmaSetIMIEn(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
        HalSclHwSetJpdLock(pCtx, 0);
    }
    if (pstHalHwCtx->stPortCfg[E_HAL_SCL_INPUT_PORT].bBind && pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT)
    {
        stHwCfg.pCtx = pCtx;
        stHwCfg.enPortId = E_HAL_SCL_INPUT_PORT;
        stHwCfg.u32Val1 = 0;
        _HalSclSetBindRotMux(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU);
    }
}

void HalSclHwGetQpHistogram(HalSclHandlerConfig_t *pCtx, HalSetQpHistogramConfig_t *pstQpCfg)
{
    if (pstQpCfg)
    {
        pstQpCfg->u32QpHistogram = _HalSclHvspGetQpHistogram(pstQpCfg->pstInQ->enPortId);
    }
}

void HalSclHwSetInputConfig(HalSclHandlerConfig_t *pCtx, HalSetInputConfig_t *pstInputCfg)
{
    HalSetHwConfig_t stHwCfg;

    stHwCfg.pCtx = pCtx;
    stHwCfg.enPortId = pstInputCfg->pstInQ->enPortId;
    if (pstInputCfg->enPortIPMux == E_HAL_SCL_IP_MUX_PAT_TGEN || pstInputCfg->enPortIPMux == E_HAL_SCL_IP_MUX_PAT_TGEN_YUV)
    {
        stHwCfg.u32Val1 = 1;
        stHwCfg.u32Val2 = ((pstInputCfg->enPatType == E_HAL_PATGEN_DYNAMIC || pstInputCfg->enPatType == E_HAL_PATGEN_DYNAMIC_TIMEGEN) ? 0x2 : 0)
                          | ((pstInputCfg->enPatType > E_HAL_PATGEN_DYNAMIC) ? 0x1 : 0);
        _HalSclHwSetPatGen(&stHwCfg, pstInputCfg);
    }
}

void HalSclHwSetPatGenConfig(HalSclHandlerConfig_t *pCtx, HalSetInputConfig_t *pstInputCfg)
{
    HalSetHwConfig_t stHwCfg;
    MhalSclHandleConfig_t *pstMhalCtx = pCtx->pvSclMhalCtx;

    stHwCfg.pCtx = pCtx;
    stHwCfg.u32Val1 = (pstInputCfg->enPortIPMux == E_HAL_SCL_IP_MUX_PAT_TGEN) ? 1 : 0;
    stHwCfg.u32Val2 = ((pstInputCfg->enPatType == E_HAL_PATGEN_DYNAMIC || pstInputCfg->enPatType == E_HAL_PATGEN_DYNAMIC_TIMEGEN) ? 0x2 : 0)
                      | ((pstInputCfg->enPatType > E_HAL_PATGEN_DYNAMIC) ? 0x1 : 0);
    if (pstInputCfg->enPortIPMux == E_HAL_SCL_IP_MUX_PAT_TGEN && pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_VIF)
    {
        pstInputCfg->enPortIPMux = E_HAL_SCL_IP_MUX_PAT_TGEN_YUV;
    }
    _HalSclHwSetPatGen(&stHwCfg, pstInputCfg);
}

void HalSclHwSetSizeConfig(HalSclHandlerConfig_t *pCtx, HalSetSizeConfig_t *pstSizeCfg)
{
    HalSetHwConfig_t stHwCfg;

    stHwCfg.pCtx = pCtx;
    stHwCfg.enPortId = pstSizeCfg->pstInQ->enPortId;
    _HalSclHvspSetCropConfig(pCtx, pstSizeCfg);
    if (stHwCfg.enPortId != E_HAL_SCL_INPUT_PORT && stHwCfg.enPortId != E_HAL_ROT_OUTPUT_PORT)
    {
        _HalSclHvspSetDdaConfig(&stHwCfg, pstSizeCfg);
    }
    if (stHwCfg.enPortId != E_HAL_SCL_INPUT_PORT && stHwCfg.enPortId != E_HAL_ROT_OUTPUT_PORT)
    {
        _HalSclHwSetHvspConfig(&stHwCfg, pstSizeCfg);
    }
    _HalSclDmaSetSize(&stHwCfg, pstSizeCfg);
}

void HalSclHwSetDmaRot(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg)
{
    HalSetHwConfig_t stHwCfg;

    stHwCfg.pCtx = pCtx;
    stHwCfg.enPortId = pstImgCfg->pstInQ->enPortId;
    stHwCfg.u32Val1 = pstImgCfg->enRot;
    _HalSclDmaSetRot(&stHwCfg);
}

void HalSclHwSetDmaMirror(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg)
{
    HalSetHwConfig_t stHwCfg;

    stHwCfg.pCtx = pCtx;
    stHwCfg.enPortId = pstImgCfg->pstInQ->enPortId;
    stHwCfg.u32Val1 = pstImgCfg->bMirror;
    stHwCfg.u32Val2 = pstImgCfg->bMirror;
    _HalSclDmaSetMirror(&stHwCfg);
}

void HalSclHwSetDmaFlip(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg)
{
    HalSetHwConfig_t stHwCfg;

    stHwCfg.pCtx = pCtx;
    stHwCfg.enPortId = pstImgCfg->pstInQ->enPortId;
    stHwCfg.u32Val1 = pstImgCfg->bFlip;
    _HalSclDmaSetFlip(&stHwCfg);
}

void HalSclHwSetDmaConfig(HalSclHandlerConfig_t *pCtx, HalSetDmaConfig_t *pstDmaCfg)
{
    HalSetHwConfig_t stHwCfg;

    stHwCfg.pCtx = pCtx;
    stHwCfg.enPortId = pstDmaCfg->pstInQ->enPortId;
    if (stHwCfg.enPortId == E_HAL_SCL_INPUT_PORT)
    {
        _HalSclDmaSetRdmaConfig(&stHwCfg, pstDmaCfg);
        HalSclHwSetJpdLock(pCtx, (pstDmaCfg->enWdmaType >= E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI
                                  && pstDmaCfg->enWdmaType <= E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI) ? 1 : 0);
    }
    else
    {
        _HalSclDmaSetWdmaConfig(&stHwCfg, pstDmaCfg);
        _HalSclDmaSetOutputMatchline(&stHwCfg, pstDmaCfg);
        HalSclHwSetJpeLock(pCtx, stHwCfg.enPortId, (pstDmaCfg->enWdmaType >= E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI
                                                     && pstDmaCfg->enWdmaType <= E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI) ? 1 : 0);
        HalSclHwSetVencLock(pCtx, stHwCfg.enPortId, (pstDmaCfg->enWdmaType == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL
                                                      || pstDmaCfg->enWdmaType == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING) ? 1 : 0);
    }
}

void HalSclHwSetDmaBufConfig(HalSclHandlerConfig_t *pCtx, HalSetProcessConfig_t *pstProcessCfg)
{
    HalSetHwConfig_t stHwCfg;
    unsigned char u8bLock[3];

    stHwCfg.pCtx = pCtx;
    stHwCfg.enPortId = pstProcessCfg->pstInQ->enPortId;
    _HalSclDmaSetBufferConfig(&stHwCfg, pstProcessCfg);
    if (pstProcessCfg->bMirror)
    {
        stHwCfg.u32Val1 = pstProcessCfg->bMirror;
        stHwCfg.u32Val2 = pstProcessCfg->bLineOffset ? 0 : 1;
        _HalSclDmaSetMirror(&stHwCfg);
    }
    if (stHwCfg.enPortId <= E_HAL_SCL_OUTPUT_PORT5)
    {
        u8bLock[0] = HalSclHwGetJpeLock(pCtx->pvSclMhalCtx, stHwCfg.enPortId);
        u8bLock[1] = HalSclHwGetVencLock(pCtx->pvSclMhalCtx, stHwCfg.enPortId);
        if (pstProcessCfg->stDmaBufCfg.stVencHkInfo.enPortId == stHwCfg.enPortId)
        {
            if (u8bLock[1])
            {
                if ((pstProcessCfg->stDmaBufCfg.stVencHkInfo.bHkRing || pstProcessCfg->stDmaBufCfg.stVencHkInfo.bHkDual) && u8bLock[1] == 2)
                {
                    HalSclHwSetVencLock(pCtx, pstProcessCfg->stDmaBufCfg.stVencHkInfo.enPortId, 1);
                }
                _HalSclDmaSetVencHandShakeConfig(&stHwCfg, pstProcessCfg);
            }
            else if (pstProcessCfg->stDmaBufCfg.stVencHkInfo.bHkRing || pstProcessCfg->stDmaBufCfg.stVencHkInfo.bHkDual)
            {
                HAL_SCL_ERR("[%s] [%s @ %d] Port [%d] venc set lock fail,already be used\n", "HAL_SCL_IF", __FUNCTION__, 4136,
                            pstProcessCfg->stDmaBufCfg.stVencHkInfo.enPortId);
            }
        }
        if (pstProcessCfg->stDmaBufCfg.stJpeHkInfo.enPortId == stHwCfg.enPortId)
        {
            if (u8bLock[0])
            {
                if (pstProcessCfg->stDmaBufCfg.stJpeHkInfo.bJpeHkEn && u8bLock[0] == 2)
                {
                    HalSclHwSetJpeLock(pCtx, pstProcessCfg->stDmaBufCfg.stJpeHkInfo.enPortId, 1);
                }
                _HalSclDmaSetJpeHandShakeConfig(&stHwCfg, pstProcessCfg);
            }
            else if (pstProcessCfg->stDmaBufCfg.stJpeHkInfo.bJpeHkEn)
            {
                HAL_SCL_ERR("[%s] [%s @ %d] Port [%d] jpe set lock fail,already be used\n", "HAL_SCL_IF", __FUNCTION__, 4155,
                            pstProcessCfg->stDmaBufCfg.stJpeHkInfo.enPortId);
            }
        }
    }
    if (stHwCfg.enPortId == E_HAL_SCL_INPUT_PORT)
    {
        u8bLock[2] = HalSclHwGetJpdLock(pCtx->pvSclMhalCtx);
        if (u8bLock[2])
        {
            if (pstProcessCfg->stDmaBufCfg.stJpdHkInfo.bJpeHkEn && u8bLock[2] == 2)
            {
                HalSclHwSetJpdLock(pCtx, 1);
            }
            _HalSclDmaSetJpdHandShakeConfig(&stHwCfg, pstProcessCfg);
        }
        else if (pstProcessCfg->stDmaBufCfg.stJpdHkInfo.bJpeHkEn)
        {
            HAL_SCL_ERR("[%s] [%s @ %d] Port [%d] jpd set lock fail,already be used\n", "HAL_SCL_IF", __FUNCTION__, 4177,
                        stHwCfg.enPortId);
        }
    }
}

void HalSclHwRegFlip(HalSclHandlerConfig_t *pCtx, HalSetRegFilpConfig_t *pstRegFlipCfg)
{
    HalSetHwConfig_t stHwCfg;
    HalVpeDmaPort_e enPortId;
    MhalSclHandleConfig_t *pstMhalCtx = pCtx->pvSclMhalCtx;
    HalSclHwCtxConfig_t *pstHalHwCtx = pCtx->pvSclHalHwCtx;
    unsigned int u32Reg;
    unsigned char u8RdmaTrigger = 0;

    stHwCfg.pCtx = pCtx;
    for (enPortId = E_HAL_SCL_OUTPUT_PORT0; enPortId < E_HAL_SCL_OUTPUT_PORT_NUM; enPortId++)
    {
        if (pstHalHwCtx->stPortCfg[enPortId].bBind && pstHalHwCtx->stPortCfg[enPortId].bFormatChange
            && (pstHalHwCtx->stPortCfg[enPortId].enPortFormat == E_HAL_SCLDMA_COLOR_YUVSep422
                || pstHalHwCtx->stPortCfg[enPortId].enPortFormat == E_HAL_SCLDMA_COLOR_YUVSep420))
        {
            stHwCfg.pCtx = pCtx;
            stHwCfg.enPortId = enPortId;
            stHwCfg.u32Val1 = 0;
            _HalSclDmaSetWDMAEn(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_CMDQ_BUF);
            stHwCfg.pCtx = pCtx;
            stHwCfg.enPortId = enPortId;
            stHwCfg.u32Val1 = 1;
            _HalSclDmaSetWDMAEn(&stHwCfg, E_HAL_SCL_WRITE_REG_MODE_DIRECT_CMDQ_BUF);
        }
    }
    _HalSclHwRegFlipWriteDummyBeforeFire(pCtx);
    HalUtilityFilpRegFire(pCtx);
    _HalSclHwUpdateHvspTbl(pCtx, pstRegFlipCfg);
    if (pstMhalCtx)
    {
        switch (pstMhalCtx->eInMode)
        {
            case E_HAL_SCL_INPUT_MODE_ISP:
                u32Reg = 0x121BB2;
                break;
            case E_HAL_SCL_INPUT_MODE_VIF:
                u32Reg = 0x121EB2;
                break;
            case E_HAL_SCL_INPUT_MODE_RDMA:
                u32Reg = 0x121BB6;
                break;
            case E_HAL_SCL_INPUT_MODE_DIP:
            case E_HAL_SCL_INPUT_MODE_ROT:
                u32Reg = 0x121EB6;
                break;
            default:
                u32Reg = 0;
                break;
        }
    }
    _HalSclHwRegFlipOpenCmdqIntMsk(pCtx);
    HAL_SCL_DBG(HAL_SCL_DBG_LV_FLIP(), "[%s] [%s @ %d]CMDQ:0x%p InPort:%d FC:%hd ,Ctx:0x%p @%llu\n", "HAL_SCL", __FUNCTION__, 4216,
                pstMhalCtx->CmdqHandler, pstMhalCtx->eInMode, pstMhalCtx->stCtx.u16FenceId, pCtx, DrvSclOsGetSystemTimeStamp());
    for (enPortId = E_HAL_SCL_OUTPUT_PORT0; enPortId < E_HAL_SCL_OUTPUT_PORT_NUM; enPortId++)
    {
        if (pstHalHwCtx->stPortCfg[enPortId].bBind)
        {
            stHwCfg.enPortId = enPortId;
            stHwCfg.u32Val1 = pstRegFlipCfg->bTrigEn[enPortId];
            _HalSclDmaSetWDMATrigger(&stHwCfg);
            if (pstMhalCtx
                && (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP)
                && stHwCfg.u32Val1)
            {
                u8RdmaTrigger = 1;
            }
            if (stHwCfg.u32Val1)
            {
                HAL_SCL_DBG(HAL_SCL_DBG_LV_FLIP(), "Port:%d Trigger\n", enPortId);
                HalUtilityW2BYTEMSKDirectCmdq(pCtx, u32Reg, 0x1 << stHwCfg.enPortId, 0x1 << stHwCfg.enPortId);
            }
        }
    }
    if (pstMhalCtx)
    {
        if ((pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP) && u8RdmaTrigger)
        {
            stHwCfg.enPortId = E_HAL_SCL_INPUT_PORT;
            stHwCfg.u32Val1 = 1;
            _HalSclDmaSetRDMATrigger(&stHwCfg);
            HAL_SCL_DBG(HAL_SCL_DBG_LV_FLIP(), "RDMA Trigger\n");
        }
        if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT)
        {
            stHwCfg.enPortId = E_HAL_ROT_OUTPUT_PORT;
            stHwCfg.u32Val1 = pstRegFlipCfg->bTrigEn[E_HAL_ROT_OUTPUT_PORT];
            if (stHwCfg.u32Val1)
            {
                HalUtilityW2BYTEMSKDirectCmdq(pCtx, u32Reg, 0x80, 0x80);
                HalUtilityPollWait(pstRegFlipCfg->CmdqHandler, 0x122580, 0, 0x1, 2000000000);
                HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x122580, 0x1, 0x1);
                _HalSclDmaSetRotTrigger(&stHwCfg);
                HAL_SCL_DBG(HAL_SCL_DBG_LV_FLIP(), "Rot Trigger\n");
            }
        }
    }
    HalUtilityW2BYTEMSKDirectCmdqWrite(pCtx);
}

void HalSclHwWaitDone(HalSclHandlerConfig_t *pCtx, HalSclWaitDoneType_e enWait)
{
    _HalSclHwRegFlipWaitDoneEvent(pCtx);
    _HalSclHwRegFlipThenWaitDoneGet(pCtx);
    _HalSclHwRegFlipSetDoneDummy(pCtx);
    _HalSclHwSetDelayToFlipNextFrame(pCtx);
}

unsigned int HalSclClkGetCID(unsigned char u8ClkNum)
{
    switch (u8ClkNum)
    {
        case 0:
            return 131;
        case 1:
            return 132;
        default:
            return 0;
    }
}

void HalSclHwSwReset(HalSetSwResetConfig_t *pstReset)
{
    if (gbFunc[E_HAL_SCL_FUNC_RESET])
    {
        _HalSclSetSwReset(pstReset->enInputMode, pstReset->bTotalReset);
    }
    else
    {
        HAL_SCL_INFO("[%s] [%s @ %d] Reset Abort, Totally [%hhd] InputMode:[%d]\n", "HAL_SCL", __FUNCTION__, 4294,
                     pstReset->bTotalReset, pstReset->enInputMode);
    }
}
