#include "../../../hal/common/inc/hal_scl_common_all.h"
#include "../../../hal/mercury6/scl/inc/hal_scl_capability.h"
#include "../inc/linux/drv_scl_os.h"
#include "../inc/scl_dbg.h"
#include "../../../../../include/vpe/mhal_vpe.h"
#include "../../../hal/common/inc/hal_scl_enum.h"
#include "../../../hal/mercury6/scl/inc/hal_scl_st.h"
#include "../inc/drv_scl_irq_st.h"
#include "cam_os_wrapper.h"
#include "../../../hal/mercury6/scl/inc/hal_scl_irq.h"
#include "../../../hal/common/inc/hal_scl_debug.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define DRV_SCL_IRQ_MSG_PREFIX "[%s] [%s @ %d] "

#define DRV_SCL_IRQ_ERR(line, fmt, args...) \
    CamOsPrintf(KERN_WARNING "\033[1;31m" DRV_SCL_IRQ_MSG_PREFIX fmt "\033[m", "DRV_SCL_IRQ", __FUNCTION__, line, ##args)

#define DRV_SCL_IRQ_INFO(line, fmt, args...) \
    CamOsPrintf(KERN_DEBUG DRV_SCL_IRQ_MSG_PREFIX fmt, "DRV_SCL_IRQ", __FUNCTION__, line, ##args)

#define DRV_SCL_IRQ_DBG(mask, line, fmt, args...)                                                          \
    do                                                                                                     \
    {                                                                                                      \
        if (gbDbgMessageLv[5] & (mask))                                                                    \
        {                                                                                                  \
            if (gbDbgMessageLv[6])                                                                         \
            {                                                                                              \
                CamOsPrintf(KERN_WARNING DRV_SCL_IRQ_MSG_PREFIX fmt, "DRV_SCL_IRQ", __FUNCTION__, line, ##args); \
            }                                                                                              \
            else                                                                                           \
            {                                                                                              \
                CamOsPrintf(KERN_DEBUG DRV_SCL_IRQ_MSG_PREFIX fmt, "DRV_SCL_IRQ", __FUNCTION__, line, ##args); \
            }                                                                                              \
        }                                                                                                  \
    } while (0)

#define DRV_SCL_IRQ_DBG_LV_ISR      0x82
#define DRV_SCL_IRQ_DBG_LV_ISR_PORT 0x80

#define DRV_SCL_IRQ_GET_TOP_TYPE(enIsrType)                                                          \
    (((enIsrType) == E_HAL_SCL_IRQ_RT)    ? E_HAL_SCLIRQ_SCTOP_0                                     \
     : ((enIsrType) == E_HAL_SCL_IRQ_VIF) ? E_HAL_SCLIRQ_SCTOP_1                                     \
     : ((enIsrType) == E_HAL_SCL_IRQ_M2M) ? E_HAL_SCLIRQ_SCTOP_2                                     \
     : ((enIsrType) == E_HAL_SCL_IRQ_DIP || (enIsrType) == E_HAL_SCL_IRQ_ROT) ? E_HAL_SCLIRQ_SCTOP_3 \
                                                                              : E_HAL_SCLIRQ_SCTOP_NUM)

#define DRV_SCL_IRQ_REG_CMDQ_IDLE(enIsrType)                                                \
    (((enIsrType) == E_HAL_SCL_IRQ_RT)    ? 0x121AB0                                        \
     : ((enIsrType) == E_HAL_SCL_IRQ_VIF) ? 0x121DB0                                        \
     : ((enIsrType) == E_HAL_SCL_IRQ_M2M) ? 0x1214C2                                        \
     : ((enIsrType) == E_HAL_SCL_IRQ_DIP || (enIsrType) == E_HAL_SCL_IRQ_ROT) ? 0x122480 : 0)

#define DRV_SCL_IRQ_REG_SW_IDLE(enIsrType)    (((enIsrType) == E_HAL_SCL_IRQ_VIF) ? 0x121DB2 : 0x121AB2)
#define DRV_SCL_IRQ_REG_CMDQ_FLAG(enIsrType)  (((enIsrType) == E_HAL_SCL_IRQ_VIF) ? 0x12104E : 0x121046)
#define DRV_SCL_IRQ_REG_PROC_CNT(enIsrType)   (((enIsrType) == E_HAL_SCL_IRQ_VIF) ? 0x122080 : 0x121CB0)
#define DRV_SCL_IRQ_REG_PORT_DONE(enIsrType)  (((enIsrType) == E_HAL_SCL_IRQ_RT) ? 0x121BB0 : 0x121BB4)

#define DRV_SCL_IRQ_ALL_INT 0xFFFFFFFFFFFFULL
#define DRV_SCL_IRQ_ALL_CMDQ_INT 0xFFFF

static inline unsigned char _DrvSclIrqQueryInfo(HalQueryIrqConfig_t *pstQ, HalSclIrqQueryType_e enType, long long unsigned int *pu64Ans);
static unsigned char _DrvSclIrqQueryPortActInfo(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId);
static inline unsigned char _DrvSclIrqQueryPortDoneInfo(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId);
static long long unsigned int _DrvSclIrqQueryPortYBufInfo(HalVpeDmaPort_e enPortId);
static inline long long unsigned int _DrvSclIrqQueryPortCBufInfo(HalVpeDmaPort_e enPortId);
short unsigned int _DrvSclIrqQueryWaitFence(HalSclIrqEnableType_e enIsrType);
static short unsigned int _DrvSclIrqQueryProcessFence(HalSclIrqEnableType_e enIsrType);
static inline void _DrvSclIrqSetHwStatusIntsByPort(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId);
static void _DrvSclIrqSetFpsStatusIntsByPort(DrvSclIrqFpsStatistic_t *pstFpsCfg, long long unsigned int u64Time, HalVpeDmaPort_e enPortId);
static inline void _DrvSclIrqSetHwStatusInts(HalSclIrqEnableType_e enIsrType, long long unsigned int u64Time);
static void _DrvSclIrqUpdateProcessTimeHist(HalSclIrqEnableType_e enIsrType, unsigned int u32Time, unsigned char bDone);
static inline unsigned char _DrvSclIrqInterruptEnable(HalSclIrqScTopType_e enType, long long unsigned int u64IRQ);
static inline unsigned char _DrvSclIrqInterruptDisable(HalSclIrqScTopType_e enType, long long unsigned int u64IRQ);
static inline unsigned char _DrvSclIrqCmdqDisable(HalSclIrqCMDQType_e enType, short unsigned int u16IRQ);
unsigned char DrvSclIrqEnableIrq(HalSclIrqEnableType_e enIsrType);
void DrvSclIrqDisableIrq(HalSclIrqEnableType_e enIsrType);
inline void DrvSclIrqSetSclIsrOpenMode(HalSclIrqEnableType_e enIsrType, HalSclIrqEnableMode_e enIsrEnMode);
HalSclIrqEnableMode_e DrvSclIrqGetSclIsrOpenMode(HalSclIrqEnableType_e enIsrType);
unsigned char DrvSclIrqGetIsBlankingRegion(HalSclIrqEnableType_e enIsrType);
void DrvSclIrqSetCMDQIdle(HalSclIrqEnableType_e enIsrType, unsigned char bIdle);
unsigned char DrvSclIrqGetIsCMDQIdle(HalSclIrqEnableType_e enIsrType);
unsigned char DrvSclIrqInitVariable(void);
DrvSclIrqScIntsType_e DrvSclIrqIsrHandler(HalSclIrqEnableType_e enIsrType, long long unsigned int u64Time);
unsigned char DrvSclIrqGetActiveBuf(HalVpeDmaPort_e enPortId, long long unsigned int *pu64PhyAddr);
unsigned char DrvSclIrqGetPortActive(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId);
HalSclIrqEnableType_e DrvSclIrqGetIsrType(HalVpeDmaPort_e enPortId);
void DrvSclIrqGetFps(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId, unsigned char bHW, unsigned int *pu32Fps, unsigned int *pu32FpsFloat);
unsigned int DrvSclIrqGetProcessHist(HalSclIrqEnableType_e enIsrType, DrvSclIrqProcessHistType_e enHistType);
unsigned int DrvSclIrqGetProcessDiffDoneHist(HalSclIrqEnableType_e enIsrType, DrvSclIrqProcessHistType_e enHistType);
void DrvSclIrqResetSclHistInts(void);
inline void DrvSclIrqSetSclInts(HalSclIrqEnableType_e enIsrType, DrvSclIrqScIntsType_e enDrvIrqIntsType, long long unsigned int u64Time);
DrvSclIrqStatistic_t *DrvSclIrqGetSclInts(HalSclIrqEnableType_e enIsrType);
unsigned char DrvSclIrqInit(void);
unsigned char DrvSclIrqExit(void);

HalSclIrqEnableMode_e _geIrqEnableMode[5];

HalSclIrqEnableType_e _geIrqEnableTop[4];

static int _SCLIRQ_Mutex = -1;

long long unsigned int gu64ActTime[5][4];

unsigned int gu32ProcessDiffTime[5][11];

unsigned int gu32ProcessDiffDoneTime[5][11];

DrvSclIrqStatistic_t gstSCInts[5];

DrvSclIrqFpsStatistic_t gstHwFps[5];

DrvSclIrqFpsStatistic_t gstProcessFps[5];

static inline unsigned char _DrvSclIrqQueryInfo(HalQueryIrqConfig_t *pstQ, HalSclIrqQueryType_e enType, long long unsigned int *pu64Ans)
{
    unsigned char bQueryRet = TRUE;

    if (pstQ && pu64Ans)
    {
        pstQ->enType = enType;
        bQueryRet = HalSclIrqQueryInfo(NULL, pstQ);
        *pu64Ans = pstQ->u64QueryAns;
    }
    return bQueryRet;
}

static unsigned char _DrvSclIrqQueryPortActInfo(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId)
{
    long long unsigned int u64Act = 0;
    unsigned char bQueryRet;
    HalQueryIrqConfig_t stQ;

    stQ.enIsrType = enIsrType;
    stQ.enPortId = enPortId;
    bQueryRet = _DrvSclIrqQueryInfo(&stQ, E_HAL_SCLIRQ_QUERY_PORT_ACT, &u64Act);
    return (bQueryRet == 0 && u64Act) ? TRUE : FALSE;
}

static inline unsigned char _DrvSclIrqQueryPortDoneInfo(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId)
{
    long long unsigned int u64Done = 0;
    unsigned char bQueryRet;
    HalQueryIrqConfig_t stQ;

    stQ.enIsrType = enIsrType;
    stQ.enPortId = enPortId;
    bQueryRet = _DrvSclIrqQueryInfo(&stQ, E_HAL_SCLIRQ_QUERY_PORT_DONE, &u64Done);
    return (bQueryRet == 0 && u64Done) ? TRUE : FALSE;
}

static long long unsigned int _DrvSclIrqQueryPortYBufInfo(HalVpeDmaPort_e enPortId)
{
    long long unsigned int u64YBuf = 0;
    unsigned char bQueryRet;
    HalQueryIrqConfig_t stQ;

    stQ.enIsrType = E_HAL_SCL_IRQ_TYPE;
    stQ.enPortId = enPortId;
    bQueryRet = _DrvSclIrqQueryInfo(&stQ, E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_Y, &u64YBuf);
    return (bQueryRet == 0) ? u64YBuf : 0;
}

static inline long long unsigned int _DrvSclIrqQueryPortCBufInfo(HalVpeDmaPort_e enPortId)
{
    long long unsigned int u64CBuf = 0;
    unsigned char bQueryRet;
    HalQueryIrqConfig_t stQ;

    stQ.enIsrType = E_HAL_SCL_IRQ_TYPE;
    stQ.enPortId = enPortId;
    bQueryRet = _DrvSclIrqQueryInfo(&stQ, E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_C, &u64CBuf);
    return (bQueryRet == 0) ? u64CBuf : 0;
}

short unsigned int _DrvSclIrqQueryWaitFence(HalSclIrqEnableType_e enIsrType)
{
    long long unsigned int u64WaitFence = 0;
    unsigned char bQueryRet;
    HalQueryIrqConfig_t stQ;

    stQ.enIsrType = enIsrType;
    stQ.enPortId = E_HAL_SCL_OUTPUT_PORT0;
    bQueryRet = _DrvSclIrqQueryInfo(&stQ, E_HAL_SCLIRQ_QUERY_WAIT_FENCE, &u64WaitFence);
    return (bQueryRet == 0) ? (short unsigned int)u64WaitFence : 0;
}

static short unsigned int _DrvSclIrqQueryProcessFence(HalSclIrqEnableType_e enIsrType)
{
    long long unsigned int u64ProcFence = 0;
    unsigned char bQueryRet;
    HalQueryIrqConfig_t stQ;

    stQ.enIsrType = enIsrType;
    stQ.enPortId = E_HAL_SCL_OUTPUT_PORT0;
    bQueryRet = _DrvSclIrqQueryInfo(&stQ, E_HAL_SCLIRQ_QUERY_PROC_FENCE, &u64ProcFence);
    return (bQueryRet == 0) ? (short unsigned int)u64ProcFence : 0;
}

static inline void _DrvSclIrqSetHwStatusIntsByPort(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId)
{
    unsigned int u32Reg;

    gstSCInts[enIsrType].u32QueueRCnt[enPortId]++;
    gstSCInts[enIsrType].u32PortDoneCount[enPortId]++;
    gstSCInts[enIsrType].u8Act[enPortId] = 0;
    u32Reg = DRV_SCL_IRQ_REG_PORT_DONE(enIsrType);
    HalSclIrqSetReg(u32Reg, 0, 1 << enPortId);
}

static void _DrvSclIrqSetFpsStatusIntsByPort(DrvSclIrqFpsStatistic_t *pstFpsCfg, long long unsigned int u64Time, HalVpeDmaPort_e enPortId)
{
    unsigned int u32Temp;

    if (pstFpsCfg)
    {
        pstFpsCfg->u32DoneCount[enPortId]++;
        if (pstFpsCfg->u32DoneCount[enPortId] >= 1000)
        {
            u32Temp = ((unsigned int)u64Time - pstFpsCfg->u32OriTime[enPortId]) / pstFpsCfg->u32DoneCount[enPortId];
            pstFpsCfg->u32DoneCount[enPortId] = 0;
            if (u32Temp)
            {
                pstFpsCfg->u32Fps[enPortId] = 10000000 / u32Temp;
            }
            pstFpsCfg->u32OriTime[enPortId] = (unsigned int)u64Time;
        }
    }
}

static inline void _DrvSclIrqSetHwStatusInts(HalSclIrqEnableType_e enIsrType, long long unsigned int u64Time)
{
    HalVpeDmaPort_e enPortId;

    for (enPortId = E_HAL_SCL_OUTPUT_PORT0; enPortId < E_HAL_SCL_OUTPUT_PORT_NUM; enPortId++)
    {
        if (_DrvSclIrqQueryPortDoneInfo(enIsrType, enPortId))
        {
            _DrvSclIrqSetHwStatusIntsByPort(enIsrType, enPortId);
            _DrvSclIrqSetFpsStatusIntsByPort(&gstHwFps[enIsrType], u64Time, enPortId);
        }
        gstSCInts[enIsrType].u32ActiveAddr[enPortId] = (unsigned int)_DrvSclIrqQueryPortYBufInfo(enPortId);
    }
    if (enIsrType == E_HAL_SCL_IRQ_RT || enIsrType == E_HAL_SCL_IRQ_VIF)
    {
        gstSCInts[enIsrType].u16ProcessFence = _DrvSclIrqQueryProcessFence(enIsrType);
    }
}

static void _DrvSclIrqUpdateProcessTimeHist(HalSclIrqEnableType_e enIsrType, unsigned int u32Time, unsigned char bDone)
{
    unsigned int u32TimeRegion;
    unsigned int *pu32ProcessDiffTime;
    DrvSclIrqProcessHistType_e enHistType;

    pu32ProcessDiffTime = bDone ? gu32ProcessDiffDoneTime[enIsrType] : gu32ProcessDiffTime[enIsrType];
    for (enHistType = E_DRV_SCLIRQ_Process_Hist_10; enHistType < E_DRV_SCLIRQ_Process_Hist_100UP; enHistType++)
    {
        u32TimeRegion = (enHistType + 1) * 10000;
        if (u32Time < u32TimeRegion)
        {
            pu32ProcessDiffTime[enHistType]++;
            return;
        }
    }
    pu32ProcessDiffTime[E_DRV_SCLIRQ_Process_Hist_100UP]++;
}

static inline unsigned char _DrvSclIrqInterruptEnable(HalSclIrqScTopType_e enType, long long unsigned int u64IRQ)
{
    unsigned char bRet = TRUE;

    if (u64IRQ)
    {
        HalSclIrqSetMask(enType, u64IRQ, FALSE);
        HalSclIrqSetClear(enType, u64IRQ, FALSE);
    }
    return bRet;
}

static inline unsigned char _DrvSclIrqInterruptDisable(HalSclIrqScTopType_e enType, long long unsigned int u64IRQ)
{
    unsigned char bRet = TRUE;

    if (u64IRQ)
    {
        HalSclIrqSetMask(enType, u64IRQ, TRUE);
        HalSclIrqSetClear(enType, u64IRQ, TRUE);
        HalSclIrqSetClear(enType, u64IRQ, FALSE);
    }
    return bRet;
}

static inline unsigned char _DrvSclIrqCmdqDisable(HalSclIrqCMDQType_e enType, short unsigned int u16IRQ)
{
    unsigned char bRet = TRUE;

    if (u16IRQ)
    {
        HalSclIrqCmdqSetMask(enType, u16IRQ, TRUE);
        HalSclIrqCmdqSetClear(enType, u16IRQ, TRUE);
        HalSclIrqCmdqSetClear(enType, u16IRQ, FALSE);
    }
    return bRet;
}

unsigned char DrvSclIrqEnableIrq(HalSclIrqEnableType_e enIsrType)
{
    unsigned char bQueryRet;
    unsigned char u8IrqQueryType;
    long long unsigned int u64IRQEvent[7];
    HalSclIrqScTopType_e enIrqTopType;
    HalQueryIrqConfig_t stQ;

    if (enIsrType >= E_HAL_SCL_IRQ_TYPE)
    {
        return FALSE;
    }
    stQ.enIsrType = enIsrType;
    enIrqTopType = DRV_SCL_IRQ_GET_TOP_TYPE(enIsrType);
    if (enIrqTopType == E_HAL_SCLIRQ_SCTOP_NUM)
    {
        DRV_SCL_IRQ_ERR(601, "Isr :[%d] Irq Enable fail\n", enIsrType);
        return FALSE;
    }
    if (_geIrqEnableTop[enIrqTopType] & (1 << enIsrType))
    {
        DRV_SCL_IRQ_ERR(610, "Isr :[%d] Irq Enable fail: already enable this irq type in top%d\n", enIsrType, enIrqTopType);
        return FALSE;
    }
    _geIrqEnableTop[enIrqTopType] |= (1 << enIsrType);
    for (u8IrqQueryType = E_HAL_SCLIRQ_QUERY_VSYNC; u8IrqQueryType < E_HAL_SCLIRQ_QUERY_OTHERS; u8IrqQueryType++)
    {
        bQueryRet = _DrvSclIrqQueryInfo(&stQ, u8IrqQueryType, &u64IRQEvent[u8IrqQueryType]);
        if (bQueryRet == 0)
        {
            if ((_geIrqEnableMode[enIsrType] & E_HAL_SCL_IRQ_MULTIINT_MODE) || u8IrqQueryType == E_HAL_SCLIRQ_QUERY_DONE)
            {
                _DrvSclIrqInterruptEnable(enIrqTopType, u64IRQEvent[u8IrqQueryType]);
            }
            else
            {
                _DrvSclIrqInterruptDisable(enIrqTopType, u64IRQEvent[u8IrqQueryType]);
            }
        }
        else
        {
            DRV_SCL_IRQ_INFO(626, "Isr [%d] Query [%d] Ret Wrong [%d]\n", stQ.enIsrType, stQ.enType, bQueryRet);
        }
    }
    bQueryRet = _DrvSclIrqQueryInfo(&stQ, E_HAL_SCLIRQ_QUERY_OTHERS, &u64IRQEvent[E_HAL_SCLIRQ_QUERY_OTHERS]);
    if (bQueryRet == 0)
    {
        HalSclIrqOnOffOthers(enIrqTopType, TRUE);
    }
    return TRUE;
}

void DrvSclIrqDisableIrq(HalSclIrqEnableType_e enIsrType)
{
    unsigned char bQueryRet;
    unsigned char u8IrqQueryType;
    long long unsigned int u64IRQEvent[7];
    HalSclIrqScTopType_e enIrqTopType;
    HalQueryIrqConfig_t stQ;

    if (enIsrType >= E_HAL_SCL_IRQ_TYPE)
    {
        return;
    }
    stQ.enIsrType = enIsrType;
    enIrqTopType = DRV_SCL_IRQ_GET_TOP_TYPE(enIsrType);
    if (enIrqTopType == E_HAL_SCLIRQ_SCTOP_NUM)
    {
        DRV_SCL_IRQ_ERR(657, "Isr :[%d] Irq disable fail\n", enIsrType);
        return;
    }
    if (_geIrqEnableTop[enIrqTopType] & (1 << enIsrType))
    {
        _geIrqEnableTop[enIrqTopType] &= ~(1 << enIsrType);
    }
    else
    {
        DRV_SCL_IRQ_INFO(666, "Isr :[%d] Irq Disable fail:not enable\n", enIsrType);
        return;
    }
    for (u8IrqQueryType = E_HAL_SCLIRQ_QUERY_VSYNC; u8IrqQueryType < E_HAL_SCLIRQ_QUERY_OTHERS; u8IrqQueryType++)
    {
        bQueryRet = _DrvSclIrqQueryInfo(&stQ, u8IrqQueryType, &u64IRQEvent[u8IrqQueryType]);
        if (bQueryRet == 0)
        {
            _DrvSclIrqInterruptDisable(enIrqTopType, u64IRQEvent[u8IrqQueryType]);
        }
        else
        {
            DRV_SCL_IRQ_INFO(679, "Isr [%d] Query [%d] Ret Wrong [%d]\n", stQ.enIsrType, stQ.enType, bQueryRet);
        }
    }
    bQueryRet = _DrvSclIrqQueryInfo(&stQ, E_HAL_SCLIRQ_QUERY_OTHERS, &u64IRQEvent[E_HAL_SCLIRQ_QUERY_OTHERS]);
    if (bQueryRet == 0)
    {
        HalSclIrqOnOffOthers(enIrqTopType, FALSE);
    }
}

inline void DrvSclIrqSetSclIsrOpenMode(HalSclIrqEnableType_e enIsrType, HalSclIrqEnableMode_e enIsrEnMode)
{
    if (enIsrType < E_HAL_SCL_IRQ_TYPE)
    {
        _geIrqEnableMode[enIsrType] = enIsrEnMode;
    }
}

HalSclIrqEnableMode_e DrvSclIrqGetSclIsrOpenMode(HalSclIrqEnableType_e enIsrType)
{
    if (enIsrType >= E_HAL_SCL_IRQ_TYPE)
    {
        return 0;
    }
    return _geIrqEnableMode[enIsrType];
}

unsigned char DrvSclIrqGetIsBlankingRegion(HalSclIrqEnableType_e enIsrType)
{
    unsigned char bRet;
    unsigned int u32Reg;

    if (enIsrType >= E_HAL_SCL_IRQ_TYPE)
    {
        return FALSE;
    }
    if (_geIrqEnableMode[enIsrType] & E_HAL_SCL_IRQ_MULTIINT_MODE)
    {
        u32Reg = DRV_SCL_IRQ_REG_SW_IDLE(enIsrType);
        bRet = (HalSclIrqGetRegVal(u32Reg) & 0x2) ? TRUE : FALSE;
    }
    else
    {
        bRet = TRUE;
    }
    return bRet;
}

void DrvSclIrqSetCMDQIdle(HalSclIrqEnableType_e enIsrType, unsigned char bIdle)
{
    unsigned int u32Reg;

    u32Reg = DRV_SCL_IRQ_REG_CMDQ_IDLE(enIsrType);
    if (u32Reg)
    {
        HalSclIrqSetReg(u32Reg, bIdle ? 1 : 0, 0x1);
    }
}

unsigned char DrvSclIrqGetIsCMDQIdle(HalSclIrqEnableType_e enIsrType)
{
    short unsigned int u16ProcessFence;
    unsigned char bRet = FALSE;

    if (HalSclIrqGetRegVal(DRV_SCL_IRQ_REG_CMDQ_IDLE(enIsrType)) & 0x1)
    {
        if (HalSclIrqGetRegVal(DRV_SCL_IRQ_REG_CMDQ_IDLE(enIsrType)) & 0x1)
        {
            u16ProcessFence = _DrvSclIrqQueryProcessFence(enIsrType);
            if (gstSCInts[enIsrType].u16InProcessCnt == u16ProcessFence && (HalSclIrqGetRegVal(DRV_SCL_IRQ_REG_CMDQ_IDLE(enIsrType)) & 0x1))
            {
                bRet = TRUE;
                DRV_SCL_IRQ_DBG(DRV_SCL_IRQ_DBG_LV_ISR_PORT, 755, "CMDQ is idle, in process cnt [%hhx] time [%llu]\n",
                                gstSCInts[enIsrType].u16InProcessCnt, DrvSclOsGetSystemTimeStamp());
            }
        }
    }
    return bRet;
}

unsigned char DrvSclIrqInitVariable(void)
{
    DrvSclOsMemset(gstSCInts, 0, sizeof(gstSCInts));
    DrvSclOsMemset(gstHwFps, 0, sizeof(gstHwFps));
    DrvSclOsMemset(gstProcessFps, 0, sizeof(gstProcessFps));
    DrvSclOsMemset(gu64ActTime, 0, sizeof(gu64ActTime));
    DrvSclOsMemset(gu32ProcessDiffTime, 0, sizeof(gu32ProcessDiffTime));
    DrvSclOsMemset(gu32ProcessDiffDoneTime, 0, sizeof(gu32ProcessDiffDoneTime));
    HalSclIrqInit();
    return TRUE;
}

DrvSclIrqScIntsType_e DrvSclIrqIsrHandler(HalSclIrqEnableType_e enIsrType, long long unsigned int u64Time)
{
    DrvSclIrqScIntsType_e enRet = E_DRV_SCL_IRQ_NONE;
    DrvSclIrqScIntsType_e enDrvIrqIntType;
    unsigned char u8IrqQueryType;
    unsigned char bQueryRet;
    unsigned char bDvFlag = FALSE;
    long long unsigned int u64Flag = 0;
    long long unsigned int u64RealFlag;
    long long unsigned int u64IRQEnFlag = 0;
    long long unsigned int u64ClrFlag = 0;
    long long unsigned int u64OpenInt;
    long long unsigned int u64IRQEvent[7];
    HalSclIrqScTopType_e enIrqTopType;
    HalVpeDmaPort_e enPort;
    HalQueryIrqConfig_t stQ;
    HalExecIrqConfig_t stExec;

    if (enIsrType >= E_HAL_SCL_IRQ_TYPE)
    {
        return E_DRV_SCL_IRQ_NONE;
    }
    stQ.enIsrType = enIsrType;
    enIrqTopType = DRV_SCL_IRQ_GET_TOP_TYPE(enIsrType);
    if (enIrqTopType == E_HAL_SCLIRQ_SCTOP_NUM)
    {
        DRV_SCL_IRQ_ERR(810, "Isr :[%d] Irq Check fail\n", enIsrType);
        return E_DRV_SCL_IRQ_NONE;
    }
    for (u8IrqQueryType = E_HAL_SCLIRQ_QUERY_VSYNC; u8IrqQueryType < E_HAL_SCLIRQ_QUERY_OTHERS; u8IrqQueryType++)
    {
        bQueryRet = _DrvSclIrqQueryInfo(&stQ, u8IrqQueryType, &u64IRQEvent[u8IrqQueryType]);
        if (bQueryRet == 0)
        {
            u64IRQEnFlag |= u64IRQEvent[u8IrqQueryType];
        }
        else
        {
            DRV_SCL_IRQ_INFO(823, "Isr [%d] Query [%d] Ret Wrong [%d]\n", stQ.enIsrType, stQ.enType, bQueryRet);
        }
    }
    u64Flag = HalSclIrqGetFlag(enIrqTopType, u64IRQEnFlag);
    u64OpenInt = u64IRQEnFlag & ~HalSclIrqGetMask(enIrqTopType, u64IRQEnFlag);
    u64RealFlag = u64OpenInt & u64Flag;
    if ((_geIrqEnableMode[enIsrType] & (E_HAL_SCL_IRQ_REALTIME_MODE | E_HAL_SCL_IRQ_MULTIINT_MODE))
        == (E_HAL_SCL_IRQ_REALTIME_MODE | E_HAL_SCL_IRQ_MULTIINT_MODE))
    {
        bDvFlag = HalSclIrqIsDvFlag(enIsrType, u64Flag);
        HalSclIrqFlagCondition(enIsrType, &u64Flag);
    }
    for (u8IrqQueryType = E_HAL_SCLIRQ_QUERY_VSYNC; u8IrqQueryType < E_HAL_SCLIRQ_QUERY_OTHERS; u8IrqQueryType++)
    {
        if (u64Flag & u64IRQEvent[u8IrqQueryType])
        {
            enDrvIrqIntType = (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_VSYNC)           ? E_DRV_SCL_IRQ_VSYNC
                              : (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_DONE)          ? E_DRV_SCL_IRQ_SCDONE
                              : (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_VENCFRMST)     ? E_DRV_SCL_IRQ_VENCFRMST
                              : (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_MATCHLINE_0)   ? E_DRV_SCL_IRQ_MATCHLINE_0
                              : (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_MATCHLINE_1)   ? E_DRV_SCL_IRQ_MATCHLINE_1
                                                                                     : E_DRV_SCL_IRQ_MATCHLINE_2;
            DrvSclIrqSetSclInts(enIsrType, enDrvIrqIntType, u64Time);
            u64ClrFlag |= (u64IRQEvent[u8IrqQueryType] & u64Flag);
            if (u64RealFlag & u64IRQEvent[u8IrqQueryType])
            {
                enRet |= enDrvIrqIntType;
                stExec.enIsrType = enIsrType;
                stExec.u64Time = u64Time;
                stExec.enType = (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_VSYNC)           ? E_HAL_SCLIRQ_EXEC_VSYNC
                                : (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_DONE)          ? E_HAL_SCLIRQ_EXEC_DONE
                                : (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_VENCFRMST)     ? E_HAL_SCLIRQ_EXEC_VENST
                                : (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_MATCHLINE_0)   ? E_HAL_SCLIRQ_EXEC_MATCHLINE_0
                                : (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_MATCHLINE_1)   ? E_HAL_SCLIRQ_EXEC_MATCHLINE_1
                                                                                       : E_HAL_SCLIRQ_EXEC_MATCHLINE_2;
                HalSclIrqExecHandle(NULL, &stExec);
            }
        }
    }
    if (bDvFlag)
    {
        enRet |= E_DRV_SCL_IRQ_SCDONE;
    }
    HalSclIrqSetClear(enIrqTopType, u64ClrFlag, TRUE);
    bQueryRet = _DrvSclIrqQueryInfo(&stQ, E_HAL_SCLIRQ_QUERY_OTHERS, &u64IRQEvent[E_HAL_SCLIRQ_QUERY_OTHERS]);
    if (bQueryRet == 0)
    {
        HalSclIrqClearOthers(enIrqTopType, u64ClrFlag);
    }
    if (_geIrqEnableMode[enIsrType] & E_HAL_SCL_IRQ_REALTIME_MODE)
    {
        DRV_SCL_IRQ_DBG(DRV_SCL_IRQ_DBG_LV_ISR, 875,
                        "IsrType [%d] CmdqIdle [%hx] CmdqFlag [%hx] SwIdle [%hx] ProcActCnt [%hu] WaitCnt [%hu] ProcQueueCnt [%hu]\n",
                        enIsrType, HalSclIrqGetRegVal(DRV_SCL_IRQ_REG_CMDQ_IDLE(enIsrType)) & 0x1,
                        HalSclIrqGetRegVal(DRV_SCL_IRQ_REG_CMDQ_FLAG(enIsrType)),
                        HalSclIrqGetRegVal(DRV_SCL_IRQ_REG_SW_IDLE(enIsrType)) & 0x2, _DrvSclIrqQueryProcessFence(enIsrType),
                        _DrvSclIrqQueryWaitFence(enIsrType), HalSclIrqGetRegVal(DRV_SCL_IRQ_REG_PROC_CNT(enIsrType)));
    }
    else
    {
        DRV_SCL_IRQ_DBG(DRV_SCL_IRQ_DBG_LV_ISR, 890, "IsrType [%d] ProcActCnt [%hu] WaitCnt [%hu] \n", enIsrType,
                        _DrvSclIrqQueryProcessFence(enIsrType), _DrvSclIrqQueryWaitFence(enIsrType));
    }
    for (enPort = E_HAL_SCL_OUTPUT_PORT0; enPort < E_HAL_SCL_OUTPUT_PORT_NUM; enPort++)
    {
        DRV_SCL_IRQ_DBG(DRV_SCL_IRQ_DBG_LV_ISR_PORT, 902, "Port [%d] Act [%hhx] YAddr [%llx] CropV [%hu] CropH [%hu] DmaV [%hu]\n",
                        enPort, _DrvSclIrqQueryPortActInfo(enIsrType, enPort), _DrvSclIrqQueryPortYBufInfo(enPort),
                        HalSclDebugGetCropV(enPort), HalSclDebugGetCropH(enPort), HalSclDebugGetDmaV(enPort));
    }
    DRV_SCL_IRQ_DBG(DRV_SCL_IRQ_DBG_LV_ISR_PORT, 915, "Isr [%x] Top [%llx] Real [%llx] Flag [%llx] EnFlag[%llx] Ret [%d]\n",
                    enIsrType, enIrqTopType, u64RealFlag, u64Flag, u64OpenInt, enRet);
    return enRet;
}

unsigned char DrvSclIrqGetActiveBuf(HalVpeDmaPort_e enPortId, long long unsigned int *pu64PhyAddr)
{
    unsigned char bRet = FALSE;

    if (pu64PhyAddr)
    {
        pu64PhyAddr[0] = _DrvSclIrqQueryPortYBufInfo(enPortId);
        pu64PhyAddr[1] = _DrvSclIrqQueryPortCBufInfo(enPortId);
    }
    return bRet;
}

unsigned char DrvSclIrqGetPortActive(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId)
{
    unsigned char bRet;

    bRet = _DrvSclIrqQueryPortActInfo(enIsrType, enPortId) ? TRUE : FALSE;
    return bRet;
}

HalSclIrqEnableType_e DrvSclIrqGetIsrType(HalVpeDmaPort_e enPortId)
{
    HalSclIrqEnableType_e enType;
    HalSclIrqEnableMode_e enMode;

    enMode = (HalSclIrqEnableMode_e)((((enPortId == E_HAL_SCL_OUTPUT_PORT0) ? E_HAL_SCL_IRQ_MATCHLINE_PORT0 : 0)
                                      | ((enPortId == E_HAL_SCL_OUTPUT_PORT1) ? E_HAL_SCL_IRQ_MATCHLINE_PORT1 : 0)
                                      | ((enPortId == E_HAL_SCL_OUTPUT_PORT2) ? E_HAL_SCL_IRQ_MATCHLINE_PORT2 : 0)
                                      | ((enPortId == E_HAL_SCL_OUTPUT_PORT3) ? E_HAL_SCL_IRQ_MATCHLINE_PORT3 : 0)
                                      | ((enPortId == E_HAL_SCL_OUTPUT_PORT4) ? E_HAL_SCL_IRQ_MATCHLINE_PORT4 : 0)
                                      | ((enPortId == E_HAL_SCL_OUTPUT_PORT5) ? E_HAL_SCL_IRQ_MATCHLINE_PORT5 : 0))
                                     << 8);
    for (enType = E_HAL_SCL_IRQ_RT; enType < E_HAL_SCL_IRQ_TYPE; enType++)
    {
        if (_geIrqEnableMode[enType] & enMode)
        {
            break;
        }
    }
    return enType;
}

void DrvSclIrqGetFps(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId, unsigned char bHW, unsigned int *pu32Fps, unsigned int *pu32FpsFloat)
{
    DrvSclIrqFpsStatistic_t *pstFps;

    pstFps = bHW ? &gstHwFps[enIsrType] : &gstProcessFps[enIsrType];
    *pu32Fps = pstFps->u32Fps[enPortId] / 10;
    *pu32FpsFloat = pstFps->u32Fps[enPortId] % 10;
}

unsigned int DrvSclIrqGetProcessHist(HalSclIrqEnableType_e enIsrType, DrvSclIrqProcessHistType_e enHistType)
{
    return gu32ProcessDiffTime[enIsrType][enHistType];
}

unsigned int DrvSclIrqGetProcessDiffDoneHist(HalSclIrqEnableType_e enIsrType, DrvSclIrqProcessHistType_e enHistType)
{
    return gu32ProcessDiffDoneTime[enIsrType][enHistType];
}

void DrvSclIrqResetSclHistInts(void)
{
    DrvSclOsMemset(gstSCInts, 0, sizeof(gstSCInts));
    DrvSclOsMemset(gu32ProcessDiffTime, 0, sizeof(gu32ProcessDiffTime));
    DrvSclOsMemset(gu32ProcessDiffDoneTime, 0, sizeof(gu32ProcessDiffDoneTime));
}

inline void DrvSclIrqSetSclInts(HalSclIrqEnableType_e enIsrType, DrvSclIrqScIntsType_e enDrvIrqIntsType, long long unsigned int u64Time)
{
    long long unsigned int u64DiffTime = 0;
    unsigned int u32Reg;
    HalVpeDmaPort_e enPortId;

    if (enIsrType >= E_HAL_SCL_IRQ_TYPE)
    {
        return;
    }
    _DrvSclIrqSetHwStatusInts(enIsrType, DrvSclOsGetSystemTimeStamp());
    switch (enDrvIrqIntsType)
    {
        case E_DRV_SCL_IRQ_AFF:
            gstSCInts[enIsrType].u32AffCount++;
            break;
        case E_DRV_SCL_IRQ_SCDONE:
            gstSCInts[enIsrType].u32SCLDoneCount++;
            gu64ActTime[enIsrType][2] = u64Time;
            if (gu64ActTime[enIsrType][0])
            {
                u64DiffTime = u64Time - gu64ActTime[enIsrType][0];
                gu64ActTime[enIsrType][0] = 0;
                if (u64DiffTime == 0)
                {
                    u64DiffTime = u64Time - gu64ActTime[enIsrType][1];
                }
                gstSCInts[enIsrType].u32ActiveTime = (unsigned int)u64DiffTime;
            }
            gu64ActTime[enIsrType][1] = u64Time;
            break;
        case E_DRV_SCL_IRQ_ISPDONE:
            gstSCInts[enIsrType].u32ISPDoneCount++;
            if (gu64ActTime[enIsrType][0])
            {
                u64DiffTime = u64Time - gu64ActTime[enIsrType][0];
                gstSCInts[enIsrType].u32ISPTime = (unsigned int)u64DiffTime;
            }
            break;
        case E_DRV_SCL_IRQ_VSYNC:
            gstSCInts[enIsrType].u32VsyncCount++;
            gu64ActTime[enIsrType][0] = u64Time;
            for (enPortId = E_HAL_SCL_OUTPUT_PORT0; enPortId < E_HAL_DMA_PORT_MAX; enPortId++)
            {
                if (_DrvSclIrqQueryPortActInfo(enIsrType, enPortId))
                {
                    gstSCInts[enIsrType].u8Act[enPortId] = 1;
                }
            }
            if (gu64ActTime[enIsrType][2])
            {
                u64DiffTime = u64Time - gu64ActTime[enIsrType][2];
                gu64ActTime[enIsrType][2] = 0;
                gstSCInts[enIsrType].u32BlankingTime = (unsigned int)u64DiffTime;
            }
            break;
        case E_DRV_SCL_IRQ_ERR:
            gstSCInts[enIsrType].u16ErrorCount++;
            break;
        case E_DRV_SCL_IRQ_PROCESSCNT:
            if (enIsrType == E_HAL_SCL_IRQ_RT || enIsrType == E_HAL_SCL_IRQ_VIF)
            {
                u32Reg = DRV_SCL_IRQ_REG_PROC_CNT(enIsrType);
                HalSclIrqSetReg(u32Reg, (short unsigned int)u64Time, 0xFFFF);
                gstSCInts[enIsrType].u16InProcessCnt = (short unsigned int)u64Time;
            }
            break;
        case E_DRV_SCL_IRQ_ADDPORT0QUEUE:
            gstSCInts[enIsrType].u32QueueWCnt[E_HAL_SCL_OUTPUT_PORT0]++;
            _DrvSclIrqSetFpsStatusIntsByPort(&gstProcessFps[enIsrType], u64Time, E_HAL_SCL_OUTPUT_PORT0);
            break;
        case E_DRV_SCL_IRQ_ADDPORT1QUEUE:
            gstSCInts[enIsrType].u32QueueWCnt[E_HAL_SCL_OUTPUT_PORT1]++;
            _DrvSclIrqSetFpsStatusIntsByPort(&gstProcessFps[enIsrType], u64Time, E_HAL_SCL_OUTPUT_PORT1);
            break;
        case E_DRV_SCL_IRQ_ADDPORT2QUEUE:
            gstSCInts[enIsrType].u32QueueWCnt[E_HAL_SCL_OUTPUT_PORT2]++;
            _DrvSclIrqSetFpsStatusIntsByPort(&gstProcessFps[enIsrType], u64Time, E_HAL_SCL_OUTPUT_PORT2);
            break;
        case E_DRV_SCL_IRQ_ADDPORT3QUEUE:
            gstSCInts[enIsrType].u32QueueWCnt[E_HAL_SCL_OUTPUT_PORT3]++;
            _DrvSclIrqSetFpsStatusIntsByPort(&gstProcessFps[enIsrType], u64Time, E_HAL_SCL_OUTPUT_PORT3);
            break;
        case E_DRV_SCL_IRQ_ADDPORT4QUEUE:
            gstSCInts[enIsrType].u32QueueWCnt[E_HAL_SCL_OUTPUT_PORT4]++;
            _DrvSclIrqSetFpsStatusIntsByPort(&gstProcessFps[enIsrType], u64Time, E_HAL_SCL_OUTPUT_PORT4);
            break;
        case E_DRV_SCL_IRQ_ADDPORT5QUEUE:
            gstSCInts[enIsrType].u32QueueWCnt[E_HAL_SCL_OUTPUT_PORT5]++;
            _DrvSclIrqSetFpsStatusIntsByPort(&gstProcessFps[enIsrType], u64Time, E_HAL_SCL_OUTPUT_PORT5);
            break;
        case E_DRV_SCL_IRQ_ADDINPORTQUEUE:
            gstSCInts[enIsrType].u32QueueWCnt[E_HAL_SCL_INPUT_PORT]++;
            _DrvSclIrqSetFpsStatusIntsByPort(&gstProcessFps[enIsrType], u64Time, E_HAL_SCL_INPUT_PORT);
            break;
        case E_DRV_SCL_IRQ_ADDROTPORTQUEUE:
            gstSCInts[enIsrType].u32QueueWCnt[E_HAL_ROT_OUTPUT_PORT]++;
            _DrvSclIrqSetFpsStatusIntsByPort(&gstProcessFps[enIsrType], u64Time, E_HAL_ROT_OUTPUT_PORT);
            break;
        case E_DRV_SCL_IRQ_PROCESSLATE:
            gstSCInts[enIsrType].u8ProcessLateCnt++;
            break;
        case E_DRV_SCL_IRQ_PROCESSDROP:
            gstSCInts[enIsrType].u8ProcessDropCnt++;
            break;
        case E_DRV_SCL_IRQ_PROCESSDIFF:
            if (gu64ActTime[enIsrType][3])
            {
                u64DiffTime = u64Time - gu64ActTime[enIsrType][3];
                gstSCInts[enIsrType].u32ProcessDiffTime = (unsigned int)u64DiffTime;
            }
            gu64ActTime[enIsrType][3] = u64Time;
            _DrvSclIrqUpdateProcessTimeHist(enIsrType, (unsigned int)u64DiffTime, FALSE);
            if (gu64ActTime[enIsrType][1])
            {
                u64DiffTime = u64Time - gu64ActTime[enIsrType][1];
                gstSCInts[enIsrType].u32ProcessDiffDoneTime = (unsigned int)u64DiffTime;
                _DrvSclIrqUpdateProcessTimeHist(enIsrType, (unsigned int)u64DiffTime, TRUE);
            }
            break;
        case E_DRV_SCL_IRQ_MATCHLINE_0:
            gstSCInts[enIsrType].u32LineDoneCount[0]++;
            break;
        case E_DRV_SCL_IRQ_MATCHLINE_1:
            gstSCInts[enIsrType].u32LineDoneCount[1]++;
            break;
        case E_DRV_SCL_IRQ_MATCHLINE_2:
            gstSCInts[enIsrType].u32LineDoneCount[2]++;
            break;
        default:
            break;
    }
}

DrvSclIrqStatistic_t *DrvSclIrqGetSclInts(HalSclIrqEnableType_e enIsrType)
{
    return &gstSCInts[enIsrType];
}

unsigned char DrvSclIrqInit(void)
{
    unsigned char j;
    unsigned char u8MutexWord[] = "_SCLIRQ_Mutex";

    if (_SCLIRQ_Mutex != -1)
    {
        return TRUE;
    }
    if (!DrvSclOsInit())
    {
        DRV_SCL_IRQ_ERR(1211, "DrvSclOsInit Fail\n");
        return FALSE;
    }
    _SCLIRQ_Mutex = DrvSclOsCreateMutex(E_DRV_SCLOS_FIFO, u8MutexWord, 1);
    if (_SCLIRQ_Mutex == -1)
    {
        DRV_SCL_IRQ_ERR(1219, "DrvSclOsCreateMutex Fail\n");
        return FALSE;
    }
    for (j = 0; j < E_HAL_SCLIRQ_SCTOP_NUM; j++)
    {
        _geIrqEnableTop[j] = 0;
        _DrvSclIrqInterruptDisable(j, DRV_SCL_IRQ_ALL_INT);
    }
    _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_0, DRV_SCL_IRQ_ALL_CMDQ_INT);
    _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_1, DRV_SCL_IRQ_ALL_CMDQ_INT);
    _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_2, DRV_SCL_IRQ_ALL_CMDQ_INT);
    _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_3, DRV_SCL_IRQ_ALL_CMDQ_INT);
    for (j = 0; j < E_HAL_SCL_IRQ_TYPE; j++)
    {
        DrvSclIrqSetSclIsrOpenMode(j, 0);
        DrvSclIrqSetCMDQIdle(j, TRUE);
    }
    DrvSclIrqInitVariable();
    return TRUE;
}

unsigned char DrvSclIrqExit(void)
{
    unsigned char bRet;
    unsigned char j;

    if (_SCLIRQ_Mutex != -1)
    {
        DrvSclOsDeleteMutex(_SCLIRQ_Mutex);
        _SCLIRQ_Mutex = -1;
    }
    else
    {
        bRet = FALSE;
        return bRet;
    }
    for (j = 0; j < E_HAL_SCLIRQ_SCTOP_NUM; j++)
    {
        _geIrqEnableTop[j] = 0;
        _DrvSclIrqInterruptDisable(j, DRV_SCL_IRQ_ALL_INT);
    }
    _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_0, DRV_SCL_IRQ_ALL_CMDQ_INT);
    _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_1, DRV_SCL_IRQ_ALL_CMDQ_INT);
    _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_2, DRV_SCL_IRQ_ALL_CMDQ_INT);
    _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_3, DRV_SCL_IRQ_ALL_CMDQ_INT);
    for (j = 0; j < E_HAL_SCL_IRQ_TYPE; j++)
    {
        DrvSclIrqSetSclIsrOpenMode(j, 0);
    }
    DrvSclOsExit();
    bRet = TRUE;
    return bRet;
}
