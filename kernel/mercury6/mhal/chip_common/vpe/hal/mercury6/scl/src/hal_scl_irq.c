#include "cam_os_wrapper.h"
#include "../../../common/inc/hal_scl_common_all.h"
#include "../inc/hal_scl_capability.h"
#include "../../../common/inc/hal_scl_enum.h"
#include "../inc/hal_scl_st.h"
#include "../../../../drv/scl/inc/linux/drv_scl_os.h"
#include "../../../../drv/scl/inc/scl_dbg.h"
#include "../inc/hal_utility.h"

unsigned char gbPtgen;

#define REG_SC_TOP_BASE        0x121000
#define REG_SC_TOP_CMDQ_BASE   0x121040
#define REG_SC_TOP_INT_MASK    0x80
#define REG_SC_TOP_INT_FLAG    0x8C
#define REG_SC_TOP_INT_CLEAR_0 0x121092
#define REG_SC_TOP_INT_CLEAR_1 0x121094
#define REG_SC_TOP_INT_CLEAR_2 0x121096
#define REG_SCL_HVSP0_BLANKING 0x121AB2
#define REG_SCL_HVSP3_BLANKING 0x121DB2
#define REG_SCL_HVSP2_M2M_TRIG 0x121CB2
#define REG_SCL_HVSP2_DIP_TRIG 0x121CB4
#define REG_SCL_ROT_INT_CTRL   0x12263C
#define REG_SCL_ROT_BUSY       0x122580

#define REG_SCL_HVSP1_ACT_RT    0x121BB2
#define REG_SCL_HVSP1_ACT_M2M   0x121BB6
#define REG_SCL_HVSP4_ACT_VIF   0x121EB2
#define REG_SCL_HVSP4_ACT_DIP   0x121EB6
#define REG_SCL_HVSP1_DONE_RT   0x121BB0
#define REG_SCL_HVSP1_DONE_M2M  0x121BB4
#define REG_SCL_HVSP4_DONE_VIF  0x121EB0
#define REG_SCL_HVSP4_DONE_DIP  0x121EB4
#define REG_SCL_HVSP0_FENCE_RT  0x121AB6
#define REG_SCL_HVSP3_FENCE_VIF 0x121DB6
#define REG_SCL_HVSP5_FENCE_M2M 0x121FB2
#define REG_SCL_HVSP5_FENCE_DIP 0x121FB6
#define REG_SCL_HVSP0_PROC_RT   0x121AB4
#define REG_SCL_HVSP3_PROC_VIF  0x121DB4
#define REG_SCL_HVSP5_PROC_M2M  0x121FB0
#define REG_SCL_HVSP5_PROC_DIP  0x121FB4

#define REG_SCL_WDMA_BASE(port) (0x122000 + ((port) << 8))
#define REG_SCL_WDMA_ACT_Y      0x10
#define REG_SCL_WDMA_ACT_C      0x20
#define REG_SCL_WDMA_ACT_V      0x30
#define REG_SCL_RDMA0_BASE      0x121200
#define REG_SCL_RDMA1_BASE      0x121300
#define REG_SCL_ROT_BASE        0x122600

#define HAL_SCLIRQ_RET_OK           0
#define HAL_SCLIRQ_RET_PORT_NOTSUP  3
#define HAL_SCLIRQ_RET_QUERY_NOTSUP 4

#define HAL_SCLIRQ_DBG_LV_VSYNC     0x01
#define HAL_SCLIRQ_DBG_LV_DONE      0x02
#define HAL_SCLIRQ_DBG_LV_ISPEND    0x04
#define HAL_SCLIRQ_DBG_LV_MATCHLINE 0x10
#define HAL_SCLIRQ_DBG_LV_OTHERS    0x20
#define HAL_SCLIRQ_DBG_LV_UNKNOWN   0x80
#define HAL_SCLIRQ_DBG_LV_QUERY     0x08

#define HAL_SCLIRQ_MSG_PREFIX "[%s] [%s @ %d] "

#define HAL_SCLIRQ_DBG(cond, line, fmt, args...)                                                     \
    do                                                                                               \
    {                                                                                                \
        if (cond)                                                                                    \
        {                                                                                            \
            CamOsPrintf(gbDbgMessageLv[6] ? KERN_WARNING HAL_SCLIRQ_MSG_PREFIX fmt                   \
                                          : KERN_DEBUG HAL_SCLIRQ_MSG_PREFIX fmt,                    \
                        "HAL_SCL_IRQ", __FUNCTION__, line, ##args);                                  \
        }                                                                                            \
    } while (0)

#define HAL_SCLIRQ_ERR(line, fmt, args...) \
    CamOsPrintf(KERN_WARNING "\033[1;31m" HAL_SCLIRQ_MSG_PREFIX fmt "\033[m", "HAL_SCL_IRQ", __FUNCTION__, line, ##args)

#define HAL_SCLIRQ_EXEC_DBG_LV(enType)                                                                       \
    ((enType) == E_HAL_SCLIRQ_EXEC_VSYNC    ? HAL_SCLIRQ_DBG_LV_VSYNC                                        \
     : (enType) == E_HAL_SCLIRQ_EXEC_DONE   ? HAL_SCLIRQ_DBG_LV_DONE                                         \
     : (enType) == E_HAL_SCLIRQ_EXEC_ISPEND ? HAL_SCLIRQ_DBG_LV_ISPEND                                       \
     : ((enType) >= E_HAL_SCLIRQ_EXEC_MATCHLINE_0 && (enType) <= E_HAL_SCLIRQ_EXEC_MATCHLINE_2)              \
         ? HAL_SCLIRQ_DBG_LV_MATCHLINE                                                                       \
     : (enType) == E_HAL_SCLIRQ_EXEC_OTHERS ? HAL_SCLIRQ_DBG_LV_OTHERS                                       \
                                            : HAL_SCLIRQ_DBG_LV_UNKNOWN)

#define HAL_SCLIRQ_EXEC_NAME(enType)                                      \
    ((enType) == E_HAL_SCLIRQ_EXEC_VSYNC         ? "VSYNC"                \
     : (enType) == E_HAL_SCLIRQ_EXEC_DONE        ? "SC DONE"              \
     : (enType) == E_HAL_SCLIRQ_EXEC_ISPEND      ? "ISP DONE"             \
     : (enType) == E_HAL_SCLIRQ_EXEC_VENST       ? "VENCST"               \
     : (enType) == E_HAL_SCLIRQ_EXEC_MATCHLINE_0 ? "MATCH V0"             \
     : (enType) == E_HAL_SCLIRQ_EXEC_MATCHLINE_1 ? "MATCH V1"             \
     : (enType) == E_HAL_SCLIRQ_EXEC_MATCHLINE_2 ? "MATCH V2"             \
     : (enType) == E_HAL_SCLIRQ_EXEC_OTHERS      ? "OTHERS"               \
                                                 : "UNKNOWN")

#define HAL_SCLIRQ_PORT_NAME(enPort)                                \
    ((enPort) >= E_HAL_DMA_PORT_MAX               ? "PIPELINE"      \
     : (enPort) == E_HAL_SCL_OUTPUT_PORT0         ? "PORT0"         \
     : (enPort) == E_HAL_SCL_OUTPUT_PORT1         ? "PORT1"         \
     : (enPort) == E_HAL_SCL_OUTPUT_PORT2         ? "PORT2"         \
     : (enPort) == E_HAL_SCL_OUTPUT_PORT3         ? "PORT3"         \
     : (enPort) == E_HAL_SCL_OUTPUT_PORT4         ? "PORT4"         \
     : (enPort) == E_HAL_SCL_OUTPUT_PORT5         ? "PORT5"         \
     : (enPort) == E_HAL_ROT_OUTPUT_PORT          ? "ROTOUT"        \
                                                  : "INPUTPORT")

#define HAL_SCLIRQ_IS_DIP_ROT(enIsrType) ((enIsrType) == E_HAL_SCL_IRQ_DIP || (enIsrType) == E_HAL_SCL_IRQ_ROT)

#define HAL_SCLIRQ_TOP_BANK(enTopType)                                                  \
    (((enTopType) >= E_HAL_SCLIRQ_SCTOP_1 && (enTopType) <= E_HAL_SCLIRQ_SCTOP_3)        \
         ? (REG_SC_TOP_BASE + (enTopType) * 0x20)                                        \
         : REG_SC_TOP_BASE)

#define HAL_SCLIRQ_CMDQ_BANK(enCmdTopType)                                                    \
    (((enCmdTopType) >= E_HAL_SCLIRQ_CMDQ_1 && (enCmdTopType) <= E_HAL_SCLIRQ_CMDQ_3)          \
         ? (REG_SC_TOP_CMDQ_BASE + (enCmdTopType) * 0x8)                                       \
         : REG_SC_TOP_CMDQ_BASE)

static inline void _HalSclIrqSetIsBlankingRegion(unsigned char bBlanking, HalSclIrqEnableType_e enType);
static inline void _HalSclIrqExecM2MTopHandle(void *pCtx, HalExecIrqConfig_t *pstExec);
static inline void _HalSclIrqExecSCTopHandle(void *pCtx, HalExecIrqConfig_t *pstExec);
void HalSclIrqInit(void);
unsigned char HalSclIrqIsDvFlag(HalSclIrqEnableType_e enIsrType, long long unsigned int u64Flag);
void HalSclIrqFlagCondition(HalSclIrqEnableType_e enIsrType, long long unsigned int *pu64Flag);
void HalSclIrqOnOffOthers(HalSclIrqScTopType_e enTopType, unsigned char bEn);
void HalSclIrqClearOthers(HalSclIrqScTopType_e enTopType, long long unsigned int u64flag);
void HalSclIrqExecHandle(void *pvCtxIn, HalExecIrqConfig_t *pstExec);
unsigned char HalSclIrqQueryInfo(void *pvCtxIn, HalQueryIrqConfig_t *pstQuery);
short unsigned int HalSclIrqGetRegVal(unsigned int u32Reg);
inline void HalSclIrqSetReg(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);
long long unsigned int HalSclIrqGetFlag(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ);
void HalSclIrqSetClear(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ, unsigned char bClear);
void HalSclIrqSetMask(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ, unsigned char bMask);
long long unsigned int HalSclIrqGetMask(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ);
short unsigned int HalSclIrqCmdqGetFlag(HalSclIrqCMDQType_e enCmdTopType, short unsigned int u16IRQ);
void HalSclIrqCmdqSetClear(HalSclIrqCMDQType_e enCmdTopType, short unsigned int u16IRQ, unsigned char bClear);
void HalSclIrqCmdqSetMask(HalSclIrqCMDQType_e enCmdTopType, short unsigned int u16IRQ, unsigned char bMask);
short unsigned int HalSclIrqCmdqGetMask(HalSclIrqCMDQType_e enCmdTopType, short unsigned int u16IRQ);

static inline void _HalSclIrqSetIsBlankingRegion(unsigned char bBlanking, HalSclIrqEnableType_e enType)
{
    if (enType == E_HAL_SCL_IRQ_RT || enType == E_HAL_SCL_IRQ_VIF)
    {
        HalSclIrqSetReg(enType == E_HAL_SCL_IRQ_RT ? REG_SCL_HVSP0_BLANKING : REG_SCL_HVSP3_BLANKING,
                        bBlanking ? 0x2 : 0, 0x2);
    }
}

static inline void _HalSclIrqExecM2MTopHandle(void *pCtx, HalExecIrqConfig_t *pstExec)
{
    HalSclIrqEnableType_e enType = pstExec->enIsrType;

    switch (pstExec->enType)
    {
        case E_HAL_SCLIRQ_EXEC_VSYNC:
            HalSclIrqSetReg(enType == E_HAL_SCL_IRQ_M2M ? REG_SCL_HVSP2_M2M_TRIG : REG_SCL_HVSP2_DIP_TRIG, 0, 0x1);
            break;
        case E_HAL_SCLIRQ_EXEC_DONE:
            HalSclIrqSetReg(enType == E_HAL_SCL_IRQ_M2M ? REG_SCL_HVSP2_M2M_TRIG : REG_SCL_HVSP2_DIP_TRIG, 0x1, 0x1);
            break;
        default:
            break;
    }
}

static inline void _HalSclIrqExecSCTopHandle(void *pCtx, HalExecIrqConfig_t *pstExec)
{
    static unsigned char nSwDoneFlag = 0;

    switch (pstExec->enType)
    {
        case E_HAL_SCLIRQ_EXEC_VSYNC:
            _HalSclIrqSetIsBlankingRegion(0, pstExec->enIsrType);
            if (!nSwDoneFlag && gbPtgen)
            {
                _HalSclIrqSetIsBlankingRegion(1, pstExec->enIsrType);
            }
            nSwDoneFlag = 0;
            break;
        case E_HAL_SCLIRQ_EXEC_DONE:
            nSwDoneFlag = 1;
            _HalSclIrqSetIsBlankingRegion(1, pstExec->enIsrType);
            break;
        default:
            break;
    }
}

void HalSclIrqInit(void)
{
    HalSclIrqSetReg(REG_SCL_HVSP0_BLANKING, 0x2, 0x2);
    HalSclIrqSetReg(REG_SCL_HVSP3_BLANKING, 0x2, 0x2);
    gbPtgen = 0;
}

unsigned char HalSclIrqIsDvFlag(HalSclIrqEnableType_e enIsrType, long long unsigned int u64Flag)
{
    long long unsigned int u64ChkMask = enIsrType == E_HAL_SCL_IRQ_RT    ? 0x200
                                        : enIsrType == E_HAL_SCL_IRQ_VIF ? 0x400
                                        : enIsrType == E_HAL_SCL_IRQ_M2M ? 0x800
                                        : enIsrType == E_HAL_SCL_IRQ_DIP ? 0x1000
                                                                         : 0;
    long long unsigned int u64ChkVsyncMask = enIsrType == E_HAL_SCL_IRQ_RT    ? 0x1
                                             : enIsrType == E_HAL_SCL_IRQ_VIF ? 0x2
                                             : enIsrType == E_HAL_SCL_IRQ_M2M ? 0x4
                                             : enIsrType == E_HAL_SCL_IRQ_DIP ? 0x8
                                                                              : 0;

    if (u64Flag & u64ChkMask)
    {
        if (u64Flag & u64ChkVsyncMask)
        {
            return 1;
        }
        return 0;
    }

    return 0;
}

void HalSclIrqFlagCondition(HalSclIrqEnableType_e enIsrType, long long unsigned int *pu64Flag)
{
    long long unsigned int u64ChkMask = enIsrType == E_HAL_SCL_IRQ_RT    ? 0x200
                                        : enIsrType == E_HAL_SCL_IRQ_VIF ? 0x400
                                        : enIsrType == E_HAL_SCL_IRQ_M2M ? 0x800
                                        : enIsrType == E_HAL_SCL_IRQ_DIP ? 0x1000
                                                                         : 0;
    long long unsigned int u64ChkVsyncMask = enIsrType == E_HAL_SCL_IRQ_RT    ? 0x1
                                             : enIsrType == E_HAL_SCL_IRQ_VIF ? 0x2
                                             : enIsrType == E_HAL_SCL_IRQ_M2M ? 0x4
                                             : enIsrType == E_HAL_SCL_IRQ_DIP ? 0x8
                                                                              : 0;

    if (pu64Flag)
    {
        if ((*pu64Flag & u64ChkMask) && (*pu64Flag & u64ChkVsyncMask))
        {
            *pu64Flag &= ~u64ChkMask;
        }
    }
}

void HalSclIrqOnOffOthers(HalSclIrqScTopType_e enTopType, unsigned char bEn)
{
    HalSclIrqSetReg(REG_SCL_ROT_INT_CTRL, bEn ? 0 : 0x30, 0x30);
}

void HalSclIrqClearOthers(HalSclIrqScTopType_e enTopType, long long unsigned int u64flag)
{
    if (u64flag & 0x800000000000ULL)
    {
        HalSclIrqSetReg(REG_SCL_ROT_INT_CTRL, 0x300, 0x300);
        HalSclIrqSetReg(REG_SCL_ROT_BUSY, 0, 0x1);
    }
}

void HalSclIrqExecHandle(void *pvCtxIn, HalExecIrqConfig_t *pstExec)
{
    HalSclHandlerConfig_t *pCtx = (HalSclHandlerConfig_t *)pvCtxIn;

    if (pstExec->enIsrType == E_HAL_SCL_IRQ_RT || pstExec->enIsrType == E_HAL_SCL_IRQ_VIF)
    {
        _HalSclIrqExecSCTopHandle(pCtx, pstExec);
    }
    else if (pstExec->enIsrType == E_HAL_SCL_IRQ_M2M || pstExec->enIsrType == E_HAL_SCL_IRQ_DIP)
    {
        _HalSclIrqExecM2MTopHandle(pCtx, pstExec);
    }

    HAL_SCLIRQ_DBG(gbDbgMessageLv[5] & HAL_SCLIRQ_EXEC_DBG_LV(pstExec->enType), 167, "IsrType[%d] [%s] Time[%llu]\n",
                   pstExec->enIsrType, HAL_SCLIRQ_EXEC_NAME(pstExec->enType), pstExec->u64Time);
}

unsigned char HalSclIrqQueryInfo(void *pvCtxIn, HalQueryIrqConfig_t *pstQuery)
{
    unsigned char      bRet = HAL_SCLIRQ_RET_OK;
    unsigned int       u32Reg;
    short unsigned int u16Msk;

    switch (pstQuery->enType)
    {
        case E_HAL_SCLIRQ_QUERY_VSYNC:
            pstQuery->u64QueryAns = pstQuery->enIsrType == E_HAL_SCL_IRQ_VIF   ? 0x2
                                    : pstQuery->enIsrType == E_HAL_SCL_IRQ_M2M ? 0x4
                                    : pstQuery->enIsrType == E_HAL_SCL_IRQ_DIP ? 0x8
                                    : pstQuery->enIsrType == E_HAL_SCL_IRQ_ROT ? 0
                                                                               : 0x1;
            break;

        case E_HAL_SCLIRQ_QUERY_DONE:
            pstQuery->u64QueryAns = pstQuery->enIsrType == E_HAL_SCL_IRQ_VIF   ? 0x400
                                    : pstQuery->enIsrType == E_HAL_SCL_IRQ_M2M ? 0x800
                                    : pstQuery->enIsrType == E_HAL_SCL_IRQ_DIP ? 0x1000
                                    : pstQuery->enIsrType == E_HAL_SCL_IRQ_ROT ? 0x800000000000ULL
                                                                               : 0x200;
            break;

        case E_HAL_SCLIRQ_QUERY_VENCFRMST:
            pstQuery->u64QueryAns = 0x4000000000ULL;
            break;

        case E_HAL_SCLIRQ_QUERY_MATCHLINE_0:
            if (_geIrqEnableMode[pstQuery->enIsrType] & E_HAL_SCL_IRQ_MATCHLINE_PORT0)
            {
                pstQuery->u64QueryAns = 0x10000000000ULL;
            }
            else
            {
                pstQuery->u64QueryAns = 0;
            }
            break;

        case E_HAL_SCLIRQ_QUERY_MATCHLINE_1:
            if (_geIrqEnableMode[pstQuery->enIsrType] & E_HAL_SCL_IRQ_MATCHLINE_PORT1)
            {
                pstQuery->u64QueryAns = 0x20000000000ULL;
            }
            else
            {
                pstQuery->u64QueryAns = 0;
            }
            break;

        case E_HAL_SCLIRQ_QUERY_MATCHLINE_2:
            if (_geIrqEnableMode[pstQuery->enIsrType] & E_HAL_SCL_IRQ_MATCHLINE_PORT2)
            {
                pstQuery->u64QueryAns = 0x40000000000ULL;
            }
            else
            {
                pstQuery->u64QueryAns = 0;
            }
            break;

        case E_HAL_SCLIRQ_QUERY_PORT_ACT:
            u32Reg = pstQuery->enIsrType == E_HAL_SCL_IRQ_VIF   ? REG_SCL_HVSP4_ACT_VIF
                     : pstQuery->enIsrType == E_HAL_SCL_IRQ_M2M ? REG_SCL_HVSP1_ACT_M2M
                     : HAL_SCLIRQ_IS_DIP_ROT(pstQuery->enIsrType) ? REG_SCL_HVSP4_ACT_DIP
                                                                  : REG_SCL_HVSP1_ACT_RT;
            if (pstQuery->enPortId < E_HAL_DMA_PORT_MAX)
            {
                u16Msk                = 0x1 << pstQuery->enPortId;
                pstQuery->u64QueryAns = (HalUtilityR2BYTEDirect(u32Reg) & u16Msk) ? 1 : 0;
            }
            else
            {
                HAL_SCLIRQ_ERR(236, "HW Not Support Port [%d]\n", pstQuery->enPortId);
                pstQuery->u64QueryAns = 0;
                bRet                  = HAL_SCLIRQ_RET_PORT_NOTSUP;
            }
            break;

        case E_HAL_SCLIRQ_QUERY_PORT_DONE:
            u32Reg = pstQuery->enIsrType == E_HAL_SCL_IRQ_VIF   ? REG_SCL_HVSP4_DONE_VIF
                     : pstQuery->enIsrType == E_HAL_SCL_IRQ_M2M ? REG_SCL_HVSP1_DONE_M2M
                     : HAL_SCLIRQ_IS_DIP_ROT(pstQuery->enIsrType) ? REG_SCL_HVSP4_DONE_DIP
                                                                  : REG_SCL_HVSP1_DONE_RT;
            if (pstQuery->enPortId < E_HAL_DMA_PORT_MAX)
            {
                u16Msk                = 0x1 << pstQuery->enPortId;
                pstQuery->u64QueryAns = (HalUtilityR2BYTEDirect(u32Reg) & u16Msk) ? 1 : 0;
            }
            else
            {
                HAL_SCLIRQ_ERR(256, "HW Not Support Port [%d]\n", pstQuery->enPortId);
                pstQuery->u64QueryAns = 0;
                bRet                  = HAL_SCLIRQ_RET_PORT_NOTSUP;
            }
            break;

        case E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_Y:
            u32Reg = pstQuery->enPortId <= E_HAL_SCL_OUTPUT_PORT5 ? REG_SCL_WDMA_BASE(pstQuery->enPortId) + REG_SCL_WDMA_ACT_Y
                     : pstQuery->enPortId == E_HAL_ROT_OUTPUT_PORT ? REG_SCL_ROT_BASE + 0x20
                     : pstQuery->enPortId != E_HAL_SCL_INPUT_PORT  ? 0
                     : pstQuery->enIsrType == E_HAL_SCL_IRQ_M2M    ? REG_SCL_RDMA0_BASE + 0x10
                     : pstQuery->enIsrType == E_HAL_SCL_IRQ_DIP    ? REG_SCL_RDMA1_BASE + 0x10
                     : pstQuery->enIsrType == E_HAL_SCL_IRQ_ROT    ? REG_SCL_ROT_BASE + 0x10
                                                                   : 0;
            if (u32Reg)
            {
                pstQuery->u64QueryAns = ((long long unsigned int)HalUtilityR4BYTEDirect(u32Reg)) << 4;
            }
            else
            {
                HAL_SCLIRQ_ERR(270, "HW Not Support Port [%d]\n", pstQuery->enPortId);
                pstQuery->u64QueryAns = 0;
                bRet                  = HAL_SCLIRQ_RET_PORT_NOTSUP;
            }
            break;

        case E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_C:
            u32Reg = pstQuery->enPortId <= E_HAL_SCL_OUTPUT_PORT5 ? REG_SCL_WDMA_BASE(pstQuery->enPortId) + REG_SCL_WDMA_ACT_C
                     : pstQuery->enPortId == E_HAL_ROT_OUTPUT_PORT ? REG_SCL_ROT_BASE + 0x24
                     : pstQuery->enPortId != E_HAL_SCL_INPUT_PORT  ? 0
                     : pstQuery->enIsrType == E_HAL_SCL_IRQ_M2M    ? REG_SCL_RDMA0_BASE + 0x20
                     : pstQuery->enIsrType == E_HAL_SCL_IRQ_DIP    ? REG_SCL_RDMA1_BASE + 0x20
                     : pstQuery->enIsrType == E_HAL_SCL_IRQ_ROT    ? REG_SCL_ROT_BASE + 0x14
                                                                   : 0;
            if (u32Reg)
            {
                pstQuery->u64QueryAns = ((long long unsigned int)HalUtilityR4BYTEDirect(u32Reg)) << 4;
            }
            else
            {
                HAL_SCLIRQ_ERR(284, "HW Not Support Port [%d]\n", pstQuery->enPortId);
                pstQuery->u64QueryAns = 0;
                bRet                  = HAL_SCLIRQ_RET_PORT_NOTSUP;
            }
            break;

        case E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_V:
            u32Reg = pstQuery->enPortId <= E_HAL_SCL_OUTPUT_PORT5 ? REG_SCL_WDMA_BASE(pstQuery->enPortId) + REG_SCL_WDMA_ACT_V
                     : pstQuery->enPortId == E_HAL_ROT_OUTPUT_PORT ? REG_SCL_ROT_BASE + 0x28
                     : pstQuery->enPortId != E_HAL_SCL_INPUT_PORT  ? 0
                     : pstQuery->enIsrType == E_HAL_SCL_IRQ_M2M    ? REG_SCL_RDMA0_BASE + 0x30
                     : pstQuery->enIsrType == E_HAL_SCL_IRQ_DIP    ? REG_SCL_RDMA1_BASE + 0x30
                     : pstQuery->enIsrType == E_HAL_SCL_IRQ_ROT    ? REG_SCL_ROT_BASE + 0x18
                                                                   : 0;
            if (u32Reg)
            {
                pstQuery->u64QueryAns = ((long long unsigned int)HalUtilityR4BYTEDirect(u32Reg)) << 4;
            }
            else
            {
                HAL_SCLIRQ_ERR(298, "HW Not Support Port [%d]\n", pstQuery->enPortId);
                pstQuery->u64QueryAns = 0;
                bRet                  = HAL_SCLIRQ_RET_PORT_NOTSUP;
            }
            break;

        case E_HAL_SCLIRQ_QUERY_WAIT_FENCE:
            u32Reg = pstQuery->enIsrType == E_HAL_SCL_IRQ_VIF   ? REG_SCL_HVSP3_FENCE_VIF
                     : pstQuery->enIsrType == E_HAL_SCL_IRQ_M2M ? REG_SCL_HVSP5_FENCE_M2M
                     : HAL_SCLIRQ_IS_DIP_ROT(pstQuery->enIsrType) ? REG_SCL_HVSP5_FENCE_DIP
                                                                  : REG_SCL_HVSP0_FENCE_RT;
            pstQuery->u64QueryAns = HalUtilityR2BYTEDirect(u32Reg);
            break;

        case E_HAL_SCLIRQ_QUERY_PROC_FENCE:
            u32Reg = pstQuery->enIsrType == E_HAL_SCL_IRQ_VIF   ? REG_SCL_HVSP3_PROC_VIF
                     : pstQuery->enIsrType == E_HAL_SCL_IRQ_M2M ? REG_SCL_HVSP5_PROC_M2M
                     : HAL_SCLIRQ_IS_DIP_ROT(pstQuery->enIsrType) ? REG_SCL_HVSP5_PROC_DIP
                                                                  : REG_SCL_HVSP0_PROC_RT;
            pstQuery->u64QueryAns = HalUtilityR2BYTEDirect(u32Reg);
            break;

        case E_HAL_SCLIRQ_QUERY_OTHERS:
            if (pstQuery->enIsrType == E_HAL_SCL_IRQ_ROT)
            {
                pstQuery->u64QueryAns = 0;
            }
            else
            {
                pstQuery->u64QueryAns = 0;
                bRet                  = HAL_SCLIRQ_RET_QUERY_NOTSUP;
            }
            break;

        default:
            HAL_SCLIRQ_ERR(334, "Query Type [%d] not Supported\n", pstQuery->enType);
            pstQuery->u64QueryAns = 0;
            bRet                  = HAL_SCLIRQ_RET_QUERY_NOTSUP;
            break;
    }

    HAL_SCLIRQ_DBG(gbDbgMessageLv[8] & HAL_SCLIRQ_DBG_LV_QUERY, 340,
                   "IsrType [%d] Port [%s] QueryType [%d] Ans [%llx] Ret [%d]\n", pstQuery->enIsrType,
                   HAL_SCLIRQ_PORT_NAME(pstQuery->enPortId), pstQuery->enType, pstQuery->u64QueryAns, bRet);

    return bRet;
}

short unsigned int HalSclIrqGetRegVal(unsigned int u32Reg)
{
    return u32Reg ? HalUtilityR2BYTEDirect(u32Reg) : 0;
}

inline void HalSclIrqSetReg(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask)
{
    HalUtilityW2BYTEMSKDirect(u32Reg, u16Val, u16Mask);
}

long long unsigned int HalSclIrqGetFlag(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ)
{
    unsigned int           u32Bank = HAL_SCLIRQ_TOP_BANK(enTopType);
    unsigned int           u32Mask;
    long long unsigned int u64Flag = 0;

    if (u64IRQ & 0xFFFFFFFF)
    {
        u32Mask = u64IRQ & 0xFFFFFFFF;
        u64Flag = HalUtilityR4BYTEDirect(u32Bank + REG_SC_TOP_INT_FLAG) & u32Mask;
    }

    if (u64IRQ & 0xFFFF00000000ULL)
    {
        u32Mask = (u64IRQ >> 32) & 0xFFFF;
        u64Flag |= ((long long unsigned int)(HalUtilityR4BYTEDirect(u32Bank + REG_SC_TOP_INT_FLAG + 4) & u32Mask)) << 32;
    }

    return u64Flag;
}

void HalSclIrqSetClear(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ, unsigned char bClear)
{
    short unsigned int u16Mask;

    if (u64IRQ & 0xFFFF)
    {
        u16Mask = u64IRQ & 0xFFFF;
        HalSclIrqSetReg(REG_SC_TOP_INT_CLEAR_0, bClear ? u16Mask : 0, bClear ? u16Mask : 0xFFFF);
    }

    if (u64IRQ & 0xFFFF0000)
    {
        u16Mask = (u64IRQ >> 16) & 0xFFFF;
        HalSclIrqSetReg(REG_SC_TOP_INT_CLEAR_1, bClear ? u16Mask : 0, bClear ? u16Mask : 0xFFFF);
    }

    if (u64IRQ & 0xFFFF00000000ULL)
    {
        u16Mask = (u64IRQ >> 32) & 0xFFFF;
        HalSclIrqSetReg(REG_SC_TOP_INT_CLEAR_2, bClear ? u16Mask : 0, bClear ? u16Mask : 0xFFFF);
    }
}

void HalSclIrqSetMask(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ, unsigned char bMask)
{
    unsigned int       u32Bank = HAL_SCLIRQ_TOP_BANK(enTopType);
    short unsigned int u16Val;
    short unsigned int u16Mask;

    if (u64IRQ & 0xFFFF)
    {
        u16Mask = u64IRQ & 0xFFFF;
        u16Val  = bMask ? u16Mask : 0;
        HalSclIrqSetReg(u32Bank + REG_SC_TOP_INT_MASK, u16Val, u16Mask);
    }

    if (u64IRQ & 0xFFFF0000)
    {
        u16Mask = (u64IRQ >> 16) & 0xFFFF;
        u16Val  = bMask ? u16Mask : 0;
        HalSclIrqSetReg(u32Bank + REG_SC_TOP_INT_MASK + 2, u16Val, u16Mask);
    }

    if (u64IRQ & 0xFFFF00000000ULL)
    {
        u16Mask = (u64IRQ >> 32) & 0xFFFF;
        u16Val  = bMask ? u16Mask : 0;
        HalSclIrqSetReg(u32Bank + REG_SC_TOP_INT_MASK + 4, u16Val, u16Mask);
    }
}

long long unsigned int HalSclIrqGetMask(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ)
{
    short unsigned int     u16Val;
    short unsigned int     u16Mask;
    long long unsigned int u64Mask = 0;
    unsigned int           u32Bank = HAL_SCLIRQ_TOP_BANK(enTopType);

    if (u64IRQ & 0xFFFF)
    {
        u16Mask = u64IRQ & 0xFFFF;
        u16Val  = HalUtilityR2BYTEDirect(u32Bank + REG_SC_TOP_INT_MASK);
        u64Mask = u16Val & u16Mask;
    }

    if (u64IRQ & 0xFFFF0000)
    {
        u16Mask = (u64IRQ >> 16) & 0xFFFF;
        u16Val  = HalUtilityR2BYTEDirect(u32Bank + REG_SC_TOP_INT_MASK + 2);
        u64Mask |= ((long long unsigned int)(u16Val & u16Mask)) << 16;
    }

    if (u64IRQ & 0xFFFF00000000ULL)
    {
        u16Mask = (u64IRQ >> 32) & 0xFFFF;
        u16Val  = HalUtilityR2BYTEDirect(u32Bank + REG_SC_TOP_INT_MASK + 4);
        u64Mask |= ((long long unsigned int)(u16Val & u16Mask)) << 32;
    }

    return u64Mask;
}

short unsigned int HalSclIrqCmdqGetFlag(HalSclIrqCMDQType_e enCmdTopType, short unsigned int u16IRQ)
{
    unsigned int u32Bank = HAL_SCLIRQ_CMDQ_BANK(enCmdTopType);

    return HalUtilityR2BYTEDirect(u32Bank + 0x4) & u16IRQ;
}

void HalSclIrqCmdqSetClear(HalSclIrqCMDQType_e enCmdTopType, short unsigned int u16IRQ, unsigned char bClear)
{
    unsigned int u32Bank = HAL_SCLIRQ_CMDQ_BANK(enCmdTopType);

    HalSclIrqSetReg(u32Bank + 0x6, bClear ? u16IRQ : 0, u16IRQ);
}

void HalSclIrqCmdqSetMask(HalSclIrqCMDQType_e enCmdTopType, short unsigned int u16IRQ, unsigned char bMask)
{
    unsigned int u32Bank = HAL_SCLIRQ_CMDQ_BANK(enCmdTopType);

    HalSclIrqSetReg(u32Bank, bMask ? u16IRQ : 0, u16IRQ);
}

short unsigned int HalSclIrqCmdqGetMask(HalSclIrqCMDQType_e enCmdTopType, short unsigned int u16IRQ)
{
    unsigned int u32Bank = HAL_SCLIRQ_CMDQ_BANK(enCmdTopType);

    return HalUtilityR2BYTEDirect(u32Bank) & u16IRQ;
}
