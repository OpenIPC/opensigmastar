#include "../../../hal/common/inc/hal_scl_common_all.h"
#include "../inc/linux/drv_scl_os.h"
#include "../inc/scl_dbg.h"
#include "../../../hal/common/inc/hal_scl_enum.h"
#include "../../../hal/infinity6e/scl/inc/hal_scl_st.h"
#include "../inc/drv_scl_irq_st.h"
#include "cam_os_wrapper.h"
#include "../../../hal/infinity6e/scl/inc/hal_scl_irq.h"
#include "../../../hal/common/inc/hal_scl_debug.h"
#include "../../../../../include/vpe/mhal_vpe.h"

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

#define DRV_SCL_IRQ_DBG_LV_ISR      0x80

#define DRV_SCL_IRQ_REG_CMDQ_IDLE            0x1210B0
#define DRV_SCL_IRQ_REG_CMDQ_FLAG            0x12183E
#define DRV_SCL_IRQ_REG_SW_IDLE              0x1210B2
#define DRV_SCL_IRQ_REG_PROC_CNT             0x1210BA
#define DRV_SCL_IRQ_REG_PORT_DONE(enIsrType)  (((enIsrType) == E_HAL_SCL_IRQ_RT) ? 0x1211B4 : 0x1211B8)
#define DRV_SCL_IRQ_TIMESTAMP_NUM            100

#define DRV_SCL_IRQ_ALL_INT 0xFFFFFFFFFFFFULL
#define DRV_SCL_IRQ_ALL_CMDQ_INT 0xFFFF

static unsigned char _DrvSclIrqQueryInfo(HalQueryIrqConfig_t *pstQ, HalSclIrqQueryType_e enType, long long unsigned int *pu64Ans);
static unsigned char _DrvSclIrqQueryPortActInfo(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId);
static unsigned char _DrvSclIrqQueryPortDoneInfo(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId);
static long long unsigned int _DrvSclIrqQueryPortYBufInfo(HalVpeDmaPort_e enPortId);
static long long unsigned int _DrvSclIrqQueryPortCBufInfo(HalVpeDmaPort_e enPortId);
short unsigned int _DrvSclIrqQueryWaitFence(void);
static short unsigned int _DrvSclIrqQueryProcessFence(void);
static void _DrvSclIrqSetHwStatusIntsByPort(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId);
static void _DrvSclIrqSetFpsStatusIntsByPort(DrvSclIrqFpsStatistic_t *pstFpsCfg, long long unsigned int u64Time, HalVpeDmaPort_e enPortId);
static void _DrvSclIrqSetHwStatusInts(HalSclIrqEnableType_e enIsrType, long long unsigned int u64Time);
static void _DrvSclIrqUpdateProcessTimeHist(HalSclIrqEnableType_e enIsrType, long unsigned int u32Time, unsigned char bDone);
static unsigned char _DrvSclIrqInterruptDisable(HalSclIrqScTopType_e enType, long long unsigned int u64IRQ);
static unsigned char _DrvSclIrqCmdqDisable(HalSclIrqCMDQType_e enType, short unsigned int u16IRQ);
static void _DrvSclIrqSetSclIntsTimeStamp(HalSclIrqEnableType_e enIsrType, DrvSclIrqTimeStampType_e enStampType, long long unsigned int u64Time);
static void _DrvSclIrqTimeStampAddList(DrvSclIrqTimeStampLinklistHead_t *pstNew, DrvSclIrqTimeStampLinklistHead_t *pstPrev);
static DrvSclIrqTimeStampLinklistHead_t *_DrvSclIrqTimeStampCreateEntry(HalSclIrqEnableType_e enIsrType, DrvSclIrqTimeStampType_e enStampType);
static DrvSclIrqTimeStampLinklistHead_t *_DrvSclIrqTimeStampSearchPreEntry(DrvSclIrqTimeStampLinklistHead_t *pstEntry, DrvSclIrqTimeStampLinklistHead_t *pstLinkTail);
static void _DrvSclIrqTimeStampCreateAndAddEntry(HalSclIrqEnableType_e enIsrType, DrvSclIrqTimeStampType_e enStampType, DrvSclIrqTimeStampLinklistHead_t *pstLinkTail);
void DrvSclIrqPrintSclHistInts(HalSclIrqEnableType_e enIsrType, unsigned char u8Flag);
void DrvSclIrqEnableIrq(HalSclIrqEnableType_e enIsrType);
void DrvSclIrqDisableIrq(HalSclIrqEnableType_e enIsrType);
void DrvSclIrqSetSclIsrOpenMode(HalSclIrqEnableType_e enIsrType, HalSclIrqEnableMode_e enIsrEnMode);
unsigned char DrvSclIrqGetIsBlankingRegion(HalSclIrqEnableType_e enIsrType);
void DrvSclIrqSetCMDQIdle(unsigned char bIdle);
unsigned char DrvSclIrqGetIsCMDQIdle(void);
unsigned char DrvSclIrqInitVariable(void);
DrvSclIrqScIntsType_e DrvSclIrqIsrHandler(HalSclIrqEnableType_e enIsrType, long long unsigned int u64Time);
unsigned char DrvSclIrqGetActiveBuf(HalVpeDmaPort_e enPortId, long long unsigned int *pu64PhyAddr);
unsigned char DrvSclIrqGetPortActive(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId);
void DrvSclIrqGetFps(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId, unsigned char bHW, long unsigned int *pu32Fps, long unsigned int *pu32FpsFloat);
long unsigned int DrvSclIrqGetProcessHist(HalSclIrqEnableType_e enIsrType, DrvSclIrqProcessHistType_e enHistType);
long unsigned int DrvSclIrqGetProcessDiffDoneHist(HalSclIrqEnableType_e enIsrType, DrvSclIrqProcessHistType_e enHistType);
void DrvSclIrqResetSclHistInts(void);
void DrvSclIrqSetSclInts(HalSclIrqEnableType_e enIsrType, DrvSclIrqScIntsType_e enDrvIrqIntsType, long long unsigned int u64Time);
DrvSclIrqStatistic_t *DrvSclIrqGetSclInts(HalSclIrqEnableType_e enIsrType);
unsigned char DrvSclIrqInit(void);
unsigned char DrvSclIrqExit(void);

HalSclIrqEnableMode_e _geIrqEnableMode[2];

static long int _SCLIRQ_Mutex = -1;

long long unsigned int gu64ActTime[2][4];

long unsigned int gu32ProcessDiffTime[2][11];

long unsigned int gu32ProcessDiffDoneTime[2][11];

DrvSclIrqTimeStampConfig_t gstTimeStampBuffer[2][8];

DrvSclIrqStatistic_t gstSCInts[2];

DrvSclIrqFpsStatistic_t gstHwFps[2];

DrvSclIrqFpsStatistic_t gstProcessFps[2];

static unsigned char _DrvSclIrqQueryInfo(HalQueryIrqConfig_t *pstQ, HalSclIrqQueryType_e enType, long long unsigned int *pu64Ans)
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

static unsigned char _DrvSclIrqQueryPortDoneInfo(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId)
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
    long long unsigned int u64Addr = 0;
    unsigned char bQueryRet;
    HalQueryIrqConfig_t stQ;

    stQ.enIsrType = E_HAL_SCL_IRQ_RT;
    stQ.enPortId = enPortId;
    bQueryRet = _DrvSclIrqQueryInfo(&stQ, E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_Y, &u64Addr);
    return (bQueryRet == 0) ? u64Addr : 0;
}

static long long unsigned int _DrvSclIrqQueryPortCBufInfo(HalVpeDmaPort_e enPortId)
{
    long long unsigned int u64CBuf = 0;
    unsigned char bQueryRet;
    HalQueryIrqConfig_t stQ;

    stQ.enIsrType = E_HAL_SCL_IRQ_RT;
    stQ.enPortId = enPortId;
    bQueryRet = _DrvSclIrqQueryInfo(&stQ, E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_C, &u64CBuf);
    return (bQueryRet == 0) ? u64CBuf : 0;
}

short unsigned int _DrvSclIrqQueryWaitFence(void)
{
    u64 u64Fence;
    HalQueryIrqConfig_t stQ;

    u64Fence = 0;
    stQ.enIsrType = E_HAL_SCL_IRQ_RT;
    stQ.enPortId = E_HAL_SCL_OUTPUT_PORT0;
    if (_DrvSclIrqQueryInfo(&stQ,E_HAL_SCLIRQ_QUERY_WAIT_FENCE,&u64Fence) == 0)
        return u64Fence;
    return 0;
}

static short unsigned int _DrvSclIrqQueryProcessFence(void)
{
    long long unsigned int u64ProcFence = 0;
    unsigned char bQueryRet;
    HalQueryIrqConfig_t stQ;

    stQ.enIsrType = E_HAL_SCL_IRQ_RT;
    stQ.enPortId = E_HAL_SCL_OUTPUT_PORT0;
    bQueryRet = _DrvSclIrqQueryInfo(&stQ, E_HAL_SCLIRQ_QUERY_PROC_FENCE, &u64ProcFence);
    return (bQueryRet == 0) ? (short unsigned int)u64ProcFence : 0;
}

static void _DrvSclIrqSetHwStatusIntsByPort(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId)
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

static void _DrvSclIrqSetHwStatusInts(HalSclIrqEnableType_e enIsrType, long long unsigned int u64Time)
{
    HalVpeDmaPort_e enPortId;

    for (enPortId = E_HAL_SCL_OUTPUT_PORT0; enPortId < E_HAL_SCL_INPUT_PORT; enPortId++)
    {
        if (_DrvSclIrqQueryPortDoneInfo(enIsrType, enPortId))
        {
            _DrvSclIrqSetHwStatusIntsByPort(enIsrType, enPortId);
            _DrvSclIrqSetFpsStatusIntsByPort(&gstHwFps[enIsrType], u64Time, enPortId);
        }
        gstSCInts[enIsrType].u32ActiveAddr[enPortId] = (unsigned int)_DrvSclIrqQueryPortYBufInfo(enPortId);
    }
    if (enIsrType == E_HAL_SCL_IRQ_RT)
    {
        gstSCInts[enIsrType].u16ProcessFence = _DrvSclIrqQueryProcessFence();
    }
}

static void _DrvSclIrqUpdateProcessTimeHist(HalSclIrqEnableType_e enIsrType, long unsigned int u32Time, unsigned char bDone)
{
    unsigned long *pu32ProcessDiffTime;
    DrvSclIrqProcessHistType_e enHistType;

    pu32ProcessDiffTime = bDone ? gu32ProcessDiffDoneTime[enIsrType] : gu32ProcessDiffTime[enIsrType];
    for (enHistType = E_DRV_SCLIRQ_Process_Hist_10; enHistType < E_DRV_SCLIRQ_Process_Hist_100UP; enHistType++)
    {
        if (u32Time < ((enHistType + 1) * 10000))
        {
            pu32ProcessDiffTime[enHistType]++;
            return;
        }
    }
    pu32ProcessDiffTime[E_DRV_SCLIRQ_Process_Hist_100UP]++;
}

static unsigned char _DrvSclIrqInterruptDisable(HalSclIrqScTopType_e enType, long long unsigned int u64IRQ)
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

static unsigned char _DrvSclIrqCmdqDisable(HalSclIrqCMDQType_e enType, short unsigned int u16IRQ)
{
    if (u16IRQ)
    {
        HalSclIrqCmdqSetMask(enType, DRV_SCL_IRQ_ALL_CMDQ_INT, TRUE);
        HalSclIrqCmdqSetClear(enType, DRV_SCL_IRQ_ALL_CMDQ_INT, TRUE);
        HalSclIrqCmdqSetClear(enType, DRV_SCL_IRQ_ALL_CMDQ_INT, FALSE);
    }
    return TRUE;
}

static void _DrvSclIrqSetSclIntsTimeStamp(HalSclIrqEnableType_e enIsrType, DrvSclIrqTimeStampType_e enStampType, long long unsigned int u64Time)
{
    long long unsigned int *pu64Buf;

    if (gstTimeStampBuffer[enIsrType][enStampType].memVirAddr && !gstTimeStampBuffer[enIsrType][enStampType].bLock)
    {
        pu64Buf = (long long unsigned int *)gstTimeStampBuffer[enIsrType][enStampType].memVirAddr;
        pu64Buf += gstTimeStampBuffer[enIsrType][enStampType].u32WPoint;
        *pu64Buf = u64Time;
        gstTimeStampBuffer[enIsrType][enStampType].u32WPoint++;
        if (gstTimeStampBuffer[enIsrType][enStampType].u32WPoint >= DRV_SCL_IRQ_TIMESTAMP_NUM)
        {
            gstTimeStampBuffer[enIsrType][enStampType].u32WPoint = 0;
        }
        if (gstTimeStampBuffer[enIsrType][enStampType].u32WPoint == gstTimeStampBuffer[enIsrType][enStampType].u32RPoint)
        {
            gstTimeStampBuffer[enIsrType][enStampType].bRing = 1;
        }
    }
}

static void _DrvSclIrqTimeStampAddList(DrvSclIrqTimeStampLinklistHead_t *pstNew, DrvSclIrqTimeStampLinklistHead_t *pstPrev)
{
    DrvSclIrqTimeStampLinklistHead_t *pstNext = pstPrev->next;

    pstPrev->next = pstNew;
    pstNew->next = pstNext;
    pstNew->prev = pstPrev;
    pstNext->prev = pstNew;
}

static DrvSclIrqTimeStampLinklistHead_t *_DrvSclIrqTimeStampCreateEntry(HalSclIrqEnableType_e enIsrType, DrvSclIrqTimeStampType_e enStampType)
{
    DrvSclIrqTimeStampLinklistHead_t *pstEntry;
    long long unsigned int *pu64Buf;

    if (gstTimeStampBuffer[enIsrType][enStampType].bRing)
    {
        gstTimeStampBuffer[enIsrType][enStampType].u32RPoint = gstTimeStampBuffer[enIsrType][enStampType].u32WPoint;
        gstTimeStampBuffer[enIsrType][enStampType].bRing = 0;
    }
    else if (gstTimeStampBuffer[enIsrType][enStampType].u32WPoint == gstTimeStampBuffer[enIsrType][enStampType].u32RPoint)
    {
        return NULL;
    }
    pu64Buf = (long long unsigned int *)gstTimeStampBuffer[enIsrType][enStampType].memVirAddr;
    pu64Buf += gstTimeStampBuffer[enIsrType][enStampType].u32RPoint;
    pstEntry = DrvSclOsMemalloc(sizeof(DrvSclIrqTimeStampLinklistHead_t), 0xD0);
    pstEntry->enType = enStampType;
    pstEntry->u64Val = *pu64Buf;
    gstTimeStampBuffer[enIsrType][enStampType].u32RPoint++;
    if (gstTimeStampBuffer[enIsrType][enStampType].u32RPoint >= DRV_SCL_IRQ_TIMESTAMP_NUM)
    {
        gstTimeStampBuffer[enIsrType][enStampType].u32RPoint = 0;
    }
    return pstEntry;
}

static DrvSclIrqTimeStampLinklistHead_t *_DrvSclIrqTimeStampSearchPreEntry(DrvSclIrqTimeStampLinklistHead_t *pstEntry, DrvSclIrqTimeStampLinklistHead_t *pstLinkTail)
{
    DrvSclIrqTimeStampLinklistHead_t *pstPrev = pstLinkTail->prev;

    while (pstPrev->enType != E_DRV_SCLIRQ_TimeStamp_NUM)
    {
        if (pstEntry->u64Val >= pstPrev->u64Val || pstPrev->prev == NULL)
        {
            break;
        }
        pstPrev = pstPrev->prev;
    }
    return pstPrev;
}

static void _DrvSclIrqTimeStampCreateAndAddEntry(HalSclIrqEnableType_e enIsrType, DrvSclIrqTimeStampType_e enStampType, DrvSclIrqTimeStampLinklistHead_t *pstLinkTail)
{
    DrvSclIrqTimeStampLinklistHead_t *pstEntry;

    if (gstTimeStampBuffer[enIsrType][enStampType].memVirAddr)
    {
        pstEntry = _DrvSclIrqTimeStampCreateEntry(enIsrType, enStampType);
        if (pstEntry)
        {
            _DrvSclIrqTimeStampAddList(pstEntry, _DrvSclIrqTimeStampSearchPreEntry(pstEntry, pstLinkTail));
        }
    }
}

void DrvSclIrqPrintSclHistInts(HalSclIrqEnableType_e enIsrType, unsigned char u8Flag)
{
    DrvSclIrqTimeStampLinklistHead_t *pVirAddr;
    u32 uVar2;
    char *pcVar3;
    DrvSclIrqTimeStampConfig_t *pDVar4;
    DrvSclIrqTimeStampType_e DVar5;
    u8 *puVar6;
    DrvSclIrqTimeStampLinklistHead_t stLinkHead;
    DrvSclIrqTimeStampLinklistHead_t stLinkTail;
    u8 bPrint[8];

    stLinkTail.prev = &stLinkHead;
    *(u32 *)&stLinkHead.u64Val = 0;
    *(u32 *)((char *)&stLinkHead.u64Val + 4) = 0;
    *(u32 *)&stLinkTail.u64Val = 0xffffffff;
    *(u32 *)((char *)&stLinkTail.u64Val + 4) = 0xffffffff;
    stLinkHead.prev = NULL;
    stLinkHead.enType = E_DRV_SCLIRQ_TimeStamp_NUM;
    stLinkTail.next = NULL;
    stLinkTail.enType = E_DRV_SCLIRQ_TimeStamp_NUM;
    stLinkHead.next = &stLinkTail;
    DrvSclOsMemset(bPrint,0,8);
    if (gstTimeStampBuffer[enIsrType][0].memVirAddr != 0)
    {
        pDVar4 = gstTimeStampBuffer[enIsrType];
        for (uVar2 = 0; uVar2 < 8; uVar2++)
        {
            if ((u8Flag >> (uVar2 & 0xff)) << 0x1f < 0)
            {
                bPrint[uVar2] = 1;
                pDVar4->bLock = 1;
            }
            pDVar4 = pDVar4 + 1;
        }
    }
    puVar6 = bPrint;
    for (DVar5 = E_DRV_SCLIRQ_TimeStamp_Vsync; DVar5 < E_DRV_SCLIRQ_TimeStamp_NUM; DVar5 += E_DRV_SCLIRQ_TimeStamp_ISPDone)
    {
        if (*puVar6 != 0)
            _DrvSclIrqTimeStampCreateAndAddEntry(enIsrType,DVar5,&stLinkTail);
        puVar6 = puVar6 + 1;
    }
    while (pVirAddr = stLinkHead.next, DVar5 = (stLinkHead.next)->enType, DVar5 != E_DRV_SCLIRQ_TimeStamp_NUM)
    {
        if (DVar5 == E_DRV_SCLIRQ_TimeStamp_Vsync)
        {
            pcVar3 = "Vsync";
        }
        else if (DVar5 != E_DRV_SCLIRQ_TimeStamp_SCDone)
        {
            pcVar3 = "ISPDone";
            if (DVar5 != E_DRV_SCLIRQ_TimeStamp_ISPDone)
            {
                if (DVar5 == E_DRV_SCLIRQ_TimeStamp_Process)
                {
                    pcVar3 = "Process";
                }
                else if (DVar5 == E_DRV_SCLIRQ_TimeStamp_Late)
                {
                    pcVar3 = "Process Late";
                }
                else if (DVar5 == E_DRV_SCLIRQ_TimeStamp_Drop)
                {
                    pcVar3 = "Process Drop";
                }
                else if (DVar5 != E_DRV_SCLIRQ_TimeStamp_SCDoneWhenLate)
                {
                    pcVar3 = "ProcessWhenLate";
                    if (DVar5 != E_DRV_SCLIRQ_TimeStamp_ProcessWhenLate)
                        pcVar3 = "UNKNOWN";
                }
                else
                    pcVar3 = "SCDoneWhenLate";
            }
        }
        else
            pcVar3 = "SCDone";
        CamOsPrintf("\0017[Drvsclirq]%s @:%llu\n", pcVar3, stLinkHead.next->u64Val);
        stLinkHead.next = pVirAddr->next;
        (stLinkHead.next)->prev = &stLinkHead;
        pVirAddr->next = NULL;
        pVirAddr->prev = NULL;
        DrvSclOsMemFree(pVirAddr);
        _DrvSclIrqTimeStampCreateAndAddEntry(enIsrType,DVar5,&stLinkTail);
    }
    if (gstTimeStampBuffer[enIsrType][0].memVirAddr != 0)
    {
        uVar2 = 0;
        pDVar4 = gstTimeStampBuffer[enIsrType];
        do
        {
            if ((u8Flag >> (uVar2 & 0xff)) << 0x1f < 0)
                pDVar4->bLock = 0;
            uVar2 = uVar2 + 1;
            pDVar4 = pDVar4 + 1;
        } while (uVar2 != 8);
    }
}

void DrvSclIrqEnableIrq(HalSclIrqEnableType_e enIsrType)
{
    u64 u64IRQ;
    u8 uVar1;
    HalSclIrqQueryType_e enType;
    u64 *pu64Ans;
    HalSclIrqScTopType_e local_80[2];
    HalQueryIrqConfig_t stQ;
    u64 u64IRQEvent[7];

    local_80[0] = E_HAL_SCLIRQ_SCTOP_0;
    local_80[1] = 0;
    if (enIsrType < E_HAL_SCL_IRQ_TYPE)
    {
        stQ.enIsrType = enIsrType;
        _DrvSclIrqQueryInfo(&stQ,E_HAL_SCLIRQ_QUERY_IRQ_TOP_NUM,(u64 *)local_80);
        pu64Ans = u64IRQEvent;
        for (enType = E_HAL_SCLIRQ_QUERY_VSYNC; enType < E_HAL_SCLIRQ_QUERY_OTHERS; enType += E_HAL_SCLIRQ_QUERY_DONE)
        {
            uVar1 = _DrvSclIrqQueryInfo(&stQ,enType,pu64Ans);
            if (uVar1 == 0)
            {
                u64IRQ = *pu64Ans;
                if ((_geIrqEnableMode[enIsrType] & 0x20) == 0 && enType != E_HAL_SCLIRQ_QUERY_DONE)
                {
                    if ((int)*pu64Ans != 0 || *(int *)((int)pu64Ans + 4) != 0)
                        _DrvSclIrqInterruptDisable(local_80[0],*pu64Ans);
                }
                else if ((int)*pu64Ans != 0 || *(int *)((int)pu64Ans + 4) != 0)
                {
                    HalSclIrqSetMask(local_80[0],*pu64Ans,0);
                    HalSclIrqSetClear(local_80[0],u64IRQ,0);
                }
            }
            else
                CamOsPrintf("\0017[%s] [%s @ %d] Isr [%d] Query [%d] Ret Wrong [%d]\n", "DRV_SCL_IRQ", __FUNCTION__, 0x26a, stQ.enIsrType, stQ.enType, uVar1);
            pu64Ans = pu64Ans + 1;
        }
        uVar1 = _DrvSclIrqQueryInfo(&stQ,E_HAL_SCLIRQ_QUERY_OTHERS,u64IRQEvent + 6);
        if (uVar1 == 0)
        {
            uVar1 = (u8)(_geIrqEnableMode[enIsrType] & E_HAL_SCL_IRQ_MULTIINT_MODE);
            if ((_geIrqEnableMode[enIsrType] & E_HAL_SCL_IRQ_MULTIINT_MODE) != E_HAL_SCL_IRQ_OFF)
                uVar1 = u64IRQEvent[6];
            HalSclIrqOnOffOthers(local_80[0],uVar1);
        }
        else
            CamOsPrintf("\0017[%s] [%s @ %d] Isr [%d] Query [%d] Ret Wrong [%d]\n", "DRV_SCL_IRQ", __FUNCTION__, 0x27a, stQ.enIsrType, stQ.enType, uVar1);
    }
}

void DrvSclIrqDisableIrq(HalSclIrqEnableType_e enIsrType)
{
    u8 uVar1;
    HalSclIrqQueryType_e enType;
    u64 *pu64Ans;
    HalSclIrqScTopType_e local_70[2];
    HalQueryIrqConfig_t stQ;
    u64 u64IRQEvent[7];

    local_70[0] = E_HAL_SCLIRQ_SCTOP_0;
    local_70[1] = 0;
    if (enIsrType < E_HAL_SCL_IRQ_TYPE)
    {
        stQ.enIsrType = enIsrType;
        _DrvSclIrqQueryInfo(&stQ,E_HAL_SCLIRQ_QUERY_IRQ_TOP_NUM,(u64 *)local_70);
        pu64Ans = u64IRQEvent;
        for (enType = E_HAL_SCLIRQ_QUERY_VSYNC; enType < E_HAL_SCLIRQ_QUERY_OTHERS; enType += E_HAL_SCLIRQ_QUERY_DONE)
        {
            uVar1 = _DrvSclIrqQueryInfo(&stQ,enType,pu64Ans);
            if (uVar1 == 0)
            {
                if ((int)*pu64Ans != 0 || *(int *)((int)pu64Ans + 4) != 0)
                    _DrvSclIrqInterruptDisable(local_70[0],*pu64Ans);
            }
            else
                CamOsPrintf("\0017[%s] [%s @ %d] Isr [%d] Query [%d] Ret Wrong [%d]\n", "DRV_SCL_IRQ", __FUNCTION__, 0x298, stQ.enIsrType, stQ.enType, uVar1);
            pu64Ans = pu64Ans + 1;
        }
        HalSclIrqOnOffOthers(local_70[0],0);
    }
}

void DrvSclIrqSetSclIsrOpenMode(HalSclIrqEnableType_e enIsrType, HalSclIrqEnableMode_e enIsrEnMode)
{
    if (enIsrType < E_HAL_SCL_IRQ_TYPE)
    {
        _geIrqEnableMode[enIsrType] = enIsrEnMode;
    }
}

unsigned char DrvSclIrqGetIsBlankingRegion(HalSclIrqEnableType_e enIsrType)
{
    u8 bVar1;
    u16 uVar2;

    if (enIsrType < E_HAL_SCL_IRQ_TYPE)
    {
        if (_geIrqEnableMode[enIsrType] & 0x20)
        {
            uVar2 = HalSclIrqGetRegVal(0x1210b2);
            bVar1 = (u8)(((u32)uVar2 << 0x1e) >> 0x1f);
        }
        else
        {
            bVar1 = 1;
        }
    }
    else
    {
        bVar1 = 0;
    }
    return bVar1;
}

void DrvSclIrqSetCMDQIdle(unsigned char arg0)
{
	HalSclIrqSetReg(0x001210b0, arg0 != 0, 1);
}

unsigned char DrvSclIrqGetIsCMDQIdle(void)
{
    u64 u64Time;
    u8 uVar1;
    u16 uVar2;
    u16 uVar3;
    u8 *puVar4;

    uVar2 = HalSclIrqGetRegVal(0x1210b0);
    if (((((uVar2 & 0x1) != 0) && (uVar2 = HalSclIrqGetRegVal(0x1210b0), (uVar2 & 0x1) != 0)) && (uVar2 = _DrvSclIrqQueryProcessFence(), gstSCInts[0].u16InProcessCnt == uVar2)) && (uVar3 = HalSclIrqGetRegVal(0x1210b0), uVar2 = gstSCInts[0].u16InProcessCnt, (uVar3 & 0x1) != 0))
    {
        if ((s8)gbDbgMessageLv[5] < 0)
        {
            if (gbDbgMessageLv[6] == 0)
            {
                u64Time = DrvSclOsGetSystemTimeStamp();
                puVar4 = "\0017[%s] [%s @ %d] CMDQ is idle, in process cnt [%hhx] time [%llu]\n";
            }
            else
            {
                u64Time = DrvSclOsGetSystemTimeStamp();
                puVar4 = "\0014[%s] [%s @ %d] CMDQ is idle, in process cnt [%hhx] time [%llu]\n";
            }
            CamOsPrintf(puVar4,"DRV_SCL_IRQ",__FUNCTION__, 0x2d0, uVar2, u64Time);
        }
        uVar1 = 1;
    }
    else
        uVar1 = 0;
    return uVar1;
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
    long long unsigned int u64IrqTopType = E_HAL_SCLIRQ_SCTOP_0;
    HalVpeDmaPort_e enPort;
    HalQueryIrqConfig_t stQ;
    HalExecIrqConfig_t stExec;
    if (enIsrType < E_HAL_SCL_IRQ_TYPE)
    {
        stQ.enIsrType = enIsrType;
        for (u8IrqQueryType = E_HAL_SCLIRQ_QUERY_VSYNC; u8IrqQueryType < E_HAL_SCLIRQ_QUERY_OTHERS; u8IrqQueryType++)
        {
            bQueryRet = _DrvSclIrqQueryInfo(&stQ, u8IrqQueryType, &u64IRQEvent[u8IrqQueryType]);
            if (bQueryRet == 0)
            {
                u64IRQEnFlag |= u64IRQEvent[u8IrqQueryType];
            }
            else
                DRV_SCL_IRQ_INFO(783, "Isr [%d] Query [%d] Ret Wrong [%d]\n", stQ.enIsrType, stQ.enType, bQueryRet);
        }
        _DrvSclIrqQueryInfo(&stQ, E_HAL_SCLIRQ_QUERY_IRQ_TOP_NUM, &u64IrqTopType);
        u64Flag = HalSclIrqGetFlag((HalSclIrqScTopType_e)u64IrqTopType, u64IRQEnFlag);
        u64OpenInt = ~HalSclIrqGetMask((HalSclIrqScTopType_e)u64IrqTopType, u64IRQEnFlag);
        u64RealFlag = u64OpenInt & u64Flag;
        if ((_geIrqEnableMode[enIsrType] & (E_HAL_SCL_IRQ_REALTIME_MODE | E_HAL_SCL_IRQ_MULTIINT_MODE)) == (E_HAL_SCL_IRQ_REALTIME_MODE | E_HAL_SCL_IRQ_MULTIINT_MODE))
        {
            bDvFlag = HalSclIrqIsDvFlag(enIsrType, u64Flag);
            HalSclIrqFlagCondition(enIsrType, &u64Flag);
        }
        for (u8IrqQueryType = E_HAL_SCLIRQ_QUERY_VSYNC; u8IrqQueryType < E_HAL_SCLIRQ_QUERY_OTHERS; u8IrqQueryType++)
        {
            if (u64Flag & u64IRQEvent[u8IrqQueryType])
            {
                enDrvIrqIntType = (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_VSYNC)           ? E_DRV_SCL_IRQ_VSYNC : (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_DONE)          ? E_DRV_SCL_IRQ_SCDONE : (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_VENCFRMST)     ? E_DRV_SCL_IRQ_VENCFRMST : (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_MATCHLINE_0)   ? E_DRV_SCL_IRQ_MATCHLINE_0 : (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_MATCHLINE_1)   ? E_DRV_SCL_IRQ_MATCHLINE_1 : E_DRV_SCL_IRQ_MATCHLINE_2;
                DrvSclIrqSetSclInts(enIsrType, enDrvIrqIntType, u64Time);
                u64ClrFlag |= (u64IRQEvent[u8IrqQueryType] & u64Flag);
                if (u64RealFlag & u64IRQEvent[u8IrqQueryType])
                {
                    enRet |= enDrvIrqIntType;
                    stExec.enIsrType = enIsrType;
                    stExec.u64Time = u64Time;
                    stExec.enType = (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_VSYNC)           ? E_HAL_SCLIRQ_EXEC_VSYNC : (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_DONE)          ? E_HAL_SCLIRQ_EXEC_DONE : (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_VENCFRMST)     ? E_HAL_SCLIRQ_EXEC_VENST : (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_MATCHLINE_0)   ? E_HAL_SCLIRQ_EXEC_MATCHLINE_0 : (u8IrqQueryType == E_HAL_SCLIRQ_QUERY_MATCHLINE_1)   ? E_HAL_SCLIRQ_EXEC_MATCHLINE_1 : E_HAL_SCLIRQ_EXEC_MATCHLINE_2;
                    HalSclIrqExecHandle(NULL, &stExec);
                }
            }
        }
        if (bDvFlag)
            enRet |= E_DRV_SCL_IRQ_SCDONE;
        HalSclIrqSetClear((HalSclIrqScTopType_e)u64IrqTopType, u64ClrFlag, TRUE);
        HalSclIrqSetClear((HalSclIrqScTopType_e)u64IrqTopType, u64OpenInt | u64ClrFlag, FALSE);
        if (enIsrType == E_HAL_SCL_IRQ_RT)
            DRV_SCL_IRQ_DBG(DRV_SCL_IRQ_DBG_LV_ISR, 834, "IsrType [%d] CmdqIdle [%hx] CmdqFlag [%hx] SwIdle [%hx] ProcActCnt [%hu] WaitCnt [%hu] ProcQueueCnt [%hu]\n", enIsrType, HalSclIrqGetRegVal(DRV_SCL_IRQ_REG_CMDQ_IDLE) & 0x1, HalSclIrqGetRegVal(DRV_SCL_IRQ_REG_CMDQ_FLAG), HalSclIrqGetRegVal(DRV_SCL_IRQ_REG_SW_IDLE) & 0x2, _DrvSclIrqQueryProcessFence(), _DrvSclIrqQueryWaitFence(), HalSclIrqGetRegVal(DRV_SCL_IRQ_REG_PROC_CNT));
        for (enPort = E_HAL_SCL_OUTPUT_PORT0; enPort < E_HAL_SCL_INPUT_PORT; enPort++)
            DRV_SCL_IRQ_DBG(DRV_SCL_IRQ_DBG_LV_ISR, 850, "Port [%d] Act [%hhx] YAddr [%llx] CropV [%hu] CropH [%hu] DmaV [%hu]\n", enPort, _DrvSclIrqQueryPortActInfo(enIsrType, enPort), _DrvSclIrqQueryPortYBufInfo(enPort), HalSclDebugGetCropV(enPort), HalSclDebugGetCropH(enPort), HalSclDebugGetDmaV(enPort));
        DRV_SCL_IRQ_DBG(DRV_SCL_IRQ_DBG_LV_ISR, 863, "Isr [%x] Top [%llx] Real [%llx] Flag [%llx]\n", enIsrType, u64IrqTopType, u64RealFlag, u64Flag);
        return enRet;
    }
    return E_DRV_SCL_IRQ_NONE;
}

unsigned char DrvSclIrqGetActiveBuf(HalVpeDmaPort_e enPortId, long long unsigned int *pu64PhyAddr)
{
    unsigned char bRet = FALSE;

    if (pu64PhyAddr)
    {
        pu64PhyAddr[0] = _DrvSclIrqQueryPortYBufInfo(enPortId);
        pu64PhyAddr[1] = _DrvSclIrqQueryPortCBufInfo(enPortId);
        return bRet;
    }
    return bRet;
}

unsigned char DrvSclIrqGetPortActive(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId)
{
    unsigned char bRet;

    bRet = _DrvSclIrqQueryPortActInfo(enIsrType, enPortId) ? TRUE : FALSE;
    return bRet;
}

void DrvSclIrqGetFps(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId, unsigned char bHW, long unsigned int *pu32Fps, long unsigned int *pu32FpsFloat)
{
    DrvSclIrqFpsStatistic_t *pstFps;

    pstFps = bHW ? &gstHwFps[enIsrType] : &gstProcessFps[enIsrType];
    *pu32Fps = pstFps->u32Fps[enPortId] / 10;
    *pu32FpsFloat = pstFps->u32Fps[enPortId] % 10;
}

long unsigned int DrvSclIrqGetProcessHist(HalSclIrqEnableType_e enIsrType, DrvSclIrqProcessHistType_e enHistType)
{
    return gu32ProcessDiffTime[enIsrType][enHistType];
}

long unsigned int DrvSclIrqGetProcessDiffDoneHist(HalSclIrqEnableType_e enIsrType, DrvSclIrqProcessHistType_e enHistType)
{
    return gu32ProcessDiffDoneTime[enIsrType][enHistType];
}

void DrvSclIrqResetSclHistInts(void)
{
    DrvSclOsMemset(gstSCInts, 0, sizeof(gstSCInts));
    DrvSclOsMemset(gu32ProcessDiffTime, 0, sizeof(gu32ProcessDiffTime));
    DrvSclOsMemset(gu32ProcessDiffDoneTime, 0, sizeof(gu32ProcessDiffDoneTime));
}

void DrvSclIrqSetSclInts(HalSclIrqEnableType_e enIsrType, DrvSclIrqScIntsType_e enDrvIrqIntsType, long long unsigned int u64Time)
{
    long long unsigned int u64DiffTime;
    HalVpeDmaPort_e enPortId;

    if (enIsrType >= E_HAL_SCL_IRQ_TYPE)
        return;
    _DrvSclIrqSetHwStatusInts(enIsrType, DrvSclOsGetSystemTimeStamp());
    switch (enDrvIrqIntsType)
    {
        case E_DRV_SCL_IRQ_AFF:
            gstSCInts[enIsrType].u32AffCount++;
            break;
        case E_DRV_SCL_IRQ_SCDONE:
            gstSCInts[enIsrType].u32SCLDoneCount++;
            gu64ActTime[enIsrType][1] = u64Time;
            gu64ActTime[enIsrType][2] = u64Time;
            if (gu64ActTime[enIsrType][0])
            {
                u64DiffTime = u64Time - gu64ActTime[enIsrType][0];
                gu64ActTime[enIsrType][0] = 0;
                gstSCInts[enIsrType].u32ActiveTime = (unsigned int)u64DiffTime;
            }
            _DrvSclIrqSetSclIntsTimeStamp(enIsrType, E_DRV_SCLIRQ_TimeStamp_SCDone, u64Time);
            break;
        case E_DRV_SCL_IRQ_ISPDONE:
            gstSCInts[enIsrType].u32ISPDoneCount++;
            if (gu64ActTime[enIsrType][0])
            {
                u64DiffTime = u64Time - gu64ActTime[enIsrType][0];
                gstSCInts[enIsrType].u32ISPTime = (unsigned int)u64DiffTime;
            }
            _DrvSclIrqSetSclIntsTimeStamp(enIsrType, E_DRV_SCLIRQ_TimeStamp_ISPDone, u64Time);
            break;
        case E_DRV_SCL_IRQ_VSYNC:
            gstSCInts[enIsrType].u32VsyncCount++;
            gu64ActTime[enIsrType][0] = u64Time;
            for (enPortId = E_HAL_SCL_OUTPUT_PORT0; enPortId < E_HAL_SCL_INPUT_PORT; enPortId++)
            {
                if (_DrvSclIrqQueryPortActInfo(enIsrType, enPortId))
                    gstSCInts[enIsrType].u8Act[enPortId] = 1;
            }
            if (gu64ActTime[enIsrType][2])
            {
                u64DiffTime = u64Time - gu64ActTime[enIsrType][2];
                gu64ActTime[enIsrType][2] = 0;
                gstSCInts[enIsrType].u32BlankingTime = (unsigned int)u64DiffTime;
            }
            _DrvSclIrqSetSclIntsTimeStamp(enIsrType, E_DRV_SCLIRQ_TimeStamp_Vsync, u64Time);
            break;
        case E_DRV_SCL_IRQ_ERR:
            gstSCInts[enIsrType].u16ErrorCount++;
            break;
        case E_DRV_SCL_IRQ_PROCESSCNT:
            if (enIsrType == E_HAL_SCL_IRQ_RT)
            {
                HalSclIrqSetReg(DRV_SCL_IRQ_REG_PROC_CNT, (short unsigned int)u64Time, 0xFFFF);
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
        case E_DRV_SCL_IRQ_PROCESSLATE:
            gstSCInts[enIsrType].u8ProcessLateCnt++;
            _DrvSclIrqSetSclIntsTimeStamp(enIsrType, E_DRV_SCLIRQ_TimeStamp_Late, u64Time);
            _DrvSclIrqSetSclIntsTimeStamp(enIsrType, E_DRV_SCLIRQ_TimeStamp_ProcessWhenLate, gu64ActTime[enIsrType][3]);
            _DrvSclIrqSetSclIntsTimeStamp(enIsrType, E_DRV_SCLIRQ_TimeStamp_SCDoneWhenLate, gu64ActTime[enIsrType][1]);
            break;
        case E_DRV_SCL_IRQ_PROCESSDROP:
            gstSCInts[enIsrType].u8ProcessDropCnt++;
            _DrvSclIrqSetSclIntsTimeStamp(enIsrType, E_DRV_SCLIRQ_TimeStamp_Drop, u64Time);
            _DrvSclIrqSetSclIntsTimeStamp(enIsrType, E_DRV_SCLIRQ_TimeStamp_ProcessWhenLate, gu64ActTime[enIsrType][3]);
            _DrvSclIrqSetSclIntsTimeStamp(enIsrType, E_DRV_SCLIRQ_TimeStamp_SCDoneWhenLate, gu64ActTime[enIsrType][1]);
            break;
        case E_DRV_SCL_IRQ_PROCESSDIFF:
            if (gu64ActTime[enIsrType][3])
            {
                u64DiffTime = u64Time - gu64ActTime[enIsrType][3];
                gstSCInts[enIsrType].u32ProcessDiffTime = (unsigned int)u64DiffTime;
            }
            else
                u64DiffTime = 0;
            gu64ActTime[enIsrType][3] = u64Time;
            _DrvSclIrqUpdateProcessTimeHist(enIsrType, (unsigned int)u64DiffTime, FALSE);
            if (gu64ActTime[enIsrType][1])
            {
                u64DiffTime = u64Time - gu64ActTime[enIsrType][1];
                gstSCInts[enIsrType].u32ProcessDiffDoneTime = (unsigned int)u64DiffTime;
                _DrvSclIrqUpdateProcessTimeHist(enIsrType, (unsigned int)u64DiffTime, TRUE);
            }
            _DrvSclIrqSetSclIntsTimeStamp(enIsrType, E_DRV_SCLIRQ_TimeStamp_Process, u64Time);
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
    unsigned char u8MutexWord[] = "_SCLIRQ_Mutex";
    DrvSclIrqTimeStampConfig_t *pstBuf;
    void *pvMem;
    u32 i, j;

    if (_SCLIRQ_Mutex != -1)
        return 1;

    if (DrvSclOsInit() == 0)
    {
        CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] DrvSclOsInit Fail\n\033[m", "DRV_SCL_IRQ", __FUNCTION__, 0x454);
        return 0;
    }

    _SCLIRQ_Mutex = DrvSclOsCreateMutex(E_DRV_SCLOS_FIFO, u8MutexWord, 1);
    if (_SCLIRQ_Mutex == -1)
    {
        CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] DrvSclOsCreateMutex Fail\n\033[m", "DRV_SCL_IRQ", __FUNCTION__, 0x45c);
        return 0;
    }

    _DrvSclIrqInterruptDisable(E_HAL_SCLIRQ_SCTOP_0, 0xffffffffffff);
    _DrvSclIrqInterruptDisable(E_HAL_SCLIRQ_SCTOP_1, 0xffffffffffff);
    _DrvSclIrqInterruptDisable(E_HAL_SCLIRQ_SCTOP_2, 0xffffffffffff);
    _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_0, DRV_SCL_IRQ_ALL_CMDQ_INT);
    _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_1, DRV_SCL_IRQ_ALL_CMDQ_INT);
    _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_2, DRV_SCL_IRQ_ALL_CMDQ_INT);

    for (i = 0; i < 2; i++)
    {
        _geIrqEnableMode[i] = E_HAL_SCL_IRQ_OFF;
        pstBuf = gstTimeStampBuffer[i];
        pvMem = DrvSclOsMemalloc(0x1900, 0xd0);
        pstBuf[0].memVirAddr = (DrvSclOsDmemBusType_t)pvMem;
        if (pvMem)
        {
            DrvSclOsMemset(pvMem, 0, 0x1900);
            for (j = 0; j < 8; j++)
            {
                pstBuf[j].u32WPoint = 0;
                pstBuf[j].u32RPoint = 0;
                pstBuf[j].bLock = 0;
                pstBuf[j].bRing = 0;
                if (j)
                    pstBuf[j].memVirAddr = pstBuf[j - 1].memVirAddr + 800;
            }
        }
    }
    DrvSclIrqInitVariable();
    DrvSclIrqSetCMDQIdle(1);
    return 1;
}

unsigned char DrvSclIrqExit(void)
{
    if (_SCLIRQ_Mutex != -1)
    {
        DrvSclOsDeleteMutex(_SCLIRQ_Mutex);
        _SCLIRQ_Mutex = -1;
        _DrvSclIrqInterruptDisable(E_HAL_SCLIRQ_SCTOP_0,0xffffffffffff);
        _DrvSclIrqInterruptDisable(E_HAL_SCLIRQ_SCTOP_1,0xffffffffffff);
        _DrvSclIrqInterruptDisable(E_HAL_SCLIRQ_SCTOP_2,0xffffffffffff);
        _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_0, DRV_SCL_IRQ_ALL_CMDQ_INT);
        _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_1, DRV_SCL_IRQ_ALL_CMDQ_INT);
        _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_2, DRV_SCL_IRQ_ALL_CMDQ_INT);
        _geIrqEnableMode[0] = E_HAL_SCL_IRQ_OFF;
        if (gstTimeStampBuffer[0][0].memVirAddr != 0)
        {
            DrvSclOsMemFree((void *)gstTimeStampBuffer[0][0].memVirAddr);
            gstTimeStampBuffer[0][0].memVirAddr = 0;
        }
        _geIrqEnableMode[1] = E_HAL_SCL_IRQ_OFF;
        if (gstTimeStampBuffer[1][0].memVirAddr != 0)
        {
            DrvSclOsMemFree((void *)gstTimeStampBuffer[1][0].memVirAddr);
            gstTimeStampBuffer[1][0].memVirAddr = 0;
        }
        DrvSclOsExit();
        return 1;
    }
    return 0;
}
