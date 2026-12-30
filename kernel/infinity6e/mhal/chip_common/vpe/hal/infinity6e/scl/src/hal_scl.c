#include "../../../common/inc/hal_scl_common_all.h"
#include "../../../../drv/scl/inc/scl_dbg.h"
#include "../../../common/inc/hal_scl_enum.h"
#include "../inc/hal_scl_st.h"
#include "../../../../drv/scl/inc/linux/drv_scl_os.h"
#include "../inc/hal_utility.h"
#include "../inc/hal_scl_irq.h"
#include "cam_os_wrapper.h"

void HalUtilityW2BYTEMSKDirect(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);

typedef struct
{
    void *pCtx;
    HalVpeDmaPort_e enPortId;
    long unsigned int u32Val1;
    long unsigned int u32Val2;
} HalSetHwConfig_t;

typedef struct
{
    long unsigned int u32ClkSpeed;
    long unsigned int u32ClkIdx;
} HalSclClk_t;

void HalUtilityW2BYTEMSKRegBuf(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);

unsigned char MST_SRAM1_Main[2][320] = {
    19,
    71,
    114,
    192,
    132,
    19,
    71,
    98,
    64,
    133,
    21,
    71,
    50,
    192,
    133,
    22,
    71,
    34,
    192,
    133,
    23,
    69,
    2,
    128,
    133,
    24,
    69,
    34,
    0,
    134,
    26,
    69,
    82,
    128,
    134,
    27,
    67,
    114,
    128,
    134,
    28,
    67,
    130,
    128,
    134,
    29,
    65,
    178,
    0,
    135,
    30,
    65,
    194,
    0,
    135,
    31,
    63,
    242,
    128,
    135,
    32,
    61,
    34,
    1,
    136,
    33,
    59,
    66,
    1,
    136,
    34,
    59,
    98,
    129,
    136,
    35,
    57,
    146,
    1,
    137,
    36,
    55,
    178,
    1,
    137,
    37,
    51,
    226,
    1,
    137,
    38,
    51,
    242,
    1,
    137,
    38,
    45,
    66,
    2,
    138,
    39,
    41,
    114,
    2,
    138,
    40,
    43,
    130,
    130,
    138,
    41,
    39,
    178,
    130,
    138,
    41,
    35,
    226,
    2,
    139,
    42,
    33,
    18,
    131,
    139,
    42,
    27,
    66,
    131,
    139,
    43,
    25,
    114,
    3,
    140,
    43,
    21,
    162,
    131,
    140,
    44,
    17,
    210,
    131,
    140,
    45,
    15,
    2,
    4,
    141,
    44,
    9,
    34,
    4,
    141,
    45,
    5,
    82,
    4,
    141,
    46,
    3,
    146,
    4,
    142,
    46,
    255,
    177,
    4,
    142,
    47,
    253,
    225,
    132,
    142,
    46,
    245,
    17,
    133,
    142,
    47,
    241,
    65,
    133,
    142,
    47,
    239,
    113,
    133,
    143,
    48,
    235,
    161,
    133,
    143,
    47,
    229,
    209,
    5,
    144,
    48,
    225,
    1,
    6,
    144,
    48,
    219,
    49,
    6,
    144,
    48,
    213,
    129,
    6,
    145,
    48,
    207,
    177,
    6,
    145,
    48,
    207,
    193,
    134,
    145,
    48,
    197,
    17,
    135,
    145,
    48,
    193,
    49,
    135,
    145,
    48,
    189,
    113,
    135,
    146,
    48,
    181,
    193,
    7,
    147,
    48,
    179,
    209,
    7,
    147,
    48,
    171,
    17,
    8,
    147,
    47,
    165,
    65,
    136,
    147,
    48,
    161,
    113,
    136,
    147,
    48,
    155,
    161,
    136,
    147,
    47,
    149,
    209,
    8,
    148,
    47,
    143,
    1,
    9,
    148,
    47,
    137,
    65,
    137,
    148,
    46,
    131,
    113,
    9,
    149,
    46,
    125,
    161,
    9,
    149,
    47,
    121,
    225,
    137,
    149,
    46,
    111,
    33,
    138,
    149,
    46,
    107,
    81,
    10,
    150,
    45,
    99,
    129,
    10,
    150,
    45,
    95,
    177,
    138,
    150,
    19,
    71,
    114,
    192,
    132,
    19,
    71,
    98,
    64,
    133,
    21,
    71,
    50,
    192,
    133,
    22,
    71,
    34,
    192,
    133,
    23,
    69,
    2,
    128,
    133,
    24,
    69,
    34,
    0,
    134,
    26,
    69,
    82,
    128,
    134,
    27,
    67,
    114,
    128,
    134,
    28,
    67,
    130,
    128,
    134,
    29,
    65,
    178,
    0,
    135,
    30,
    65,
    194,
    0,
    135,
    31,
    63,
    242,
    128,
    135,
    32,
    61,
    34,
    1,
    136,
    33,
    59,
    66,
    1,
    136,
    34,
    59,
    98,
    129,
    136,
    35,
    57,
    146,
    1,
    137,
    36,
    55,
    178,
    1,
    137,
    37,
    51,
    226,
    1,
    137,
    38,
    51,
    242,
    1,
    137,
    38,
    45,
    66,
    2,
    138,
    39,
    41,
    114,
    2,
    138,
    40,
    43,
    130,
    130,
    138,
    41,
    39,
    178,
    130,
    138,
    41,
    35,
    226,
    2,
    139,
    42,
    33,
    18,
    131,
    139,
    42,
    27,
    66,
    131,
    139,
    43,
    25,
    114,
    3,
    140,
    43,
    21,
    162,
    131,
    140,
    44,
    17,
    210,
    131,
    140,
    45,
    15,
    2,
    4,
    141,
    44,
    9,
    34,
    4,
    141,
    45,
    5,
    82,
    4,
    141,
    46,
    3,
    146,
    4,
    142,
    46,
    255,
    177,
    4,
    142,
    47,
    253,
    225,
    132,
    142,
    46,
    245,
    17,
    133,
    142,
    47,
    241,
    65,
    133,
    142,
    47,
    239,
    113,
    133,
    143,
    48,
    235,
    161,
    133,
    143,
    47,
    229,
    209,
    5,
    144,
    48,
    225,
    1,
    6,
    144,
    48,
    219,
    49,
    6,
    144,
    48,
    213,
    129,
    6,
    145,
    48,
    207,
    177,
    6,
    145,
    48,
    207,
    193,
    134,
    145,
    48,
    197,
    17,
    135,
    145,
    48,
    193,
    49,
    135,
    145,
    48,
    189,
    113,
    135,
    146,
    48,
    181,
    193,
    7,
    147,
    48,
    179,
    209,
    7,
    147,
    48,
    171,
    17,
    8,
    147,
    47,
    165,
    65,
    136,
    147,
    48,
    161,
    113,
    136,
    147,
    48,
    155,
    161,
    136,
    147,
    47,
    149,
    209,
    8,
    148,
    47,
    143,
    1,
    9,
    148,
    47,
    137,
    65,
    137,
    148,
    46,
    131,
    113,
    9,
    149,
    46,
    125,
    161,
    9,
    149,
    47,
    121,
    225,
    137,
    149,
    46,
    111,
    33,
    138,
    149,
    46,
    107,
    81,
    10,
    150,
    45,
    99,
    129,
    10,
    150,
    45,
    95,
    177,
    138,
    150,
};
unsigned char MST_SRAM2_Main[2][320] = {
    61,
    0,
    225,
    131,
    2,
    61,
    0,
    225,
    131,
    2,
    60,
    0,
    241,
    131,
    2,
    59,
    0,
    1,
    132,
    2,
    58,
    0,
    17,
    132,
    2,
    58,
    0,
    17,
    132,
    2,
    57,
    0,
    33,
    132,
    2,
    56,
    0,
    49,
    132,
    2,
    55,
    0,
    65,
    132,
    2,
    55,
    0,
    65,
    132,
    2,
    54,
    0,
    81,
    132,
    2,
    53,
    0,
    97,
    132,
    2,
    52,
    0,
    113,
    132,
    2,
    52,
    0,
    113,
    132,
    2,
    51,
    0,
    129,
    132,
    2,
    51,
    254,
    144,
    132,
    2,
    50,
    254,
    160,
    132,
    2,
    49,
    254,
    176,
    132,
    2,
    48,
    254,
    176,
    4,
    3,
    47,
    254,
    192,
    4,
    3,
    47,
    252,
    208,
    4,
    3,
    46,
    252,
    224,
    4,
    3,
    45,
    252,
    240,
    4,
    3,
    45,
    252,
    240,
    4,
    3,
    44,
    252,
    0,
    5,
    3,
    43,
    250,
    16,
    133,
    3,
    43,
    250,
    16,
    133,
    3,
    42,
    250,
    32,
    133,
    3,
    41,
    248,
    64,
    133,
    3,
    40,
    248,
    64,
    5,
    4,
    39,
    248,
    80,
    5,
    4,
    39,
    248,
    80,
    5,
    4,
    38,
    246,
    96,
    133,
    4,
    37,
    246,
    112,
    133,
    4,
    37,
    244,
    128,
    133,
    4,
    37,
    244,
    128,
    133,
    4,
    36,
    244,
    144,
    133,
    4,
    35,
    242,
    160,
    5,
    5,
    35,
    242,
    160,
    5,
    5,
    34,
    242,
    176,
    5,
    5,
    33,
    240,
    192,
    133,
    5,
    32,
    240,
    208,
    133,
    5,
    32,
    240,
    208,
    133,
    5,
    32,
    238,
    224,
    133,
    5,
    31,
    236,
    240,
    5,
    6,
    31,
    236,
    240,
    5,
    6,
    30,
    236,
    0,
    6,
    6,
    29,
    234,
    16,
    134,
    6,
    28,
    234,
    32,
    134,
    6,
    28,
    232,
    32,
    6,
    7,
    27,
    232,
    48,
    6,
    7,
    27,
    230,
    64,
    6,
    7,
    26,
    230,
    64,
    134,
    7,
    26,
    228,
    80,
    134,
    7,
    25,
    226,
    96,
    6,
    8,
    25,
    226,
    96,
    6,
    8,
    24,
    226,
    112,
    6,
    8,
    23,
    224,
    128,
    134,
    8,
    23,
    222,
    128,
    6,
    9,
    23,
    222,
    128,
    6,
    9,
    22,
    220,
    160,
    6,
    9,
    22,
    220,
    160,
    6,
    9,
    21,
    218,
    176,
    134,
    9,
    21,
    216,
    176,
    6,
    10,
    57,
    20,
    145,
    3,
    2,
    56,
    20,
    161,
    3,
    2,
    55,
    20,
    177,
    3,
    2,
    55,
    20,
    193,
    131,
    1,
    54,
    20,
    209,
    131,
    1,
    53,
    20,
    225,
    131,
    1,
    52,
    20,
    241,
    131,
    1,
    52,
    20,
    241,
    131,
    1,
    51,
    20,
    17,
    4,
    1,
    50,
    20,
    33,
    4,
    1,
    49,
    20,
    49,
    4,
    1,
    48,
    20,
    65,
    4,
    1,
    48,
    20,
    65,
    4,
    1,
    47,
    20,
    65,
    132,
    1,
    46,
    20,
    81,
    132,
    1,
    45,
    18,
    113,
    132,
    1,
    45,
    18,
    113,
    132,
    1,
    44,
    18,
    129,
    132,
    1,
    43,
    18,
    145,
    132,
    1,
    42,
    16,
    177,
    132,
    1,
    42,
    16,
    177,
    132,
    1,
    41,
    16,
    193,
    132,
    1,
    40,
    16,
    193,
    4,
    2,
    39,
    14,
    225,
    4,
    2,
    39,
    14,
    225,
    4,
    2,
    38,
    12,
    1,
    5,
    2,
    37,
    12,
    17,
    5,
    2,
    37,
    12,
    1,
    133,
    2,
    36,
    10,
    33,
    133,
    2,
    35,
    10,
    49,
    133,
    2,
    34,
    10,
    65,
    133,
    2,
    34,
    8,
    81,
    133,
    2,
    33,
    8,
    81,
    5,
    3,
    32,
    6,
    113,
    5,
    3,
    32,
    6,
    113,
    5,
    3,
    31,
    4,
    145,
    5,
    3,
    31,
    4,
    145,
    5,
    3,
    30,
    2,
    161,
    133,
    3,
    29,
    2,
    177,
    133,
    3,
    29,
    0,
    193,
    133,
    3,
    28,
    0,
    209,
    133,
    3,
    27,
    254,
    224,
    5,
    4,
    27,
    254,
    224,
    5,
    4,
    26,
    252,
    0,
    6,
    4,
    26,
    252,
    240,
    133,
    4,
    25,
    250,
    16,
    134,
    4,
    25,
    248,
    32,
    134,
    4,
    24,
    248,
    48,
    134,
    4,
    23,
    246,
    64,
    6,
    5,
    23,
    246,
    64,
    6,
    5,
    22,
    244,
    96,
    6,
    5,
    22,
    242,
    96,
    134,
    5,
    21,
    242,
    112,
    134,
    5,
    21,
    240,
    128,
    134,
    5,
    20,
    238,
    144,
    6,
    6,
    20,
    238,
    144,
    6,
    6,
    19,
    236,
    160,
    134,
    6,
    19,
    234,
    176,
    134,
    6,
    18,
    234,
    192,
    134,
    6,
    18,
    232,
    192,
    6,
    7,
    17,
    230,
    224,
    6,
    7,
    17,
    230,
    224,
    6,
    7,
    17,
    228,
    224,
    134,
    7,
    16,
    226,
    0,
    135,
    7,
};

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

extern void *gpvHvspFilterTbl[12];
extern MhalSclHandleConfig_t *m_pstJpeHkSclMhalCtx;

void _HalSclHvspSetBypassEn(HalSetHwConfig_t *pstHwCfg);
static void _HalSclHvspSetPatTgEn(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetReqLen(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetReqLenC(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetMaxLength(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetReqTh(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetReqThC(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetFrameDoneIntDependOnTrigSync(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetOneTrigModeRefVsync(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetOneTrigModeEn(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetSc0CheckFrmEndSignal(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetSc1CheckFrmEndSignal(HalSetHwConfig_t *pstHwCfg);
static void _HalSclDmaSetCscY2RPortEn(HalSetHwConfig_t *pstHwCfg);
void _HalSclDmaTrigRegenVSync(HalSetHwConfig_t *pstHwCfg);
static void _HalSclHwSetHvspSRAMDump(HalSclHvspSramDumpType_e enDump, long unsigned int u32Sram);
static void _HalSclHwSetPatGen(HalSetHwConfig_t *pstHwCfg, HalSetInputConfig_t *pstInputCfg);
static void _HalSclHwRegFlipThenWaitDoneGet(HalSclHandlerConfig_t *pCtx);
static void _HalSclHwRegFlipSetDoneDummy(HalSclHandlerConfig_t *pCtx);
void HalSclSetRegisterForceByInst(HalSclHandlerConfig_t *pCtx, long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);
void HalSclHwSetFclk1Clock(long unsigned int u32Clk);
long unsigned int HalSclHwGetDefaultFclk1Clock(long unsigned int u32IsOD, long unsigned int *pu32DefClkIdx);
long unsigned int HalSclHwGetFclk1ClockRateByIdx(long unsigned int u32Idx);
long unsigned int HalSclHwGetSupportFclk1ClockNum(void);
void HalSclHwShowAllFclk1Clock(void);
void HalSclHwSwReset(HalSetSwResetConfig_t *pstReset);
void HalSclHwInit(void);
void HalSclForceCmdqIrq(HalSclHandlerConfig_t *pCtx, unsigned char bEn);
void HalSclHwDeInit(void);
void HalSclHwChanOpen(HalSclHandlerConfig_t *pCtx);
void HalSclHwClose(HalSclHandlerConfig_t *pCtx);
void HalSclHwGetQpHistogram(HalSclHandlerConfig_t *pCtx, HalSetQpHistogramConfig_t *pstQpCfg);
void HalSclHwSetInputConfig(HalSclHandlerConfig_t *pCtx, HalSetInputConfig_t *pstInputCfg);
void HalSclHwSetPatGenConfig(HalSclHandlerConfig_t *pCtx, HalSetInputConfig_t *pstInputCfg);
void HalSclHwSetSizeConfig(HalSclHandlerConfig_t *pCtx, HalSetSizeConfig_t *pstSizeCfg);
void HalSclHwSetDmaMirror(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg);
void HalSclHwSetDmaFlip(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg);
void HalSclHwSetDmaConfig(HalSclHandlerConfig_t *pCtx, HalSetDmaConfig_t *pstDmaCfg);
void HalSclHwSetDmaBufConfig(HalSclHandlerConfig_t *pCtx, HalSetProcessConfig_t *pstProcessCfg);
void HalSclHwRegFlip(HalSclHandlerConfig_t *pCtx, HalSetRegFilpConfig_t *pstRegFlipCfg);
void HalSclHwWaitDone(HalSclHandlerConfig_t *pCtx, HalSclWaitDoneType_e enWait);
long unsigned int HalSclClkGetCID(unsigned char u8ClkNum);

static HalSclClk_t m_stSclClkOptionTbl[8] = {{0x14904840}, {0x19BFCC00, 1}, {0x16E36000, 2}, {0x1312D000, 3}, {0x112A8800, 4}, {0xE4E1C00, 5}, {0xA4CB800, 6}, {0x75AEF40, 7}};

short unsigned int gu16M2MFenceId;

long unsigned int gbSram[6] = {1, 0, 0, 1, 16, 16};

unsigned char gbForceSram[6];

unsigned char gbFunc[4] = {1, 1, 1, 1};

const const short unsigned int m_u16DmaCheckFrmEndSigBit[3][4] = {{1, 1, 1, 1}, {2, 2, 32, 32}, {4, 4, 64, 64}};

void _HalSclHvspSetBypassEn(HalSetHwConfig_t *pstHwCfg)
{
    unsigned long u32Reg;
    u16 u16Val;

    if (pstHwCfg->enPortId == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121804;
    }
    else
    {
        if (pstHwCfg->enPortId != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121806;
    }
    if (pstHwCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x8000;
    }
    HalUtilityW2BYTEMSK(u32Reg,u16Val,0x8000,pstHwCfg->pCtx);
}

static void _HalSclHvspSetPatTgEn(HalSetHwConfig_t *pstHwCfg)
{
    HalUtilityW2BYTEMSK(0x121880, pstHwCfg->u32Val1 ? 0x8003 : 0, 0x8003, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121880, (pstHwCfg->u32Val2 << 1) & 0x4, 0x4, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1218E0, (pstHwCfg->u32Val2 & 0x1) ? 0x3 : 0, 0x3, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121888, pstHwCfg->u32Val1 ? 0x1 : 0, 0x1, pstHwCfg->pCtx);
}

static void _HalSclDmaSetReqLen(HalSetHwConfig_t *pstHwCfg)
{
    unsigned long u32Reg;
    HalVpeDmaPort_e HVar1;

    HVar1 = pstHwCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121332;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x1213c2;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT2)
    {
        u32Reg = 0x121432;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_INPUT_PORT)
        {
            return;
        }
        u32Reg = 0x122f62;
    }
    HalUtilityW2BYTEMSK(u32Reg,(u16)(pstHwCfg->u32Val1 << 8),0xff00,pstHwCfg->pCtx);
}

static void _HalSclDmaSetReqLenC(HalSetHwConfig_t *pstHwCfg)
{
    unsigned long u32Reg;
    HalVpeDmaPort_e HVar1;

    HVar1 = pstHwCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x122542;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x12254a;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT2)
    {
        u32Reg = 0x122552;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_INPUT_PORT)
        {
            return;
        }
        u32Reg = 0x122546;
    }
    HalUtilityW2BYTEMSK(u32Reg,(u16)pstHwCfg->u32Val1,0xff,pstHwCfg->pCtx);
}

static void _HalSclDmaSetMaxLength(HalSetHwConfig_t *pstHwCfg)
{
    unsigned long u32Reg;
    unsigned long u32Reg_00;

    if (pstHwCfg->enPortId == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121338;
        u32Reg_00 = 0x12133a;
    }
    else if (pstHwCfg->enPortId == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x1213c8;
        u32Reg_00 = 0x1213ca;
    }
    else if (pstHwCfg->enPortId == E_HAL_SCL_OUTPUT_PORT2)
    {
        u32Reg = 0x121438;
        u32Reg_00 = 0x12143a;
    }
    else
    {
        if (pstHwCfg->enPortId != E_HAL_SCL_INPUT_PORT)
            return;
        u32Reg = 0x122f68;
        u32Reg_00 = 0x122f6a;
    }
    HalUtilityW2BYTEMSK(u32Reg,pstHwCfg->u32Val1,0xff,pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg,(u16)(pstHwCfg->u32Val1 << 8),0xff00,pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg_00,(u16)(pstHwCfg->u32Val1 << 1),0xff,pstHwCfg->pCtx);
}

static void _HalSclDmaSetReqTh(HalSetHwConfig_t *pstHwCfg)
{
    unsigned long u32Reg;
    HalVpeDmaPort_e HVar1;

    HVar1 = pstHwCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121332;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x1213c2;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT2)
    {
        u32Reg = 0x121432;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_INPUT_PORT)
        {
            return;
        }
        u32Reg = 0x122f62;
    }
    HalUtilityW2BYTEMSK(u32Reg,(u16)pstHwCfg->u32Val1,0xff,pstHwCfg->pCtx);
}

static void _HalSclDmaSetReqThC(HalSetHwConfig_t *pstHwCfg)
{
    unsigned long u32Reg;
    HalVpeDmaPort_e HVar1;

    HVar1 = pstHwCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x122542;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x12254a;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT2)
    {
        u32Reg = 0x122552;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_INPUT_PORT)
        {
            return;
        }
        u32Reg = 0x122546;
    }
    HalUtilityW2BYTEMSK(u32Reg,(u16)(pstHwCfg->u32Val1 << 8),0xff00,pstHwCfg->pCtx);
}

static void _HalSclDmaSetFrameDoneIntDependOnTrigSync(HalSetHwConfig_t *pstHwCfg)
{
    unsigned long u32Reg;
    u16 u16Val;
    HalVpeDmaPort_e HVar1;

    HVar1 = pstHwCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121302;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121308;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121402;
    }
    if (pstHwCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x1000;
    }
    HalUtilityW2BYTEMSK(u32Reg,u16Val,0x1000,pstHwCfg->pCtx);
}

static void _HalSclDmaSetOneTrigModeRefVsync(HalSetHwConfig_t *pstHwCfg)
{
    unsigned long u32Reg;
    u16 u16Val;
    HalVpeDmaPort_e HVar1;

    HVar1 = pstHwCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121302;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121308;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121402;
    }
    if (pstHwCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x80;
    }
    HalUtilityW2BYTEMSK(u32Reg,u16Val,0x80,pstHwCfg->pCtx);
}

static void _HalSclDmaSetOneTrigModeEn(HalSetHwConfig_t *pstHwCfg)
{
    unsigned long u32Reg;
    u16 u16Val;
    HalVpeDmaPort_e HVar1;

    HVar1 = pstHwCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121302;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121308;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121402;
    }
    if (pstHwCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x800;
    }
    HalUtilityW2BYTEMSK(u32Reg,u16Val,0x800,pstHwCfg->pCtx);
}

static void _HalSclDmaSetHandshakeEn(HalSetHwConfig_t *pstHwCfg)
{
    unsigned short u16Mask;

    switch (pstHwCfg->enPortId)
    {
        case E_HAL_SCL_OUTPUT_PORT0:
            u16Mask = 0x1;
            break;
        case E_HAL_SCL_OUTPUT_PORT1:
            u16Mask = 0x2;
            break;
        case E_HAL_SCL_OUTPUT_PORT2:
            u16Mask = 0x8;
            break;
        default:
            return;
    }
    HalUtilityW2BYTEMSK(0x121570, pstHwCfg->u32Val1 ? u16Mask : 0, u16Mask, pstHwCfg->pCtx);
}

static void _HalSclDmaSetSc0CheckFrmEndSignal(HalSetHwConfig_t *pstHwCfg)
{
    u16 u16Val;
    u16 u16Mask;
    HalVpeDmaPort_e HVar1;

    HVar1 = pstHwCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u16Mask = 1;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u16Mask = 2;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u16Mask = 4;
    }
    u16Val = u16Mask;
    if (pstHwCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    HalUtilityW2BYTEMSK(0x121566,u16Val,u16Mask,pstHwCfg->pCtx);
}

static void _HalSclDmaSetSc1CheckFrmEndSignal(HalSetHwConfig_t *pstHwCfg)
{
    unsigned short u16Mask;

    switch (pstHwCfg->enPortId)
    {
        case E_HAL_SCL_OUTPUT_PORT0:
            u16Mask = 0x1;
            break;
        case E_HAL_SCL_OUTPUT_PORT1:
            u16Mask = 0x20;
            break;
        case E_HAL_SCL_OUTPUT_PORT2:
            u16Mask = 0x40;
            break;
        default:
            return;
    }
    HalUtilityW2BYTEMSK(0x121566, pstHwCfg->u32Val1 ? u16Mask : 0, u16Mask, pstHwCfg->pCtx);
}

static void _HalSclDmaSetCscY2RPortEn(HalSetHwConfig_t *pstHwCfg)
{
    u16 u16Val;
    u16 u16Mask;
    HalVpeDmaPort_e HVar1;

    HVar1 = pstHwCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u16Mask = 1;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u16Mask = 2;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT2)
    {
        u16Mask = 4;
    }
    else
    {
        u16Mask = 0;
    }
    u16Val = u16Mask;
    if (pstHwCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    HalUtilityW2BYTEMSK(0x122fa2,u16Val,u16Mask,pstHwCfg->pCtx);
}

static void _HalSclDmaSetBufferConfig(HalSetHwConfig_t *pstHwCfg, HalSetProcessConfig_t *pstProcessCfg)
{
    unsigned long u32RegY;
    unsigned long u32RegC;
    unsigned long u32RegV;
    unsigned long u32RegStY;
    unsigned long u32RegStC;
    unsigned short u16Mask;
    unsigned short u16Idx;

    switch (pstHwCfg->enPortId)
    {
        case E_HAL_SCL_OUTPUT_PORT0:
            u32RegY   = 0x121310;
            u32RegC   = 0x121320;
            u32RegV   = 0x122570;
            u32RegStY = 0x1215A8;
            u32RegStC = 0x1215B4;
            u16Mask   = 0x1;
            break;
        case E_HAL_SCL_OUTPUT_PORT1:
            u32RegY   = 0x1213A0;
            u32RegC   = 0x1213B0;
            u32RegV   = 0x122590;
            u32RegStY = 0x1215B0;
            u32RegStC = 0x1215BC;
            u16Mask   = 0x10;
            break;
        case E_HAL_SCL_OUTPUT_PORT2:
            u32RegY   = 0x121410;
            u32RegC   = 0x121420;
            u32RegV   = 0x1225B0;
            u32RegStY = 0x1215E2;
            u32RegStC = 0x1215E6;
            u16Mask   = 0x80;
            break;
        case E_HAL_SCL_INPUT_PORT:
            u32RegY   = 0x122F40;
            u32RegC   = 0x122F50;
            u32RegV   = 0x122580;
            u32RegStY = 0x1215AA;
            u32RegStC = 0x1215B6;
            u16Mask   = 0x2;
            break;
        default:
            return;
    }
    if (pstProcessCfg->enWdmaType == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI || pstProcessCfg->enWdmaType == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_EMI
        || pstProcessCfg->enWdmaType == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI)
    {
        u16Idx = pstProcessCfg->stDmaBufCfg.stJpeHkInfo.u16FrameIdx & 0x3;
    }
    else if (pstProcessCfg->enWdmaType == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL || pstProcessCfg->enWdmaType == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING)
    {
        u16Idx = pstProcessCfg->stDmaBufCfg.stVencHkInfo.u16FrameIdx & 0x3;
    }
    else
    {
        u16Idx = 0;
    }
    if (u32RegY + u16Idx * 4 != u32RegY)
    {
        HalUtilityW4BYTE(u32RegY, (unsigned long)(pstProcessCfg->stDmaBufCfg.u64PhyAddr[0] >> 3), pstHwCfg->pCtx);
        HalUtilityW4BYTE(u32RegC, (unsigned long)(pstProcessCfg->stDmaBufCfg.u64PhyAddr[1] >> 3), pstHwCfg->pCtx);
        HalUtilityW4BYTE(u32RegV, (unsigned long)(pstProcessCfg->stDmaBufCfg.u64PhyAddr[2] >> 3), pstHwCfg->pCtx);
    }
    HalUtilityW4BYTE(u32RegY + u16Idx * 4, (unsigned long)(pstProcessCfg->stDmaBufCfg.u64PhyAddr[0] >> 3), pstHwCfg->pCtx);
    HalUtilityW4BYTE(u32RegC + u16Idx * 4, (unsigned long)(pstProcessCfg->stDmaBufCfg.u64PhyAddr[1] >> 3), pstHwCfg->pCtx);
    HalUtilityW4BYTE(u32RegV + u16Idx * 4, (unsigned long)(pstProcessCfg->stDmaBufCfg.u64PhyAddr[2] >> 3), pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1215A6, pstProcessCfg->bLineOffset ? u16Mask : 0, u16Mask, pstHwCfg->pCtx);
    HalUtilityW2BYTE(u32RegStY, (unsigned short)pstProcessCfg->stDmaBufCfg.u32Stride[0], pstHwCfg->pCtx);
    HalUtilityW2BYTE(u32RegStC, (unsigned short)pstProcessCfg->stDmaBufCfg.u32Stride[1], pstHwCfg->pCtx);
}

static void _HalSclDmaSetJpeHandShakeConfig(HalSetHwConfig_t *pstHwCfg, HalSetProcessConfig_t *pstProcessCfg)
{
    HalSclDmaOutputJpeHandShakeConfig_t *pstHkInfo = &pstProcessCfg->stDmaBufCfg.stJpeHkInfo;
    unsigned short u16Val = 0;
    unsigned long u32YStart = 0;
    unsigned long u32CStart = 0;
    unsigned long u32YEnd = 0;
    unsigned long u32CEnd = 0;
    unsigned long u32YSize = 0;
    unsigned long u32CSize = 0;
    unsigned long u32RegYStart;
    unsigned long u32RegCStart;
    unsigned long u32RegYEnd;
    unsigned long u32RegCEnd;

    switch (pstHkInfo->enPortId)
    {
        case E_HAL_SCL_OUTPUT_PORT0:
            u32RegYEnd   = 0x121580;
            u32RegCEnd   = 0x121584;
            u32RegYStart = 0x1215E8;
            u32RegCStart = 0x1215EC;
            break;
        case E_HAL_SCL_OUTPUT_PORT1:
            u32RegYEnd   = 0x121588;
            u32RegCEnd   = 0x12158C;
            u32RegYStart = 0x1215F0;
            u32RegCStart = 0x1215F4;
            break;
        case E_HAL_SCL_OUTPUT_PORT2:
            u32RegYEnd   = 0x121598;
            u32RegCEnd   = 0x12159C;
            u32RegYStart = 0x1215F8;
            u32RegCStart = 0x1215FC;
            break;
        default:
            return;
    }
    pstHwCfg->u32Val1 = 0;
    if (pstHkInfo->bJpeHkEn)
    {
        u16Val = pstHkInfo->enPortId | (pstHkInfo->bEmi ? 0 : 0x8) | (gbFunc[2] ? 0x80 : 0);
        if (pstHkInfo->bRingEn)
        {
            u32YStart = (unsigned long)(pstHkInfo->u64PhyRingStartAddr[0] >> 3);
            u32CStart = (unsigned long)(pstHkInfo->u64PhyRingStartAddr[1] >> 3);
            u32YEnd = (unsigned long)(pstHkInfo->u64PhyEndAddr[0] >> 3) - 1;
            u32CEnd = (unsigned long)(pstHkInfo->u64PhyEndAddr[1] >> 3) - 1;
        }
        else
        {
            u32YSize = ((pstProcessCfg->stDmaBufCfg.u32Stride[0] * 32) >> 3) - 1;
            u32CSize = ((pstProcessCfg->stDmaBufCfg.u32Stride[1] * 16) >> 3) - 1;
        }
        pstHwCfg->u32Val1 = 1;
    }
    _HalSclDmaSetHandshakeEn(pstHwCfg);
    HalUtilityW2BYTE(0x1218C8, u16Val, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1218CC, (pstHkInfo->u16FrameIdx & 0xF) << (pstHkInfo->enPortId * 4), 0xF << (pstHkInfo->enPortId * 4), pstHwCfg->pCtx);
    if (pstHkInfo->bRingEn)
    {
        HalUtilityW4BYTE(u32RegYStart, u32YStart, pstHwCfg->pCtx);
        HalUtilityW4BYTE(u32RegYEnd, u32YEnd, pstHwCfg->pCtx);
        HalUtilityW4BYTE(u32RegCStart, u32CStart, pstHwCfg->pCtx);
        HalUtilityW4BYTE(u32RegCEnd, u32CEnd, pstHwCfg->pCtx);
    }
    else
    {
        HalUtilityW4BYTE(u32RegYEnd, u32YSize, pstHwCfg->pCtx);
        HalUtilityW4BYTE(u32RegCEnd, u32CSize, pstHwCfg->pCtx);
    }
}

static void _HalSclDmaSetVencHandShakeConfig(HalSetHwConfig_t *pstHwCfg, HalSetProcessConfig_t *pstProcessCfg)
{
    HalSclDmaOutputVencHandShakeCofig_t *pstHkInfo = &pstProcessCfg->stDmaBufCfg.stVencHkInfo;
    unsigned short u16Val = 0x3;
    unsigned long u32YStart = 0;
    unsigned long u32CStart = 0;
    unsigned long u32YEnd = 0;
    unsigned long u32CEnd = 0;

    if (pstHkInfo->bHkRing || pstHkInfo->bHkDual)
    {
        u16Val = pstHwCfg->enPortId | (pstHkInfo->bHkDual ? 0x84 : 0x88);
        u32YStart = (unsigned long)pstHkInfo->u64PhyRingStartAddr[0] >> 3;
        u32CStart = (unsigned long)pstHkInfo->u64PhyRingStartAddr[1] >> 3;
        u32YEnd = ((unsigned long)pstHkInfo->u64PhyEndAddr[0] >> 3) - 1;
        u32CEnd = ((unsigned long)pstHkInfo->u64PhyEndAddr[1] >> 3) - 1;
    }
    HalUtilityW2BYTE(0x1218CA, u16Val, pstHwCfg->pCtx);
    HalUtilityW2BYTEMSK(0x1218CC, (pstHkInfo->u16FrameIdx & 0xF) << (pstHkInfo->enPortId * 4), 0xF << (pstHkInfo->enPortId * 4), pstHwCfg->pCtx);
    HalUtilityW4BYTE(0x1218D0, u32YStart << 4, pstHwCfg->pCtx);
    HalUtilityW4BYTE(0x1218D4, u32YEnd << 4, pstHwCfg->pCtx);
    HalUtilityW4BYTE(0x1218D8, u32CStart << 4, pstHwCfg->pCtx);
    HalUtilityW4BYTE(0x1218DC, u32CEnd << 4, pstHwCfg->pCtx);
}

void _HalSclDmaTrigRegenVSync(HalSetHwConfig_t *pstHwCfg)
{
    u16 u16Val;
    u16 u16Mask;
    unsigned long uVar1;

    uVar1 = pstHwCfg->u32Val1;
    if (uVar1 == 0)
    {
        return;
    }
    if (uVar1 == 1)
    {
        uVar1 = 0x12184c;
        u16Mask = 0x400;
    }
    else if (uVar1 == 2)
    {
        uVar1 = 0x12184c;
        u16Mask = 0x800;
    }
    else
    {
        if (uVar1 != 3)
        {
            return;
        }
        uVar1 = 0x121848;
        u16Mask = 4;
    }
    u16Val = u16Mask;
    if (pstHwCfg->u32Val2 == 0)
    {
        u16Val = 0;
    }
    HalUtilityW2BYTEMSK(uVar1,u16Val,u16Mask,pstHwCfg->pCtx);
}

static void _HalSclHwSetHvspSRAMDump(HalSclHvspSramDumpType_e enDump, long unsigned int u32Sram)
{
    u8 uVar1;
    u8 uVar2;
    u8 bVar3;
    u16 u16Val;
    int iVar4;
    u8 *puVar5;
    unsigned long u32Reg;
    u32 uVar6;
    u8 *puVar7;
    u16 u16Val_00;

    if (enDump != E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_V)
    {
        if (enDump == E_HAL_SCL_HVSP_SRAM_DUMP_HVSP1_V)
        {
            u32Reg = 0x121182;
            goto LAB_0001ab9e;
        }
        if (enDump == E_HAL_SCL_HVSP_SRAM_DUMP_HVSP2_V)
        {
            u32Reg = 0x121282;
            goto LAB_0001ab9e;
        }
        if (enDump != E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H)
        {
            u32Reg = 0x121282;
            if (enDump == E_HAL_SCL_HVSP_SRAM_DUMP_HVSP1_H)
                u32Reg = 0x121182;
            goto LAB_0001ab9e;
        }
    }
    u32Reg = 0x121082;
LAB_0001ab9e:
    u16Val = HalUtilityR2BYTEDirect(0x1038c8);
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x1038c8,0,0xffff);
    iVar4 = ((u32Sram & 0xff) >> 4) * 0x140;
    uVar6 = u32Sram & 1;
    puVar5 = (u8 *)MST_SRAM1_Main + iVar4;
    puVar7 = (u8 *)MST_SRAM2_Main + iVar4;
    if (enDump < E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H)
    {
        for (iVar4 = 0; iVar4 < 0x40; iVar4++)
        {
            HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg,1,1);
            HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg + 2,iVar4,0xff);
            if (uVar6 != 0)
            {
                uVar1 = puVar5[1];
                uVar2 = *puVar5;
            }
            else
            {
                uVar1 = puVar7[1];
                uVar2 = *puVar7;
            }
            HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg + 4,((u16)((u8)(uVar1) << 8) | (u8)(uVar2)),0xffff);
            if (uVar6 != 0)
            {
                uVar1 = puVar5[3];
                uVar2 = puVar5[2];
            }
            else
            {
                uVar1 = puVar7[3];
                uVar2 = puVar7[2];
            }
            HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg + 6,((u16)((u8)(uVar1) << 8) | (u8)(uVar2)),0xffff);
            bVar3 = (uVar6 != 0) ? puVar5[4] : puVar7[4];
            HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg + 8,bVar3,0xff);
            HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg,0x301,0x301);
            puVar5 = puVar5 + 5;
            HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg,0,1);
            puVar7 = puVar7 + 5;
        }
    }
    else
    {
        for (u16Val_00 = 0x40; u16Val_00 < 0x80; u16Val_00++)
        {
            HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg,1,1);
            HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg + 2,u16Val_00,0xff);
            if (uVar6 != 0)
            {
                uVar1 = puVar5[1];
                uVar2 = *puVar5;
            }
            else
            {
                uVar1 = puVar7[1];
                uVar2 = *puVar7;
            }
            HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg + 4,((u16)((u8)(uVar1) << 8) | (u8)(uVar2)),0xffff);
            if (uVar6 != 0)
            {
                uVar1 = puVar5[3];
                uVar2 = puVar5[2];
            }
            else
            {
                uVar1 = puVar7[3];
                uVar2 = puVar7[2];
            }
            HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg + 6,((u16)((u8)(uVar1) << 8) | (u8)(uVar2)),0xffff);
            bVar3 = (uVar6 != 0) ? puVar5[4] : puVar7[4];
            HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg + 8,bVar3,0xff);
            puVar5 = puVar5 + 5;
            puVar7 = puVar7 + 5;
            HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg,0x301,0x301);
            HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg,0,1);
        }
    }
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x1038c8,u16Val,0xffff);
}

static void _HalSclHwSetPatGen(HalSetHwConfig_t *pstHwCfg, HalSetInputConfig_t *pstInputCfg)
{
    u32 u32En = pstHwCfg->u32Val1;
    u32 u32Mode;
    u16 u16Width;
    u16 u16Height;
    u16 u16Htt;
    u16 u16Vtt;
    int s32HBlank;
    int s32Start;
    int s32End;

    if (u32En)
    {
        u16Width = pstInputCfg->stSrcSizeCfg.u16Width;
        u16Height = pstInputCfg->stSrcSizeCfg.u16Height;
        u32Mode = pstHwCfg->u32Val2;
        u16Htt = u16Width * 13 / 10;
        u16Vtt = u16Height * 13 / 10;
        if (u16Htt >= 0xfff)
            u16Htt = 0xfff;
        if (u16Vtt >= 0xfff)
            u16Vtt = 0xfff;
        s32HBlank = (u16Htt - u16Width - 44) / 2;
        s32Start = (u16)((u16Vtt - u16Height - 5) / 2) + 6;
        s32End = u16Height - 1 + s32Start;
        if (s32End <= 0x464)
        {
            pstHwCfg->u32Val1 = 0xffff;
            HalUtilityW2BYTEMSK(0x1218ee, (u16)pstHwCfg->u32Val1, 0xffff, pstHwCfg->pCtx);
        }
        pstHwCfg->u32Val1 = u16Vtt;
        HalUtilityW2BYTEMSK(0x1218ee, (u16)pstHwCfg->u32Val1, 0xffff, pstHwCfg->pCtx);
        pstHwCfg->u32Val1 = 1;
        HalUtilityW2BYTEMSK(0x1218e2, (u16)pstHwCfg->u32Val1, 0xffff, pstHwCfg->pCtx);
        pstHwCfg->u32Val1 = 5;
        HalUtilityW2BYTEMSK(0x1218e4, (u16)pstHwCfg->u32Val1, 0xffff, pstHwCfg->pCtx);
        pstHwCfg->u32Val1 = s32Start;
        HalUtilityW2BYTEMSK(0x1218ea, (u16)pstHwCfg->u32Val1, 0xffff, pstHwCfg->pCtx);
        pstHwCfg->u32Val1 = s32End;
        HalUtilityW2BYTEMSK(0x1218ec, (u16)pstHwCfg->u32Val1, 0xffff, pstHwCfg->pCtx);
        pstHwCfg->u32Val1 = s32Start;
        HalUtilityW2BYTEMSK(0x1218e6, (u16)pstHwCfg->u32Val1, 0xffff, pstHwCfg->pCtx);
        pstHwCfg->u32Val1 = s32End;
        HalUtilityW2BYTEMSK(0x1218e8, (u16)pstHwCfg->u32Val1, 0xffff, pstHwCfg->pCtx);
        pstHwCfg->u32Val1 = u16Htt;
        HalUtilityW2BYTEMSK(0x1218fe, (u16)pstHwCfg->u32Val1, 0xffff, pstHwCfg->pCtx);
        pstHwCfg->u32Val1 = 4;
        HalUtilityW2BYTEMSK(0x1218f2, (u16)pstHwCfg->u32Val1, 0xffff, pstHwCfg->pCtx);
        pstHwCfg->u32Val1 = 0x2f;
        HalUtilityW2BYTEMSK(0x1218f4, (u16)pstHwCfg->u32Val1, 0xffff, pstHwCfg->pCtx);
        s32Start = (u16)s32HBlank + 0x30;
        s32End = u16Width - 1 + s32Start;
        pstHwCfg->u32Val1 = s32Start;
        HalUtilityW2BYTEMSK(0x1218fa, (u16)pstHwCfg->u32Val1, 0xffff, pstHwCfg->pCtx);
        pstHwCfg->u32Val1 = s32End;
        HalUtilityW2BYTEMSK(0x1218fc, (u16)pstHwCfg->u32Val1, 0xffff, pstHwCfg->pCtx);
        pstHwCfg->u32Val1 = s32Start;
        HalUtilityW2BYTEMSK(0x1218f6, (u16)pstHwCfg->u32Val1, 0xffff, pstHwCfg->pCtx);
        pstHwCfg->u32Val1 = s32End;
        HalUtilityW2BYTEMSK(0x1218f8, (u16)pstHwCfg->u32Val1, 0xffff, pstHwCfg->pCtx);
        pstHwCfg->u32Val1 = (u8)((u16Width < 0x800) ? u16Width >> 3 : u16Width >> 4);
        pstHwCfg->u32Val2 = (u8)((u16Height < 0x800) ? u16Height >> 3 : u16Height >> 4);
        HalUtilityW2BYTEMSK(0x121884, (u16)(pstHwCfg->u32Val1 | pstHwCfg->u32Val2 << 8), 0xffff, pstHwCfg->pCtx);
        pstHwCfg->u32Val1 = u32En;
        pstHwCfg->u32Val2 = u32Mode;
    }
    else
        pstHwCfg->u32Val2 = 0;
    _HalSclHvspSetPatTgEn(pstHwCfg);
}

static void _HalSclHwRegFlipThenWaitDoneGet(HalSclHandlerConfig_t *pCtx)
{
    MhalSclHandleConfig_t *pstMhalCtx = pCtx->pvSclMhalCtx;
    HalSclHwCtxConfig_t *pstHalHwCtx = pCtx->pvSclHalHwCtx;
    unsigned short u16BitPos;

    if (pstMhalCtx)
    {
        if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_REAL_TIME)
        {
            u16BitPos = HalSclIrqGetRtCmdqIrqCheckFrmEndBit(pstHalHwCtx->enSc01SrcSel);
            HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x12183C, u16BitPos, u16BitPos);
            HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x1210B0, 0x1, 0x1);
        }
        else if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
        {
            u16BitPos = HalSclIrqGetM2MCmdqIrqCheckFrmEndBit(pstHalHwCtx->enSc01SrcSel);
            HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x12183C, u16BitPos, u16BitPos);
        }
    }
    HalUtilityW2BYTEMSKDirectCmdqWrite(pCtx);
}

static void _HalSclHwRegFlipSetDoneDummy(HalSclHandlerConfig_t *pCtx)
{
    MhalSclHandleConfig_t *pstMhalCtx = pCtx->pvSclMhalCtx;
    HalSclHwCtxConfig_t *pstHalHwCtx = pCtx->pvSclHalHwCtx;
    unsigned short u16PortId;
    unsigned short u16Dummy;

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
        if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_REAL_TIME)
        {
            HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x1211B4, u16Dummy, 0xF);
            HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x1211B6, 0, u16Dummy);
        }
        else
        {
            HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x1211B8, u16Dummy, 0xF);
            HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x1211BA, 0, u16Dummy);
        }
    }
    if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_REAL_TIME)
    {
        HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x1210B2, 0x2, 0x2);
    }
    HalUtilityW2BYTEMSKDirectCmdqWrite(pCtx);
}

void HalSclSetRegisterForceByInst(HalSclHandlerConfig_t *pCtx, long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask)
{
    HalUtilityW2BYTEMSK(u32Reg,u16Val,u16Mask,pCtx);
}

void HalSclHwSetFclk1Clock(long unsigned int u32Clk)
{
    u16 u16Val;

    if (u32Clk == 0)
    {
        u16Val = 1;
    }
    else if (u32Clk == 345000000)
    {
        u16Val = 0;
    }
    else if (u32Clk == 432000000)
    {
        u16Val = 4;
    }
    else if (u32Clk == 384000000)
    {
        u16Val = 8;
    }
    else if (u32Clk == 320000000)
    {
        u16Val = 0xc;
    }
    else if (u32Clk == 288000000)
    {
        u16Val = 0x10;
    }
    else if (u32Clk == 240000000)
    {
        u16Val = 0x14;
    }
    else if (u32Clk == 0xa4cb800)
    {
        u16Val = 0x18;
    }
    else if (u32Clk == 0x75aef40)
    {
        u16Val = 0x1c;
    }
    else
    {
        u16Val = 0;
    }
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x1038c8,u16Val,0x1f);
}

long unsigned int HalSclHwGetDefaultFclk1Clock(long unsigned int u32IsOD, long unsigned int *pu32DefClkIdx)
{
    u32 uVar1;
    unsigned long uVar2;

    uVar1 = CamOsChipRevision();
    if (uVar1 == 1)
    {
        *pu32DefClkIdx = (u32)(u32IsOD == 0);
        if (u32IsOD != 0)
        {
            return 432000000;
        }
    }
    else
    {
        if (uVar1 != 2)
        {
            return 0;
        }
        uVar2 = 2;
        if (u32IsOD == 0)
        {
            uVar2 = 0;
        }
        *pu32DefClkIdx = uVar2;
        if (u32IsOD == 0)
        {
            return 345000000;
        }
    }
    return 384000000;
}

long unsigned int HalSclHwGetFclk1ClockRateByIdx(long unsigned int u32Idx)
{
    return m_stSclClkOptionTbl[u32Idx].u32ClkSpeed;
}

long unsigned int HalSclHwGetSupportFclk1ClockNum(void)
{
    return sizeof(m_stSclClkOptionTbl) / sizeof(HalSclClk_t);
}

void HalSclHwShowAllFclk1Clock(void)
{
    int i;

    for (i = 0; i < sizeof(m_stSclClkOptionTbl) / sizeof(HalSclClk_t); i++)
    {
        CamOsPrintf(KERN_DEBUG "[%s] Clock Idx [%ld] Val [%ld]\r\n ", "HAL_SCL", i, m_stSclClkOptionTbl[i].u32ClkSpeed);
    }
}

void HalSclHwSwReset(HalSetSwResetConfig_t *pstReset)
{
    if (pstReset->bTotalReset)
    {
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121802, 0x1, 0xFFFF);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121802, 0, 0xFFFF);
    }
    else if (gbFunc[0] && pstReset->enInputMode == E_HAL_SCL_INPUT_MODE_REAL_TIME)
    {
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121802, 0x8, 0xFFFF);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121802, 0, 0xFFFF);
    }
}

void HalSclHwInit(void)
{
    u16 uVar1;
    u32 uVar2;
    unsigned long uVar3;
    HalVpeDmaPort_e HVar4;
    HalSetHwConfig_t stHwCfg;

    uVar1 = HalUtilityR2BYTEDirect(0x1210be);
    stHwCfg.pCtx = (void *)(uVar1 & 1);
    if ((uVar1 & 1) != 0)
        return;
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x1210be,1,1);
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x121884,0x1010,0xffff);
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x121886,8,0xffff);
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x121888,0xc20,0xffff);
    uVar1 = stHwCfg.pCtx;
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x1218e0,uVar1,2);
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x121900,0x80,0x80);
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x121804,0x303,0x303);
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x121566,uVar1,0x77);
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x1210a2,8,8);
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x1211a2,8,8);
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x1212a2,8,8);
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x121564,1,1);
    uVar2 = CamOsChipRevision();
    stHwCfg.u32Val1 = 1;
    HalUtilityW2BYTEMSK(0x121806,0x303,0x303,stHwCfg.pCtx);
    if (stHwCfg.u32Val1 != 0)
        uVar1 = 0x18;
    HalUtilityW2BYTEMSK(0x12180c,uVar1,0x18,stHwCfg.pCtx);
    stHwCfg.u32Val1 = 1;
    HalUtilityW2BYTEMSK(0x12185a,0x80,0x80,stHwCfg.pCtx);
    stHwCfg.u32Val1 = 0;
    stHwCfg.u32Val2 = 0;
    HalUtilityW2BYTEMSK(0x12184c,0,3,stHwCfg.pCtx);
    stHwCfg.u32Val1 = 1;
    stHwCfg.u32Val2 = 0;
    HalUtilityW2BYTEMSK(0x12184c,0,0x300,stHwCfg.pCtx);
    stHwCfg.u32Val1 = 2;
    stHwCfg.u32Val2 = 2;
    HalUtilityW2BYTEMSK(0x12184c,0x2000,0x3000,stHwCfg.pCtx);
    stHwCfg.u32Val2 = 0;
    HalUtilityW2BYTEMSK(0x12185a,0,0,stHwCfg.pCtx);
    stHwCfg.u32Val2 = 0x100;
    if (stHwCfg.u32Val1 != 0)
    {
        if (stHwCfg.u32Val1 == 1)
        {
            uVar3 = 0x121852;
            goto LAB_0001b332;
        }
        if (stHwCfg.u32Val1 == 2)
        {
            uVar3 = 0x121854;
            goto LAB_0001b332;
        }
        if (stHwCfg.u32Val1 == 3)
        {
            uVar3 = 0x121858;
            goto LAB_0001b332;
        }
    }
    else
    {
        uVar3 = 0x121850;
    LAB_0001b332:
        HalUtilityW2BYTE(uVar3,0x100,stHwCfg.pCtx);
    }
    stHwCfg.u32Val2 = 0;
    if (stHwCfg.u32Val1 != 0)
    {
        if (stHwCfg.u32Val1 == 1)
        {
            uVar3 = 0x12184e;
        }
        else if (stHwCfg.u32Val1 != 2)
        {
            if (stHwCfg.u32Val1 != 3)
                goto LAB_0001b35e;
            uVar3 = 0x12184a;
        }
        else
            uVar3 = 0x121856;
        HalUtilityW2BYTE(uVar3,0,stHwCfg.pCtx);
    }
LAB_0001b35e:
    stHwCfg.u32Val1 = 0;
    HalUtilityW2BYTE(0x122fa2,0x1000,stHwCfg.pCtx);
    HalUtilityW2BYTE(0x122fa4,0x8080,stHwCfg.pCtx);
    HalUtilityW2BYTE(0x122fa6,0xcc4,stHwCfg.pCtx);
    HalUtilityW2BYTE(0x122fa8,0x950,stHwCfg.pCtx);
    HalUtilityW2BYTE(0x122faa,0x3ffc,stHwCfg.pCtx);
    HalUtilityW2BYTE(0x122fac,0x397e,stHwCfg.pCtx);
    HalUtilityW2BYTE(0x122fae,0x950,stHwCfg.pCtx);
    HalUtilityW2BYTE(0x122fb0,0x3cde,stHwCfg.pCtx);
    HalUtilityW2BYTE(0x122fb2,0x3ffe,stHwCfg.pCtx);
    HalUtilityW2BYTE(0x122fb4,0x950,stHwCfg.pCtx);
    HalUtilityW2BYTE(0x122fb6,0x1024,stHwCfg.pCtx);
    for (HVar4 = E_HAL_SCL_OUTPUT_PORT0; HVar4 < E_HAL_SCL_INPUT_PORT; HVar4 += E_HAL_SCL_OUTPUT_PORT1)
    {
        stHwCfg.enPortId = HVar4;
        if (uVar2 == 1)
        {
            stHwCfg.u32Val1 = 0x20;
            _HalSclDmaSetReqLen(&stHwCfg);
            _HalSclDmaSetMaxLength(&stHwCfg);
            stHwCfg.u32Val1 = 0x1f;
            _HalSclDmaSetReqTh(&stHwCfg);
            stHwCfg.u32Val1 = 0x20;
            _HalSclDmaSetReqLenC(&stHwCfg);
            stHwCfg.u32Val1 = 0x1f;
        }
        else
        {
            stHwCfg.u32Val1 = 0x30;
            _HalSclDmaSetReqLen(&stHwCfg);
            _HalSclDmaSetMaxLength(&stHwCfg);
            stHwCfg.u32Val1 = 0x1f;
            _HalSclDmaSetReqTh(&stHwCfg);
            stHwCfg.u32Val1 = 0x30;
            _HalSclDmaSetReqLenC(&stHwCfg);
            stHwCfg.u32Val1 = 0x30;
        }
        _HalSclDmaSetReqThC(&stHwCfg);
    }
    stHwCfg.u32Val1 = 0x38;
    stHwCfg.enPortId = HVar4;
    _HalSclDmaSetReqLen(&stHwCfg);
    _HalSclDmaSetMaxLength(&stHwCfg);
    stHwCfg.u32Val1 = 8;
    _HalSclDmaSetReqTh(&stHwCfg);
    stHwCfg.u32Val1 = 0x38;
    _HalSclDmaSetReqLenC(&stHwCfg);
    stHwCfg.u32Val1 = 8;
    _HalSclDmaSetReqThC(&stHwCfg);
    _HalSclHwSetHvspSRAMDump(E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_V,gbSram[0]);
    _HalSclHwSetHvspSRAMDump(E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H,gbSram[3]);
    _HalSclHwSetHvspSRAMDump(E_HAL_SCL_HVSP_SRAM_DUMP_HVSP1_V,gbSram[1]);
    _HalSclHwSetHvspSRAMDump(E_HAL_SCL_HVSP_SRAM_DUMP_HVSP1_H,gbSram[4]);
    _HalSclHwSetHvspSRAMDump(E_HAL_SCL_HVSP_SRAM_DUMP_HVSP2_V,gbSram[2]);
    _HalSclHwSetHvspSRAMDump(E_HAL_SCL_HVSP_SRAM_DUMP_HVSP2_H,gbSram[5]);
}

void HalSclForceCmdqIrq(HalSclHandlerConfig_t *arg0, unsigned char arg1)
{
	HalUtilityW2BYTEMSKDirectAndNoshadow(0x0012183a, arg1 != 0 ? 0xffff : 0, 0xffff);
	if (arg1 == 0) {
		HalUtilityW2BYTEMSKDirectAndNoshadow(0x0012183c, 0xffff, 0xffff);
		HalUtilityW2BYTEMSKDirectAndNoshadow(0x0012183c, 0, 0xffff);
	}
}

void HalSclHwDeInit(void)
{
    u16 uVar1;

    uVar1 = HalUtilityR2BYTEDirect(0x1210be);
    if (uVar1 & 0x1)
    {
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121804,0x303,0x303);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121566,0,0x77);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x1210be,0,1);
        return;
    }
}

void HalSclHwChanOpen(HalSclHandlerConfig_t *pCtx)
{
    u16 uVar1;
    u16 u16Val;
    unsigned long uVar2;
    short sVar3;
    void *pvVar4;
    HalVpeDmaPort_e HVar5;
    void *pvVar6;
    bool bVar7;
    HalSetHwConfig_t stHwCfg;

    pvVar4 = pCtx->pvSclHalHwCtx;
    stHwCfg.u32Val1 = *(unsigned long *)((int)pvVar4 + 0x428);
    uVar2 = stHwCfg.u32Val1;
    stHwCfg.pCtx = pCtx;
    if (stHwCfg.u32Val1 == 0)
    {
        sVar3 = 0;
    }
    else if (stHwCfg.u32Val1 != 1)
    {
        if (stHwCfg.u32Val1 != 2)
        {
            if (stHwCfg.u32Val1 != 3)
                goto LAB_0001b610;
            uVar2 = 1;
        }
        else
            uVar2 = 0;
        sVar3 = 1;
    }
    else
        sVar3 = 0;
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x121804,sVar3 << 0xb | (u16)(uVar2 << 2),0x804);
LAB_0001b610:
    if (*(s8 *)((int)pvVar4 + 0x1d9) != 0)
    {
        bVar7 = *(s8 *)((int)pvVar4 + 0x42c) != 0;
        stHwCfg.u32Val1 = (unsigned long)bVar7;
        uVar1 = bVar7 ? 0x4000 : 0;
        HalUtilityW2BYTEMSK(0x121804,uVar1,0x4000,stHwCfg.pCtx);
    }
    HVar5 = E_HAL_SCL_OUTPUT_PORT0;
    pvVar6 = pvVar4;
    do
    {
        if (*(s8 *)((int)pvVar6 + 0xe9) != 0)
        {
            if (*(int *)((int)pvVar6 + 0xd4) == 0)
            {
                stHwCfg.u32Val1 = (unsigned long)*(u8 *)((int)pvVar6 + 0xe7);
                stHwCfg.enPortId = HVar5;
                _HalSclDmaSetOneTrigModeEn(&stHwCfg);
                _HalSclDmaSetOneTrigModeRefVsync(&stHwCfg);
                _HalSclDmaSetFrameDoneIntDependOnTrigSync(&stHwCfg);
                if (stHwCfg.enPortId != E_HAL_SCL_OUTPUT_PORT0)
                {
                    if (stHwCfg.enPortId == E_HAL_SCL_OUTPUT_PORT1)
                    {
                        uVar1 = 0x100;
                        goto LAB_0001b682;
                    }
                    if (stHwCfg.enPortId == E_HAL_SCL_OUTPUT_PORT2)
                    {
                        uVar1 = 0x200;
                        goto LAB_0001b682;
                    }
                }
                else
                {
                    uVar1 = 1;
                LAB_0001b682:
                    u16Val = uVar1;
                    if (stHwCfg.u32Val1 != 0)
                        u16Val = 0;
                    HalUtilityW2BYTEMSK(0x121804,u16Val,uVar1,stHwCfg.pCtx);
                }
                if (stHwCfg.enPortId != E_HAL_SCL_OUTPUT_PORT0)
                {
                    uVar2 = 0x121308;
                    if (stHwCfg.enPortId != E_HAL_SCL_OUTPUT_PORT1)
                    {
                        if (stHwCfg.enPortId != E_HAL_SCL_OUTPUT_PORT2)
                            goto LAB_0001b6b6;
                        uVar2 = 0x121402;
                    }
                }
                else
                    uVar2 = 0x121302;
                uVar1 = (stHwCfg.u32Val1 == 0) ? 0 : 0x8000;
                HalUtilityW2BYTEMSK(uVar2,uVar1,0x8000,stHwCfg.pCtx);
            }
            else if (*(int *)((int)pvVar6 + 0xd4) == 3)
            {
                stHwCfg.u32Val1 = 0;
                stHwCfg.enPortId = HVar5;
                _HalSclDmaSetOneTrigModeEn(&stHwCfg);
                _HalSclDmaSetOneTrigModeRefVsync(&stHwCfg);
                _HalSclDmaSetFrameDoneIntDependOnTrigSync(&stHwCfg);
            }
        }
    LAB_0001b6b6:
        HVar5 = HVar5 + E_HAL_SCL_OUTPUT_PORT1;
        pvVar6 = (void *)((int)pvVar6 + 0xf0);
        if (HVar5 == E_HAL_SCL_INPUT_PORT)
        {
            if ((((*(int *)((int)pvVar4 + 0x1c4) == 0) && (*(s8 *)((int)pvVar4 + 0x1d9) != 0)) && (*(s8 *)((int)pvVar4 + 0x1d7) != 0)) || (((*(int *)((int)pvVar4 + 0x2b4) == 0 && (*(s8 *)((int)pvVar4 + 0x2c9) != 0)) && (*(s8 *)((int)pvVar4 + 0x2c7) != 0))))
            {
                stHwCfg.u32Val1 = 1;
                uVar1 = 0;
            }
            else
            {
                if (*(int *)((int)pvVar4 + 0x1c4) != 0)
                    return;
                if (*(s8 *)((int)pvVar4 + 0x1d9) == 0)
                    return;
                if (*(s8 *)((int)pvVar4 + 0x1d7) != 0)
                    return;
                if (*(int *)((int)pvVar4 + 0x2b4) != 0)
                    return;
                if (*(s8 *)((int)pvVar4 + 0x2c9) == 0)
                    return;
                if (*(s8 *)((int)pvVar4 + 0x2c7) != 0)
                    return;
                uVar1 = 2;
                stHwCfg.u32Val1 = 0;
            }
            HalUtilityW2BYTEMSK(0x121804,uVar1,2,stHwCfg.pCtx);
            return;
        }
    } while ( true );
}

void HalSclHwClose(HalSclHandlerConfig_t *pCtx)
{
    HalSclHwCtxConfig_t *pstHalHwCtx = pCtx->pvSclHalHwCtx;

    HalUtilityW2BYTEMSKDirectAndNoshadow(0x121804, 0x80, 0x80);
    if (pstHalHwCtx->stPortCfg[E_HAL_SCL_OUTPUT_PORT0].bBind)
    {
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121302, 0, 0x8000);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121804, 0x1, 0x1);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121566, 0, m_u16DmaCheckFrmEndSigBit[0][pstHalHwCtx->enSc01SrcSel]);
    }
    if (pstHalHwCtx->stPortCfg[E_HAL_SCL_OUTPUT_PORT1].bBind)
    {
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121308, 0, 0x8000);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121804, 0x102, 0x102);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121566, 0, m_u16DmaCheckFrmEndSigBit[1][pstHalHwCtx->enSc01SrcSel]);
    }
    if (pstHalHwCtx->stPortCfg[E_HAL_SCL_OUTPUT_PORT2].bBind)
    {
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121402, 0, 0x8000);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121804, 0x202, 0x202);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121566, 0, m_u16DmaCheckFrmEndSigBit[2][pstHalHwCtx->enSc01SrcSel]);
    }
    if (pstHalHwCtx->stPortCfg[E_HAL_SCL_INPUT_PORT].bBind)
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x122F3E, 0, 0x8000);
    if (m_pstJpeHkSclMhalCtx == NULL)
    {
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121570, 0, 0xB);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x1218C8, 0, 0xFF);
    }
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x121804, 0, 0x80);
}

void HalSclHwGetQpHistogram(HalSclHandlerConfig_t *pCtx, HalSetQpHistogramConfig_t *pstQpCfg)
{
    unsigned long uVar1;
    HalVpeDmaPort_e HVar2;

    if (pstQpCfg == NULL)
    {
        return;
    }
    HVar2 = pstQpCfg->pstInQ->enPortId;
    if (HVar2 == E_HAL_SCL_OUTPUT_PORT0)
    {
        uVar1 = 0x1210a4;
    }
    else if (HVar2 == E_HAL_SCL_OUTPUT_PORT1)
    {
        uVar1 = 0x1211a4;
    }
    else
    {
        if (HVar2 != E_HAL_SCL_OUTPUT_PORT2)
        {
            uVar1 = 0;
            goto LAB_0001b89a;
        }
        uVar1 = 0x1212a4;
    }
    uVar1 = HalUtilityR4BYTEDirect(uVar1);
LAB_0001b89a:
    pstQpCfg->u32QpHistogram = uVar1;
}

void HalSclHwSetInputConfig(HalSclHandlerConfig_t *pCtx, HalSetInputConfig_t *pstInputCfg)
{
    u16 u16Val;
    u16 uVar1;
    HalSetHwConfig_t stHwCfg;

    stHwCfg.enPortId = pstInputCfg->pstInQ->enPortId;
    stHwCfg.pCtx = pCtx;
    if (pstInputCfg->enPortIPMux == E_HAL_SCL_IP_MUX_PAT_TGEN)
    {
        stHwCfg.u32Val1 = 1;
        stHwCfg.u32Val2 = 1;
        _HalSclHwSetPatGen(&stHwCfg,pstInputCfg);
        return;
    }
    if (pstInputCfg->enPortIPMux != E_HAL_SCL_IP_MUX_RDMA)
        return;
    if (pstInputCfg->enPortFormat != E_HAL_SCLDMA_COLOR_YCSep422)
    {
        u16Val = 0;
        uVar1 = 0;
        if (pstInputCfg->enPortFormat < E_HAL_SCLDMA_COLOR_NV12)
        {
            uVar1 = 0x80;
            goto LAB_0001b8ee;
        }
    }
    else
        uVar1 = 2;
    u16Val = uVar1;
    uVar1 = 0;
LAB_0001b8ee:
    HalUtilityW2BYTEMSK(0x122544,u16Val,2,pCtx);
    HalUtilityW2BYTEMSK(0x122f6c,uVar1,0x80,stHwCfg.pCtx);
}

void HalSclHwSetPatGenConfig(HalSclHandlerConfig_t *pCtx, HalSetInputConfig_t *pstInputCfg)
{
    HalSetHwConfig_t stHwCfg;

    stHwCfg.pCtx = pCtx;
    stHwCfg.u32Val1 = (pstInputCfg->enPortIPMux == E_HAL_SCL_IP_MUX_PAT_TGEN) ? 1 : 0;
    stHwCfg.u32Val2 = pstInputCfg->enCompress & E_HAL_COMPRESS_MODE_FRAME;
    _HalSclHwSetPatGen(&stHwCfg, pstInputCfg);
}

void HalSclHwSetSizeConfig(HalSclHandlerConfig_t *pCtx, HalSetSizeConfig_t *pstSizeCfg)
{
    u8 bVar1;
    u8 uVar2;
    unsigned long uVar3;
    u16 uVar4;
    u16 uVar5;
    HalVpeDmaPort_e HVar6;
    int iVar7;
    u32 uVar8;
    unsigned long uVar9;
    u32 uVar10;

    HVar6 = pstSizeCfg->pstInQ->enPortId;
    if (HVar6 != E_HAL_SCL_OUTPUT_PORT0)
    {
        if (HVar6 == E_HAL_SCL_OUTPUT_PORT1)
        {
            iVar7 = (*(s8 *)((int)pCtx->pvSclHalHwCtx + 0x42c) == 0) ? 0x10 : 0x20;
            goto LAB_0001b956;
        }
        if (HVar6 == E_HAL_SCL_OUTPUT_PORT2)
        {
            iVar7 = 0x30;
            goto LAB_0001b956;
        }
        if (HVar6 != E_HAL_SCL_INPUT_PORT)
        {
            iVar7 = 0x20;
            goto LAB_0001b956;
        }
    }
    else
    {
        iVar7 = 0;
    LAB_0001b956:
        bVar1 = (pstSizeCfg->stPreCropCfg).bCropEn;
        uVar5 = (u16)bVar1;
        if (bVar1 != 0)
            uVar5 = 1;
        HalUtilityW2BYTEMSK(iVar7 + 0x121900,uVar5,1,pCtx);
        HalUtilityW2BYTEMSK(iVar7 + 0x121902,(pstSizeCfg->stSrcSizeCfg).u16Width,0x1fff,pCtx);
        HalUtilityW2BYTEMSK(iVar7 + 0x121904,(pstSizeCfg->stSrcSizeCfg).u16Height,0x1fff,pCtx);
        HalUtilityW2BYTEMSK(iVar7 + 0x121906,(pstSizeCfg->stPreCropCfg).stCropWin.u16X,0x1fff,pCtx);
        HalUtilityW2BYTEMSK(iVar7 + 0x121908,(pstSizeCfg->stPreCropCfg).stCropWin.u16Width,0x1fff,pCtx);
        HalUtilityW2BYTEMSK(iVar7 + 0x12190a,(pstSizeCfg->stPreCropCfg).stCropWin.u16Y,0x1fff,pCtx);
        HalUtilityW2BYTEMSK(iVar7 + 0x12190c,(pstSizeCfg->stPreCropCfg).stCropWin.u16Height,0x1fff,pCtx) ;
        if (HVar6 != E_HAL_SCL_INPUT_PORT)
        {
            uVar8 = pstSizeCfg->u32HspRatio;
            if (HVar6 != E_HAL_SCL_OUTPUT_PORT0)
            {
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT1)
                {
                    uVar3 = 0x121110;
                    goto LAB_0001b9f4;
                }
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT2)
                {
                    uVar3 = 0x121210;
                    goto LAB_0001b9f4;
                }
            }
            else
            {
                uVar3 = 0x121010;
            LAB_0001b9f4:
                uVar5 = (uVar8 != 0) ? 0x100 : 0;
                HalUtilityW2BYTEMSK(uVar3,uVar5,0x100,pCtx);
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT0)
                {
                    uVar3 = 0x121016;
                }
                else if (HVar6 != E_HAL_SCL_OUTPUT_PORT1)
                {
                    if (HVar6 != E_HAL_SCL_OUTPUT_PORT2)
                        goto LAB_0001baf8;
                    uVar3 = 0x121216;
                }
                else
                    uVar3 = 0x121116;
                HalUtilityW2BYTEMSK(uVar3,(u16)(uVar8 != 0),1,pCtx);
                uVar4 = (uVar8 == 0) ? 0 : 0x40;
                HalUtilityW2BYTEMSK(uVar3,uVar4,0x40,pCtx);
                HalUtilityW2BYTEMSK(uVar3,0,0x80,pCtx);
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT0)
                {
                    uVar3 = 0x121016;
                }
                else if (HVar6 != E_HAL_SCL_OUTPUT_PORT1)
                {
                    if (HVar6 != E_HAL_SCL_OUTPUT_PORT2)
                        goto LAB_0001baf8;
                    uVar3 = 0x121216;
                }
                else
                    uVar3 = 0x121116;
                uVar4 = (uVar8 == 0) ? 0 : 2;
                HalUtilityW2BYTEMSK(uVar3,uVar4,0xe,pCtx);
                HalUtilityW2BYTEMSK(uVar3,0,0x10,pCtx);
                HalUtilityW2BYTEMSK(uVar3,0,0x20,pCtx);
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT0)
                {
                    uVar3 = 0x121018;
                }
                else if (HVar6 != E_HAL_SCL_OUTPUT_PORT1)
                {
                    if (HVar6 != E_HAL_SCL_OUTPUT_PORT2)
                        goto LAB_0001baf8;
                    uVar3 = 0x121218;
                }
                else
                    uVar3 = 0x121118;
                if (uVar8 != 0)
                {
                    uVar4 = 0;
                    if (gbFunc[1] != 0)
                        uVar4 = 1;
                }
                else
                    uVar4 = 0;
                HalUtilityW2BYTEMSK(uVar3,uVar4,1,pCtx);
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT0)
                {
                    uVar3 = 0x121018;
                }
                else if (HVar6 == E_HAL_SCL_OUTPUT_PORT1)
                {
                    uVar3 = 0x121118;
                }
                else
                {
                    if (HVar6 != E_HAL_SCL_OUTPUT_PORT2)
                        goto LAB_0001baf8;
                    uVar3 = 0x121218;
                }
                HalUtilityW2BYTEMSK(uVar3,uVar5,0x100,pCtx);
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT0)
                {
                    uVar3 = 0x121018;
                }
                else if (HVar6 == E_HAL_SCL_OUTPUT_PORT1)
                {
                    uVar3 = 0x121118;
                }
                else
                {
                    if (HVar6 != E_HAL_SCL_OUTPUT_PORT2)
                        goto LAB_0001baf8;
                    uVar3 = 0x121218;
                }
                uVar5 = (uVar8 == 0) ? 0 : 0x200;
                HalUtilityW2BYTEMSK(uVar3,uVar5,0x200,pCtx);
            }
        LAB_0001baf8:
            uVar2 = gbForceSram[HVar6];
            if (HVar6 == E_HAL_SCL_OUTPUT_PORT0)
            {
                uVar3 = 0x121018;
            LAB_0001bb14:
                if (uVar8 < 0x100001)
                {
                    uVar5 = 0;
                }
                else
                    uVar5 = 0x40;
                HalUtilityW2BYTEMSK(uVar3,uVar5,0x40,pCtx);
                if (uVar2 == 0)
                {
                    uVar5 = 0x80;
                }
                else
                    uVar5 = 0;
                HalUtilityW2BYTEMSK(uVar3,uVar5,0x80,pCtx);
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT0)
                {
                    uVar9 = 0x12100e;
                    uVar3 = 0x121002;
                }
                else if (HVar6 == E_HAL_SCL_OUTPUT_PORT1)
                {
                    uVar9 = 0x12110e;
                    uVar3 = 0x121102;
                }
                else
                {
                    if (HVar6 != E_HAL_SCL_OUTPUT_PORT2)
                        goto LAB_0001bb52;
                    uVar9 = 0x12120e;
                    uVar3 = 0x121202;
                }
                if (0xfffffe < uVar8)
                    CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Scale Ratio [0x%lx] Overflow\n\033[m", "HAL_SCL", "_HalSclHvspSetScalingHoFacotr", 0x252, uVar8);
                HalUtilityW2BYTEMSK(uVar9,(u16)uVar8,0xffff,pCtx);
                HalUtilityW2BYTEMSK(uVar9 + 2,(u16)(u8)(uVar8 >> 0x10),0xff,pCtx);
                uVar10 = (uVar8 >> 1) - 0x80000;
                if (((uVar10 & 0xfff00000) == 0) && (uVar8 != 0))
                {
                    HalUtilityW2BYTEMSK(uVar3,(u16)(uVar8 >> 1),0xffff,pCtx);
                    uVar5 = (u16)(uVar10 >> 0x10);
                }
                else
                {
                    HalUtilityW2BYTEMSK(uVar3,0,0xffff,pCtx);
                    uVar5 = 0;
                }
                HalUtilityW2BYTEMSK(uVar3 + 2,uVar5,0xff,pCtx);
            }
            else
            {
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT1)
                {
                    uVar3 = 0x121118;
                    goto LAB_0001bb14;
                }
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT2)
                {
                    uVar3 = 0x121218;
                    goto LAB_0001bb14;
                }
            }
        LAB_0001bb52:
            uVar8 = pstSizeCfg->u32VspRatio;
            if (HVar6 == E_HAL_SCL_OUTPUT_PORT0)
            {
                uVar3 = 0x121014;
            LAB_0001bb68:
                if (uVar8 == 0)
                {
                    uVar5 = 0;
                }
                else
                    uVar5 = 0x100;
                HalUtilityW2BYTEMSK(uVar3,uVar5,0x100,pCtx);
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT0)
                {
                    uVar3 = 0x121016;
                }
                else if (HVar6 == E_HAL_SCL_OUTPUT_PORT1)
                {
                    uVar3 = 0x121116;
                }
                else
                {
                    if (HVar6 != E_HAL_SCL_OUTPUT_PORT2)
                        goto LAB_0001bc80;
                    uVar3 = 0x121216;
                }
                HalUtilityW2BYTEMSK(uVar3,uVar5,0x100,pCtx);
                if (uVar8 == 0)
                {
                    uVar5 = 0;
                }
                else
                    uVar5 = 0x4000;
                HalUtilityW2BYTEMSK(uVar3,uVar5,0x4000,pCtx);
                HalUtilityW2BYTEMSK(uVar3,0,0x8000,pCtx);
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT0)
                {
                    uVar3 = 0x121016;
                }
                else if (HVar6 == E_HAL_SCL_OUTPUT_PORT1)
                {
                    uVar3 = 0x121116;
                }
                else
                {
                    if (HVar6 != E_HAL_SCL_OUTPUT_PORT2)
                        goto LAB_0001bc80;
                    uVar3 = 0x121216;
                }
                if (uVar8 == 0)
                {
                    uVar5 = 0;
                }
                else
                    uVar5 = 0x200;
                HalUtilityW2BYTEMSK(uVar3,uVar5,0xe00,pCtx);
                HalUtilityW2BYTEMSK(uVar3,0,0x1000,pCtx);
                HalUtilityW2BYTEMSK(uVar3,0,0x2000,pCtx);
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT0)
                {
                    uVar3 = 0x121018;
                }
                else if (HVar6 == E_HAL_SCL_OUTPUT_PORT1)
                {
                    uVar3 = 0x121118;
                }
                else
                {
                    if (HVar6 != E_HAL_SCL_OUTPUT_PORT2)
                        goto LAB_0001bc80;
                    uVar3 = 0x121218;
                }
                if (uVar8 == 0)
                {
                    uVar5 = 0;
                }
                else if (gbFunc[1] == 0)
                {
                    uVar5 = 0;
                }
                else
                    uVar5 = 2;
                HalUtilityW2BYTEMSK(uVar3,uVar5,2,pCtx);
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT0)
                {
                    uVar3 = 0x121018;
                }
                else if (HVar6 == E_HAL_SCL_OUTPUT_PORT1)
                {
                    uVar3 = 0x121118;
                }
                else
                {
                    if (HVar6 != E_HAL_SCL_OUTPUT_PORT2)
                        goto LAB_0001bc80;
                    uVar3 = 0x121218;
                }
                if (uVar8 == 0)
                {
                    uVar5 = 0;
                }
                else
                    uVar5 = 0x400;
                HalUtilityW2BYTEMSK(uVar3,uVar5,0x400,pCtx);
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT0)
                {
                    uVar3 = 0x121018;
                }
                else if (HVar6 == E_HAL_SCL_OUTPUT_PORT1)
                {
                    uVar3 = 0x121118;
                }
                else
                {
                    if (HVar6 != E_HAL_SCL_OUTPUT_PORT2)
                        goto LAB_0001bc80;
                    uVar3 = 0x121218;
                }
                if (uVar8 == 0)
                {
                    uVar5 = 0;
                }
                else
                    uVar5 = 0x800;
                HalUtilityW2BYTEMSK(uVar3,uVar5,0x800,pCtx);
            }
            else
            {
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT1)
                {
                    uVar3 = 0x121114;
                    goto LAB_0001bb68;
                }
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT2)
                {
                    uVar3 = 0x121214;
                    goto LAB_0001bb68;
                }
            }
        LAB_0001bc80:
            uVar2 = gbForceSram[HVar6];
            if (HVar6 == E_HAL_SCL_OUTPUT_PORT0)
            {
                uVar3 = 0x121018;
            LAB_0001bccc:
                if (uVar8 < 0x100001)
                {
                    uVar5 = 0;
                }
                else
                    uVar5 = 0x4000;
                HalUtilityW2BYTEMSK(uVar3,uVar5,0x4000,pCtx);
                if (uVar2 == 0)
                {
                    uVar5 = 0x8000;
                }
                else
                    uVar5 = 0;
                HalUtilityW2BYTEMSK(uVar3,uVar5,0x8000,pCtx);
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT0)
                {
                    uVar9 = 0x121012;
                    uVar3 = 0x121006;
                }
                else if (HVar6 == E_HAL_SCL_OUTPUT_PORT1)
                {
                    uVar9 = 0x121112;
                    uVar3 = 0x121106;
                }
                else
                {
                    if (HVar6 != E_HAL_SCL_OUTPUT_PORT2)
                        goto LAB_0001bd0a;
                    uVar9 = 0x121212;
                    uVar3 = 0x121206;
                }
                if (0xfffffe < uVar8)
                    CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Scale Ratio [0x%lx] Overflow\n\033[m", "HAL_SCL", "_HalSclHvspSetScalingVeFactor", 0x21d, uVar8);
                HalUtilityW2BYTEMSK(uVar9,(u16)uVar8,0xffff,pCtx);
                HalUtilityW2BYTEMSK(uVar9 + 2,(u16)(u8)(uVar8 >> 0x10),0xff,pCtx);
                uVar10 = (uVar8 >> 1) - 0x80000;
                if (((uVar10 & 0xff000000) == 0) && (uVar8 != 0))
                {
                    HalUtilityW2BYTEMSK(uVar3,(u16)(uVar8 >> 1),0xffff,pCtx);
                    uVar5 = (u16)(uVar10 >> 0x10);
                }
                else
                {
                    HalUtilityW2BYTEMSK(uVar3,0,0xffff,pCtx);
                    uVar5 = 0;
                }
                HalUtilityW2BYTEMSK(uVar3 + 2,uVar5,0xff,pCtx);
            }
            else
            {
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT1)
                {
                    uVar3 = 0x121118;
                    goto LAB_0001bccc;
                }
                if (HVar6 == E_HAL_SCL_OUTPUT_PORT2)
                {
                    uVar3 = 0x121218;
                    goto LAB_0001bccc;
                }
            }
        LAB_0001bd0a:
            if ((pstSizeCfg->stPreCropCfg).bCropEn == 0)
            {
                uVar5 = (pstSizeCfg->stSrcSizeCfg).u16Width;
                uVar4 = (pstSizeCfg->stSrcSizeCfg).u16Height;
            }
            else
            {
                uVar5 = (pstSizeCfg->stPreCropCfg).stCropWin.u16Width;
                uVar4 = (pstSizeCfg->stPreCropCfg).stCropWin.u16Height;
            }
            if (HVar6 == E_HAL_SCL_OUTPUT_PORT0)
            {
                uVar3 = 0x121040;
            }
            else if (HVar6 == E_HAL_SCL_OUTPUT_PORT1)
            {
                uVar3 = 0x121140;
            }
            else
            {
                if (HVar6 != E_HAL_SCL_OUTPUT_PORT2)
                    return;
                uVar3 = 0x121240;
            }
            HalUtilityW2BYTEMSK(uVar3,uVar5,0x1fff,pCtx);
            HalUtilityW2BYTEMSK(uVar3 + 2,uVar4,0xfff,pCtx);
            if (HVar6 == E_HAL_SCL_OUTPUT_PORT0)
            {
                uVar3 = 0x121016;
                uVar9 = 0x121044;
            }
            else if (HVar6 == E_HAL_SCL_OUTPUT_PORT1)
            {
                uVar9 = 0x121144;
                uVar3 = 0x121116;
            }
            else
            {
                if (HVar6 != E_HAL_SCL_OUTPUT_PORT2)
                    return;
                uVar9 = 0x121244;
                uVar3 = 0x121216;
            }
            uVar5 = (pstSizeCfg->stHvspOutputSizeCfg).u16Width;
            uVar4 = (pstSizeCfg->stHvspOutputSizeCfg).u16Height;
            HalUtilityW2BYTEMSK(uVar3,(uVar5 < 0xa81) ? 0 : 0x800,0x800,pCtx);
            HalUtilityW2BYTEMSK(uVar9,uVar5,0x3fff,pCtx);
            HalUtilityW2BYTEMSK(uVar9 + 2,uVar4,0x1fff,pCtx);
            if (HVar6 == E_HAL_SCL_OUTPUT_PORT0)
            {
                uVar3 = 0x121334;
            }
            else if (HVar6 == E_HAL_SCL_OUTPUT_PORT1)
            {
                uVar3 = 0x1213c4;
            }
            else
            {
                if (HVar6 != E_HAL_SCL_OUTPUT_PORT2)
                    return;
                uVar3 = 0x121434;
            }
            goto LAB_0001be24;
        }
    }
    uVar3 = 0x122f64;
LAB_0001be24:
    HalUtilityW2BYTE(uVar3,(pstSizeCfg->stHvspOutputSizeCfg).u16Width,pCtx);
    HalUtilityW2BYTE(uVar3 + 2,(pstSizeCfg->stHvspOutputSizeCfg).u16Height,pCtx);
}

void HalSclHwSetDmaMirror(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg)
{
    u16 u16Val;
    u16 u16Mask;
    HalVpeDmaPort_e HVar1;

    HVar1 = pstImgCfg->pstInQ->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u16Mask = 1;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u16Mask = 0x10;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u16Mask = 0x40;
    }
    u16Val = u16Mask;
    if (pstImgCfg->bMirror == 0)
    {
        u16Val = 0;
    }
    HalUtilityW2BYTEMSK(0x122fba,u16Val,u16Mask,pCtx);
}

void HalSclHwSetDmaFlip(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg)
{
    u16 u16Val;
    u16 u16Mask;
    HalVpeDmaPort_e HVar1;

    HVar1 = pstImgCfg->pstInQ->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u16Mask = 1;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u16Mask = 0x10;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u16Mask = 0x40;
    }
    u16Val = u16Mask;
    if (pstImgCfg->bFlip == 0)
    {
        u16Val = 0;
    }
    HalUtilityW2BYTEMSK(0x122f22,u16Val,u16Mask,pCtx);
}

void HalSclHwSetDmaConfig(HalSclHandlerConfig_t *pCtx, HalSetDmaConfig_t *pstDmaCfg)
{
    u16 uVar1;
    u16 uVar2;
    unsigned long uVar3;
    u16 uVar4;
    HalSclDmaColorType_e HVar5;
    u16 uVar6;
    HalVpeDmaPort_e HVar7;
    u16 u16Val;
    u16 uVar8;
    u16 u16Mask;
    u16 u16Val_00;
    u16 u16Mask_00;
    unsigned long local_5c;
    u16 local_58;
    u16 local_54;
    unsigned long local_50;
    unsigned long local_4c;
    unsigned long local_40;
    HalSetHwConfig_t stHwCfg;

    HVar7 = pstDmaCfg->pstInQ->enPortId;
    HVar5 = pstDmaCfg->enPortFormat;
    stHwCfg.pCtx = pCtx;
    stHwCfg.enPortId = HVar7;
    if (HVar7 == E_HAL_SCL_INPUT_PORT)
    {
        if (E_HAL_SCLDMA_COLOR_YUVSep420 < HVar5)
            return;
        HalUtilityW2BYTEMSK(0x122f60,0x18,0x18,pCtx);
        HalUtilityW2BYTEMSK(0x122f6c,6,7,stHwCfg.pCtx);
        return;
    }
    if (HVar7 == E_HAL_SCL_OUTPUT_PORT0)
    {
        local_5c = 0x122540;
        local_50 = 0x12133c;
        local_4c = 0x121330;
        local_40 = 0x121302;
        uVar3 = 0x122fc4;
    }
    else if (HVar7 == E_HAL_SCL_OUTPUT_PORT1)
    {
        local_5c = 0x122548;
        local_50 = 0x1213cc;
        local_4c = 0x1213c0;
        local_40 = 0x121308;
        uVar3 = 0x122fc8;
    }
    else if (HVar7 != E_HAL_SCL_OUTPUT_PORT2)
    {
        uVar3 = 0;
        local_5c = 0;
        local_50 = 0;
        local_4c = 0;
        local_40 = 0;
    }
    else
    {
        local_5c = 0x122550;
        local_50 = 0x12143c;
        local_4c = 0x121430;
        local_40 = 0x121402;
        uVar3 = 0x122fca;
    }
    uVar2 = 0;
    if (pstDmaCfg->enWdmaType != E_HAL_VPE_WDMA_TYPE_NORMAL)
        uVar2 = (pstDmaCfg->enWdmaType == E_HAL_VPE_WDMA_TYPE_LOW_LATENCY) ? 0 : 0x20;
    if (HVar5 == E_HAL_SCLDMA_COLOR_NV12)
    {
        local_58 = 8;
    LAB_0001c186:
        uVar1 = 0;
        local_54 = 0;
    }
    else if (HVar5 == E_HAL_SCLDMA_COLOR_NV21)
    {
        local_58 = 8;
    LAB_0001c1fc:
        local_54 = 0;
        uVar1 = 0x20;
    }
    else if (HVar5 == E_HAL_SCLDMA_COLOR_YUVSep420)
    {
        local_58 = 8;
        local_54 = 1;
        uVar1 = 0;
    }
    else
    {
        if (HVar5 != E_HAL_SCLDMA_COLOR_YCSep422)
        {
            if (HVar5 != E_HAL_SCLDMA_COLOR_YUVSep422)
            {
                local_58 = 0;
                if (HVar5 != E_HAL_SCLDMA_COLOR_YVYU422 && HVar5 != E_HAL_SCLDMA_COLOR_NV21)
                    goto LAB_0001c186;
                goto LAB_0001c1fc;
            }
            local_54 = 4;
        }
        else
            local_54 = 2;
        uVar1 = 0;
        local_58 = 0;
    }
    if (HVar7 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u16Mask_00 = 3;
        u16Mask = 1;
    }
    else if (HVar7 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u16Mask_00 = 0x300;
        u16Mask = 0x10;
    }
    else if (HVar7 != E_HAL_SCL_OUTPUT_PORT2)
    {
        u16Mask_00 = 0;
        u16Mask = 0;
    }
    else
    {
        u16Mask_00 = 0x3000;
        u16Mask = 0x40;
    }
    if (3 < HVar5 - E_HAL_SCLDMA_COLOR_ARGB)
    {
        u16Val = 0;
        uVar8 = 0;
        uVar4 = 0;
        uVar6 = 0;
        u16Val_00 = (HVar5 < E_HAL_SCLDMA_COLOR_NV12) ? 0x4000 : 0;
        stHwCfg.u32Val1 = 0;
        _HalSclDmaSetCscY2RPortEn(&stHwCfg);
        goto LAB_0001c296;
    }
    stHwCfg.u32Val1 = 1;
    if (HVar7 == E_HAL_SCL_OUTPUT_PORT0)
    {
        uVar4 = 0x10;
    }
    else if (HVar7 == E_HAL_SCL_OUTPUT_PORT1)
    {
        uVar4 = 0x20;
    }
    else if (HVar7 == E_HAL_SCL_OUTPUT_PORT2)
    {
        uVar4 = 0x40;
    }
    else
        uVar4 = 0;
    HalUtilityW2BYTEMSK(0x122fa2,0,uVar4,pCtx);
    _HalSclDmaSetCscY2RPortEn(&stHwCfg);
    HVar5 = pstDmaCfg->enPortFormat;
    if (HVar5 == E_HAL_SCLDMA_COLOR_ARGB)
    {
        uVar8 = u16Mask_00;
        if (HVar7 == E_HAL_SCL_OUTPUT_PORT0)
        {
            uVar4 = 2;
            uVar6 = 1;
        }
        else if (HVar7 == E_HAL_SCL_OUTPUT_PORT1)
        {
            uVar4 = 0x200;
            uVar6 = 0x100;
        }
        else
        {
            uVar6 = u16Mask_00;
            if (HVar7 != E_HAL_SCL_OUTPUT_PORT2)
                goto LAB_0001c1e4;
            uVar4 = 0x2000;
            uVar6 = 0x1000;
        }
    }
    else if (HVar5 == E_HAL_SCLDMA_COLOR_ABGR)
    {
        uVar6 = u16Mask_00;
        if (HVar7 == E_HAL_SCL_OUTPUT_PORT0)
        {
            uVar8 = 1;
            uVar4 = 2;
        }
        else if (HVar7 == E_HAL_SCL_OUTPUT_PORT1)
        {
            uVar8 = 0x100;
            uVar4 = 0x200;
        }
        else if (HVar7 == E_HAL_SCL_OUTPUT_PORT2)
        {
            uVar8 = 0x1000;
            uVar4 = 0x2000;
        }
        else
        {
            uVar8 = 0;
            uVar4 = 0;
        }
    }
    else if (HVar5 == E_HAL_SCLDMA_COLOR_RGBA)
    {
        if (HVar7 == E_HAL_SCL_OUTPUT_PORT0)
        {
            uVar8 = 2;
            uVar4 = 1;
            uVar6 = 0;
        }
        else
        {
            if (HVar7 == E_HAL_SCL_OUTPUT_PORT1)
            {
                uVar6 = 0x200;
                uVar4 = 0x100;
            }
            else if (HVar7 == E_HAL_SCL_OUTPUT_PORT2)
            {
                uVar6 = 0x2000;
                uVar4 = 0x1000;
            }
            else
            {
                uVar6 = 0;
            LAB_0001c1e4:
                uVar4 = 0;
            }
            uVar8 = uVar6;
            uVar6 = 0;
        }
    }
    else if (HVar7 == E_HAL_SCL_OUTPUT_PORT0)
    {
        uVar4 = 1;
        uVar6 = 2;
        uVar8 = 0;
    }
    else
    {
        uVar6 = 0;
        uVar8 = 0;
        if (HVar7 == E_HAL_SCL_OUTPUT_PORT1)
        {
            uVar4 = 0x100;
            uVar6 = 0x200;
        }
        else
        {
            if (HVar7 != E_HAL_SCL_OUTPUT_PORT2)
                goto LAB_0001c1e4;
            uVar4 = 0x1000;
            uVar6 = 0x2000;
        }
    }
    u16Val_00 = 0x4000;
    u16Val = u16Mask;
LAB_0001c296:
    if ((((local_40 != 0) && (local_4c != 0)) && (local_50 != 0)) && ((local_5c != 0 && (uVar3 != 0))) )
    {
        HalUtilityW2BYTEMSK(local_4c,0,0x18,stHwCfg.pCtx);
        HalUtilityW2BYTEMSK(local_4c,uVar2,0x20,stHwCfg.pCtx);
        HalUtilityW2BYTEMSK(local_50,local_58,8,stHwCfg.pCtx);
        HalUtilityW2BYTEMSK(local_50,4,4,stHwCfg.pCtx);
        HalUtilityW2BYTEMSK(local_40,u16Val_00,0x4000,stHwCfg.pCtx);
        HalUtilityW2BYTEMSK(local_5c,uVar1 | local_54,0x27,stHwCfg.pCtx);
        HalUtilityW2BYTEMSK(0x122fbe,uVar4,u16Mask_00,stHwCfg.pCtx);
        HalUtilityW2BYTEMSK(0x122fc0,uVar8,u16Mask_00,stHwCfg.pCtx);
        HalUtilityW2BYTEMSK(0x122fc2,uVar6,u16Mask_00,stHwCfg.pCtx);
        HalUtilityW2BYTEMSK(uVar3,0,0xff,stHwCfg.pCtx);
        HalUtilityW2BYTEMSK(0x122fb8,u16Val,u16Mask,stHwCfg.pCtx);
        HalUtilityW2BYTEMSK(0x122fbc,u16Val,u16Mask,stHwCfg.pCtx);
    }
    if (pstDmaCfg->enWdmaType == E_HAL_VPE_WDMA_TYPE_LOW_LATENCY)
    {
        if (stHwCfg.enPortId == E_HAL_SCL_OUTPUT_PORT1)
        {
            HalUtilityW2BYTEDirect(0x122502,2,stHwCfg.pCtx);
            uVar2 = pstDmaCfg->u16MatchLine;
            uVar3 = 0x1215c8;
        }
        else if (stHwCfg.enPortId == E_HAL_SCL_OUTPUT_PORT2)
        {
            HalUtilityW2BYTEDirect(0x122504,4,stHwCfg.pCtx);
            uVar2 = pstDmaCfg->u16MatchLine;
            uVar3 = 0x1215de;
        }
        else
        {
            if (stHwCfg.enPortId != E_HAL_SCL_OUTPUT_PORT0)
                return;
            HalUtilityW2BYTEDirect(0x122500,1,stHwCfg.pCtx);
            uVar2 = pstDmaCfg->u16MatchLine;
            uVar3 = 0x1215c0;
        }
        HalUtilityW2BYTEDirect(uVar3,uVar2,stHwCfg.pCtx);
    }
}

void HalSclHwSetDmaBufConfig(HalSclHandlerConfig_t *pCtx, HalSetProcessConfig_t *pstProcessCfg)
{
    HalSetHwConfig_t stHwCfg;
    MhalSclHandleConfig_t *pstMhalCtx = pCtx ? pCtx->pvSclMhalCtx : NULL;
    HalSclHwCtxConfig_t *pstHalHwCtx = pCtx ? pCtx->pvSclHalHwCtx : NULL;

    stHwCfg.pCtx = pCtx;
    stHwCfg.enPortId = pstProcessCfg->pstInQ->enPortId;
    _HalSclDmaSetBufferConfig(&stHwCfg, pstProcessCfg);
    if (stHwCfg.enPortId == E_HAL_SCL_INPUT_PORT)
    {
        if (pstHalHwCtx->stPortCfg[E_HAL_SCL_INPUT_PORT].bBind)
        {
            stHwCfg.u32Val1 = 1;
            HalUtilityW2BYTEMSK(0x122F3E, 0x8000, 0x8000, stHwCfg.pCtx);
        }
    }
    else if (stHwCfg.enPortId <= E_HAL_SCL_OUTPUT_PORT2)
    {
        if (pstProcessCfg->stDmaBufCfg.stVencHkInfo.enPortId == stHwCfg.enPortId)
            _HalSclDmaSetVencHandShakeConfig(&stHwCfg, pstProcessCfg);
        if (pstProcessCfg->stDmaBufCfg.stJpeHkInfo.enPortId == stHwCfg.enPortId && m_pstJpeHkSclMhalCtx == pstMhalCtx)
            _HalSclDmaSetJpeHandShakeConfig(&stHwCfg, pstProcessCfg);
        if (pstHalHwCtx->enSc01SrcSel == 0 || pstHalHwCtx->enSc01SrcSel == 1)
        {
            stHwCfg.u32Val1 = pstProcessCfg->bSet;
            _HalSclDmaSetSc0CheckFrmEndSignal(&stHwCfg);
        }
        else if (pstHalHwCtx->enSc01SrcSel == 2 || pstHalHwCtx->enSc01SrcSel == 3)
        {
            stHwCfg.u32Val1 = pstProcessCfg->bSet;
            if (pstProcessCfg->pstInQ->enPortId == E_HAL_SCL_OUTPUT_PORT0)
            {
                _HalSclDmaSetSc0CheckFrmEndSignal(&stHwCfg);
            }
            else
                _HalSclDmaSetSc1CheckFrmEndSignal(&stHwCfg);
        }
    }
}

void HalSclHwRegFlip(HalSclHandlerConfig_t *pCtx, HalSetRegFilpConfig_t *pstRegFlipCfg)
{
    static long long unsigned int u64RdmaCnt;
    u8 uVar1;
    u16 uVar2;
    unsigned long uVar3;
    int iVar4;
    u16 uVar5;
    u32 uVar6;
    void *pvVar8;

    pvVar8 = pCtx->pvSclHalHwCtx;
    if (pCtx->pvSclMhalCtx != NULL)
    {
        if (*(int *)((int)pCtx->pvSclMhalCtx + 0x370) == 0)
        {
            if (*(int *)((int)pCtx->pvSclMhalCtx + 0x36c) == 3 && (HalUtilityR2BYTEDirect(0x1210b0) & 1))
            {
                HalUtilityW2BYTEMSKDirectCmdq(pCtx, 0x12183c, 8, 8);
                HalUtilityW2BYTEMSKDirectCmdqWrite(pCtx);
                HalUtilityAddPollCmd(pCtx, 0x12183e, 8);
            }
            HalUtilityW2BYTEMSKDirectCmdq(pCtx,0x1210b0,0,1);
            HalUtilityW2BYTEMSKDirectCmdq(pCtx,0x1210b4,*(u16 *)((int)pCtx->pvSclMhalCtx + 0x364),0xffff);
            uVar3 = 0x1210b2;
            uVar5 = 2;
            uVar2 = 0;
        }
        else
        {
            if (*(int *)((int)pCtx->pvSclMhalCtx + 0x370) != 1)
                goto LAB_0001c944;
            gu16M2MFenceId = (short)u64RdmaCnt + 1;
            *(u32 *)&u64RdmaCnt = (u32)gu16M2MFenceId;
            *(u32 *)((char *)&u64RdmaCnt + 4) = 0;
            HalUtilityW2BYTEMSKDirectAndNoshadow(0x1212ba,gu16M2MFenceId,0xffff);
            uVar2 = u64RdmaCnt;
            uVar5 = 0xffff;
            uVar3 = 0x1212b4;
        }
        HalUtilityW2BYTEMSKDirectCmdq(pCtx,uVar3,uVar2,uVar5);
        HalUtilityW2BYTEMSKDirectCmdqWrite(pCtx);
    }
LAB_0001c944:
    HalUtilityFilpRegFire(pCtx);
    for (uVar6 = 0; uVar6 < 3; uVar6++)
    {
        if ((*(s8 *)((int)pvVar8 + uVar6 * 0xf0 + 0xe9) != 0) && (pCtx->pvSclMhalCtx != NULL))
        {
            uVar1 = pstRegFlipCfg->bTrigEn[uVar6];
            if (*(int *)((int)pCtx->pvSclMhalCtx + 0x370) == 0)
            {
                if (uVar6 != 0)
                {
                    uVar3 = 0x121308;
                    if (uVar6 != 1)
                        uVar3 = 0x121402;
                }
                else
                    uVar3 = 0x121302;
                uVar2 = (uVar1 == 0) ? 0 : 0x40;
                HalUtilityW2BYTEMSKDirectCmdq(pCtx,uVar3,uVar2,0x40);
                if (uVar1 != 0)
                {
                    uVar3 = 0x1211b6;
                    uVar5 = (u16)(1 << (uVar6 & 0xff));
                    uVar2 = uVar5;
                LAB_0001c9a4:
                    HalUtilityW2BYTEMSKDirectCmdq(pCtx,uVar3,uVar5,uVar2);
                }
            }
            else if (*(int *)((int)pCtx->pvSclMhalCtx + 0x370) == 1)
            {
                uVar2 = 1;
                if (uVar6 != 0)
                    uVar2 = (uVar6 == 1) ? 0x100 : 0x200;
                uVar5 = uVar2;
                if (uVar1 != 0)
                    uVar5 = 0;
                HalUtilityW2BYTEMSKDirectCmdq(pCtx,0x121804,uVar5,uVar2);
                if (uVar6 != 0)
                {
                    uVar3 = 0x121308;
                    if (uVar6 != 1)
                        uVar3 = 0x121402;
                }
                else
                    uVar3 = 0x121302;
                uVar2 = 0x8000;
                uVar5 = (uVar1 == 0) ? 0 : 0x8000;
                goto LAB_0001c9a4;
            }
        }
    }
    if ((pCtx->pvSclMhalCtx != NULL) && (*(int *)((int)pCtx->pvSclMhalCtx + 0x370) == 1))
    {
        if (((*(int *)((int)pvVar8 + 0x1c4) == 3) && ((*(s8 *)((int)pvVar8 + 0x1d9) != 0 && (pstRegFlipCfg->bTrigEn[1] != 0)))) || ((*(int *)((int)pvVar8 + 0x2b4) == 3 && ((*(s8 *)((int)pvVar8 + 0x2c9) != 0 && (pstRegFlipCfg->bTrigEn[2] != 0))))))
        {
            uVar2 = 0;
        LAB_0001c9ee:
            HalUtilityW2BYTEMSKDirectCmdq(pCtx,0x121804,uVar2,2);
            if (*(int *)((int)pCtx->pvSclMhalCtx + 0x370) != 1)
                goto LAB_0001ca3a;
        }
        else if (((((*(int *)((int)pvVar8 + 0x1c4) == 3) && (*(s8 *)((int)pvVar8 + 0x1d9) != 0)) && (pstRegFlipCfg->bTrigEn[1] == 0)) && ((*(int *)((int)pvVar8 + 0x2b4) == 3 && (*(s8 *)((int)pvVar8 + 0x2c9) != 0)))) && (pstRegFlipCfg->bTrigEn[2] == 0))
        {
            uVar2 = 2;
            goto LAB_0001c9ee;
        }
        HalUtilityW2BYTEMSKDirectCmdq(pCtx,0x12184c,0x800,0x800);
        for (uVar6 = 0; uVar6 < 3; uVar6++)
        {
            if ((*(s8 *)((int)pvVar8 + uVar6 * 0xf0 + 0xe9) != 0) && (pstRegFlipCfg->bTrigEn[uVar6] != 0))
            {
                uVar2 = (u16)(1 << (uVar6 & 0xff));
                HalUtilityW2BYTEMSKDirectCmdq(pCtx,0x1211ba,uVar2,uVar2);
            }
        }
    }
LAB_0001ca3a:
    if (pCtx->pvSclMhalCtx != NULL)
    {
        iVar4 = *(int *)((int)pCtx->pvSclMhalCtx + 0x370);
        if (iVar4 == 0)
        {
            uVar2 = HalSclIrqGetRtCmdqIrqCheckFrmEndBit(*(unsigned long *)((int)pCtx->pvSclHalHwCtx + 0x428));
        }
        else
        {
            if (iVar4 != 1)
                goto LAB_0001ca7a;
            uVar2 = HalSclIrqGetM2MCmdqIrqCheckFrmEndBit(*(unsigned long *)((int)pCtx->pvSclHalHwCtx + 0x428));
        }
        HalUtilityW2BYTEMSKDirectCmdq(pCtx,0x121838,~uVar2,uVar2);
        HalUtilityW2BYTEMSKDirectCmdq(pCtx,0x12183c,uVar2,uVar2);
        HalUtilityW2BYTEMSKDirectCmdq(pCtx,0x12183c,~uVar2,uVar2);
    }
LAB_0001ca7a:
    HalUtilityW2BYTEMSKDirectCmdqWrite(pCtx);
}

void HalSclHwWaitDone(HalSclHandlerConfig_t *pCtx, HalSclWaitDoneType_e enWait)
{
    u32 uVar1;
    u16 u16PollingTime;
    int iVar2;
    void *pvVar3;
    u32 uVar4;

    pvVar3 = pCtx->pvSclMhalCtx;
    if (pvVar3 != NULL)
    {
        if (*(int *)((int)pvVar3 + 0x370) == 0)
        {
            HalUtilityAddWaitCmd(pCtx);
            HalUtilityW2BYTEMSKDirectCmdq(pCtx,0x1210b6,*(u16 *)((int)pvVar3 + 0x364),0xffff);
            HalUtilityW2BYTEMSKDirectCmdqWrite(pCtx);
            _HalSclHwRegFlipThenWaitDoneGet(pCtx);
            _HalSclHwRegFlipSetDoneDummy(pCtx);
            pvVar3 = pCtx->pvSclMhalCtx;
            if ((pvVar3 != NULL) && (*(int *)((int)pvVar3 + 0x370) == 0))
            {
                uVar1 = 0;
                for (iVar2 = 0; iVar2 < 3; iVar2++)
                {
                    if (((*(s8 *)((int)pCtx->pvSclHalHwCtx + iVar2 * 0xf0 + 0xe9) != 0) && (*(s8 *)((int)pvVar3 + iVar2 + 800) != 0)) && (uVar4 = (u32)*(u16 *)((int)pvVar3 + iVar2 * 8 + 0x2e0), uVar1 < uVar4))
                        uVar1 = uVar4;
                }
                u16PollingTime = 0;
                if (uVar1 != 0)
                {
                    uVar4 = (u32)*(u16 *)((int)pvVar3 + 0x300);
                    if (uVar4 != 0)
                    {
                        uVar1 = ((u32)(uVar4) / (u32)(uVar1));
                        iVar2 = ((int)(33000) / (int)(uVar4));
                        u16PollingTime = (short)uVar1 * (short)iVar2;
                    }
                    else
                        u16PollingTime = 0;
                }
                if (999 < u16PollingTime)
                    u16PollingTime = 1000;
                if (u16PollingTime == 0)
                    u16PollingTime = 1;
                HalUtilityAddDelayCmd(pCtx,u16PollingTime);
                return;
            }
        }
        else if (*(int *)((int)pvVar3 + 0x370) == 1)
        {
            HalUtilityAddWaitCmd(pCtx);
            HalUtilityW2BYTEMSKDirectCmdq(pCtx,0x1212b6,gu16M2MFenceId,0xffff);
            _HalSclHwRegFlipThenWaitDoneGet(pCtx);
            HalUtilityW2BYTEMSKDirectCmdq(pCtx,0x121802,0x10,0x10);
            HalUtilityW2BYTEMSKDirectCmdq(pCtx,0x121802,0,0x10);
            _HalSclHwRegFlipSetDoneDummy(pCtx);
            return;
        }
    }
}

long unsigned int HalSclClkGetCID(unsigned char u8ClkNum)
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
