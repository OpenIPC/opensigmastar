#include "../../../common/inc/hal_scl_enum.h"
#include "../inc/hal_scl_st.h"
#include "../../../../drv/scl/inc/scl_dbg.h"
#include "../inc/hal_utility.h"
#include "cam_os_wrapper.h"
#include "../../../../drv/scl/inc/linux/drv_scl_os.h"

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

unsigned char _HalSclIrqQueryPortEnableInfo(HalVpeDmaPort_e enPort);
void _HalSclIrqSetIsBlankingRegion(unsigned char bBk);
void _HalSclIrqExecM2MTopHandle(void *pCtx, HalExecIrqConfig_t *pstExec);
void _HalSclIrqExecSCTopHandle(void *pCtx, HalExecIrqConfig_t *pstExec);
void HalSclIrqInit(void);
unsigned char HalSclIrqIsDvFlag(HalSclIrqEnableType_e enIsrType, long long unsigned int u64Flag);
void HalSclIrqFlagCondition(HalSclIrqEnableType_e enIsrType, long long unsigned int *pu64Flag);
void HalSclIrqOnOffOthers(HalSclIrqScTopType_e enType, unsigned char bEn);
void HalSclIrqExecHandle(void *pCtx, HalExecIrqConfig_t *pstExec);
unsigned char HalSclIrqQueryInfo(void *pCtx, HalQueryIrqConfig_t *pstQuery);
unsigned char HalSclIrqSetWaitDone(void *pCtx, HalSclWaitDoneType_e enWait);
long long unsigned int HalSclIrqGetFlag(HalSclIrqScTopType_e enType, long long unsigned int u64IRQ);
void HalSclIrqSetClear(HalSclIrqScTopType_e enType, long long unsigned int u64IRQ, unsigned char bEn);
short unsigned int HalSclIrqGetRegVal(long unsigned int u32Reg);
inline void HalSclIrqSetReg(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);
void HalSclIrqSetMask(HalSclIrqScTopType_e enType, long long unsigned int u64IRQ, unsigned char bMask);
long long unsigned int HalSclIrqGetMask(HalSclIrqScTopType_e enType, long long unsigned int u64IRQ);
void HalSclIrqCmdqSetMask(HalSclIrqCMDQType_e enType, short unsigned int u16IRQ, unsigned char bMask);
void HalSclIrqCmdqSetClear(HalSclIrqCMDQType_e enType, short unsigned int u16IRQ, unsigned char bEn);
short unsigned int HalSclIrqCmdqGetFlag(HalSclIrqCMDQType_e enType, short unsigned int u16IRQ);
short unsigned int HalSclIrqCmdqGetMask(HalSclIrqCMDQType_e enType, short unsigned int u16IRQ);

unsigned char gbInputSrcReady;

unsigned char gbFirstIsrEnable;

static long unsigned int m_u32SclSrcSel[2] = {4, 4};

const const long long unsigned int m_u64CpuIrqCheckFrmEndSig[2][4] = {{4, 4, 4, 2}, {4, 4, 2, 4}};

const const short unsigned int m_u16RtCmdqIrqCheckFrmEndBit[4] = {2, 2, 2, 1};

const const short unsigned int m_u16M2mCmdqIrqCheckFrmEndBit[4] = {512, 512, 256, 512};

unsigned char _HalSclIrqQueryPortEnableInfo(HalVpeDmaPort_e enPort)
{
    HalQueryIrqConfig_t stQ;

    stQ.enType = E_HAL_SCLIRQ_QUERY_PORT_ACT;
    stQ.enIsrType = E_HAL_SCL_IRQ_RT;
    stQ.enPortId = enPort;
    HalSclIrqQueryInfo(NULL,&stQ);
    return *(u32 *)((char *)&stQ.u64QueryAns + 4) != 0 || (int)stQ.u64QueryAns != 0;
}

void _HalSclIrqSetIsBlankingRegion(unsigned char bBk)
{
    u16 u16Val;

    if (bBk == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 2;
    }
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x1210b2,u16Val,2);
}

void _HalSclIrqExecM2MTopHandle(void *pCtx, HalExecIrqConfig_t *pstExec)
{
    if (pstExec->enType == E_HAL_SCLIRQ_EXEC_VSYNC)
    {
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x1210BC, 0, 0x1);
    }
    else if (pstExec->enType == E_HAL_SCLIRQ_EXEC_DONE)
    {
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x1210BC, 0x1, 0x1);
    }
}

void _HalSclIrqExecSCTopHandle(void *pCtx, HalExecIrqConfig_t *pstExec)
{
    static unsigned char nSwDoneFlag;
    static unsigned char u8HvspEnFlag;
    u8 uVar1;
    u8 bVar2;
    HalSclIrqExecType_e HVar3;

    HVar3 = pstExec->enType;
    if (HVar3 == E_HAL_SCLIRQ_EXEC_DONE)
    {
        nSwDoneFlag = 1;
    }
    else
    {
        if (HVar3 == E_HAL_SCLIRQ_EXEC_VSYNC)
        {
            if (gbInputSrcReady != 0)
            {
                _HalSclIrqSetIsBlankingRegion(0);
            }
            if ((nSwDoneFlag == 0) && (gbPtgen != 0))
            {
                _HalSclIrqSetIsBlankingRegion(1);
            }
            uVar1 = _HalSclIrqQueryPortEnableInfo(E_HAL_SCL_OUTPUT_PORT0);
            if ((uVar1 == 0) && (bVar2 = _HalSclIrqQueryPortEnableInfo(E_HAL_SCL_OUTPUT_PORT1), (bVar2 & 0x7f) == 0))
            {
                bVar2 = _HalSclIrqQueryPortEnableInfo(E_HAL_SCL_OUTPUT_PORT2);
                if ((bVar2 & 0x3f) == 0)
                {
                    u8HvspEnFlag = 0;
                }
                else
                {
                    u8HvspEnFlag = 1;
                }
            }
            else
            {
                u8HvspEnFlag = 1;
            }
            nSwDoneFlag = 0;
            return;
        }
        if (HVar3 != E_HAL_SCLIRQ_EXEC_ISPEND)
        {
            return;
        }
        gbInputSrcReady = 1;
        if (gbFirstIsrEnable != 0)
        {
            if ((int)(_geIrqEnableMode[pstExec->enIsrType] << 0x18) < 0)
            {
                HalUtilityW2BYTEMSKDirectAndNoshadow(0x121802,1,0xffff);
                HalUtilityW2BYTEMSKDirectAndNoshadow(0x121802,0,0xffff);
            }
            CamOsPrintf("\0017[VPESCL]%s SW Reset @:%llu\n",__FUNCTION__,(int)pstExec->u64Time, *(u32 *)((int)&pstExec->u64Time + 4));
            gbFirstIsrEnable = 0;
        }
        uVar1 = _HalSclIrqQueryPortEnableInfo(E_HAL_SCL_OUTPUT_PORT0);
        if ((((uVar1 != 0) || (bVar2 = _HalSclIrqQueryPortEnableInfo(E_HAL_SCL_OUTPUT_PORT1), (bVar2 & 0x7f) != 0)) || (bVar2 = _HalSclIrqQueryPortEnableInfo(E_HAL_SCL_OUTPUT_PORT2), (bVar2 & 0x3f) != 0)) || (u8HvspEnFlag != 0))
        {
            return;
        }
    }
    _HalSclIrqSetIsBlankingRegion(1);
}

void HalSclIrqInit(void)
{
    _HalSclIrqSetIsBlankingRegion(1);
    gbInputSrcReady = 0;
    gbPtgen = 0;
    gbFirstIsrEnable = 0;
}

unsigned char HalSclIrqIsDvFlag(HalSclIrqEnableType_e enIsrType, long long unsigned int u64Flag)
{
    return ((u32)u64Flag & 0x14) == 0x14;
}

void HalSclIrqFlagCondition(HalSclIrqEnableType_e enIsrType, long long unsigned int *pu64Flag)
{
    if (((u32)*pu64Flag & 0x14) == 0x14)
    {
        *(u32 *)pu64Flag = (u32)*pu64Flag & 0xfffffffb;
        *(u32 *)((int)pu64Flag + 4) = *(u32 *)((int)pu64Flag + 4);
    }
}

void HalSclIrqOnOffOthers(HalSclIrqScTopType_e enType, unsigned char bEn)
{
    if (enType == E_HAL_SCLIRQ_SCTOP_0)
    {
        gbFirstIsrEnable = bEn;
    }
}

void HalSclIrqExecHandle(void *pCtx, HalExecIrqConfig_t *pstExec)
{
    HalSclIrqExecType_e HVar1;
    char *a0;
    u8 bVar2;
    char *a3;

    if (pstExec->enIsrType == E_HAL_SCL_IRQ_RT)
    {
        _HalSclIrqExecSCTopHandle(pCtx,pstExec);
    }
    else if (pstExec->enIsrType == E_HAL_SCL_IRQ_M2M)
    {
        _HalSclIrqExecM2MTopHandle(pCtx,pstExec);
    }
    HVar1 = pstExec->enType;
    if (HVar1 == E_HAL_SCLIRQ_EXEC_VSYNC)
    {
        bVar2 = 1;
    }
    else if (HVar1 == E_HAL_SCLIRQ_EXEC_DONE)
    {
        bVar2 = 2;
    }
    else if (HVar1 == E_HAL_SCLIRQ_EXEC_ISPEND)
    {
        bVar2 = 4;
    }
    else if (HVar1 - E_HAL_SCLIRQ_EXEC_MATCHLINE_0 < 3)
    {
        bVar2 = 0x10;
    }
    else if (HVar1 == E_HAL_SCLIRQ_EXEC_OTHERS)
    {
        bVar2 = 0x20;
    }
    else
    {
        bVar2 = 0x80;
    }
    if ((bVar2 & gbDbgMessageLv[5]) != 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            if (HVar1 == E_HAL_SCLIRQ_EXEC_VSYNC)
            {
                a3 = "VSYNC";
            }
            else if (HVar1 == E_HAL_SCLIRQ_EXEC_DONE)
            {
                a3 = "SC DONE";
            }
            else if (HVar1 == E_HAL_SCLIRQ_EXEC_ISPEND)
            {
                a3 = "ISP DONE";
            }
            else if (HVar1 == E_HAL_SCLIRQ_EXEC_VENST)
            {
                a3 = "VENCST";
            }
            else if (HVar1 == E_HAL_SCLIRQ_EXEC_MATCHLINE_0)
            {
                a3 = "MATCH V0";
            }
            else if (HVar1 == E_HAL_SCLIRQ_EXEC_MATCHLINE_1)
            {
                a3 = "MATCH V1";
            }
            else if (HVar1 == E_HAL_SCLIRQ_EXEC_MATCHLINE_2)
            {
                a3 = "MATCH V2";
            }
            else
            {
                a3 = "OTHERS";
                if (HVar1 != E_HAL_SCLIRQ_EXEC_OTHERS)
                {
                    a3 = "UNKNOWN";
                }
            }
            a0 = "\0017[VPESCL]%s %d %s!!@:%llu\n";
        }
        else
        {
            if (HVar1 == E_HAL_SCLIRQ_EXEC_VSYNC)
            {
                a3 = "VSYNC";
            }
            else if (HVar1 == E_HAL_SCLIRQ_EXEC_DONE)
            {
                a3 = "SC DONE";
            }
            else if (HVar1 == E_HAL_SCLIRQ_EXEC_ISPEND)
            {
                a3 = "ISP DONE";
            }
            else if (HVar1 == E_HAL_SCLIRQ_EXEC_VENST)
            {
                a3 = "VENCST";
            }
            else if (HVar1 == E_HAL_SCLIRQ_EXEC_MATCHLINE_0)
            {
                a3 = "MATCH V0";
            }
            else if (HVar1 == E_HAL_SCLIRQ_EXEC_MATCHLINE_1)
            {
                a3 = "MATCH V1";
            }
            else if (HVar1 == E_HAL_SCLIRQ_EXEC_MATCHLINE_2)
            {
                a3 = "MATCH V2";
            }
            else
            {
                a3 = "OTHERS";
                if (HVar1 != E_HAL_SCLIRQ_EXEC_OTHERS)
                {
                    a3 = "UNKNOWN";
                }
            }
            a0 = "\0014[VPESCL]%s %d %s!!@:%llu\n";
        }
        CamOsPrintf(a0,__FUNCTION__,pstExec->enIsrType,a3,pstExec->u64Time);
    }
}

unsigned char HalSclIrqQueryInfo(void *pCtx, HalQueryIrqConfig_t *pstQuery)
{
    u16 uVar1;
    u16 uVar2;
    u32 uVar3;
    char *a0;
    unsigned long uVar4;
    HalVpeDmaPort_e HVar5;
    int a2;
    u32 uVar6;
    HalSclIrqEnableType_e HVar7;
    u32 uVar8;
    char *a3;
    u8 uVar9;

    switch(pstQuery->enType)
    {
        case E_HAL_SCLIRQ_QUERY_VSYNC:
        uVar6 = 0x10;
        break;
        case E_HAL_SCLIRQ_QUERY_DONE:
        uVar6 = 4;
        break;
        case E_HAL_SCLIRQ_QUERY_VENCFRMST:
        uVar6 = 0x8000;
        break;
        case E_HAL_SCLIRQ_QUERY_OTHERS:
        case E_HAL_SCLIRQ_QUERY_ISPEND:
        case E_HAL_SCLIRQ_QUERY_AFF:
        case E_HAL_SCLIRQ_QUERY_WAIT_FENCE:
        uVar6 = 0;
        break;
        default:
        uVar9 = 4;
        CamOsPrintf("\0014\x1b[1;31m[HALSCL]%s @:%d, Query Type not Supported:%d \n\x1b[m", __FUNCTION__,0x113,pstQuery->enType);
        *(u32 *)&pstQuery->u64QueryAns = 0;
        *(u32 *)((int)&pstQuery->u64QueryAns + 4) = 0;
        goto LAB_0001e402;
        case E_HAL_SCLIRQ_QUERY_MATCHLINE_1:
        uVar6 = 0;
        if (pstQuery->enPortId == E_HAL_SCL_OUTPUT_PORT0)
        {
            uVar8 = 0x400;
        }
        else
        {
            if (pstQuery->enPortId != E_HAL_SCL_OUTPUT_PORT1) break;
            uVar8 = 0x800;
        }
        goto LAB_0001e3d6;
        case E_HAL_SCLIRQ_QUERY_MATCHLINE_2:
        uVar6 = 0;
        if (pstQuery->enPortId == E_HAL_SCL_OUTPUT_PORT0)
        {
            uVar8 = 0x1000;
        }
        else
        {
            if (pstQuery->enPortId != E_HAL_SCL_OUTPUT_PORT1) break;
            uVar8 = 0x2000;
        }
        goto LAB_0001e3d6;
        case E_HAL_SCLIRQ_QUERY_PORT_ACT:
        HVar5 = pstQuery->enPortId;
        if (HVar5 == E_HAL_SCL_OUTPUT_PORT0)
        {
            uVar2 = 1;
        }
        else if (HVar5 == E_HAL_SCL_OUTPUT_PORT1)
        {
            uVar2 = 2;
        }
        else if (HVar5 == E_HAL_SCL_OUTPUT_PORT2)
        {
            uVar2 = 4;
        }
        else
        {
            uVar2 = 0;
        }
        uVar1 = HalUtilityR2BYTEDirect(0x1211b6);
        if ((uVar1 & uVar2) == 0)
        {
            HVar7 = E_HAL_SCL_IRQ_RT;
        }
        else
        {
            HVar7 = E_HAL_SCL_IRQ_M2M;
        }
        goto LAB_0001e36e;
        case E_HAL_SCLIRQ_QUERY_PORT_DONE:
        HVar5 = pstQuery->enPortId;
        if (E_HAL_SCL_OUTPUT_PORT2 < HVar5)
        {
            a2 = 0xd9;
            override_prt_1e480_962084f7: CamOsPrintf("\0014\x1b[1;31m[HALSCL]%s @:%d, HW Not Port:%d \n\x1b[m",__FUNCTION__,a2, HVar5);
            uVar9 = 3;
            *(u32 *)&pstQuery->u64QueryAns = 0;
            *(u32 *)((int)&pstQuery->u64QueryAns + 4) = 0;
            goto LAB_0001e402;
        }
        uVar2 = HalUtilityR2BYTEDirect(0x1210b6);
        uVar3 = (int)(u32)uVar2 >> (pstQuery->enPortId & 0xff) & 1;
        goto LAB_0001e3e6;
        case E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_Y:
        HVar5 = pstQuery->enPortId;
        if (HVar5 == E_HAL_SCL_OUTPUT_PORT0)
        {
            uVar4 = 0x121310;
        }
        else if (HVar5 == E_HAL_SCL_OUTPUT_PORT1)
        {
            uVar4 = 0x1213a0;
        }
        else
        {
            if (HVar5 != E_HAL_SCL_OUTPUT_PORT2)
            {
                a2 = 0xe8;
                goto override_prt_1e480_962084f7;
            }
            uVar4 = 0x121410;
        }
        goto LAB_0001e49a;
        case E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_C:
        HVar5 = pstQuery->enPortId;
        if (HVar5 == E_HAL_SCL_OUTPUT_PORT0)
        {
            uVar4 = 0x121320;
        }
        else if (HVar5 == E_HAL_SCL_OUTPUT_PORT1)
        {
            uVar4 = 0x1213b0;
        }
        else
        {
            if (HVar5 != E_HAL_SCL_OUTPUT_PORT2)
            {
                a2 = 0xf7;
                goto override_prt_1e480_962084f7;
            }
            uVar4 = 0x121420;
        }
        goto LAB_0001e49a;
        case E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_V:
        HVar5 = pstQuery->enPortId;
        if (HVar5 == E_HAL_SCL_OUTPUT_PORT0)
        {
            uVar4 = 0x122570;
        }
        else if (HVar5 == E_HAL_SCL_OUTPUT_PORT1)
        {
            uVar4 = 0x122590;
        }
        else
        {
            if (HVar5 != E_HAL_SCL_OUTPUT_PORT2)
            {
                a2 = 0x106;
                goto override_prt_1e480_962084f7;
            }
            uVar4 = 0x1225b0;
        }
LAB_0001e49a:
        uVar4 = HalUtilityR4BYTEDirect(uVar4);
        *(unsigned long *)((int)&pstQuery->u64QueryAns + 4) = uVar4 >> 0x1d;
        *(unsigned long *)&pstQuery->u64QueryAns = uVar4 << 3;
        goto LAB_0001e4a6;
        case E_HAL_SCLIRQ_QUERY_PROC_FENCE:
        uVar2 = HalUtilityR2BYTEDirect(0x1210b4);
        uVar3 = (u32)uVar2;
LAB_0001e3e6:
        *(u32 *)&pstQuery->u64QueryAns = uVar3;
        *(u32 *)((int)&pstQuery->u64QueryAns + 4) = 0;
        goto LAB_0001e4a6;
        case E_HAL_SCLIRQ_QUERY_IRQ_TOP_NUM:
        HVar7 = pstQuery->enIsrType;
LAB_0001e36e:
        uVar9 = 0;
        *(HalSclIrqEnableType_e *)&pstQuery->u64QueryAns = HVar7;
        *(u32 *)((int)&pstQuery->u64QueryAns + 4) = 0;
        goto LAB_0001e402;
    }
    uVar8 = 0;
LAB_0001e3d6:
    *(u32 *)&pstQuery->u64QueryAns = uVar6;
    *(u32 *)((int)&pstQuery->u64QueryAns + 4) = uVar8;
LAB_0001e4a6:
    uVar9 = 0;
LAB_0001e402:
    if ((int)((u32)gbDbgMessageLv[8] << 0x1c) < 0)
    {
        HVar5 = pstQuery->enPortId;
        if (gbDbgMessageLv[6] == 0)
        {
            if (HVar5 < E_HAL_DMA_PORT_MAX)
            {
                if (HVar5 == E_HAL_SCL_OUTPUT_PORT0)
                {
                    a3 = "PORT0";
                }
                else
                {
                    a3 = "PORT1";
                    if (HVar5 != E_HAL_SCL_OUTPUT_PORT1)
                    {
                        a3 = "PORT2";
                    }
                }
            }
            else
            {
                a3 = "NOT SUPPORT PORT";
            }
            a0 = "\0017[VPESCL]%s %d %s %d!!Ans:%llx\n";
        }
        else
        {
            if (HVar5 < E_HAL_DMA_PORT_MAX)
            {
                if (HVar5 == E_HAL_SCL_OUTPUT_PORT0)
                {
                    a3 = "PORT0";
                }
                else
                {
                    a3 = "PORT1";
                    if (HVar5 != E_HAL_SCL_OUTPUT_PORT1)
                    {
                        a3 = "PORT2";
                    }
                }
            }
            else
            {
                a3 = "NOT SUPPORT PORT";
            }
            a0 = "\0014[VPESCL]%s %d %s %d!!Ans:%llx\n";
        }
        CamOsPrintf(a0,__FUNCTION__,pstQuery->enIsrType,a3,pstQuery->enType, pstQuery->u64QueryAns);
    }
    return uVar9;
}

unsigned char HalSclIrqSetWaitDone(void *pCtx, HalSclWaitDoneType_e enWait)
{
    return 0;
}

short unsigned int HalSclIrqGetRegVal(long unsigned int u32Reg)
{
    return u32Reg ? HalUtilityR2BYTEDirect(u32Reg) : 0;
}

inline void HalSclIrqSetReg(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask)
{
    HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg, u16Val, u16Mask);
}

long long unsigned int HalSclIrqGetFlag(HalSclIrqScTopType_e enType, long long unsigned int u64IRQ)
{
    unsigned long uVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    unsigned long uVar5;

    uVar3 = (u32)(u64IRQ >> 0x20);
    if (enType == E_HAL_SCLIRQ_SCTOP_1)
    {
        uVar5 = 0x1218a2;
    }
    else if (enType == E_HAL_SCLIRQ_SCTOP_2)
    {
        uVar5 = 0x1218ba;
    }
    else
    {
        uVar5 = 0x121826;
    }
    uVar2 = 0;
    if ((u32)u64IRQ != 0)
    {
        uVar1 = HalUtilityR4BYTEDirect(uVar5);
        uVar2 = uVar1 & (u32)u64IRQ;
    }
    uVar4 = 0;
    if (enType == E_HAL_SCLIRQ_SCTOP_0)
    {
        if (uVar3 != 0)
        {
            uVar5 = HalUtilityR4BYTEDirect(uVar5 + 4);
            uVar4 = uVar5 & uVar3;
        }
    }
    else if ((u64IRQ & 0xffff00000000) != 0)
    {
        uVar5 = HalUtilityR4BYTEDirect(uVar5 + 4);
        uVar4 = uVar5 & uVar3 & 0xffff;
    }
    return (((u64)(u32)(uVar4) << 32) | (u32)(uVar2));
}

void HalSclIrqSetClear(HalSclIrqScTopType_e enType, long long unsigned int u64IRQ, unsigned char bEn)
{
    u16 uVar1;
    u16 uVar2;

    if ((u64IRQ & 0xffff) != 0)
    {
        if (bEn == 0)
        {
            uVar1 = 0xffff;
            uVar2 = 0;
        }
        else
        {
            uVar1 = (u16)u64IRQ;
            uVar2 = uVar1;
        }
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121820,uVar2,uVar1);
    }
    uVar2 = (u16)(u64IRQ >> 0x10);
    if ((u64IRQ & 0xffff0000) != 0)
    {
        uVar1 = uVar2;
        if (bEn == 0)
        {
            uVar2 = 0xffff;
            uVar1 = 0;
        }
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121822,uVar1,uVar2);
    }
    uVar2 = (u16)(u64IRQ >> 0x20);
    if ((u64IRQ & 0xffff00000000) == 0)
    {
        return;
    }
    uVar1 = uVar2;
    if (bEn == 0)
    {
        uVar2 = 0xffff;
        uVar1 = 0;
    }
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x121824,uVar1,uVar2);
}

void HalSclIrqSetMask(HalSclIrqScTopType_e enType, long long unsigned int u64IRQ, unsigned char bMask)
{
    u16 uVar1;
    u16 uVar2;
    unsigned long u32Reg;

    if (enType == E_HAL_SCLIRQ_SCTOP_1)
    {
        u32Reg = 0x121890;
    }
    else
    {
        u32Reg = 0x1218a8;
        if (enType != E_HAL_SCLIRQ_SCTOP_2)
        {
            u32Reg = 0x121810;
        }
    }
    if ((u64IRQ & 0xffff) != 0)
    {
        uVar1 = (u16)u64IRQ;
        if (bMask == 0)
        {
            uVar1 = 0;
        }
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg,uVar1,(u16)u64IRQ);
    }
    uVar1 = (u16)(u64IRQ >> 0x10);
    if ((u64IRQ & 0xffff0000) != 0)
    {
        uVar2 = uVar1;
        if (bMask == 0)
        {
            uVar2 = 0;
        }
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg + 2,uVar2,uVar1);
    }
    uVar1 = (u16)(u64IRQ >> 0x20);
    if ((u64IRQ & 0xffff00000000) != 0)
    {
        uVar2 = uVar1;
        if (bMask == 0)
        {
            uVar2 = 0;
        }
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg + 4,uVar2,uVar1);
        return;
    }
}

long long unsigned int HalSclIrqGetMask(HalSclIrqScTopType_e enType, long long unsigned int u64IRQ)
{
    u16 uVar1;
    u32 uVar2;
    u32 uVar3;
    unsigned long u32Reg;

    uVar2 = (u32)u64IRQ;
    if (enType == E_HAL_SCLIRQ_SCTOP_1)
    {
        u32Reg = 0x121890;
    }
    else if (enType == E_HAL_SCLIRQ_SCTOP_2)
    {
        u32Reg = 0x1218a8;
    }
    else
    {
        u32Reg = 0x121810;
    }
    uVar3 = uVar2 & 0xffff;
    if ((u64IRQ & 0xffff) != 0)
    {
        uVar1 = HalUtilityR2BYTEDirect(u32Reg);
        uVar3 = uVar1 & uVar2;
    }
    if ((u64IRQ & 0xffff0000) != 0)
    {
        uVar1 = HalUtilityR2BYTEDirect(u32Reg + 2);
        uVar3 = uVar3 | ((u32)uVar1 & uVar2 >> 0x10) << 0x10;
    }
    uVar2 = 0;
    if ((u64IRQ & 0xffff00000000) != 0)
    {
        uVar1 = HalUtilityR2BYTEDirect(u32Reg + 4);
        uVar2 = (u32)uVar1 & (u32)(u64IRQ >> 0x20) & 0xffff;
    }
    return (((u64)(u32)(uVar2) << 32) | (u32)(uVar3));
}

short unsigned int HalSclIrqCmdqGetFlag(HalSclIrqCMDQType_e enType, short unsigned int u16IRQ)
{
    u16 uVar1;

    uVar1 = HalUtilityR2BYTEDirect(0x12183e);
    return uVar1 & u16IRQ;
}

void HalSclIrqCmdqSetClear(HalSclIrqCMDQType_e enType, short unsigned int u16IRQ, unsigned char bEn)
{
    u16 u16Val;

    u16Val = u16IRQ;
    if (bEn == 0)
    {
        u16Val = 0;
    }
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x12183c,u16Val,u16IRQ);
}

void HalSclIrqCmdqSetMask(HalSclIrqCMDQType_e enType, short unsigned int u16IRQ, unsigned char bMask)
{
    u16 u16Val;

    u16Val = u16IRQ;
    if (bMask == 0)
    {
        u16Val = 0;
    }
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x121838,u16Val,u16IRQ);
}

short unsigned int HalSclIrqCmdqGetMask(HalSclIrqCMDQType_e enType, short unsigned int u16IRQ)
{
    u16 uVar1;

    uVar1 = HalUtilityR2BYTEDirect(0x121838);
    return uVar1 & u16IRQ;
}
