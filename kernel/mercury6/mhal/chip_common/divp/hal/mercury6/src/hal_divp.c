#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../common/v02/hal_divp_common.h"
#include "cam_os_wrapper.h"
#include "../../../drv/inc/v02/linux/divp_dbg.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define DIVP_DBG_LV_MSG 0x1
#define DIVP_DBG_LV_REG 0x2

#define DIVP_ERR(fmt, args...) CamOsPrintf("\033[1;31m" fmt "\033[0m", ##args)
#define DIVP_DBG(lv, fmt, args...)            \
    do                                        \
    {                                         \
        if (gDivpDbgLvl & (lv))               \
        {                                     \
            CamOsPrintf(fmt, ##args);         \
        }                                     \
    } while (0)
#define DIVP_DBG_FUNC() DIVP_DBG(DIVP_DBG_LV_REG, "// %s\n", __FUNCTION__)

#define DIVP_RIU_BASE     0xFD000000
#define DIVP_RIU_R2B(reg) (*(volatile MS_U16 *)(DIVP_RIU_BASE + (reg)))

#define DIVP_ADDR_ALIGN     16
#define DIVP_MAX_SIZE_ROT   8192
#define DIVP_MIN_SIZE_ROT   16
#define DIVP_MAX_SCALING    4096
#define DIVP_SRAM_ENTRY     64
#define DIVP_SRAM_ENTRY_LEN 5

#define IS_DIVP_YUV420(fmt) \
    ((fmt) == E_HAL_DIVP_FMT_YUV420_SP || (fmt) == E_HAL_DIVP_FMT_YUV420_SP_VU || (fmt) == E_HAL_DIVP_FMT_YUV420_TILE)
#define IS_DIVP_RGB(fmt) \
    ((fmt) == E_HAL_DIVP_FMT_RGB565 || (fmt) == E_HAL_DIVP_FMT_ARGB8888 || (fmt) == E_HAL_DIVP_FMT_ABGR8888)
#define IS_DIVP_SRAM_MODE(md) ((md) == E_HAL_DIVP_HVSP_FILTER_SRAM0 || (md) == E_HAL_DIVP_HVSP_FILTER_SRAM1)
#define DIVP_BPP(fmt)                                                                                         \
    (((fmt) == E_HAL_DIVP_FMT_YUV422_YUYV || (fmt) == E_HAL_DIVP_FMT_YUV422_YVYU                           \
      || (fmt) == E_HAL_DIVP_FMT_YUV422_UYVY || (fmt) == E_HAL_DIVP_FMT_YUV422_VYUY                         \
      || (fmt) == E_HAL_DIVP_FMT_RGB565)                                                                     \
         ? 2                                                                                                  \
         : (((fmt) == E_HAL_DIVP_FMT_ARGB8888 || (fmt) == E_HAL_DIVP_FMT_ABGR8888) ? 4 : 1))

static inline MS_BOOL _HAL_DIVP_CheckInputSrc(HAL_DIVP_InstInfo_t *pDivpInst);
static inline MS_BOOL _HAL_DIVP_CheckAddr(HAL_DIVP_InstInfo_t *pDivpInst);
static inline MS_BOOL _HAL_DIVP_CheckSize(HAL_DIVP_InstInfo_t *pDivpInst);
static inline MS_BOOL _HAL_DIVP_CheckCrop(HAL_DIVP_InstInfo_t *pDivpInst);
static inline MS_BOOL _HAL_DIVP_CheckFmt(HAL_DIVP_InstInfo_t *pDivpInst);
static inline MS_BOOL _HAL_DIVP_CheckAlign(HAL_DIVP_InstInfo_t *pDivpInst);
static inline MS_BOOL _HAL_DIVP_CheckScaling(HAL_DIVP_InstInfo_t *pDivpInst);
static inline MS_BOOL _HAL_DIVP_CheckRotate(HAL_DIVP_InstInfo_t *pDivpInst);
static inline void _HAL_DIVP_W2B_MSK(MHAL_CMDQ_CmdqInterface_t *pstCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask);
static inline void _HAL_DIVP_PreSetting(HAL_DIVP_InstInfo_t *pDivpInst);
static void _HAL_DIVP_SetInputSrc(HAL_DIVP_InstInfo_t *pDivpInst);
static inline void _HAL_DIVP_SetRotate(HAL_DIVP_InstInfo_t *pDivpInst);
static inline void _HAL_DIVP_SetRead(HAL_DIVP_InstInfo_t *pDivpInst);
static inline void _HAL_DIVP_SetCrop(HAL_DIVP_InstInfo_t *pDivpInst);
static inline MS_U16 _HAL_DIVP_RecheckDdaOutSize(MS_U16 u16In, MS_U16 u16Out);
static inline void _HAL_DIVP_SetDda(MHAL_CMDQ_CmdqInterface_t *pstCmdq, HAL_DIVP_Hvsp_t *pstDda);
static inline void _HAL_DIVP_SetHvspCfg(MHAL_CMDQ_CmdqInterface_t *pstCmdq, HAL_DIVP_Hvsp_t *pstHvsp);
static inline void _HAL_DIVP_SetHvsp(MHAL_CMDQ_CmdqInterface_t *pstCmdq, HAL_DIVP_Hvsp_t *pstHvsp);
static inline void _HAL_DIVP_SetScaling(HAL_DIVP_InstInfo_t *pDivpInst);
static inline void _HAL_DIVP_SetWrite(HAL_DIVP_InstInfo_t *pDivpInst);
static inline void _HAL_DIVP_Trigger(HAL_DIVP_InstInfo_t *pDivpInst);
static inline void _HAL_DIVP_EnableFrameDoneIsr(HAL_DIVP_InstInfo_t *pDivpInst);
static inline void _HAL_DIVP_SetY2RParams(void);
static inline void _HAL_DIVP_SetHvspSram(HAL_DIVP_HvspSram_t *pstHvspSram);
MS_BOOL HAL_DIVP_CheckDevId(HAL_DIVP_DevId_e eDevId);
MS_BOOL HAL_DIVP_Init(void);
MS_BOOL HAL_DIVP_DeInit(void);
MS_BOOL HAL_DIVP_CheckLimitation(HAL_DIVP_InstInfo_t *pDivpInst);
MS_BOOL HAL_DIVP_Process(HAL_DIVP_InstInfo_t *pDivpInst);
MS_BOOL HAL_DIVP_CleanFrameDoneIsr(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
MS_BOOL HAL_DIVP_HvspInit(void);
MS_BOOL HAL_DIVP_ForceDipr(void);
MS_BOOL HAL_DIVP_ClockOn(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
MS_BOOL HAL_DIVP_ClockOff(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);

MS_BOOL gDivpForceDipr;
MS_U32 gDdaOutW;
MS_U32 gDdaOutH;

static MS_U8 _gu8SramTbl[4][320] = {
    {
        0x13, 0x47, 0x72, 0xC0, 0x84, 0x13, 0x47, 0x62, 0x40, 0x85,
        0x15, 0x47, 0x32, 0xC0, 0x85, 0x16, 0x47, 0x22, 0xC0, 0x85,
        0x17, 0x45, 0x02, 0x80, 0x85, 0x18, 0x45, 0x22, 0x00, 0x86,
        0x1A, 0x45, 0x52, 0x80, 0x86, 0x1B, 0x43, 0x72, 0x80, 0x86,
        0x1C, 0x43, 0x82, 0x80, 0x86, 0x1D, 0x41, 0xB2, 0x00, 0x87,
        0x1E, 0x41, 0xC2, 0x00, 0x87, 0x1F, 0x3F, 0xF2, 0x80, 0x87,
        0x20, 0x3D, 0x22, 0x01, 0x88, 0x21, 0x3B, 0x42, 0x01, 0x88,
        0x22, 0x3B, 0x62, 0x81, 0x88, 0x23, 0x39, 0x92, 0x01, 0x89,
        0x24, 0x37, 0xB2, 0x01, 0x89, 0x25, 0x33, 0xE2, 0x01, 0x89,
        0x26, 0x33, 0xF2, 0x01, 0x89, 0x26, 0x2D, 0x42, 0x02, 0x8A,
        0x27, 0x29, 0x72, 0x02, 0x8A, 0x28, 0x2B, 0x82, 0x82, 0x8A,
        0x29, 0x27, 0xB2, 0x82, 0x8A, 0x29, 0x23, 0xE2, 0x02, 0x8B,
        0x2A, 0x21, 0x12, 0x83, 0x8B, 0x2A, 0x1B, 0x42, 0x83, 0x8B,
        0x2B, 0x19, 0x72, 0x03, 0x8C, 0x2B, 0x15, 0xA2, 0x83, 0x8C,
        0x2C, 0x11, 0xD2, 0x83, 0x8C, 0x2D, 0x0F, 0x02, 0x04, 0x8D,
        0x2C, 0x09, 0x22, 0x04, 0x8D, 0x2D, 0x05, 0x52, 0x04, 0x8D,
        0x2E, 0x03, 0x92, 0x04, 0x8E, 0x2E, 0xFF, 0xB1, 0x04, 0x8E,
        0x2F, 0xFD, 0xE1, 0x84, 0x8E, 0x2E, 0xF5, 0x11, 0x85, 0x8E,
        0x2F, 0xF1, 0x41, 0x85, 0x8E, 0x2F, 0xEF, 0x71, 0x85, 0x8F,
        0x30, 0xEB, 0xA1, 0x85, 0x8F, 0x2F, 0xE5, 0xD1, 0x05, 0x90,
        0x30, 0xE1, 0x01, 0x06, 0x90, 0x30, 0xDB, 0x31, 0x06, 0x90,
        0x30, 0xD5, 0x81, 0x06, 0x91, 0x30, 0xCF, 0xB1, 0x06, 0x91,
        0x30, 0xCF, 0xC1, 0x86, 0x91, 0x30, 0xC5, 0x11, 0x87, 0x91,
        0x30, 0xC1, 0x31, 0x87, 0x91, 0x30, 0xBD, 0x71, 0x87, 0x92,
        0x30, 0xB5, 0xC1, 0x07, 0x93, 0x30, 0xB3, 0xD1, 0x07, 0x93,
        0x30, 0xAB, 0x11, 0x08, 0x93, 0x2F, 0xA5, 0x41, 0x88, 0x93,
        0x30, 0xA1, 0x71, 0x88, 0x93, 0x30, 0x9B, 0xA1, 0x88, 0x93,
        0x2F, 0x95, 0xD1, 0x08, 0x94, 0x2F, 0x8F, 0x01, 0x09, 0x94,
        0x2F, 0x89, 0x41, 0x89, 0x94, 0x2E, 0x83, 0x71, 0x09, 0x95,
        0x2E, 0x7D, 0xA1, 0x09, 0x95, 0x2F, 0x79, 0xE1, 0x89, 0x95,
        0x2E, 0x6F, 0x21, 0x8A, 0x95, 0x2E, 0x6B, 0x51, 0x0A, 0x96,
        0x2D, 0x63, 0x81, 0x0A, 0x96, 0x2D, 0x5F, 0xB1, 0x8A, 0x96,
    },
    {
        0x13, 0x47, 0x72, 0xC0, 0x84, 0x13, 0x47, 0x62, 0x40, 0x85,
        0x15, 0x47, 0x32, 0xC0, 0x85, 0x16, 0x47, 0x22, 0xC0, 0x85,
        0x17, 0x45, 0x02, 0x80, 0x85, 0x18, 0x45, 0x22, 0x00, 0x86,
        0x1A, 0x45, 0x52, 0x80, 0x86, 0x1B, 0x43, 0x72, 0x80, 0x86,
        0x1C, 0x43, 0x82, 0x80, 0x86, 0x1D, 0x41, 0xB2, 0x00, 0x87,
        0x1E, 0x41, 0xC2, 0x00, 0x87, 0x1F, 0x3F, 0xF2, 0x80, 0x87,
        0x20, 0x3D, 0x22, 0x01, 0x88, 0x21, 0x3B, 0x42, 0x01, 0x88,
        0x22, 0x3B, 0x62, 0x81, 0x88, 0x23, 0x39, 0x92, 0x01, 0x89,
        0x24, 0x37, 0xB2, 0x01, 0x89, 0x25, 0x33, 0xE2, 0x01, 0x89,
        0x26, 0x33, 0xF2, 0x01, 0x89, 0x26, 0x2D, 0x42, 0x02, 0x8A,
        0x27, 0x29, 0x72, 0x02, 0x8A, 0x28, 0x2B, 0x82, 0x82, 0x8A,
        0x29, 0x27, 0xB2, 0x82, 0x8A, 0x29, 0x23, 0xE2, 0x02, 0x8B,
        0x2A, 0x21, 0x12, 0x83, 0x8B, 0x2A, 0x1B, 0x42, 0x83, 0x8B,
        0x2B, 0x19, 0x72, 0x03, 0x8C, 0x2B, 0x15, 0xA2, 0x83, 0x8C,
        0x2C, 0x11, 0xD2, 0x83, 0x8C, 0x2D, 0x0F, 0x02, 0x04, 0x8D,
        0x2C, 0x09, 0x22, 0x04, 0x8D, 0x2D, 0x05, 0x52, 0x04, 0x8D,
        0x2E, 0x03, 0x92, 0x04, 0x8E, 0x2E, 0xFF, 0xB1, 0x04, 0x8E,
        0x2F, 0xFD, 0xE1, 0x84, 0x8E, 0x2E, 0xF5, 0x11, 0x85, 0x8E,
        0x2F, 0xF1, 0x41, 0x85, 0x8E, 0x2F, 0xEF, 0x71, 0x85, 0x8F,
        0x30, 0xEB, 0xA1, 0x85, 0x8F, 0x2F, 0xE5, 0xD1, 0x05, 0x90,
        0x30, 0xE1, 0x01, 0x06, 0x90, 0x30, 0xDB, 0x31, 0x06, 0x90,
        0x30, 0xD5, 0x81, 0x06, 0x91, 0x30, 0xCF, 0xB1, 0x06, 0x91,
        0x30, 0xCF, 0xC1, 0x86, 0x91, 0x30, 0xC5, 0x11, 0x87, 0x91,
        0x30, 0xC1, 0x31, 0x87, 0x91, 0x30, 0xBD, 0x71, 0x87, 0x92,
        0x30, 0xB5, 0xC1, 0x07, 0x93, 0x30, 0xB3, 0xD1, 0x07, 0x93,
        0x30, 0xAB, 0x11, 0x08, 0x93, 0x2F, 0xA5, 0x41, 0x88, 0x93,
        0x30, 0xA1, 0x71, 0x88, 0x93, 0x30, 0x9B, 0xA1, 0x88, 0x93,
        0x2F, 0x95, 0xD1, 0x08, 0x94, 0x2F, 0x8F, 0x01, 0x09, 0x94,
        0x2F, 0x89, 0x41, 0x89, 0x94, 0x2E, 0x83, 0x71, 0x09, 0x95,
        0x2E, 0x7D, 0xA1, 0x09, 0x95, 0x2F, 0x79, 0xE1, 0x89, 0x95,
        0x2E, 0x6F, 0x21, 0x8A, 0x95, 0x2E, 0x6B, 0x51, 0x0A, 0x96,
        0x2D, 0x63, 0x81, 0x0A, 0x96, 0x2D, 0x5F, 0xB1, 0x8A, 0x96,
    },
    {
        0x3D, 0x00, 0xE1, 0x83, 0x02, 0x3D, 0x00, 0xE1, 0x83, 0x02,
        0x3C, 0x00, 0xF1, 0x83, 0x02, 0x3B, 0x00, 0x01, 0x84, 0x02,
        0x3A, 0x00, 0x11, 0x84, 0x02, 0x3A, 0x00, 0x11, 0x84, 0x02,
        0x39, 0x00, 0x21, 0x84, 0x02, 0x38, 0x00, 0x31, 0x84, 0x02,
        0x37, 0x00, 0x41, 0x84, 0x02, 0x37, 0x00, 0x41, 0x84, 0x02,
        0x36, 0x00, 0x51, 0x84, 0x02, 0x35, 0x00, 0x61, 0x84, 0x02,
        0x34, 0x00, 0x71, 0x84, 0x02, 0x34, 0x00, 0x71, 0x84, 0x02,
        0x33, 0x00, 0x81, 0x84, 0x02, 0x33, 0xFE, 0x90, 0x84, 0x02,
        0x32, 0xFE, 0xA0, 0x84, 0x02, 0x31, 0xFE, 0xB0, 0x84, 0x02,
        0x30, 0xFE, 0xB0, 0x04, 0x03, 0x2F, 0xFE, 0xC0, 0x04, 0x03,
        0x2F, 0xFC, 0xD0, 0x04, 0x03, 0x2E, 0xFC, 0xE0, 0x04, 0x03,
        0x2D, 0xFC, 0xF0, 0x04, 0x03, 0x2D, 0xFC, 0xF0, 0x04, 0x03,
        0x2C, 0xFC, 0x00, 0x05, 0x03, 0x2B, 0xFA, 0x10, 0x85, 0x03,
        0x2B, 0xFA, 0x10, 0x85, 0x03, 0x2A, 0xFA, 0x20, 0x85, 0x03,
        0x29, 0xF8, 0x40, 0x85, 0x03, 0x28, 0xF8, 0x40, 0x05, 0x04,
        0x27, 0xF8, 0x50, 0x05, 0x04, 0x27, 0xF8, 0x50, 0x05, 0x04,
        0x26, 0xF6, 0x60, 0x85, 0x04, 0x25, 0xF6, 0x70, 0x85, 0x04,
        0x25, 0xF4, 0x80, 0x85, 0x04, 0x25, 0xF4, 0x80, 0x85, 0x04,
        0x24, 0xF4, 0x90, 0x85, 0x04, 0x23, 0xF2, 0xA0, 0x05, 0x05,
        0x23, 0xF2, 0xA0, 0x05, 0x05, 0x22, 0xF2, 0xB0, 0x05, 0x05,
        0x21, 0xF0, 0xC0, 0x85, 0x05, 0x20, 0xF0, 0xD0, 0x85, 0x05,
        0x20, 0xF0, 0xD0, 0x85, 0x05, 0x20, 0xEE, 0xE0, 0x85, 0x05,
        0x1F, 0xEC, 0xF0, 0x05, 0x06, 0x1F, 0xEC, 0xF0, 0x05, 0x06,
        0x1E, 0xEC, 0x00, 0x06, 0x06, 0x1D, 0xEA, 0x10, 0x86, 0x06,
        0x1C, 0xEA, 0x20, 0x86, 0x06, 0x1C, 0xE8, 0x20, 0x06, 0x07,
        0x1B, 0xE8, 0x30, 0x06, 0x07, 0x1B, 0xE6, 0x40, 0x06, 0x07,
        0x1A, 0xE6, 0x40, 0x86, 0x07, 0x1A, 0xE4, 0x50, 0x86, 0x07,
        0x19, 0xE2, 0x60, 0x06, 0x08, 0x19, 0xE2, 0x60, 0x06, 0x08,
        0x18, 0xE2, 0x70, 0x06, 0x08, 0x17, 0xE0, 0x80, 0x86, 0x08,
        0x17, 0xDE, 0x80, 0x06, 0x09, 0x17, 0xDE, 0x80, 0x06, 0x09,
        0x16, 0xDC, 0xA0, 0x06, 0x09, 0x16, 0xDC, 0xA0, 0x06, 0x09,
        0x15, 0xDA, 0xB0, 0x86, 0x09, 0x15, 0xD8, 0xB0, 0x06, 0x0A,
    },
    {
        0x39, 0x14, 0x91, 0x03, 0x02, 0x38, 0x14, 0xA1, 0x03, 0x02,
        0x37, 0x14, 0xB1, 0x03, 0x02, 0x37, 0x14, 0xC1, 0x83, 0x01,
        0x36, 0x14, 0xD1, 0x83, 0x01, 0x35, 0x14, 0xE1, 0x83, 0x01,
        0x34, 0x14, 0xF1, 0x83, 0x01, 0x34, 0x14, 0xF1, 0x83, 0x01,
        0x33, 0x14, 0x11, 0x04, 0x01, 0x32, 0x14, 0x21, 0x04, 0x01,
        0x31, 0x14, 0x31, 0x04, 0x01, 0x30, 0x14, 0x41, 0x04, 0x01,
        0x30, 0x14, 0x41, 0x04, 0x01, 0x2F, 0x14, 0x41, 0x84, 0x01,
        0x2E, 0x14, 0x51, 0x84, 0x01, 0x2D, 0x12, 0x71, 0x84, 0x01,
        0x2D, 0x12, 0x71, 0x84, 0x01, 0x2C, 0x12, 0x81, 0x84, 0x01,
        0x2B, 0x12, 0x91, 0x84, 0x01, 0x2A, 0x10, 0xB1, 0x84, 0x01,
        0x2A, 0x10, 0xB1, 0x84, 0x01, 0x29, 0x10, 0xC1, 0x84, 0x01,
        0x28, 0x10, 0xC1, 0x04, 0x02, 0x27, 0x0E, 0xE1, 0x04, 0x02,
        0x27, 0x0E, 0xE1, 0x04, 0x02, 0x26, 0x0C, 0x01, 0x05, 0x02,
        0x25, 0x0C, 0x11, 0x05, 0x02, 0x25, 0x0C, 0x01, 0x85, 0x02,
        0x24, 0x0A, 0x21, 0x85, 0x02, 0x23, 0x0A, 0x31, 0x85, 0x02,
        0x22, 0x0A, 0x41, 0x85, 0x02, 0x22, 0x08, 0x51, 0x85, 0x02,
        0x21, 0x08, 0x51, 0x05, 0x03, 0x20, 0x06, 0x71, 0x05, 0x03,
        0x20, 0x06, 0x71, 0x05, 0x03, 0x1F, 0x04, 0x91, 0x05, 0x03,
        0x1F, 0x04, 0x91, 0x05, 0x03, 0x1E, 0x02, 0xA1, 0x85, 0x03,
        0x1D, 0x02, 0xB1, 0x85, 0x03, 0x1D, 0x00, 0xC1, 0x85, 0x03,
        0x1C, 0x00, 0xD1, 0x85, 0x03, 0x1B, 0xFE, 0xE0, 0x05, 0x04,
        0x1B, 0xFE, 0xE0, 0x05, 0x04, 0x1A, 0xFC, 0x00, 0x06, 0x04,
        0x1A, 0xFC, 0xF0, 0x85, 0x04, 0x19, 0xFA, 0x10, 0x86, 0x04,
        0x19, 0xF8, 0x20, 0x86, 0x04, 0x18, 0xF8, 0x30, 0x86, 0x04,
        0x17, 0xF6, 0x40, 0x06, 0x05, 0x17, 0xF6, 0x40, 0x06, 0x05,
        0x16, 0xF4, 0x60, 0x06, 0x05, 0x16, 0xF2, 0x60, 0x86, 0x05,
        0x15, 0xF2, 0x70, 0x86, 0x05, 0x15, 0xF0, 0x80, 0x86, 0x05,
        0x14, 0xEE, 0x90, 0x06, 0x06, 0x14, 0xEE, 0x90, 0x06, 0x06,
        0x13, 0xEC, 0xA0, 0x86, 0x06, 0x13, 0xEA, 0xB0, 0x86, 0x06,
        0x12, 0xEA, 0xC0, 0x86, 0x06, 0x12, 0xE8, 0xC0, 0x06, 0x07,
        0x11, 0xE6, 0xE0, 0x06, 0x07, 0x11, 0xE6, 0xE0, 0x06, 0x07,
        0x11, 0xE4, 0xE0, 0x86, 0x07, 0x10, 0xE2, 0x00, 0x87, 0x07,
    },
};

static CamOsTimespec_t _gTime;

static inline MS_BOOL _HAL_DIVP_CheckInputSrc(HAL_DIVP_InstInfo_t *pDivpInst)
{
    switch (pDivpInst->eInputSrc)
    {
        case E_HAL_DIVP_INPUT_SRC_DRAM:
        case E_HAL_DIVP_INPUT_SRC_SCL:
        case E_HAL_DIVP_INPUT_SRC_SCL_RDMA:
        case E_HAL_DIVP_INPUT_SRC_SCL_VIF:
            break;
        default:
            DIVP_ERR("[%s] Error Type (%d)\n", __FUNCTION__, pDivpInst->eInputSrc);
            return FALSE;
    }

    return TRUE;
}

static inline MS_BOOL _HAL_DIVP_CheckAddr(HAL_DIVP_InstInfo_t *pDivpInst)
{
    if (pDivpInst->eInputSrc == E_HAL_DIVP_INPUT_SRC_DRAM)
    {
        if (IS_DIVP_YUV420(pDivpInst->stDiprInfo.eFmt))
        {
            if (pDivpInst->stDiprInfo.u32UAddr % DIVP_ADDR_ALIGN)
            {
                DIVP_ERR("[%s] Input C Addr(0x%x) need %d aligned\n", __FUNCTION__, pDivpInst->stDiprInfo.u32UAddr,
                         DIVP_ADDR_ALIGN);
                return FALSE;
            }
        }

        if (pDivpInst->stDiprInfo.u32YAddr % DIVP_ADDR_ALIGN)
        {
            DIVP_ERR("[%s] Input Addr(0x%x) need %d aligned\n", __FUNCTION__, pDivpInst->stDiprInfo.u32YAddr,
                     DIVP_ADDR_ALIGN);
            return FALSE;
        }
    }

    if (IS_DIVP_YUV420(pDivpInst->stDipwInfo.eFmt))
    {
        if (pDivpInst->stDipwInfo.u32UAddr % DIVP_ADDR_ALIGN)
        {
            DIVP_ERR("[%s] Output C Addr(0x%x) need %d aligned\n", __FUNCTION__, pDivpInst->stDipwInfo.u32UAddr,
                     DIVP_ADDR_ALIGN);
            return FALSE;
        }
    }

    if (pDivpInst->stDipwInfo.u32YAddr % DIVP_ADDR_ALIGN)
    {
        DIVP_ERR("[%s] Output Addr(0x%x) need %d aligned\n", __FUNCTION__, pDivpInst->stDipwInfo.u32YAddr,
                 DIVP_ADDR_ALIGN);
        return FALSE;
    }

    return TRUE;
}

static inline MS_BOOL _HAL_DIVP_CheckSize(HAL_DIVP_InstInfo_t *pDivpInst)
{
    MS_U16 u16MaxInWidth, u16MaxOutWidth;

    if (pDivpInst->stRot.bEn)
    {
        if (pDivpInst->stDiprInfo.u16Width > DIVP_MAX_SIZE_ROT || pDivpInst->stDiprInfo.u16Height > DIVP_MAX_SIZE_ROT
            || pDivpInst->stDiprInfo.u16Pitch > DIVP_MAX_SIZE_ROT)
        {
            DIVP_ERR("[%s] Size is too large with Rotate. Max=(%dx%d), Input=(%dx%d,%d)\n", __FUNCTION__,
                     DIVP_MAX_SIZE_ROT, DIVP_MAX_SIZE_ROT, pDivpInst->stDiprInfo.u16Width,
                     pDivpInst->stDiprInfo.u16Height, pDivpInst->stDiprInfo.u16Pitch);
            return FALSE;
        }

        if (pDivpInst->stDiprInfo.u16Width < DIVP_MIN_SIZE_ROT || pDivpInst->stDiprInfo.u16Height < DIVP_MIN_SIZE_ROT
            || pDivpInst->stDiprInfo.u16Pitch < DIVP_MIN_SIZE_ROT)
        {
            DIVP_ERR("[%s] Size is too small with Rotate. Min=(%dx%d), Input=(%dx%d,%d)\n", __FUNCTION__,
                     DIVP_MAX_SIZE_ROT, DIVP_MAX_SIZE_ROT, pDivpInst->stDiprInfo.u16Width,
                     pDivpInst->stDiprInfo.u16Height, pDivpInst->stDiprInfo.u16Pitch);
            return FALSE;
        }
    }
    else
    {
        u16MaxInWidth = IS_DIVP_YUV420(pDivpInst->stDiprInfo.eFmt) ? 0x1080 : 0xFFFF;
        u16MaxOutWidth = IS_DIVP_YUV420(pDivpInst->stDipwInfo.eFmt) ? 0x1000 : 0xFFFF;

        if (pDivpInst->stCrop.u16Width > u16MaxInWidth || pDivpInst->stDiprInfo.u16Width > u16MaxInWidth
            || pDivpInst->stDipwInfo.u16Width > u16MaxOutWidth)
        {
            DIVP_ERR(
                "[%s] Size is too large. MaxIn=(%dx%d), MaxOut=(%dx%d), Crop=(%dx%d), Input=(%dx%d), Output=(%dx%d)\n",
                __FUNCTION__, u16MaxInWidth, 0xFFFF, u16MaxOutWidth, 0xFFFF, pDivpInst->stCrop.u16Width,
                pDivpInst->stCrop.u16Height, pDivpInst->stDiprInfo.u16Width, pDivpInst->stDiprInfo.u16Height,
                pDivpInst->stDipwInfo.u16Width, pDivpInst->stDipwInfo.u16Height);
            return FALSE;
        }

        if (pDivpInst->stDiprInfo.u16Width < 16 || pDivpInst->stDiprInfo.u16Height < 2
            || pDivpInst->stDipwInfo.u16Width < 16 || pDivpInst->stDipwInfo.u16Height < 2)
        {
            DIVP_ERR("[%s] Size is too small. Min=(%dx%d), Input=(%dx%d), Output=(%dx%d)\n", __FUNCTION__, 16, 2,
                     pDivpInst->stDiprInfo.u16Width, pDivpInst->stDiprInfo.u16Height, pDivpInst->stDipwInfo.u16Width,
                     pDivpInst->stDipwInfo.u16Height);
            return FALSE;
        }

        if (pDivpInst->eInputSrc == E_HAL_DIVP_INPUT_SRC_SCL || pDivpInst->eInputSrc == E_HAL_DIVP_INPUT_SRC_SCL_RDMA
            || pDivpInst->eInputSrc == E_HAL_DIVP_INPUT_SRC_SCL_VIF)
        {
            if (pDivpInst->stDipwInfo.u16Pitch < 16)
            {
                DIVP_ERR("[%s] OutPitch is out of range. Range=(%d~%d), (%d)\n", __FUNCTION__, 16, 0xFFFF,
                         pDivpInst->stDipwInfo.u16Pitch);
                return FALSE;
            }
        }
        else
        {
            if (pDivpInst->stDiprInfo.u16Pitch < 16 || pDivpInst->stDipwInfo.u16Pitch < 16)
            {
                DIVP_ERR("[%s] InPitch/OutPitch is out of range. Range=(%d~%d), (%d/%d)\n", __FUNCTION__, 16, 0xFFFF,
                         pDivpInst->stDiprInfo.u16Pitch, pDivpInst->stDipwInfo.u16Pitch);
                return FALSE;
            }
        }
    }

    return TRUE;
}

static inline MS_BOOL _HAL_DIVP_CheckCrop(HAL_DIVP_InstInfo_t *pDivpInst)
{
    if ((pDivpInst->stCrop.u16X % 2) || (pDivpInst->stCrop.u16Y % 2) || (pDivpInst->stCrop.u16Width % 2)
        || (pDivpInst->stCrop.u16Height % 2))
    {
        DIVP_ERR("[%s] Crop need %d aligned. (x,y,w,h)=(%d,%d,%d,%d)\n", __FUNCTION__, 2, pDivpInst->stCrop.u16X,
                 pDivpInst->stCrop.u16Y, pDivpInst->stCrop.u16Width, pDivpInst->stCrop.u16Height);
        return FALSE;
    }

    return TRUE;
}

static inline MS_BOOL _HAL_DIVP_CheckFmt(HAL_DIVP_InstInfo_t *pDivpInst)
{
    if (pDivpInst->stRot.bEn)
    {
        switch (pDivpInst->stDiprInfo.eFmt)
        {
            case E_HAL_DIVP_FMT_YUV422_YUYV:
            case E_HAL_DIVP_FMT_RGB565:
            case E_HAL_DIVP_FMT_ARGB8888:
            case E_HAL_DIVP_FMT_YUV420_SP:
            case E_HAL_DIVP_FMT_YUV420_SP_VU:
            case E_HAL_DIVP_FMT_YUV422_SP:
            case E_HAL_DIVP_FMT_YUV422_PLN:
            case E_HAL_DIVP_FMT_YUV420_PLN:
                break;
            default:
                DIVP_ERR("[%s] Format not support with Rotate.\n", __FUNCTION__);
                return FALSE;
        }
    }
    else
    {
        switch (pDivpInst->stDiprInfo.eFmt)
        {
            case E_HAL_DIVP_FMT_YUV422_YUYV:
            case E_HAL_DIVP_FMT_YUV422_YVYU:
            case E_HAL_DIVP_FMT_YUV422_UYVY:
            case E_HAL_DIVP_FMT_YUV422_VYUY:
                break;
            case E_HAL_DIVP_FMT_ARGB8888:
            case E_HAL_DIVP_FMT_ABGR8888:
            case E_HAL_DIVP_FMT_YUV420_SP:
            case E_HAL_DIVP_FMT_YUV420_SP_VU:
                break;
            default:
                DIVP_ERR("[%s] Input format not support.\n", __FUNCTION__);
                return FALSE;
        }

        switch (pDivpInst->stDipwInfo.eFmt)
        {
            case E_HAL_DIVP_FMT_YUV422_YUYV:
            case E_HAL_DIVP_FMT_YUV422_YVYU:
            case E_HAL_DIVP_FMT_YUV422_UYVY:
            case E_HAL_DIVP_FMT_YUV422_VYUY:
            case E_HAL_DIVP_FMT_ARGB8888:
            case E_HAL_DIVP_FMT_ABGR8888:
            case E_HAL_DIVP_FMT_YUV420_SP:
            case E_HAL_DIVP_FMT_YUV420_SP_VU:
            case E_HAL_DIVP_FMT_YUV420_TILE:
                break;
            default:
                DIVP_ERR("[%s] Output format not support.\n", __FUNCTION__);
                return FALSE;
        }
    }

    return TRUE;
}

static inline MS_BOOL _HAL_DIVP_CheckAlign(HAL_DIVP_InstInfo_t *pDivpInst)
{
    HAL_DIVP_Format_e eFmt = pDivpInst->stDiprInfo.eFmt;
    MS_U16 u16Align = 0, u16Pitch;

    if (pDivpInst->stRot.bEn)
    {
        if (eFmt == E_HAL_DIVP_FMT_ARGB8888)
            u16Align = 4;
        else if (eFmt == E_HAL_DIVP_FMT_RGB565 || eFmt == E_HAL_DIVP_FMT_YUV422_YUYV || eFmt == E_HAL_DIVP_FMT_YUV422_UYVY)
            u16Align = 8;
        else if (eFmt == E_HAL_DIVP_FMT_YUV422_SP || eFmt == E_HAL_DIVP_FMT_YUV420_SP)
            u16Align = 16;
        else if (eFmt == E_HAL_DIVP_FMT_YUV422_PLN || eFmt == E_HAL_DIVP_FMT_YUV420_PLN)
            u16Align = 32;

        if ((pDivpInst->stDiprInfo.u16Width % 2) || (pDivpInst->stDiprInfo.u16Height % 2)
            || (pDivpInst->stDiprInfo.u16Pitch % u16Align) || (pDivpInst->stDipwInfo.u16Pitch % u16Align))
        {
            DIVP_ERR("[%s] InWidth/InHeight/InPitch/OutPitch need %d/%d/%d/%d aligned with Rotate. (%d/%d/%d/%d)\n",
                     __FUNCTION__, 2, 2, u16Align, u16Align, pDivpInst->stDiprInfo.u16Width,
                     pDivpInst->stDiprInfo.u16Height, pDivpInst->stDiprInfo.u16Pitch, pDivpInst->stDipwInfo.u16Pitch);
            return FALSE;
        }
    }
    else
    {
        if ((pDivpInst->stDiprInfo.u16Width % 16) || (pDivpInst->stDipwInfo.u16Width % 2))
        {
            DIVP_ERR("[%s] InWidth/OutWidth need (%d/%d) aligned. (%d/%d)\n", __FUNCTION__, 16, 2,
                     pDivpInst->stDiprInfo.u16Width, pDivpInst->stDipwInfo.u16Width);
            return FALSE;
        }

        u16Align = (pDivpInst->stDipwInfo.eFmt == E_HAL_DIVP_FMT_YUV420_TILE) ? 128 : 16;
        u16Pitch = pDivpInst->stDipwInfo.u16Pitch;
        if (u16Pitch % u16Align)
        {
            DIVP_ERR("[%s] OutPitch need %d aligned. (%d)\n", __FUNCTION__, u16Align, u16Pitch);
            return FALSE;
        }

        if (pDivpInst->eInputSrc == E_HAL_DIVP_INPUT_SRC_DRAM)
        {
            u16Align = 16;
            u16Pitch = pDivpInst->stDiprInfo.u16Pitch;
            if (u16Pitch % u16Align)
            {
                DIVP_ERR("[%s] InPitch need %d aligned. (%d)\n", __FUNCTION__, u16Align, u16Pitch);
                return FALSE;
            }
        }
    }

    return TRUE;
}

static inline MS_BOOL _HAL_DIVP_CheckScaling(HAL_DIVP_InstInfo_t *pDivpInst)
{
    if (pDivpInst->stHvsp.bH || pDivpInst->stHvsp.bV)
    {
        if (pDivpInst->stHvsp.u16InWidth > pDivpInst->stHvsp.u16OutWidth * DIVP_MAX_SCALING)
        {
            DIVP_ERR("[%s] H ratio (in/out) can't larger than %d !!!!\n", __FUNCTION__, DIVP_MAX_SCALING);
            return FALSE;
        }

        if (pDivpInst->stHvsp.u16InHeight > pDivpInst->stHvsp.u16OutHeight * DIVP_MAX_SCALING)
        {
            DIVP_ERR("[%s] V ratio (in/out) can't larger than %d !!!!\n", __FUNCTION__, DIVP_MAX_SCALING);
            return FALSE;
        }
    }

    return TRUE;
}

static inline MS_BOOL _HAL_DIVP_CheckRotate(HAL_DIVP_InstInfo_t *pDivpInst)
{
    if (pDivpInst->stRot.bEn)
    {
        if (pDivpInst->stCrop.bEn)
        {
            DIVP_ERR("[%s] Cannot support with Crop\n", __FUNCTION__);
            return FALSE;
        }

        if (pDivpInst->stHvsp.bH || pDivpInst->stHvsp.bV)
        {
            DIVP_ERR("[%s] Cannot support with Scaling\n", __FUNCTION__);
            return FALSE;
        }

        if (pDivpInst->stMir.bH || pDivpInst->stMir.bV)
        {
            DIVP_ERR("[%s] Cannot support with Mirror/Flip\n", __FUNCTION__);
            return FALSE;
        }

        if (pDivpInst->stDipwInfo.eFmt != pDivpInst->stDiprInfo.eFmt)
        {
            DIVP_ERR("[%s] Cannot support with Format convert\n", __FUNCTION__);
            return FALSE;
        }

        if (pDivpInst->eInputSrc != E_HAL_DIVP_INPUT_SRC_DRAM)
        {
            DIVP_ERR("[%s] InputSrc must select E_MHAL_DIVP_INPUT_SRC_DRAM\n", __FUNCTION__);
            return FALSE;
        }

        if (pDivpInst->stRot.eType >= E_HAL_DIVP_ROTATE_NUM)
        {
            DIVP_ERR("[%s] Type error\n", __FUNCTION__);
            return FALSE;
        }
    }

    return TRUE;
}

static inline void _HAL_DIVP_W2B_MSK(MHAL_CMDQ_CmdqInterface_t *pstCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    MS_U32 u16TmpVal;

    if (pstCmdq == NULL)
    {
        u16TmpVal = (DIVP_RIU_R2B(u32Reg) & ~u16Mask) | (u16Val & u16Mask);
        DIVP_DBG(DIVP_DBG_LV_REG, "wriu -w 0x%04x 0x%04x\n", u32Reg >> 1, u16TmpVal);
        DIVP_RIU_R2B(u32Reg) = u16TmpVal;
    }
    else
    {
        DIVP_DBG(DIVP_DBG_LV_REG, "CMDQ => reg:0x%04x, val:0x%04x, mask:0x%04x\n", u32Reg >> 1, u16Val, u16Mask);
        pstCmdq->MHAL_CMDQ_WriteRegCmdqMask(pstCmdq, u32Reg >> 1, u16Val, u16Mask);
    }
}

static inline void _HAL_DIVP_PreSetting(HAL_DIVP_InstInfo_t *pDivpInst)
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdq = pDivpInst->pstCmdq;

    DIVP_DBG_FUNC();
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x242004, 0x0010, 0x0010);

    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243F88, 0x0000, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243F90, 0x0000, 0xFFFF);

    _HAL_DIVP_W2B_MSK(pstCmdq, 0x242004, 0x0000, 0x0010);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x244A04, 0x800E, 0x801E);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243208, 0x0000, 0x0001);
}

static void _HAL_DIVP_SetInputSrc(HAL_DIVP_InstInfo_t *pDivpInst)
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdq = pDivpInst->pstCmdq;

    if (gDivpForceDipr)
        return;

    DIVP_DBG_FUNC();
    if (pDivpInst->eInputSrc == E_HAL_DIVP_INPUT_SRC_DRAM)
    {
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242018, 0x0C00, 0x0C00);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242604, pDivpInst->stRot.bEn ? 0x0000 : 0x8000, 0x8000);
    }
    else if (pDivpInst->eInputSrc == E_HAL_DIVP_INPUT_SRC_SCL)
    {
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242018, 0x0000, 0x0C00);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242604, 0x0000, 0x8000);
    }
    else if (pDivpInst->eInputSrc == E_HAL_DIVP_INPUT_SRC_SCL_RDMA)
    {
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242018, 0x0800, 0x0C00);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242604, 0x0000, 0x8000);
    }
    else if (pDivpInst->eInputSrc == E_HAL_DIVP_INPUT_SRC_SCL_VIF)
    {
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242018, 0x0400, 0x0C00);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242604, 0x0000, 0x8000);
    }
}

static inline void _HAL_DIVP_SetRotate(HAL_DIVP_InstInfo_t *pDivpInst)
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdq = pDivpInst->pstCmdq;
    HAL_DIVP_PROPERTY_t stDivpr = pDivpInst->stDiprInfo;
    HAL_DIVP_PROPERTY_t stDivpw = pDivpInst->stDipwInfo;
    MS_U16 u16FmtReg;
    MS_U16 u16RotReg;
    MS_U16 u16InYLnOft;
    MS_U16 u16OutYLnOft;
    MS_U16 u16InCLnOft;
    MS_U16 u16OutCLnOft;

    DIVP_DBG_FUNC();
    if (pDivpInst->stRot.bEn)
    {
        u16FmtReg = (stDivpr.eFmt == E_HAL_DIVP_FMT_ARGB8888)    ? 0x0
                    : (stDivpr.eFmt == E_HAL_DIVP_FMT_RGB565)    ? 0x1
                    : (stDivpr.eFmt == E_HAL_DIVP_FMT_YUV422_YUYV
                       || stDivpr.eFmt == E_HAL_DIVP_FMT_YUV422_UYVY) ? 0x4
                    : (stDivpr.eFmt == E_HAL_DIVP_FMT_YUV422_SP) ? 0x5
                    : (stDivpr.eFmt == E_HAL_DIVP_FMT_YUV422_PLN) ? 0x6
                    : (stDivpr.eFmt == E_HAL_DIVP_FMT_YUV420_SP) ? 0x8
                    : (stDivpr.eFmt == E_HAL_DIVP_FMT_YUV420_PLN) ? 0x9
                                                                  : 0x0;
        u16RotReg = (pDivpInst->stRot.eType == E_HAL_DIVP_ROTATE_90)    ? 0x10
                    : (pDivpInst->stRot.eType == E_HAL_DIVP_ROTATE_270) ? 0x30
                                                                        : 0x00;
        u16InYLnOft = stDivpr.u16Pitch;
        u16OutYLnOft = stDivpw.u16Pitch;
        u16InCLnOft = (stDivpr.eFmt == E_HAL_DIVP_FMT_YUV420_SP) ? stDivpr.u16Pitch : 0;
        u16OutCLnOft = (stDivpw.eFmt == E_HAL_DIVP_FMT_YUV420_SP) ? stDivpw.u16Pitch : 0;

        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242018, 0x8000, 0x8000);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C04, u16FmtReg | u16RotReg, 0x003F);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C08, stDivpr.u16Width, 0x3FFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C0C, stDivpr.u16Height, 0x3FFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C10, u16InYLnOft, 0x3FFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C14, u16InCLnOft, 0x3FFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C18, u16OutYLnOft, 0x3FFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C1C, u16OutCLnOft, 0x3FFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C20, (MS_U16)stDivpr.u32YAddr, 0xFFF0);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C24, (MS_U16)(stDivpr.u32YAddr >> 16), 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C28, (MS_U16)stDivpr.u32UAddr, 0xFFF0);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C2C, (MS_U16)(stDivpr.u32UAddr >> 16), 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C30, (MS_U16)stDivpr.u32VAddr, 0xFFF0);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C34, (MS_U16)(stDivpr.u32VAddr >> 16), 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C40, (MS_U16)stDivpw.u32YAddr, 0xFFF0);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C44, (MS_U16)(stDivpw.u32YAddr >> 16), 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C48, (MS_U16)stDivpw.u32UAddr, 0xFFF0);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C4C, (MS_U16)(stDivpw.u32UAddr >> 16), 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C50, (MS_U16)stDivpw.u32VAddr, 0xFFF0);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C54, (MS_U16)(stDivpw.u32VAddr >> 16), 0xFFFF);
    }
    else
    {
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242018, 0x0000, 0x8000);
    }
}

static inline void _HAL_DIVP_SetRead(HAL_DIVP_InstInfo_t *pDivpInst)
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdq = pDivpInst->pstCmdq;
    HAL_DIVP_Format_e eFmt = pDivpInst->stDiprInfo.eFmt;
    MS_U16 u16Width = pDivpInst->stDiprInfo.u16Width;
    MS_U16 u16Height = pDivpInst->stDiprInfo.u16Height;
    MS_U16 u16Pitch = pDivpInst->stDiprInfo.u16Pitch;
    MS_U16 u16LnOftY = u16Pitch;
    MS_U16 u16LnOftC;
    MS_U32 u32YAddr = pDivpInst->stDiprInfo.u32YAddr >> 4;
    MS_U32 u32UAddr = pDivpInst->stDiprInfo.u32UAddr >> 4;
    MS_U32 u32YMaxAddr, u32CMaxAddr = 0;
    MS_U16 u16420to422, u16422to444, u16422Bypass, u16YCSwap, u1632bMd;
    MS_U16 u16YGLoc, u16UBLoc, u16VRLoc, u16Yuv444Md;
    MS_U16 u16Y2R, u16Y16En, u16Cb128En, u16Cr128En;

    DIVP_DBG_FUNC();
    if (pDivpInst->eInputSrc == E_HAL_DIVP_INPUT_SRC_DRAM)
    {
        u16LnOftC = IS_DIVP_YUV420(eFmt) ? u16Pitch : 0;

        u16YCSwap = (eFmt == E_HAL_DIVP_FMT_YUV422_UYVY || eFmt == E_HAL_DIVP_FMT_YUV422_VYUY) ? 0x1000 : 0;

        if (eFmt == E_HAL_DIVP_FMT_ARGB8888)
        {
            u16YGLoc = 0x2000;
            u16UBLoc = 0x0100;
            u16VRLoc = 0x0000;
            u1632bMd = 0x8000;
            u16Y2R = 0x1;
            u16Y16En = 0x1;
            u16Cb128En = 0x1;
            u16Cr128En = 0x10;
        }
        else if (eFmt == E_HAL_DIVP_FMT_ABGR8888)
        {
            u16YGLoc = 0x0000;
            u16UBLoc = 0x0100;
            u16VRLoc = 0x0800;
            u1632bMd = 0x8000;
            u16Y2R = 0x1;
            u16Y16En = 0x1;
            u16Cb128En = 0x1;
            u16Cr128En = 0x10;
        }
        else
        {
            u16YGLoc = 0;
            u16UBLoc = 0;
            u16VRLoc = 0;
            u1632bMd = 0;
            u16Y2R = 0;
            u16Y16En = 0;
            u16Cb128En = 0;
            u16Cr128En = 0;
        }

        if (IS_DIVP_YUV420(eFmt))
        {
            u16420to422 = 0x0004;
            u16422to444 = 0x0200;
            u16422Bypass = 0;
            u16Yuv444Md = 0;
        }
        else if (IS_DIVP_RGB(eFmt))
        {
            u16420to422 = 0;
            u16422to444 = 0;
            u16422Bypass = 0;
            u16Yuv444Md = 0x0C00;
        }
        else
        {
            u16420to422 = 0;
            u16422to444 = 0x0200;
            u16422Bypass = 0x0080;
            u16Yuv444Md = 0x0C00;
        }

        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242610, u16Width, 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242614, u16Height, 0xFFFF);

        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242620, (MS_U16)u32YAddr, 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242624, (MS_U16)(u32YAddr >> 16), 0x0FFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242640, (MS_U16)u32UAddr, 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242644, (MS_U16)(u32UAddr >> 16), 0x0FFF);

        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242684, 0x3E02, 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242688, 0x3E02, 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x24268C, 0x3E3E, 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242690, 0x007C, 0x00FF);

        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242608, u16420to422 | u16422to444 | u16422Bypass | u16Yuv444Md | u16YCSwap,
                          0x1F84);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x24260C, u1632bMd | u16YGLoc | u16UBLoc | u16VRLoc, 0xBF00);

        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242740, u16Y2R, 0x0001);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x242748, u16Y16En, 0x0001);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x24274C, u16Cb128En | u16Cr128En, 0x0011);

        _HAL_DIVP_W2B_MSK(pstCmdq, 0x2426A0, (MS_U16)u32YAddr, 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x2426A4, (MS_U16)(u32YAddr >> 16), 0x0FFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x2426B0, (MS_U16)u32UAddr, 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x2426B4, (MS_U16)(u32UAddr >> 16), 0x0FFF);

        u32YMaxAddr = u32YAddr + (u16Height * u16Pitch * DIVP_BPP(eFmt)) / 16 - 1;
        if (IS_DIVP_YUV420(eFmt))
            u32CMaxAddr = u32UAddr + (u16Height * u16Pitch) / 32 - 1;

        _HAL_DIVP_W2B_MSK(pstCmdq, 0x2426A8, (MS_U16)u32YMaxAddr, 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x2426AC, (MS_U16)(u32YMaxAddr >> 16), 0x0FFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x2426B8, (MS_U16)u32CMaxAddr, 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x2426BC, (MS_U16)(u32CMaxAddr >> 16), 0x0FFF);

        _HAL_DIVP_W2B_MSK(pstCmdq, 0x2426C0, u16LnOftY, 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x2426C4, u16LnOftC, 0xFFFF);
    }
}

static inline void _HAL_DIVP_SetCrop(HAL_DIVP_InstInfo_t *pDivpInst)
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdq = pDivpInst->pstCmdq;

    DIVP_DBG_FUNC();
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243240, pDivpInst->stCrop.bEn ? 0x0001 : 0x0000, 0x0001);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243244, pDivpInst->stDiprInfo.u16Width, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243248, pDivpInst->stDiprInfo.u16Height, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x24324C, pDivpInst->stCrop.u16X, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243250, pDivpInst->stCrop.u16Width, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243254, pDivpInst->stCrop.u16Y, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243258, pDivpInst->stCrop.u16Height, 0xFFFF);
}

static inline MS_U16 _HAL_DIVP_RecheckDdaOutSize(MS_U16 u16In, MS_U16 u16Out)
{
    MS_U64 u64Ratio1;
    MS_U64 u64Ratio2;
    MS_U16 u16NewOut;

    do
    {
        u16NewOut = u16Out;
        u64Ratio1 = (u16In + (u16NewOut << 12) - 1) / u16In;
        u64Ratio2 = (u16In + (u16NewOut << 12) - 2) / (u16In - 1);
        u16Out--;
    } while (u64Ratio1 == u64Ratio2);

    return u16NewOut;
}

static inline void _HAL_DIVP_SetDda(MHAL_CMDQ_CmdqInterface_t *pstCmdq, HAL_DIVP_Hvsp_t *pstDda)
{
    MS_U16 u16InW = pstDda->u16InWidth;
    MS_U16 u16InH = pstDda->u16InHeight;
    MS_U16 u16OutW = pstDda->u16OutWidth;
    MS_U16 u16OutH = pstDda->u16OutHeight;

    DIVP_DBG_FUNC();
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243F88, u16InW, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243F8C, u16InH, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243F90, u16OutW, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243F94, u16OutH, 0xFFFF);

    pstDda->u64HRatio = ((u16OutW << 12) + u16InW - 1) / u16InW;
    if (pstDda->bH == FALSE)
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x243F80, 0x0000, 0x9FFF);
    else
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x243F80, 0x8000 | (MS_U16)pstDda->u64HRatio, 0x9FFF);

    pstDda->u64VRatio = ((u16OutH << 12) + u16InH - 1) / u16InH;
    if (pstDda->bV == FALSE)
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x243F84, 0x0000, 0x9FFF);
    else
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x243F84, 0x8000 | (MS_U16)pstDda->u64VRatio, 0x9FFF);
}

static inline void _HAL_DIVP_SetHvspCfg(MHAL_CMDQ_CmdqInterface_t *pstCmdq, HAL_DIVP_Hvsp_t *pstHvsp)
{
    MS_U16 u16MdYHo, u16MdCHo, u16SelCHo, u16YHoEn, u16SelYHo;
    MS_U16 u16MdYVe, u16MdCVe, u16SelCVe, u16YVeEn, u16SelYVe;
    MS_U16 u16LbMd;

    DIVP_DBG_FUNC();

    pstHvsp->bLbMd = (pstHvsp->u16InWidth > 2048) ? TRUE : FALSE;

    if (pstHvsp->u64RatioThd == 0)
        pstHvsp->u64RatioThd = 0x17FDA8;

    if (pstHvsp->u64HRatio <= pstHvsp->u64RatioThd)
    {
        pstHvsp->eYHoMd = pstHvsp->bH ? E_HAL_DIVP_HVSP_FILTER_BILINEAR : E_HAL_DIVP_HVSP_FILTER_BYPASS;
    }
    else
    {
        pstHvsp->eYHoMd = pstHvsp->bH ? E_HAL_DIVP_HVSP_FILTER_SRAM0 : E_HAL_DIVP_HVSP_FILTER_BYPASS;
    }
    pstHvsp->eCHoMd = pstHvsp->bH ? E_HAL_DIVP_HVSP_FILTER_BILINEAR : E_HAL_DIVP_HVSP_FILTER_BYPASS;

    if (pstHvsp->u64VRatio <= pstHvsp->u64RatioThd)
    {
        pstHvsp->eYVeMd = pstHvsp->bV ? E_HAL_DIVP_HVSP_FILTER_BILINEAR : E_HAL_DIVP_HVSP_FILTER_BYPASS;
    }
    else
    {
        pstHvsp->eYVeMd = pstHvsp->bV ? (pstHvsp->bLbMd ? E_HAL_DIVP_HVSP_FILTER_BILINEAR : E_HAL_DIVP_HVSP_FILTER_SRAM0)
                                      : E_HAL_DIVP_HVSP_FILTER_BYPASS;
    }
    pstHvsp->eCVeMd = pstHvsp->bV ? E_HAL_DIVP_HVSP_FILTER_BILINEAR : E_HAL_DIVP_HVSP_FILTER_BYPASS;

    u16LbMd = pstHvsp->bLbMd ? 0x0800 : 0;

    u16YHoEn = (pstHvsp->eYHoMd != E_HAL_DIVP_HVSP_FILTER_BYPASS) ? 0x0001 : 0;
    u16MdCHo = (pstHvsp->eCHoMd != E_HAL_DIVP_HVSP_FILTER_BYPASS) ? 0x0002 : 0;
    u16SelCHo = IS_DIVP_SRAM_MODE(pstHvsp->eCHoMd) ? 0x0020 : 0;
    u16SelYHo = IS_DIVP_SRAM_MODE(pstHvsp->eYHoMd) ? 0x0040 : 0;
    u16MdYHo = (pstHvsp->eYHoMd == E_HAL_DIVP_HVSP_FILTER_SRAM1) ? 0x0080 : 0;

    u16YVeEn = (pstHvsp->eYVeMd != E_HAL_DIVP_HVSP_FILTER_BYPASS) ? 0x0100 : 0;
    u16MdCVe = (pstHvsp->eCVeMd != E_HAL_DIVP_HVSP_FILTER_BYPASS) ? 0x0200 : 0;
    u16SelCVe = IS_DIVP_SRAM_MODE(pstHvsp->eCVeMd) ? 0x2000 : 0;
    u16SelYVe = IS_DIVP_SRAM_MODE(pstHvsp->eYVeMd) ? 0x4000 : 0;
    u16MdYVe = (pstHvsp->eYVeMd == E_HAL_DIVP_HVSP_FILTER_SRAM1) ? 0x8000 : 0;

    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243E2C,
                      u16YHoEn | u16MdCHo | u16SelCHo | u16SelYHo | u16MdYHo | u16YVeEn | u16MdCVe | u16LbMd
                          | u16SelCVe | u16SelYVe | u16MdYVe,
                      0xEFEF);
}

static inline void _HAL_DIVP_SetHvsp(MHAL_CMDQ_CmdqInterface_t *pstCmdq, HAL_DIVP_Hvsp_t *pstHvsp)
{
    MS_U16 u16InW = pstHvsp->u16InWidth;
    MS_U16 u16InH = pstHvsp->u16InHeight;
    MS_U16 u16OutW = pstHvsp->u16OutWidth;
    MS_U16 u16OutH = pstHvsp->u16OutHeight;

    DIVP_DBG_FUNC();
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243E80, u16InW, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243E84, u16InH, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243E88, u16OutW, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243E8C, u16OutH, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243E30, 0xFFF0, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243F44, 0x0008, 0x0008);

    pstHvsp->u64HRatio = ((MS_U64)u16InW << 20) / u16OutW;
    if (pstHvsp->bH == FALSE)
    {
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x243E1C, 0x0000, 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x243E20, 0x0000, 0x01FF);
    }
    else
    {
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x243E1C, (MS_U16)pstHvsp->u64HRatio, 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x243E20, 0x0100 | (MS_U16)(pstHvsp->u64HRatio >> 16), 0x01FF);
    }

    pstHvsp->u64VRatio = ((MS_U64)u16InH << 20) / u16OutH;
    if (pstHvsp->bV == FALSE)
    {
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x243E24, 0x0000, 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x243E28, 0x0000, 0x01FF);
    }
    else
    {
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x243E24, (MS_U16)pstHvsp->u64VRatio, 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x243E28, 0x0100 | (MS_U16)(pstHvsp->u64VRatio >> 16), 0x01FF);
    }

    _HAL_DIVP_SetHvspCfg(pstCmdq, pstHvsp);
}

static inline void _HAL_DIVP_SetScaling(HAL_DIVP_InstInfo_t *pDivpInst)
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdq = pDivpInst->pstCmdq;
    HAL_DIVP_Format_e eFmt = pDivpInst->stDiprInfo.eFmt;
    HAL_DIVP_Hvsp_t *pstDda = &pDivpInst->stDda;
    HAL_DIVP_Hvsp_t *pstHvsp = &pDivpInst->stHvsp;
    MS_U16 u16InW = pstHvsp->u16InWidth;
    MS_U16 u16InH = pstHvsp->u16InHeight;
    MS_U16 u16OutW = pstHvsp->u16OutWidth;
    MS_U16 u16OutH = pstHvsp->u16OutHeight;
    MS_U16 u16LnBuf, u16MaxDdaOutW, u16UVSwap;

    DIVP_DBG_FUNC();

    u16UVSwap = (eFmt == E_HAL_DIVP_FMT_YUV422_YVYU || eFmt == E_HAL_DIVP_FMT_YUV422_VYUY
                 || eFmt == E_HAL_DIVP_FMT_YUV420_SP_VU || eFmt == E_HAL_DIVP_FMT_YUV422_SP_VU)
                    ? 0x0008
                    : 0;

    if (u16InW > 4096 || u16InW > u16OutW * 4 || u16InH > u16OutH * 4)
    {
        if (u16InH > u16OutH * 4)
        {
            pstDda->bV = TRUE;
            pstDda->u16OutHeight = u16OutH * 4;
        }
        else
        {
            pstDda->bV = FALSE;
            pstDda->u16OutHeight = u16InH;
        }

        u16LnBuf = pstDda->bV ? 1024 : ((u16OutW > 2048) ? 4096 : 2048);
        u16MaxDdaOutW = (u16InW < u16LnBuf) ? u16InW : u16LnBuf;

        if (u16MaxDdaOutW > u16OutW * 4)
            pstDda->u16OutWidth = u16OutW * 4;
        else
            pstDda->u16OutWidth = u16MaxDdaOutW;
    }
    else
    {
        pstDda->u16OutWidth = u16InW;
        pstDda->u16OutHeight = u16InH;
    }

    pstDda->u16OutWidth = _HAL_DIVP_RecheckDdaOutSize(u16InW, pstDda->u16OutWidth);
    pstDda->u16OutHeight = _HAL_DIVP_RecheckDdaOutSize(u16InH, pstDda->u16OutHeight);

    pstDda->u16OutWidth = gDdaOutW ? gDdaOutW : pstDda->u16OutWidth;
    pstDda->u16OutHeight = gDdaOutH ? gDdaOutH : pstDda->u16OutHeight;

    _HAL_DIVP_W2B_MSK(pstCmdq, 0x243F54, u16UVSwap, 0x0008);

    pstDda->u16InWidth = u16InW;
    pstDda->u16InHeight = u16InH;
    pstDda->bH = (u16InW != pstDda->u16OutWidth) ? TRUE : FALSE;
    pstDda->bV = (u16InH != pstDda->u16OutHeight) ? TRUE : FALSE;
    _HAL_DIVP_SetDda(pstCmdq, pstDda);

    pstHvsp->u16InWidth = pstDda->u16OutWidth;
    pstHvsp->u16InHeight = pstDda->u16OutHeight;
    pstHvsp->bH = (pstHvsp->u16InWidth != pstHvsp->u16OutWidth) ? TRUE : FALSE;
    pstHvsp->bV = (pstHvsp->u16InHeight != pstHvsp->u16OutHeight) ? TRUE : FALSE;
    _HAL_DIVP_SetHvsp(pstCmdq, pstHvsp);
}

static inline void _HAL_DIVP_SetWrite(HAL_DIVP_InstInfo_t *pDivpInst)
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdq = pDivpInst->pstCmdq;
    HAL_DIVP_Format_e eFmt = pDivpInst->stDipwInfo.eFmt;
    MS_U32 u32YAddr = pDivpInst->stDipwInfo.u32YAddr;
    MS_U32 u32UAddr = pDivpInst->stDipwInfo.u32UAddr;
    MS_U32 u32Shift;
    MS_U16 u16Width = pDivpInst->stDipwInfo.u16Width;
    MS_U16 u16Height = pDivpInst->stDipwInfo.u16Height;
    MS_U16 u16Pitch = pDivpInst->stDipwInfo.u16Pitch;
    MS_U16 u16LnOftY = u16Pitch;
    MS_U16 u16LnOftC;
    MS_U16 u16HMir = 0, u16VMir = 0, u16YGLoc, u16UBLoc, u16VRLoc;
    MS_U16 u16ArgbMd, u16Yuv444Md, u16Y2R, u16YCSwap, u16UVSwap;
    MS_U16 u1632bMd, u16422to420, u16422pack;

    DIVP_DBG_FUNC();

    u16LnOftC = IS_DIVP_YUV420(eFmt) ? u16Pitch : 0;

    if (pDivpInst->stMir.bH)
    {
        u16HMir = 0x2000;
        u32Shift = ((u16Width + 15) / 16) * 16 - 1;
        u32YAddr += u32Shift * DIVP_BPP(eFmt);
        u32UAddr += IS_DIVP_YUV420(eFmt) ? u32Shift : 0;
    }

    if (pDivpInst->stMir.bV)
    {
        u16VMir = 0x1000;
        u32YAddr += DIVP_BPP(eFmt) * u16Pitch * (u16Height - 1);
        u32UAddr += IS_DIVP_YUV420(eFmt) ? u16Pitch * (u16Height / 2 - 1) : 0;
    }

    u32YAddr = u32YAddr >> 4;
    u32UAddr = u32UAddr >> 4;

    u16YCSwap = (eFmt == E_HAL_DIVP_FMT_YUV422_UYVY || eFmt == E_HAL_DIVP_FMT_YUV422_VYUY) ? 0x0002 : 0;
    u16UVSwap = (eFmt == E_HAL_DIVP_FMT_YUV422_YVYU || eFmt == E_HAL_DIVP_FMT_YUV422_VYUY
                 || eFmt == E_HAL_DIVP_FMT_YUV420_SP_VU || eFmt == E_HAL_DIVP_FMT_YUV422_SP_VU)
                    ? 0x0001
                    : 0;

    if (eFmt == E_HAL_DIVP_FMT_ARGB8888)
    {
        u16YGLoc = 0x2000;
        u16UBLoc = 0x0100;
        u16VRLoc = 0x0000;
        u16ArgbMd = 0x4000;
        u1632bMd = 0x8000;
        u16Y2R = 0x0020;
    }
    else if (eFmt == E_HAL_DIVP_FMT_ABGR8888)
    {
        u16YGLoc = 0x0000;
        u16UBLoc = 0x0100;
        u16VRLoc = 0x0800;
        u16ArgbMd = 0x4000;
        u1632bMd = 0x8000;
        u16Y2R = 0x0020;
    }
    else
    {
        u16YGLoc = 0;
        u16UBLoc = 0;
        u16VRLoc = 0;
        u16ArgbMd = 0;
        u1632bMd = 0;
        u16Y2R = 0;
    }

    if (IS_DIVP_YUV420(eFmt))
    {
        u16Yuv444Md = 0;
        u16422to420 = 0x0008;
        u16422pack = 0;
    }
    else if (IS_DIVP_RGB(eFmt))
    {
        u16Yuv444Md = 0x0300;
        u16422to420 = 0;
        u16422pack = 0;
    }
    else
    {
        u16Yuv444Md = 0x0300;
        u16422to420 = 0;
        u16422pack = 0x0080;
    }

    _HAL_DIVP_W2B_MSK(pstCmdq, 0x24320C, (eFmt == E_HAL_DIVP_FMT_YUV420_TILE) ? 0x0001 : 0x0000, 0x0001);

    _HAL_DIVP_W2B_MSK(pstCmdq, 0x244A10, u16Width, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x244A14, u16Height, 0xFFFF);

    _HAL_DIVP_W2B_MSK(pstCmdq, 0x244A20, (MS_U16)u32YAddr, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x244A24, (MS_U16)(u32YAddr >> 16), 0x0FFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x244A40, (MS_U16)u32UAddr, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x244A44, (MS_U16)(u32UAddr >> 16), 0x0FFF);

    _HAL_DIVP_W2B_MSK(pstCmdq, 0x244A84, 0x3030, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x244A88, 0x1818, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x244A8C, 0x3030, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x244A90, 0x0060, 0x00FF);

    _HAL_DIVP_W2B_MSK(pstCmdq, 0x244A08,
                      u16ArgbMd | u16HMir | u16VMir | u16YCSwap | u16UVSwap | u16422to420 | u16422pack | u16Yuv444Md
                          | 0x0004,
                      0x738F);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x244A0C, u1632bMd | u16YGLoc | u16UBLoc | u16VRLoc, 0xBFFF);

    _HAL_DIVP_W2B_MSK(pstCmdq, 0x242204, u16Y2R, 0x0020);

    _HAL_DIVP_W2B_MSK(pstCmdq, 0x244AC0, u16LnOftY, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x244AC4, u16LnOftC, 0xFFFF);
}

static inline void _HAL_DIVP_Trigger(HAL_DIVP_InstInfo_t *pDivpInst)
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdq = pDivpInst->pstCmdq;

    CamOsGetMonotonicTime(&_gTime);
    DIVP_DBG(DIVP_DBG_LV_REG, "// [%d]%s\n", _gTime.nNanoSec, __FUNCTION__);

    if (pDivpInst->stRot.bEn)
    {
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C00, 0x0001, 0x0001);
    }
    else if (pDivpInst->eInputSrc == E_HAL_DIVP_INPUT_SRC_SCL || pDivpInst->eInputSrc == E_HAL_DIVP_INPUT_SRC_SCL_RDMA
             || pDivpInst->eInputSrc == E_HAL_DIVP_INPUT_SRC_SCL_VIF)
    {
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244A04, 0x0001, 0x0001);
    }
    else if (pDivpInst->eInputSrc == E_HAL_DIVP_INPUT_SRC_DRAM)
    {
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x244A04, 0x0001, 0x0001);
        _HAL_DIVP_W2B_MSK(pstCmdq, 0x24204C, 0x0001, 0x0001);
    }
}

static inline void _HAL_DIVP_EnableFrameDoneIsr(HAL_DIVP_InstInfo_t *pDivpInst)
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdq = pDivpInst->pstCmdq;
    MS_U16 u16ChkMsk = 0;
    MS_U16 u16RotMsk = 0xFFFF;
    MS_U16 u16IrqMsk0 = 0xFFFF;
    MS_U16 u16IrqMsk1 = 0xFFFF;
    MS_U16 u16IrqMsk2 = 0xFFFF;
    MS_U16 u16CmdqIrqMsk = 0xFFFF;

    DIVP_DBG_FUNC();
    if (pDivpInst->bIrqEn)
    {
        if (pDivpInst->stRot.bEn)
        {
            u16ChkMsk = 0x2000;
            u16RotMsk = 0xFFEF;
            u16IrqMsk0 = 0xFFFF;
            u16IrqMsk1 = 0xFFFF;
            u16IrqMsk2 = 0x7FFF;
            u16CmdqIrqMsk = 0x7FFF;
        }
        else if (pDivpInst->eInputSrc == E_HAL_DIVP_INPUT_SRC_SCL
                 || pDivpInst->eInputSrc == E_HAL_DIVP_INPUT_SRC_SCL_RDMA
                 || pDivpInst->eInputSrc == E_HAL_DIVP_INPUT_SRC_SCL_VIF)
        {
            u16ChkMsk = 0x2000;
            u16RotMsk = 0xFFFF;
            u16IrqMsk0 = 0xEFFF;
            u16IrqMsk1 = 0xFFFF;
            u16IrqMsk2 = 0xFFFF;
            u16CmdqIrqMsk = 0xF7FF;
        }
        else if (pDivpInst->eInputSrc == E_HAL_DIVP_INPUT_SRC_DRAM)
        {
            u16ChkMsk = 0x6000;
            u16RotMsk = 0xFFFF;
            u16IrqMsk0 = 0xEFFF;
            u16IrqMsk1 = 0xFFFF;
            u16IrqMsk2 = 0xFFFF;
            u16CmdqIrqMsk = 0xF7FF;
        }
    }

    _HAL_DIVP_W2B_MSK(pstCmdq, 0x24200C, u16ChkMsk, 0xFF00);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x244C78, u16RotMsk, 0x0030);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x2421C0, u16IrqMsk0, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x2421C4, u16IrqMsk1, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x2421C8, u16IrqMsk2, 0xFFFF);
    _HAL_DIVP_W2B_MSK(pstCmdq, 0x2420B0, u16CmdqIrqMsk, 0xFFFF);
}

static inline void _HAL_DIVP_SetY2RParams(void)
{
    DIVP_DBG_FUNC();
    _HAL_DIVP_W2B_MSK(NULL, 0x242754, 0x01C2, 0xFFFF);
    _HAL_DIVP_W2B_MSK(NULL, 0x242758, 0x1E87, 0xFFFF);
    _HAL_DIVP_W2B_MSK(NULL, 0x24275C, 0x1FB7, 0xFFFF);
    _HAL_DIVP_W2B_MSK(NULL, 0x242760, 0x0107, 0xFFFF);
    _HAL_DIVP_W2B_MSK(NULL, 0x242764, 0x0204, 0xFFFF);
    _HAL_DIVP_W2B_MSK(NULL, 0x242768, 0x0064, 0xFFFF);
    _HAL_DIVP_W2B_MSK(NULL, 0x24276C, 0x1F68, 0xFFFF);
    _HAL_DIVP_W2B_MSK(NULL, 0x242770, 0x1ED6, 0xFFFF);
    _HAL_DIVP_W2B_MSK(NULL, 0x242774, 0x01C2, 0xFFFF);

    _HAL_DIVP_W2B_MSK(NULL, 0x242208, 0x1080, 0xFFFF);
    _HAL_DIVP_W2B_MSK(NULL, 0x24220C, 0x8080, 0xFFFF);
    _HAL_DIVP_W2B_MSK(NULL, 0x242210, 0x0CC4, 0xFFFF);
    _HAL_DIVP_W2B_MSK(NULL, 0x242214, 0x0950, 0xFFFF);
    _HAL_DIVP_W2B_MSK(NULL, 0x242218, 0x3FFC, 0xFFFF);
    _HAL_DIVP_W2B_MSK(NULL, 0x24221C, 0x397E, 0xFFFF);
    _HAL_DIVP_W2B_MSK(NULL, 0x242220, 0x0950, 0xFFFF);
    _HAL_DIVP_W2B_MSK(NULL, 0x242224, 0x3CDE, 0xFFFF);
    _HAL_DIVP_W2B_MSK(NULL, 0x242228, 0x3FFE, 0xFFFF);
    _HAL_DIVP_W2B_MSK(NULL, 0x24222C, 0x0950, 0xFFFF);
    _HAL_DIVP_W2B_MSK(NULL, 0x242230, 0x1024, 0xFFFF);
}

static inline void _HAL_DIVP_SetHvspSram(HAL_DIVP_HvspSram_t *pstHvspSram)
{
    MS_U16 u16Addr, u16Val, u16Cnt;
    MS_U16 u16Shift = (pstHvspSram->eType == E_HAL_DIVP_HVSP_SRAM_TYPE_H) ? 0x40 : 0;
    MS_U16 u16En = 0x0301;
    MS_U32 u32RegLog = gDivpDbgLvl & DIVP_DBG_LV_REG;
    MS_U8 *pTbl = pstHvspSram->pu8SramTbl;

    DIVP_DBG_FUNC();
    gDivpDbgLvl &= ~DIVP_DBG_LV_REG;

    for (u16Cnt = 0; u16Cnt < DIVP_SRAM_ENTRY; u16Cnt++)
    {
        _HAL_DIVP_W2B_MSK(NULL, 0x243F04, 0x0001, 0x0001);
        u16Addr = u16Cnt + u16Shift;
        _HAL_DIVP_W2B_MSK(NULL, 0x243F08, u16Addr, 0x00FF);

        u16Val = pTbl[0] | (pTbl[1] << 8);
        _HAL_DIVP_W2B_MSK(NULL, 0x243F0C, u16Val, 0xFFFF);
        DIVP_DBG(DIVP_DBG_LV_MSG, "[%sSP] Val12:%hx\n",
                 (pstHvspSram->eType == E_HAL_DIVP_HVSP_SRAM_TYPE_V) ? "V" : "H", u16Val);

        u16Val = pTbl[2] | (pTbl[3] << 8);
        _HAL_DIVP_W2B_MSK(NULL, 0x243F0E, u16Val, 0xFFFF);
        DIVP_DBG(DIVP_DBG_LV_MSG, "[%sSP] Val34:%hx\n",
                 (pstHvspSram->eType == E_HAL_DIVP_HVSP_SRAM_TYPE_V) ? "V" : "H", u16Val);

        u16Val = pTbl[4];
        _HAL_DIVP_W2B_MSK(NULL, 0x243F10, u16Val, 0x00FF);
        DIVP_DBG(DIVP_DBG_LV_MSG, "[%sSP] Val5:%hx\n",
                 (pstHvspSram->eType == E_HAL_DIVP_HVSP_SRAM_TYPE_V) ? "V" : "H", u16Val);

        _HAL_DIVP_W2B_MSK(NULL, 0x243F04, u16En, u16En);
        _HAL_DIVP_W2B_MSK(NULL, 0x243F04, 0x0000, 0x0001);

        pTbl += DIVP_SRAM_ENTRY_LEN;
    }

    gDivpDbgLvl |= u32RegLog;
}

MS_BOOL HAL_DIVP_CheckDevId(HAL_DIVP_DevId_e eDevId)
{
    return (eDevId < E_HAL_DIVP_Dev2) ? TRUE : FALSE;
}

MS_BOOL HAL_DIVP_Init(void)
{
    HAL_DIVP_InstInfo_t stDivpInst = {0};

    DIVP_DBG_FUNC();

    _HAL_DIVP_W2B_MSK(NULL, 0x244A04, 0x000E, 0x801E);

    _HAL_DIVP_W2B_MSK(NULL, 0x243208, 0x0001, 0x0001);

    _HAL_DIVP_W2B_MSK(NULL, 0x244C00, 0x0100, 0x0100);

    _HAL_DIVP_W2B_MSK(NULL, 0x242608, 0x8000, 0x8000);

    _HAL_DIVP_W2B_MSK(NULL, 0x2426C8, 0x0001, 0x0001);
    _HAL_DIVP_W2B_MSK(NULL, 0x244AC8, 0x0001, 0x0001);

    stDivpInst.eInputSrc = E_HAL_DIVP_INPUT_SRC_SCL;
    _HAL_DIVP_SetInputSrc(&stDivpInst);

    _HAL_DIVP_SetY2RParams();

    return TRUE;
}

MS_BOOL HAL_DIVP_DeInit(void)
{
    DIVP_DBG_FUNC();
    _HAL_DIVP_W2B_MSK(NULL, 0x244A04, 0x000E, 0x801E);
    _HAL_DIVP_W2B_MSK(NULL, 0x243208, 0x0001, 0x0001);

    return TRUE;
}

MS_BOOL HAL_DIVP_CheckLimitation(HAL_DIVP_InstInfo_t *pDivpInst)
{
    if (!_HAL_DIVP_CheckInputSrc(pDivpInst))
        return FALSE;
    if (!_HAL_DIVP_CheckAddr(pDivpInst))
        return FALSE;
    if (!_HAL_DIVP_CheckSize(pDivpInst))
        return FALSE;
    if (!_HAL_DIVP_CheckCrop(pDivpInst))
        return FALSE;
    if (!_HAL_DIVP_CheckFmt(pDivpInst))
        return FALSE;
    if (!_HAL_DIVP_CheckAlign(pDivpInst))
        return FALSE;
    if (!_HAL_DIVP_CheckScaling(pDivpInst))
        return FALSE;
    if (!_HAL_DIVP_CheckRotate(pDivpInst))
        return FALSE;

    return TRUE;
}

MS_BOOL HAL_DIVP_Process(HAL_DIVP_InstInfo_t *pDivpInst)
{
    _HAL_DIVP_PreSetting(pDivpInst);
    _HAL_DIVP_EnableFrameDoneIsr(pDivpInst);
    _HAL_DIVP_SetInputSrc(pDivpInst);
    _HAL_DIVP_SetRotate(pDivpInst);
    _HAL_DIVP_SetRead(pDivpInst);
    _HAL_DIVP_SetCrop(pDivpInst);
    _HAL_DIVP_SetScaling(pDivpInst);
    _HAL_DIVP_SetWrite(pDivpInst);
    _HAL_DIVP_Trigger(pDivpInst);

    return TRUE;
}

MS_BOOL HAL_DIVP_CleanFrameDoneIsr(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    MS_U16 u16RotClr = 0x0300;
    MS_U16 u16IrqClr0 = 0x3000;
    MS_U16 u16IrqClr1 = 0x0000;
    MS_U16 u16IrqClr2 = 0x8000;
    MS_U16 u16CmdqIrqClr = 0x8880;

    CamOsGetMonotonicTime(&_gTime);
    DIVP_DBG(DIVP_DBG_LV_REG, "// [%d]%s\n", _gTime.nNanoSec, __FUNCTION__);
    if (pstCmdQInfo == NULL)
    {
        _HAL_DIVP_W2B_MSK(pstCmdQInfo, 0x244C78, u16RotClr, 0x0300);
        _HAL_DIVP_W2B_MSK(pstCmdQInfo, 0x242124, u16IrqClr0, 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdQInfo, 0x242128, u16IrqClr1, 0xFFFF);
        _HAL_DIVP_W2B_MSK(pstCmdQInfo, 0x24212C, u16IrqClr2, 0xFFFF);
    }
    else
    {
        _HAL_DIVP_W2B_MSK(pstCmdQInfo, 0x2420BC, u16CmdqIrqClr, 0xFFFF);
    }

    return TRUE;
}

MS_BOOL HAL_DIVP_HvspInit(void)
{
    HAL_DIVP_HvspSram_t stHvspSram;
    MS_U16 u16ClkGate;

    u16ClkGate = DIVP_RIU_R2B(0x243208);
    _HAL_DIVP_W2B_MSK(NULL, 0x243208, 0x0000, 0x0001);

    stHvspSram.u32SramId = 0;
    stHvspSram.pu8SramTbl = _gu8SramTbl[2];
    stHvspSram.eType = E_HAL_DIVP_HVSP_SRAM_TYPE_V;
    stHvspSram.eColor = E_HAL_DIVP_HVSP_SRAM_COLOR_Y;
    _HAL_DIVP_SetHvspSram(&stHvspSram);

    stHvspSram.u32SramId = 0;
    stHvspSram.pu8SramTbl = _gu8SramTbl[3];
    stHvspSram.eColor = E_HAL_DIVP_HVSP_SRAM_COLOR_Y;
    stHvspSram.eType = E_HAL_DIVP_HVSP_SRAM_TYPE_H;
    _HAL_DIVP_SetHvspSram(&stHvspSram);

    _HAL_DIVP_W2B_MSK(NULL, 0x243208, u16ClkGate & 0x0001, 0x0001);

    return TRUE;
}

MS_BOOL HAL_DIVP_ForceDipr(void)
{
    _HAL_DIVP_W2B_MSK(NULL, 0x242018, 0x0C00, 0x0C00);
    _HAL_DIVP_W2B_MSK(NULL, 0x242604, 0x8000, 0x8000);

    return TRUE;
}

MS_BOOL HAL_DIVP_ClockOn(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    _HAL_DIVP_W2B_MSK(pstCmdQInfo, 0x207190, 0x0000, 0x0001);

    return TRUE;
}

MS_BOOL HAL_DIVP_ClockOff(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    _HAL_DIVP_W2B_MSK(pstCmdQInfo, 0x207190, 0x0001, 0x0001);

    return TRUE;
}
