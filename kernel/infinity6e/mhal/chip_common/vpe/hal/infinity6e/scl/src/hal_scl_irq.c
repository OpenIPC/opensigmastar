#include "../../../common/inc/hal_scl_common_all.h"
#include "../../../common/inc/hal_scl_enum.h"
#include "../inc/hal_scl_st.h"
#include "../../../../drv/scl/inc/linux/drv_scl_os.h"
#include "../../../../drv/scl/inc/scl_dbg.h"
#include "../inc/hal_utility.h"
#include "cam_os_wrapper.h"

void HalUtilityW2BYTEMSKDirect(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);

unsigned char gbPtgen;

#define REG_SC_TOP_BASE        0x121000
#define REG_SC_TOP_INT_CLEAR   0x121820
#define REG_SCL_BLANKING       0x1210B2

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

#define HAL_SCLIRQ_PORT_NAME(enPort)                           \
    ((enPort) >= E_HAL_DMA_PORT_MAX       ? "NOT SUPPORT PORT" \
     : (enPort) == E_HAL_SCL_OUTPUT_PORT0 ? "PORT0"            \
     : (enPort) == E_HAL_SCL_OUTPUT_PORT1 ? "PORT1"            \
     : (enPort) == E_HAL_SCL_OUTPUT_PORT2 ? "PORT2"            \
                                          : "INPUTPORT")

static unsigned char _HalSclIrqQueryPortActInfo(HalVpeDmaPort_e enPortId);
static void _HalSclIrqSetIsBlankingRegion(unsigned char bBlanking);
void HalSclIrqInit(void);
unsigned char HalSclIrqIsDvFlag(HalSclIrqEnableType_e enIsrType, long long unsigned int u64Flag);
void HalSclIrqFlagCondition(HalSclIrqEnableType_e enIsrType, long long unsigned int *pu64Flag);
void HalSclIrqOnOffOthers(HalSclIrqScTopType_e enTopType, unsigned char bEn);
void HalSclIrqExecHandle(void *pvCtxIn, HalExecIrqConfig_t *pstExec);
unsigned char HalSclIrqQueryInfo(void *pvCtxIn, HalQueryIrqConfig_t *pstQuery);
short unsigned int HalSclIrqGetRegVal(long unsigned int u32Reg);
void HalSclIrqSetSrcSelCtxByIsrType(HalSclIrqEnableType_e enIsrType, long unsigned int u32SrcSel);
short unsigned int HalSclIrqGetRtCmdqIrqCheckFrmEndBit(long unsigned int u32SrcSel);
short unsigned int HalSclIrqGetM2MCmdqIrqCheckFrmEndBit(long unsigned int u32SrcSel);
void HalSclIrqGetInterruptRegInfo(HalSclIrqScTopType_e enTopType);
long long unsigned int HalSclIrqGetFlag(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ);
void HalSclIrqSetClear(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ, unsigned char bClear);
void HalSclIrqSetMask(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ, unsigned char bMask);
long long unsigned int HalSclIrqGetMask(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ);
short unsigned int HalSclIrqCmdqGetFlag(HalSclIrqCMDQType_e enCmdTopType, short unsigned int u16IRQ);
void HalSclIrqCmdqSetClear(HalSclIrqCMDQType_e enCmdTopType, short unsigned int u16IRQ, unsigned char bClear);
void HalSclIrqCmdqSetMask(HalSclIrqCMDQType_e enCmdTopType, short unsigned int u16IRQ, unsigned char bMask);
short unsigned int HalSclIrqCmdqGetMask(HalSclIrqCMDQType_e enCmdTopType, short unsigned int u16IRQ);

static unsigned char gbInputSrcReady;

static unsigned char gbFirstIsrEnable;

static long unsigned int m_u32SclSrcSel[2] = {4, 4};

const const long long unsigned int m_u64CpuIrqCheckFrmEndSig[2][4] = {{4, 4, 4, 2}, {4, 4, 2, 4}};

const const short unsigned int m_u16RtCmdqIrqCheckFrmEndBit[4] = {2, 2, 2, 1};

const const short unsigned int m_u16M2mCmdqIrqCheckFrmEndBit[4] = {512, 512, 256, 512};

static unsigned char _HalSclIrqQueryPortActInfo(HalVpeDmaPort_e enPortId)
{
    HalQueryIrqConfig_t stQ;

    stQ.enType = E_HAL_SCLIRQ_QUERY_PORT_ACT;
    stQ.enIsrType = E_HAL_SCL_IRQ_RT;
    stQ.enPortId = enPortId;
    HalSclIrqQueryInfo(NULL, &stQ);
    return stQ.u64QueryAns ? 1 : 0;
}

static void _HalSclIrqSetIsBlankingRegion(unsigned char bBlanking)
{
    HalUtilityW2BYTEMSKDirectAndNoshadow(REG_SCL_BLANKING, bBlanking ? 0x2 : 0, 0x2);
}

void HalSclIrqInit(void)
{
    _HalSclIrqSetIsBlankingRegion(1);
    gbInputSrcReady = 1;
    gbFirstIsrEnable = 0;
    gbPtgen = 0;
    m_u32SclSrcSel[E_HAL_SCL_IRQ_RT] = E_HAL_SCL_SC01_SRC_TYPE_NUM;
    m_u32SclSrcSel[E_HAL_SCL_IRQ_M2M] = E_HAL_SCL_SC01_SRC_TYPE_NUM;
}

unsigned char HalSclIrqIsDvFlag(HalSclIrqEnableType_e enIsrType, long long unsigned int u64Flag)
{
    if (m_u32SclSrcSel[enIsrType] >= 4 || ((u32)u64Flag & (u32)m_u64CpuIrqCheckFrmEndSig[enIsrType][m_u32SclSrcSel[enIsrType]]) == 0 && !(((u32)(u64Flag >> 0x20) & *(u32 *)((int)m_u64CpuIrqCheckFrmEndSig[enIsrType] + m_u32SclSrcSel[enIsrType] * 8 + 4)) != 0))
        return 0;
    return (u8)(((u32)u64Flag << 0x1b) >> 0x1f);
}

void HalSclIrqFlagCondition(HalSclIrqEnableType_e enIsrType, long long unsigned int *pu64Flag)
{
    u32 u32SrcSel = m_u32SclSrcSel[enIsrType];
    u64 u64FrmEndSig;

    if (u32SrcSel >= 4 || pu64Flag == NULL)
        return;
    u64FrmEndSig = m_u64CpuIrqCheckFrmEndSig[enIsrType][u32SrcSel];
    if ((*pu64Flag & u64FrmEndSig) && (*pu64Flag & 0x10))
        *pu64Flag &= ~u64FrmEndSig;
}

void HalSclIrqOnOffOthers(HalSclIrqScTopType_e enTopType, unsigned char bEn)
{
    if (enTopType == E_HAL_SCLIRQ_SCTOP_0)
    {
        gbFirstIsrEnable = bEn;
    }
}

void HalSclIrqExecHandle(void *pvCtxIn, HalExecIrqConfig_t *pstExec)
{
    static unsigned char nSwDoneFlag;
    static unsigned char u8HvspEnFlag;
    u8 bVar2;
    HalSclIrqExecType_e HVar3;
    u8 *puVar4;
    char *pcVar5;

    HVar3 = pstExec->enType;
    if (pstExec->enIsrType != E_HAL_SCL_IRQ_RT)
    {
        if (pstExec->enIsrType == E_HAL_SCL_IRQ_M2M && (HVar3 == E_HAL_SCLIRQ_EXEC_VSYNC || HVar3 == E_HAL_SCLIRQ_EXEC_DONE))
        {
            HalUtilityW2BYTEMSKDirectAndNoshadow(0x1210bc,(u16)HVar3,1);
            goto LAB_0001f718;
        }
        goto LAB_0001f718;
    }
    if (HVar3 != E_HAL_SCLIRQ_EXEC_DONE)
    {
        if (HVar3 != E_HAL_SCLIRQ_EXEC_ISPEND)
        {
            if (HVar3 == E_HAL_SCLIRQ_EXEC_VSYNC)
            {
                if (gbInputSrcReady != 0)
                    _HalSclIrqSetIsBlankingRegion(0);
                if ((nSwDoneFlag == 0) && (gbPtgen != 0))
                    _HalSclIrqSetIsBlankingRegion(1);
                if (_HalSclIrqQueryPortActInfo(E_HAL_SCL_OUTPUT_PORT0) != 0 || (bVar2 = _HalSclIrqQueryPortActInfo(E_HAL_SCL_OUTPUT_PORT1), (bVar2 & 0x7f) != 0))
                {
                    u8HvspEnFlag = true;
                }
                else
                {
                    bVar2 = _HalSclIrqQueryPortActInfo(E_HAL_SCL_OUTPUT_PORT2);
                    u8HvspEnFlag = (bVar2 & 0x3f) != 0;
                }
                nSwDoneFlag = 0;
                goto LAB_0001f718;
            }
            goto LAB_0001f718;
        }
        gbInputSrcReady = 1;
        if (gbFirstIsrEnable != 0)
        {
            if (_geIrqEnableMode[0] & 0x80)
            {
                HalUtilityW2BYTEMSKDirectAndNoshadow(0x121802,1,0xffff);
                HalUtilityW2BYTEMSKDirectAndNoshadow(0x121802,0,0xffff);
                CamOsPrintf("\0017[%s] [%s] SW Total Reset @:%llu\n", "HAL_SCL_IRQ", "_HalSclIrqExecSCTopHandle", pstExec->u64Time);
            }
            gbFirstIsrEnable = 0;
        }
        if (((_HalSclIrqQueryPortActInfo(E_HAL_SCL_OUTPUT_PORT0) != 0) || (bVar2 = _HalSclIrqQueryPortActInfo(E_HAL_SCL_OUTPUT_PORT1), (bVar2 & 0x7f) != 0)) || (bVar2 = _HalSclIrqQueryPortActInfo(E_HAL_SCL_OUTPUT_PORT2), u8HvspEnFlag != 0 || (bVar2 & 0x3f) != 0))
            goto LAB_0001f718;
    }
    else
        nSwDoneFlag = 1;
    _HalSclIrqSetIsBlankingRegion(1);
LAB_0001f718:
    HVar3 = pstExec->enType;
    bVar2 = (HVar3 == E_HAL_SCLIRQ_EXEC_VSYNC) ? 1 : (HVar3 == E_HAL_SCLIRQ_EXEC_DONE) ? 2 : (HVar3 == E_HAL_SCLIRQ_EXEC_ISPEND) ? 4 : (HVar3 - E_HAL_SCLIRQ_EXEC_MATCHLINE_0 < 3) ? 0x10 : (HVar3 == E_HAL_SCLIRQ_EXEC_OTHERS) ? 0x20 : 0x80;
    if ((gbDbgMessageLv[5] & bVar2) != 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            if (HVar3 == E_HAL_SCLIRQ_EXEC_VSYNC)
            {
                pcVar5 = "VSYNC";
            }
            else if (HVar3 == E_HAL_SCLIRQ_EXEC_DONE)
            {
                pcVar5 = "SC DONE";
            }
            else if (HVar3 == E_HAL_SCLIRQ_EXEC_ISPEND)
            {
                pcVar5 = "ISP DONE";
            }
            else if (HVar3 == E_HAL_SCLIRQ_EXEC_VENST)
            {
                pcVar5 = "VENCST";
            }
            else if (HVar3 == E_HAL_SCLIRQ_EXEC_MATCHLINE_0)
            {
                pcVar5 = "MATCH V0";
            }
            else if (HVar3 == E_HAL_SCLIRQ_EXEC_MATCHLINE_1)
            {
                pcVar5 = "MATCH V1";
            }
            else if (HVar3 == E_HAL_SCLIRQ_EXEC_MATCHLINE_2)
            {
                pcVar5 = "MATCH V2";
            }
            else if (HVar3 == E_HAL_SCLIRQ_EXEC_OTHERS)
            {
                pcVar5 = "OTHERS";
            }
            else
                pcVar5 = "UNKNOWN";
            puVar4 = "\0017[%s] [%s @ %d] IsrType[%d] [%s] Time[%llu]\n";
        }
        else
        {
            if (HVar3 == E_HAL_SCLIRQ_EXEC_VSYNC)
            {
                pcVar5 = "VSYNC";
            }
            else if (HVar3 == E_HAL_SCLIRQ_EXEC_DONE)
            {
                pcVar5 = "SC DONE";
            }
            else if (HVar3 == E_HAL_SCLIRQ_EXEC_ISPEND)
            {
                pcVar5 = "ISP DONE";
            }
            else if (HVar3 == E_HAL_SCLIRQ_EXEC_VENST)
            {
                pcVar5 = "VENCST";
            }
            else if (HVar3 == E_HAL_SCLIRQ_EXEC_MATCHLINE_0)
            {
                pcVar5 = "MATCH V0";
            }
            else if (HVar3 == E_HAL_SCLIRQ_EXEC_MATCHLINE_1)
            {
                pcVar5 = "MATCH V1";
            }
            else if (HVar3 == E_HAL_SCLIRQ_EXEC_MATCHLINE_2)
            {
                pcVar5 = "MATCH V2";
            }
            else if (HVar3 == E_HAL_SCLIRQ_EXEC_OTHERS)
            {
                pcVar5 = "OTHERS";
            }
            else
                pcVar5 = "UNKNOWN";
            puVar4 = "\0014[%s] [%s @ %d] IsrType[%d] [%s] Time[%llu]\n";
        }
        CamOsPrintf(puVar4,"HAL_SCL_IRQ","HalSclIrqExecHandle",0xcd,pstExec->enIsrType,pcVar5, pstExec->u64Time);
    }
}

unsigned char HalSclIrqQueryInfo(void *pvCtxIn, HalQueryIrqConfig_t *pstQuery)
{
    u16 uVar1;
    u16 uVar2;
    u8 *puVar3;
    unsigned long uVar4;
    HalSclIrqEnableType_e HVar5;
    u32 uVar6;
    u32 uVar7;
    HalVpeDmaPort_e HVar8;
    char *pcVar9;
    u32 uVar10;
    u8 uVar11;
    bool bVar12;

    switch (pstQuery->enType)
    {
        case E_HAL_SCLIRQ_QUERY_VSYNC:
            uVar10 = (pstQuery->enIsrType != E_HAL_SCL_IRQ_M2M) ? 0x10 : 1;
            goto LAB_0001f3d0;
        case E_HAL_SCLIRQ_QUERY_DONE:
            HVar5 = pstQuery->enIsrType;
            uVar7 = m_u32SclSrcSel[HVar5];
            if (3 < uVar7)
            {
                uVar11 = 1;
                CamOsPrintf("\0017[%s] [%s @ %d] Isr [%d] Ctx is NULL\n", "HAL_SCL_IRQ", __FUNCTION__, 0xeb, HVar5);
                goto LAB_0001f404;
            }
            uVar10 = (u32)m_u64CpuIrqCheckFrmEndSig[HVar5][uVar7];
            uVar6 = *(u32 *)((int)m_u64CpuIrqCheckFrmEndSig[HVar5] + uVar7 * 8 + 4);
            break;
        case E_HAL_SCLIRQ_QUERY_VENCFRMST:
            uVar10 = 0x8000;
            goto LAB_0001f3d0;
        case E_HAL_SCLIRQ_QUERY_MATCHLINE_0:
            if (-1 < (int)(_geIrqEnableMode[pstQuery->enIsrType] << 0x1f))
                goto LAB_0001f5b8;
            uVar10 = 0;
            uVar6 = 0x400;
            break;
        case E_HAL_SCLIRQ_QUERY_MATCHLINE_1:
            if (-1 < (int)(_geIrqEnableMode[pstQuery->enIsrType] << 0x1e))
                goto LAB_0001f5b8;
            uVar10 = 0;
            uVar6 = 0x800;
            break;
        case E_HAL_SCLIRQ_QUERY_MATCHLINE_2:
            if (-1 < (int)(_geIrqEnableMode[pstQuery->enIsrType] << 0x1d))
                goto LAB_0001f5b8;
            uVar10 = 0;
            uVar6 = 0x1000;
            break;
        case E_HAL_SCLIRQ_QUERY_OTHERS:
        LAB_0001f5b8:
            uVar10 = 0;
        LAB_0001f3d0:
            uVar6 = 0;
            break;
        case E_HAL_SCLIRQ_QUERY_PORT_ACT:
            uVar4 = 0x1211ba;
            if (pstQuery->enIsrType != E_HAL_SCL_IRQ_M2M)
                uVar4 = 0x1211b6;
            HVar8 = pstQuery->enPortId;
            if (HVar8 == E_HAL_SCL_OUTPUT_PORT0)
            {
            LAB_0001f4c8:
                uVar2 = 1;
            }
            else if (HVar8 == E_HAL_SCL_OUTPUT_PORT1)
            {
            LAB_0001f61e:
                uVar2 = 2;
            }
            else
            {
                if (HVar8 == E_HAL_SCL_OUTPUT_PORT2)
                    goto LAB_0001f622;
                if (HVar8 != E_HAL_SCL_INPUT_PORT)
                {
                    uVar10 = 0x11c;
                LAB_0001f4de:
                    uVar11 = 3;
                    CamOsPrintf("\0014\x1b[1;31m[%s] [%s @ %d] HW Not Support Port [%d]\n\x1b[m", "HAL_SCL_IRQ", __FUNCTION__, uVar10, HVar8);
                    *(u32 *)&pstQuery->u64QueryAns = 0;
                    *(u32 *)((int)&pstQuery->u64QueryAns + 4) = 0;
                    goto LAB_0001f404;
                }
            LAB_0001f4c4:
                uVar2 = 0;
            }
            goto LAB_0001f4ca;
        case E_HAL_SCLIRQ_QUERY_PORT_DONE:
            uVar4 = 0x1211b8;
            if (pstQuery->enIsrType != E_HAL_SCL_IRQ_M2M)
                uVar4 = 0x1211b4;
            HVar8 = pstQuery->enPortId;
            if (HVar8 == E_HAL_SCL_OUTPUT_PORT0)
                goto LAB_0001f4c8;
            if (HVar8 == E_HAL_SCL_OUTPUT_PORT1)
                goto LAB_0001f61e;
            if (HVar8 != E_HAL_SCL_OUTPUT_PORT2)
            {
                if (HVar8 != E_HAL_SCL_INPUT_PORT)
                {
                    uVar10 = 299;
                    goto LAB_0001f4de;
                }
                goto LAB_0001f4c4;
            }
        LAB_0001f622:
            uVar2 = 4;
        LAB_0001f4ca:
            uVar1 = HalUtilityR2BYTEDirect(uVar4);
            bVar12 = (uVar1 & uVar2) != 0;
            uVar11 = 0;
            *(u32 *)&pstQuery->u64QueryAns = (u32)bVar12;
            *(u32 *)((int)&pstQuery->u64QueryAns + 4) = 0;
            goto LAB_0001f404;
        case E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_Y:
            HVar8 = pstQuery->enPortId;
            if (HVar8 == E_HAL_SCL_OUTPUT_PORT0)
            {
                uVar4 = 0x121310;
            }
            else if (HVar8 == E_HAL_SCL_OUTPUT_PORT1)
            {
                uVar4 = 0x1213a0;
            }
            else if (HVar8 != E_HAL_SCL_OUTPUT_PORT2)
            {
                if (HVar8 != E_HAL_SCL_INPUT_PORT)
                {
                    uVar10 = 0x139;
                    goto LAB_0001f4de;
                }
                uVar4 = 0x122f40;
            }
            else
                uVar4 = 0x121410;
            uVar4 = HalUtilityR4BYTEDirect(uVar4);
            *(unsigned long *)&pstQuery->u64QueryAns = uVar4 << 3;
            *(unsigned long *)((int)&pstQuery->u64QueryAns + 4) = uVar4 >> 0x1d;
            goto LAB_0001f544;
        case E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_C:
            HVar8 = pstQuery->enPortId;
            if (HVar8 == E_HAL_SCL_OUTPUT_PORT0)
            {
                uVar4 = 0x121320;
            }
            else if (HVar8 == E_HAL_SCL_OUTPUT_PORT1)
            {
                uVar4 = 0x1213b0;
            }
            else if (HVar8 != E_HAL_SCL_OUTPUT_PORT2)
            {
                if (HVar8 != E_HAL_SCL_INPUT_PORT)
                {
                    uVar10 = 0x147;
                    goto LAB_0001f4de;
                }
                uVar4 = 0x122f50;
            }
            else
                uVar4 = 0x121420;
            uVar4 = HalUtilityR4BYTEDirect(uVar4);
            *(unsigned long *)&pstQuery->u64QueryAns = uVar4 << 3;
            *(unsigned long *)((int)&pstQuery->u64QueryAns + 4) = uVar4 >> 0x1d;
            goto LAB_0001f544;
        case E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_V:
            HVar8 = pstQuery->enPortId;
            if (HVar8 == E_HAL_SCL_OUTPUT_PORT0)
            {
                uVar4 = 0x122570;
            }
            else if (HVar8 == E_HAL_SCL_OUTPUT_PORT1)
            {
                uVar4 = 0x122590;
            }
            else if (HVar8 != E_HAL_SCL_OUTPUT_PORT2)
            {
                if (HVar8 != E_HAL_SCL_INPUT_PORT)
                {
                    uVar10 = 0x155;
                    goto LAB_0001f4de;
                }
                uVar4 = 0x122580;
            }
            else
                uVar4 = 0x1225b0;
            uVar4 = HalUtilityR4BYTEDirect(uVar4);
            *(unsigned long *)&pstQuery->u64QueryAns = uVar4 << 3;
            *(unsigned long *)((int)&pstQuery->u64QueryAns + 4) = uVar4 >> 0x1d;
            goto LAB_0001f544;
        case E_HAL_SCLIRQ_QUERY_WAIT_FENCE:
            uVar4 = 0x1210b6;
            goto LAB_0001f5a6;
        case E_HAL_SCLIRQ_QUERY_PROC_FENCE:
            uVar4 = 0x1210b4;
        LAB_0001f5a6:
            uVar2 = HalUtilityR2BYTEDirect(uVar4);
            uVar11 = 0;
            *(u32 *)&pstQuery->u64QueryAns = (u32)uVar2;
            *(u32 *)((int)&pstQuery->u64QueryAns + 4) = 0;
            goto LAB_0001f404;
        case E_HAL_SCLIRQ_QUERY_IRQ_TOP_NUM:
            bVar12 = pstQuery->enIsrType == E_HAL_SCL_IRQ_M2M;
            uVar11 = 0;
            *(u32 *)&pstQuery->u64QueryAns = (u32)bVar12;
            *(u32 *)((int)&pstQuery->u64QueryAns + 4) = 0;
            goto LAB_0001f404;
        default:
            uVar11 = 4;
            CamOsPrintf("\0014\x1b[1;31m[%s] [%s @ %d] Query Type [%d] not Supported\n\x1b[m", "HAL_SCL_IRQ", __FUNCTION__, 0x164, pstQuery->enType);
            *(u32 *)&pstQuery->u64QueryAns = 0;
            *(u32 *)((int)&pstQuery->u64QueryAns + 4) = 0;
            goto LAB_0001f404;
    }
    *(u32 *)&pstQuery->u64QueryAns = uVar10;
    *(u32 *)((int)&pstQuery->u64QueryAns + 4) = uVar6;
LAB_0001f544:
    uVar11 = 0;
LAB_0001f404:
    if (!(gbDbgMessageLv[8] & 0x8))
        return uVar11;
    HVar8 = pstQuery->enPortId;
    if (gbDbgMessageLv[6] != 0)
    {
        if (HVar8 >= E_HAL_DMA_PORT_MAX)
        {
            pcVar9 = "NOT SUPPORT PORT";
        }
        else if (HVar8 == E_HAL_SCL_OUTPUT_PORT0)
        {
            pcVar9 = "PORT0";
        }
        else
            pcVar9 = (HVar8 == E_HAL_SCL_OUTPUT_PORT1) ? "PORT1" : (HVar8 == E_HAL_SCL_OUTPUT_PORT2) ? "PORT2" : "INPUTPORT";
        puVar3 = "\0014[%s] [%s @ %d] IsrType [%d] Port [%s] QueryType [%d] Ans [%llx] Ret [%d]\n";
    }
    else
    {
        if (HVar8 < E_HAL_DMA_PORT_MAX)
        {
            if (HVar8 == E_HAL_SCL_OUTPUT_PORT0)
            {
                pcVar9 = "PORT0";
            }
            else if (HVar8 == E_HAL_SCL_OUTPUT_PORT1)
            {
                pcVar9 = "PORT1";
            }
            else if (HVar8 == E_HAL_SCL_OUTPUT_PORT2)
            {
                pcVar9 = "PORT2";
            }
            else
                pcVar9 = "INPUTPORT";
        }
        else
            pcVar9 = "NOT SUPPORT PORT";
        puVar3 = "\0017[%s] [%s @ %d] IsrType [%d] Port [%s] QueryType [%d] Ans [%llx] Ret [%d]\n";
    }
    CamOsPrintf(puVar3,"HAL_SCL_IRQ","HalSclIrqQueryInfo",0x16a,pstQuery->enIsrType,pcVar9, pstQuery->enType, pstQuery->u64QueryAns, uVar11);
    return uVar11;
}

short unsigned int HalSclIrqGetRegVal(long unsigned int u32Reg)
{
    return u32Reg ? HalUtilityR2BYTEDirect(u32Reg) : 0;
}

void HalSclIrqSetReg(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask)
{
    HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg, u16Val, u16Mask);
}

void HalSclIrqSetSrcSelCtxByIsrType(HalSclIrqEnableType_e enIsrType, long unsigned int u32SrcSel)
{
    if (enIsrType < E_HAL_SCL_IRQ_TYPE)
    {
        m_u32SclSrcSel[enIsrType] = u32SrcSel;
    }
}

short unsigned int HalSclIrqGetRtCmdqIrqCheckFrmEndBit(long unsigned int u32SrcSel)
{
    if (u32SrcSel >= 4)
        return 0;
    return m_u16RtCmdqIrqCheckFrmEndBit[u32SrcSel];
}

short unsigned int HalSclIrqGetM2MCmdqIrqCheckFrmEndBit(long unsigned int u32SrcSel)
{
    if (u32SrcSel >= 4)
        return 0;
    return m_u16M2mCmdqIrqCheckFrmEndBit[u32SrcSel];
}

void HalSclIrqGetInterruptRegInfo(HalSclIrqScTopType_e enTopType)
{
    u16 uVar1;
    u16 uVar2;
    u16 uVar3;
    u16 uVar4;
    u16 uVar5;
    u16 uVar6;
    u16 uVar7;
    u16 uVar8;
    u16 uVar9;
    u16 uVar10;
    u16 uVar11;
    u16 uVar12;
    u16 uVar13;
    u16 uVar14;
    u16 uVar15;
    u16 uVar16;
    u16 uVar17;
    u16 uVar18;
    unsigned long u32Reg;

    uVar1 = HalUtilityR2BYTEDirect(0x121820);
    uVar2 = HalUtilityR2BYTEDirect(0x121822);
    uVar3 = HalUtilityR2BYTEDirect(0x121824);
    if (enTopType == E_HAL_SCLIRQ_SCTOP_0)
    {
        uVar4 = HalUtilityR2BYTEDirect(0x121810);
        uVar5 = HalUtilityR2BYTEDirect(0x121812);
        uVar6 = HalUtilityR2BYTEDirect(0x121814);
        uVar7 = HalUtilityR2BYTEDirect(0x121816);
        uVar8 = HalUtilityR2BYTEDirect(0x121818);
        uVar9 = HalUtilityR2BYTEDirect(0x12181a);
        uVar10 = HalUtilityR2BYTEDirect(0x121826);
        uVar11 = HalUtilityR2BYTEDirect(0x121828);
        u32Reg = 0x12182a;
    }
    else if (enTopType == E_HAL_SCLIRQ_SCTOP_1)
    {
        uVar4 = HalUtilityR2BYTEDirect(0x121890);
        uVar5 = HalUtilityR2BYTEDirect(0x121892);
        uVar6 = HalUtilityR2BYTEDirect(0x121894);
        uVar7 = HalUtilityR2BYTEDirect(0x121896);
        uVar8 = HalUtilityR2BYTEDirect(0x121898);
        uVar9 = HalUtilityR2BYTEDirect(0x12189a);
        uVar10 = HalUtilityR2BYTEDirect(0x1218a2);
        uVar11 = HalUtilityR2BYTEDirect(0x1218a4);
        u32Reg = 0x1218a6;
    }
    else
    {
        if (enTopType != E_HAL_SCLIRQ_SCTOP_2)
        {
            uVar9 = 0;
            uVar4 = 0;
            uVar12 = 0;
            uVar5 = uVar4;
            uVar7 = uVar4;
            uVar8 = uVar4;
            uVar10 = uVar4;
            uVar11 = uVar4;
            uVar6 = uVar4;
            goto LAB_0001f9e4;
        }
        uVar4 = HalUtilityR2BYTEDirect(0x1218a8);
        uVar5 = HalUtilityR2BYTEDirect(0x1218aa);
        uVar6 = HalUtilityR2BYTEDirect(0x1218ac);
        uVar7 = HalUtilityR2BYTEDirect(0x1218ae);
        uVar8 = HalUtilityR2BYTEDirect(0x1218b0);
        uVar9 = HalUtilityR2BYTEDirect(0x1218b2);
        uVar10 = HalUtilityR2BYTEDirect(0x1218ba);
        uVar11 = HalUtilityR2BYTEDirect(0x1218bc);
        u32Reg = 0x1218be;
    }
    uVar12 = HalUtilityR2BYTEDirect(u32Reg);
LAB_0001f9e4:
    uVar13 = HalUtilityR2BYTEDirect(0x121838);
    uVar14 = HalUtilityR2BYTEDirect(0x12183a);
    uVar15 = HalUtilityR2BYTEDirect(0x12183c);
    uVar16 = HalUtilityR2BYTEDirect(0x12183e);
    uVar17 = HalUtilityR2BYTEDirect(0x121804);
    uVar18 = HalUtilityR2BYTEDirect(0x121566);
    CamOsPrintf("\0014\033[1;31m[%s] Mask[%x][%x][%x] Force[%x][%x][%x] Clear[%x][%x][%x] Flag[%x][%x][%x]\n\033[m", "HAL_SCL_IRQ", uVar4, uVar5, uVar6, uVar7, uVar8, uVar9, uVar1, uVar2, uVar3, uVar10, uVar11, uVar12);
    CamOsPrintf("\0014\033[1;31m[%s] CMDQ Mask[%x] Force[%x] Clear[%x] Flag[%x] SrcSel[%x] ChkSig[%x]\n\033[m", "HAL_SCL_IRQ", uVar13, uVar14, uVar15, uVar16, uVar17, uVar18);
}

long long unsigned int HalSclIrqGetFlag(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ)
{
    u32 uVar2;
    u32 uVar3;
    unsigned long uVar4;

    if (enTopType != E_HAL_SCLIRQ_SCTOP_1)
    {
        uVar4 = 0x121826;
        if (enTopType == E_HAL_SCLIRQ_SCTOP_2)
            uVar4 = 0x1218ba;
    }
    else
        uVar4 = 0x1218a2;
    uVar3 = 0;
    if ((u32)u64IRQ != 0)
        uVar3 = HalUtilityR4BYTEDirect(uVar4) & (u32)u64IRQ;
    uVar2 = 0;
    if (!(u64IRQ & 0xffff00000000))
        return (((u64)(u32)(uVar2) << 32) | (u32)(uVar3));
    uVar4 = HalUtilityR4BYTEDirect(uVar4 + 4);
    uVar2 = uVar4 & (u32)(u64IRQ >> 0x20) & 0xffff;
    return (((u64)(u32)(uVar2) << 32) | (u32)(uVar3));
}

void HalSclIrqSetClear(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ, unsigned char bClear)
{
    short unsigned int u16Mask;

    if (u64IRQ & 0xFFFF)
    {
        u16Mask = (u64IRQ) & 0xFFFF;
        HalUtilityW2BYTEMSKDirectAndNoshadow(REG_SC_TOP_INT_CLEAR, bClear ? u16Mask : 0, bClear ? u16Mask : 0xFFFF);
    }
    if (u64IRQ & 0xFFFF0000)
    {
        u16Mask = (u64IRQ >> 16) & 0xFFFF;
        HalUtilityW2BYTEMSKDirectAndNoshadow(REG_SC_TOP_INT_CLEAR + 2, bClear ? u16Mask : 0, bClear ? u16Mask : 0xFFFF);
    }
    if (u64IRQ & 0xFFFF00000000ULL)
    {
        u16Mask = (u64IRQ >> 32) & 0xFFFF;
        HalUtilityW2BYTEMSKDirectAndNoshadow(REG_SC_TOP_INT_CLEAR + 4, bClear ? u16Mask : 0, bClear ? u16Mask : 0xFFFF);
    }
}

void HalSclIrqSetMask(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ, unsigned char bMask)
{
    u16 uVar1;
    u16 uVar2;
    unsigned long u32Reg;

    if (enTopType == E_HAL_SCLIRQ_SCTOP_1)
    {
        u32Reg = 0x121890;
    }
    else
    {
        u32Reg = 0x121810;
        if (enTopType == E_HAL_SCLIRQ_SCTOP_2)
        {
            u32Reg = 0x1218a8;
        }
    }
    if (u64IRQ & 0xffff)
    {
        uVar1 = (u16)u64IRQ;
        if (bMask == 0)
        {
            uVar1 = 0;
        }
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg,uVar1,(u16)u64IRQ);
    }
    if (u64IRQ & 0xffff0000)
    {
        uVar2 = (u16)(u64IRQ >> 0x10);
        uVar1 = uVar2;
        if (bMask == 0)
        {
            uVar1 = 0;
        }
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg + 2,uVar1,uVar2);
    }
    if (u64IRQ & 0xffff00000000)
    {
        uVar2 = (u16)(u64IRQ >> 0x20);
        uVar1 = uVar2;
        if (bMask == 0)
        {
            uVar1 = 0;
        }
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg + 4,uVar1,uVar2);
        return;
    }
}

long long unsigned int HalSclIrqGetMask(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ)
{
    u16 uVar1;
    u32 uVar2;
    u32 uVar3;
    unsigned long u32Reg;

    uVar2 = u64IRQ;
    if (enTopType != E_HAL_SCLIRQ_SCTOP_1)
    {
        u32Reg = 0x121810;
        if (enTopType == E_HAL_SCLIRQ_SCTOP_2)
            u32Reg = 0x1218a8;
    }
    else
        u32Reg = 0x121890;
    uVar3 = uVar2 & 0xffff;
    if (u64IRQ & 0xffff)
    {
        uVar1 = HalUtilityR2BYTEDirect(u32Reg);
        uVar3 = uVar1 & uVar2;
    }
    if (u64IRQ & 0xffff0000)
    {
        uVar1 = HalUtilityR2BYTEDirect(u32Reg + 2);
        uVar3 = uVar3 | (uVar1 & uVar2 >> 0x10) << 0x10;
    }
    uVar2 = 0;
    if (!(u64IRQ & 0xffff00000000))
        return (((u64)(uVar2) << 32) | (uVar3));
    uVar1 = HalUtilityR2BYTEDirect(u32Reg + 4);
    uVar2 = uVar1 & (u64IRQ >> 0x20);
    return (((u64)(uVar2) << 32) | (uVar3));
}

short unsigned int HalSclIrqCmdqGetFlag(HalSclIrqCMDQType_e enCmdTopType, short unsigned int u16IRQ)
{
    u16 uVar1;

    uVar1 = HalUtilityR2BYTEDirect(0x12183e);
    return uVar1 & u16IRQ;
}

void HalSclIrqCmdqSetClear(HalSclIrqCMDQType_e enCmdTopType, short unsigned int u16IRQ, unsigned char bClear)
{
    u16 u16Val;

    u16Val = u16IRQ;
    if (bClear == 0)
    {
        u16Val = 0;
    }
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x12183c,u16Val,u16IRQ);
}

void HalSclIrqCmdqSetMask(HalSclIrqCMDQType_e enCmdTopType, short unsigned int u16IRQ, unsigned char bMask)
{
    u16 u16Val;

    u16Val = u16IRQ;
    if (bMask == 0)
    {
        u16Val = 0;
    }
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x121838,u16Val,u16IRQ);
}

short unsigned int HalSclIrqCmdqGetMask(HalSclIrqCMDQType_e enCmdTopType, short unsigned int u16IRQ)
{
    u16 uVar1;

    uVar1 = HalUtilityR2BYTEDirect(0x121838);
    return uVar1 & u16IRQ;
}
