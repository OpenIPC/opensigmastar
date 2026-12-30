#include "../inc/linux/drv_scl_os.h"
#include "../inc/scl_dbg.h"
#include "../../../hal/common/inc/hal_scl_enum.h"
#include "../../../hal/infinity6b0/scl/inc/hal_scl_st.h"
#include "../inc/drv_scl_irq_st.h"
#include "../../../hal/infinity6b0/scl/inc/hal_scl_irq.h"
#include "cam_os_wrapper.h"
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

static inline unsigned char _DrvSclIrqQueryInfo(HalQueryIrqConfig_t *pstQ, HalSclIrqQueryType_e enType, long long unsigned int *pu64Ans);
static unsigned char _DrvSclIrqQueryPortActInfo(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId);
static long long unsigned int _DrvSclIrqQueryPortYBufInfo(HalVpeDmaPort_e enPortId);
short unsigned int _DrvSclIrqQueryWaitFence(void);
static short unsigned int _DrvSclIrqQueryProcessFence(void);
static void _DrvSclIrqSetFpsStatusIntsByPort(DrvSclIrqFpsStatistic_t *pstFpsCfg, long long unsigned int u64Time, HalVpeDmaPort_e enPortId);
static void _DrvSclIrqUpdateProcessTimeHist(HalSclIrqEnableType_e enIsrType, long unsigned int u32Time, unsigned char bDone);
static inline unsigned char _DrvSclIrqInterruptDisable(HalSclIrqScTopType_e enType, long long unsigned int u64IRQ);
static inline unsigned char _DrvSclIrqCmdqDisable(HalSclIrqCMDQType_e enType, short unsigned int u16IRQ);
static inline void _DrvSclIrqTimePrepareStampBuf(HalSclIrqEnableType_e enIsrType);
static inline void _DrvSclIrqTimeFreeStampBuf(HalSclIrqEnableType_e enIsrType);
static inline void _DrvSclIrqSetSclIntsTimeStamp(HalSclIrqEnableType_e enIsrType, DrvSclIrqTimeStampType_e enStampType, long long unsigned int u64Time);
static inline void _DrvSclIrqSetbPrintFlag(HalSclIrqEnableType_e enIsrType, unsigned char u8Flag, unsigned char *pbPrint, unsigned char bEn);
static inline void _DrvSclIrqTimeStampDelList(DrvSclIrqTimeStampLinklistHead_t *pstDel, DrvSclIrqTimeStampLinklistHead_t *pstPrev);
static inline void _DrvSclIrqTimeStampDestroyEntry(DrvSclIrqTimeStampLinklistHead_t *pstEntry);
static void _DrvSclIrqTimeStampCreateAndAddEntry(HalSclIrqEnableType_e enIsrType, DrvSclIrqTimeStampType_e enStampType, DrvSclIrqTimeStampLinklistHead_t *pstLinkTail);
static inline void _DrvSclIrqPrintSclTimeStampListInit(HalSclIrqEnableType_e enIsrType, unsigned char *pbPrint, DrvSclIrqTimeStampLinklistHead_t *pstLinkTail);
static inline DrvSclIrqTimeStampType_e _DrvSclIrqPrintSclTimeStampHead(DrvSclIrqTimeStampLinklistHead_t *pstLinkHead);
static inline void _DrvSclIrqPrintSclTimeStampListProcess(HalSclIrqEnableType_e enIsrType, unsigned char *bPrint, DrvSclIrqTimeStampLinklistHead_t *pstLinkHead, DrvSclIrqTimeStampLinklistHead_t *pstLinkTail);
void DrvSclIrqPrintSclHistInts(HalSclIrqEnableType_e enIsrType, unsigned char u8Flag);
void DrvSclIrqEnableIrq(HalSclIrqEnableType_e enIsrType);
void DrvSclIrqDisableIrq(HalSclIrqEnableType_e enIsrType);
inline void DrvSclIrqSetSclIsrOpenMode(HalSclIrqEnableType_e enIsrType, HalSclIrqEnableMode_e enIsrEnMode);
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
inline void DrvSclIrqSetSclInts(HalSclIrqEnableType_e enIsrType, DrvSclIrqScIntsType_e enDrvIrqIntsType, long long unsigned int u64Time);
DrvSclIrqStatistic_t *DrvSclIrqGetSclInts(HalSclIrqEnableType_e enIsrType);
unsigned char DrvSclIrqInit(void);
unsigned char DrvSclIrqExit(void);

HalSclIrqEnableMode_e _geIrqEnableMode[1];

static long int _SCLIRQ_Mutex = -1;

long long unsigned int gu64ActTime[1][4];

long unsigned int gu32ProcessDiffTime[1][11];

long unsigned int gu32ProcessDiffDoneTime[1][11];

DrvSclIrqTimeStampConfig_t gstTimeStampBuffer[1][8];

DrvSclIrqStatistic_t gstSCInts[1];

DrvSclIrqFpsStatistic_t gstHwFps[1];

DrvSclIrqFpsStatistic_t gstProcessFps[1];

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

short unsigned int _DrvSclIrqQueryWaitFence(void)
{
    long long unsigned int u64Fence = 0;
    HalQueryIrqConfig_t stQ;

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

static void _DrvSclIrqUpdateProcessTimeHist(HalSclIrqEnableType_e enIsrType, long unsigned int u32Time, unsigned char bDone)
{
    unsigned int *pu32ProcessDiffTime;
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
    if (u16IRQ)
    {
        HalSclIrqCmdqSetMask(enType, DRV_SCL_IRQ_ALL_CMDQ_INT, TRUE);
        HalSclIrqCmdqSetClear(enType, DRV_SCL_IRQ_ALL_CMDQ_INT, TRUE);
        HalSclIrqCmdqSetClear(enType, DRV_SCL_IRQ_ALL_CMDQ_INT, FALSE);
    }
    return TRUE;
}

static inline void _DrvSclIrqSetSclIntsTimeStamp(HalSclIrqEnableType_e enIsrType, DrvSclIrqTimeStampType_e enStampType, long long unsigned int u64Time)
{
    DrvSclOsDmemBusType_t DVar1;
    unsigned long uVar2;

    DVar1 = gstTimeStampBuffer[enIsrType][enStampType].memVirAddr;
    if ((DVar1 != 0) && (gstTimeStampBuffer[enIsrType][enStampType].bLock == 0))
    {
        *(u64 *)(DVar1 + gstTimeStampBuffer[enIsrType][enStampType].u32WPoint * 8) = u64Time;
        uVar2 = gstTimeStampBuffer[enIsrType][enStampType].u32WPoint + 1;
        if (99 < uVar2)
        {
            uVar2 = 0;
        }
        gstTimeStampBuffer[enIsrType][enStampType].u32WPoint = uVar2;
        if (uVar2 == gstTimeStampBuffer[enIsrType][enStampType].u32RPoint)
        {
            gstTimeStampBuffer[enIsrType][enStampType].bRing = 1;
        }
    }
}

static void _DrvSclIrqTimeStampCreateAndAddEntry(HalSclIrqEnableType_e enIsrType, DrvSclIrqTimeStampType_e enStampType, DrvSclIrqTimeStampLinklistHead_t *pstLinkTail)
{
    DrvSclIrqTimeStampLinklistHead_t *pDVar1;
    unsigned long uVar2;
    u32 *puVar3;
    u32 uVar4;
    DrvSclIrqTimeStampLinklistHead_t *pDVar5;
    u32 uVar6;
    DrvSclOsDmemBusType_t DVar7;
    u32 uVar8;
    bool bVar9;

    if ((enStampType != E_DRV_SCLIRQ_TimeStamp_NUM) && (DVar7 = gstTimeStampBuffer[enIsrType][enStampType].memVirAddr, DVar7 != 0))
    {
        uVar2 = gstTimeStampBuffer[enIsrType][enStampType].u32WPoint;
        if (gstTimeStampBuffer[enIsrType][enStampType].bRing == 0)
        {
            if (uVar2 == gstTimeStampBuffer[enIsrType][enStampType].u32RPoint)
            {
                return;
            }
        }
        else
        {
            gstTimeStampBuffer[enIsrType][enStampType].u32RPoint = uVar2;
            gstTimeStampBuffer[enIsrType][enStampType].bRing = 0;
        }
        uVar2 = gstTimeStampBuffer[enIsrType][enStampType].u32RPoint;
        pDVar1 = DrvSclOsMemalloc(0x18,0xd0);
        puVar3 = (u32 *)(DVar7 + uVar2 * 8);
        pDVar1->enType = enStampType;
        uVar4 = puVar3[1];
        *(u32 *)&pDVar1->u64Val = *puVar3;
        *(u32 *)((int)&pDVar1->u64Val + 4) = uVar4;
        uVar2 = gstTimeStampBuffer[enIsrType][enStampType].u32RPoint + 1;
        if (99 < uVar2)
        {
            uVar2 = 0;
        }
        gstTimeStampBuffer[enIsrType][enStampType].u32RPoint = uVar2;
        if (pDVar1 != NULL)
        {
            while (pstLinkTail = pstLinkTail->prev, pstLinkTail->enType != E_DRV_SCLIRQ_TimeStamp_NUM)
            {
                uVar6 = *(u32 *)((int)&pstLinkTail->u64Val + 4);
                uVar8 = *(u32 *)((int)&pDVar1->u64Val + 4);
                bVar9 = uVar6 <= uVar8;
                if (uVar8 == uVar6)
                {
                    bVar9 = (u32)pstLinkTail->u64Val <= (u32)pDVar1->u64Val;
                }
                if ((bVar9) || (pstLinkTail->prev == NULL)) break;
            }
            pDVar5 = pstLinkTail->next;
            pstLinkTail->next = pDVar1;
            pDVar1->next = pDVar5;
            pDVar1->prev = pstLinkTail;
            pDVar5->prev = pDVar1;
            return;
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
    HalSclIrqScTopType_e enType;
    u8 bVar1;
    u8 bEn;
    HalSclIrqQueryType_e enType_00;
    u64 *pu64Ans;
    HalSclIrqScTopType_e local_60[2];
    HalQueryIrqConfig_t stQ;
    u64 u64IRQEvent[4];

    local_60[0] = E_HAL_SCLIRQ_SCTOP_0;
    local_60[1] = 0;
    if (enIsrType == E_HAL_SCL_IRQ_RT)
    {
        stQ.enIsrType = enIsrType;
        _DrvSclIrqQueryInfo(&stQ,E_HAL_SCLIRQ_QUERY_IRQ_TOP_NUM,(u64 *)local_60);
        pu64Ans = u64IRQEvent;
        enType_00 = E_HAL_SCLIRQ_QUERY_VSYNC;
        do
        {
            bVar1 = _DrvSclIrqQueryInfo(&stQ,enType_00,pu64Ans);
            enType = local_60[0];
            if (bVar1 == 0)
            {
                u64IRQ = *pu64Ans;
                if ((_geIrqEnableMode[0] & E_HAL_SCL_IRQ_MULTIINT_MODE) == E_HAL_SCL_IRQ_OFF)
                {
                    if ((int)*pu64Ans != 0 || *(int *)((int)pu64Ans + 4) != 0)
                    {
                        _DrvSclIrqInterruptDisable(local_60[0],*pu64Ans);
                    }
                }
                else
                {
                    if ((int)*pu64Ans != 0 || *(int *)((int)pu64Ans + 4) != 0)
                    {
                        HalSclIrqSetMask(local_60[0],*pu64Ans,bVar1);
                        HalSclIrqSetClear(enType,u64IRQ,bVar1);
                    }
                }
            }
            else
            {
                CamOsPrintf("\0017[%s] [%s @ %d] Isr [%d] Query [%d] Ret Wrong [%d]\n","DRV_SCL_IRQ", __FUNCTION__,0x26a,stQ.enIsrType,stQ.enType,(u32)bVar1);
            }
            enType_00 = enType_00 + E_HAL_SCLIRQ_QUERY_DONE;
            pu64Ans = pu64Ans + 1;
        } while (enType_00 != E_HAL_SCLIRQ_QUERY_OTHERS);
        bVar1 = _DrvSclIrqQueryInfo(&stQ,E_HAL_SCLIRQ_QUERY_OTHERS,u64IRQEvent + 3);
        if (bVar1 == 0)
        {
            bEn = (u8)(_geIrqEnableMode[0] & E_HAL_SCL_IRQ_MULTIINT_MODE);
            if ((_geIrqEnableMode[0] & E_HAL_SCL_IRQ_MULTIINT_MODE) != E_HAL_SCL_IRQ_OFF)
            {
                bEn = (u8)u64IRQEvent[3];
            }
            HalSclIrqOnOffOthers(local_60[0],bEn);
        }
        else
        {
            CamOsPrintf("\0017[%s] [%s @ %d] Isr [%d] Query [%d] Ret Wrong [%d]\n","DRV_SCL_IRQ", __FUNCTION__,0x27a,stQ.enIsrType,stQ.enType,(u32)bVar1);
        }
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

inline void DrvSclIrqSetSclIsrOpenMode(HalSclIrqEnableType_e enIsrType, HalSclIrqEnableMode_e enIsrEnMode)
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

void DrvSclIrqSetCMDQIdle(unsigned char bIdle)
{
    u16 u16Val;

    u16Val = (u16)bIdle;
    if (bIdle != 0)
    {
        u16Val = 1;
    }
    HalSclIrqSetReg(0x1210b0,u16Val,1);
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
            CamOsPrintf(puVar4,"DRV_SCL_IRQ",__FUNCTION__, 726, uVar2, u64Time);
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
        bDvFlag = HalSclIrqIsDvFlag(enIsrType, u64Flag);
        HalSclIrqFlagCondition(enIsrType, &u64Flag);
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
            DRV_SCL_IRQ_DBG(DRV_SCL_IRQ_DBG_LV_ISR, 844, "IsrType [%d] CmdqIdle [%hx] CmdqFlag [%hx] SwIdle [%hx] ProcActCnt [%hu] WaitCnt [%hu] ProcQueueCnt [%hu]\n", enIsrType, HalSclIrqGetRegVal(DRV_SCL_IRQ_REG_CMDQ_IDLE) & 0x1, HalSclIrqGetRegVal(DRV_SCL_IRQ_REG_CMDQ_FLAG), HalSclIrqGetRegVal(DRV_SCL_IRQ_REG_SW_IDLE) & 0x2, _DrvSclIrqQueryProcessFence(), _DrvSclIrqQueryWaitFence(), HalSclIrqGetRegVal(DRV_SCL_IRQ_REG_PROC_CNT));
        for (enPort = E_HAL_SCL_OUTPUT_PORT0; enPort < E_HAL_DMA_PORT_MAX; enPort++)
            DRV_SCL_IRQ_DBG(DRV_SCL_IRQ_DBG_LV_ISR, 859, "Port [%d] Act [%hhx] YAddr [%llx] CropV [%hu] CropH [%hu] DmaV [%hu]\n", enPort, _DrvSclIrqQueryPortActInfo(enIsrType, enPort), _DrvSclIrqQueryPortYBufInfo(enPort), HalSclDebugGetCropV(enPort), HalSclDebugGetCropH(enPort), HalSclDebugGetDmaV(enPort));
        DRV_SCL_IRQ_DBG(DRV_SCL_IRQ_DBG_LV_ISR, 867, "Isr [%x] Top [%llx] Real [%llx] Flag [%llx]\n", enIsrType, u64IrqTopType, u64RealFlag, u64Flag);
        return enRet;
    }
    return E_DRV_SCL_IRQ_NONE;
}

unsigned char DrvSclIrqGetActiveBuf(HalVpeDmaPort_e enPortId, long long unsigned int *pu64PhyAddr)
{
    HalQueryIrqConfig_t stQ;
    long long unsigned int u64CBuf = 0;
    if (pu64PhyAddr != NULL)
    {
        pu64PhyAddr[0] = _DrvSclIrqQueryPortYBufInfo(enPortId);
        stQ.enIsrType = E_HAL_SCL_IRQ_RT;
        stQ.enPortId = enPortId;
        pu64PhyAddr[1] = (_DrvSclIrqQueryInfo(&stQ, E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_C, &u64CBuf) == 0) ? u64CBuf : 0;
    }
    return 0;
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

inline void DrvSclIrqSetSclInts(HalSclIrqEnableType_e enIsrType, DrvSclIrqScIntsType_e enDrvIrqIntsType, long long unsigned int u64Time)
{
    unsigned long u32Time;
    u8 uVar1;
    DrvSclIrqTimeStampType_e DVar2;
    int iVar3;
    HalVpeDmaPort_e HVar4;
    HalVpeDmaPort_e HVar5;
    unsigned long *puVar6;
    u64 uVar7;
    u64 uVar8;
    u64 u64Done;
    HalQueryIrqConfig_t stQ;

    iVar3 = (int)u64Time;
    uVar7 = gu64ActTime[0][0];
    if (enIsrType != E_HAL_SCL_IRQ_RT) goto LAB_00017cc8;
    uVar7 = DrvSclOsGetSystemTimeStamp();
    puVar6 = &gstSCInts[0].u32SCLDoneCount;
    HVar5 = E_HAL_SCL_OUTPUT_PORT0;
    do
    {
        *(u32 *)&u64Done = 0;
        *(u32 *)((char *)&u64Done + 4) = 0;
        stQ.enIsrType = E_HAL_SCL_IRQ_RT;
        stQ.enPortId = HVar5;
        uVar1 = _DrvSclIrqQueryInfo(&stQ,E_HAL_SCLIRQ_QUERY_PORT_DONE,&u64Done);
        if ((uVar1 == 0) && (*(u32 *)((char *)&u64Done + 4) != 0 || (int)u64Done != 0))
        {
            puVar6[0xb] = puVar6[0xb] + 1;
            puVar6[-3] = puVar6[-3] + 1;
            gstSCInts[0].u8Act[HVar5] = 0;
            HalSclIrqSetReg(0x1210b6,0,(u16)(1 << (HVar5 & 0xff)));
            _DrvSclIrqSetFpsStatusIntsByPort(gstHwFps,uVar7,HVar5);
        }
        HVar4 = HVar5 + E_HAL_SCL_OUTPUT_PORT1;
        uVar8 = _DrvSclIrqQueryPortYBufInfo(HVar5);
        puVar6 = puVar6 + 1;
        *puVar6 = (unsigned long)uVar8;
        HVar5 = HVar4;
    } while (HVar4 != E_HAL_DMA_PORT_MAX);
    gstSCInts[0].u16ProcessFence = _DrvSclIrqQueryProcessFence();
    if (enDrvIrqIntsType == E_DRV_SCL_IRQ_ADDPORT1QUEUE)
    {
        gstSCInts[0].u32QueueWCnt[1] = gstSCInts[0].u32QueueWCnt[1] + 1;
        HVar5 = E_HAL_SCL_OUTPUT_PORT1;
LAB_00017c1e:
        _DrvSclIrqSetFpsStatusIntsByPort(gstProcessFps,u64Time,HVar5);
        uVar7 = gu64ActTime[0][0];
    }
    else
    {
        uVar7 = gu64ActTime[0][0];
        if (enDrvIrqIntsType < (E_DRV_SCL_IRQ_ADDPORT1QUEUE|E_DRV_SCL_IRQ_AFF))
        {
            if (enDrvIrqIntsType == E_DRV_SCL_IRQ_SCDONE)
            {
                gstSCInts[0].u32SCLDoneCount = gstSCInts[0].u32SCLDoneCount + 1;
                if (gu64ActTime[0][0] != 0)
                {
                    gstSCInts[0].u32ActiveTime = iVar3 - (int)gu64ActTime[0][0];
                    gu64ActTime[0][0] = 0;
                }
                DVar2 = E_DRV_SCLIRQ_TimeStamp_SCDone;
                gu64ActTime[0][1] = u64Time;
                gu64ActTime[0][2] = u64Time;
            }
            else
            {
                if (E_DRV_SCL_IRQ_SCDONE < enDrvIrqIntsType)
                {
                    if (enDrvIrqIntsType == E_DRV_SCL_IRQ_PROCESSCNT)
                    {
                        HalSclIrqSetReg(0x1210ba,(u16)u64Time,0xff);
                        gstSCInts[0].u16InProcessCnt = (u16)u64Time;
                        uVar7 = gu64ActTime[0][0];
                        goto LAB_00017cc8;
                    }
                    if (enDrvIrqIntsType != E_DRV_SCL_IRQ_ADDPORT0QUEUE)
                    {
                        if (enDrvIrqIntsType == E_DRV_SCL_IRQ_ERR)
                        {
                            gstSCInts[0].u16ErrorCount = gstSCInts[0].u16ErrorCount + 1;
                        }
                        goto LAB_00017cc8;
                    }
                    gstSCInts[0].u32QueueWCnt[0] = gstSCInts[0].u32QueueWCnt[0] + 1;
                    HVar5 = E_HAL_SCL_OUTPUT_PORT0;
                    goto LAB_00017c1e;
                }
                if (enDrvIrqIntsType == E_DRV_SCL_IRQ_VSYNC)
                {
                    HVar5 = E_HAL_SCL_OUTPUT_PORT0;
                    gstSCInts[0].u32VsyncCount = gstSCInts[0].u32VsyncCount + 1;
                    gu64ActTime[0][0] = u64Time;
                    do
                    {
                        uVar1 = _DrvSclIrqQueryPortActInfo(E_HAL_SCL_IRQ_RT,HVar5);
                        if (uVar1 != 0)
                        {
                            gstSCInts[0].u8Act[HVar5] = 1;
                        }
                        HVar5 = HVar5 + E_HAL_SCL_OUTPUT_PORT1;
                    } while (HVar5 != E_HAL_DMA_PORT_MAX);
                    if ((int)gu64ActTime[0][2] != 0 || *(u32 *)((char *)&gu64ActTime[0][2] + 4) != 0)
                    {
                        gstSCInts[0].u32BlankingTime = iVar3 - (int)gu64ActTime[0][2];
                        gu64ActTime[0][2] = 0;
                    }
                    DVar2 = E_DRV_SCLIRQ_TimeStamp_Vsync;
                }
                else
                {
                    if (enDrvIrqIntsType != E_DRV_SCL_IRQ_ISPDONE)
                    {
                        if (enDrvIrqIntsType == E_DRV_SCL_IRQ_AFF)
                        {
                            gstSCInts[0].u32AffCount = gstSCInts[0].u32AffCount + 1;
                        }
                        goto LAB_00017cc8;
                    }
                    gstSCInts[0].u32ISPDoneCount = gstSCInts[0].u32ISPDoneCount + 1;
                    if (gu64ActTime[0][0] != 0)
                    {
                        gstSCInts[0].u32ISPTime = iVar3 - (int)gu64ActTime[0][0];
                    }
                    DVar2 = E_DRV_SCLIRQ_TimeStamp_ISPDone;
                }
            }
        }
        else if (enDrvIrqIntsType == E_DRV_SCL_IRQ_PROCESSDIFF)
        {
            if ((unsigned long)gu64ActTime[0][3] != 0 || *(u32 *)((char *)&gu64ActTime[0][3] + 4) != 0)
            {
                *(u32 *)&gu64ActTime[0][3] = iVar3 - (unsigned long)gu64ActTime[0][3];
                gstSCInts[0].u32ProcessDiffTime = (unsigned long)gu64ActTime[0][3];
            }
            u32Time = (unsigned long)gu64ActTime[0][3];
            gu64ActTime[0][3] = u64Time;
            _DrvSclIrqUpdateProcessTimeHist(E_HAL_SCL_IRQ_RT,u32Time,0);
            if ((int)gu64ActTime[0][1] != 0 || *(u32 *)((char *)&gu64ActTime[0][1] + 4) != 0)
            {
                gstSCInts[0].u32ProcessDiffDoneTime = iVar3 - (int)gu64ActTime[0][1];
                _DrvSclIrqUpdateProcessTimeHist(E_HAL_SCL_IRQ_RT,gstSCInts[0].u32ProcessDiffDoneTime,1) ;
            }
            DVar2 = E_DRV_SCLIRQ_TimeStamp_Process;
        }
        else
        {
            if (E_DRV_SCL_IRQ_PROCESSDIFF < enDrvIrqIntsType)
            {
                if (enDrvIrqIntsType == E_DRV_SCL_IRQ_MATCHLINE_1)
                {
                    gstSCInts[0].u32LineDoneCount[1] = gstSCInts[0].u32LineDoneCount[1] + 1;
                }
                else if (enDrvIrqIntsType == E_DRV_SCL_IRQ_MATCHLINE_2)
                {
                    gstSCInts[0].u32LineDoneCount[2] = gstSCInts[0].u32LineDoneCount[2] + 1;
                }
                else if (enDrvIrqIntsType == E_DRV_SCL_IRQ_MATCHLINE_0)
                {
                    gstSCInts[0].u32LineDoneCount[0] = gstSCInts[0].u32LineDoneCount[0] + 1;
                }
                goto LAB_00017cc8;
            }
            if (enDrvIrqIntsType == E_DRV_SCL_IRQ_PROCESSLATE)
            {
                DVar2 = E_DRV_SCLIRQ_TimeStamp_Late;
                gstSCInts[0].u8ProcessLateCnt = gstSCInts[0].u8ProcessLateCnt + 1;
            }
            else
            {
                if (enDrvIrqIntsType != E_DRV_SCL_IRQ_PROCESSDROP)
                {
                    if (enDrvIrqIntsType != E_DRV_SCL_IRQ_ADDPORT2QUEUE) goto LAB_00017cc8;
                    gstSCInts[0].u32QueueWCnt[2] = gstSCInts[0].u32QueueWCnt[2] + 1;
                    HVar5 = E_HAL_SCL_OUTPUT_PORT2;
                    goto LAB_00017c1e;
                }
                DVar2 = E_DRV_SCLIRQ_TimeStamp_Drop;
                gstSCInts[0].u8ProcessDropCnt = gstSCInts[0].u8ProcessDropCnt + 1;
            }
            _DrvSclIrqSetSclIntsTimeStamp(E_HAL_SCL_IRQ_RT,DVar2,u64Time);
            _DrvSclIrqSetSclIntsTimeStamp (E_HAL_SCL_IRQ_RT,E_DRV_SCLIRQ_TimeStamp_ProcessWhenLate,gu64ActTime[0][3]);
            DVar2 = E_DRV_SCLIRQ_TimeStamp_SCDoneWhenLate;
            u64Time = gu64ActTime[0][1];
        }
        _DrvSclIrqSetSclIntsTimeStamp(E_HAL_SCL_IRQ_RT,DVar2,u64Time);
        uVar7 = gu64ActTime[0][0];
    }
LAB_00017cc8:
    *(u32 *)((char *)&gu64ActTime[0][0] + 4) = (u32)(uVar7 >> 0x20);
    *(u32 *)&gu64ActTime[0][0] = (int)uVar7;
}

DrvSclIrqStatistic_t *DrvSclIrqGetSclInts(HalSclIrqEnableType_e enIsrType)
{
    return &gstSCInts[enIsrType];
}

unsigned char DrvSclIrqInit(void)
{
    u8 uVar2;
    DrvSclOsDmemBusType_t DVar5;
    DrvSclIrqTimeStampConfig_t *pDVar8;
    DrvSclIrqTimeStampConfig_t *pDVar9;
    HalSclIrqScTopType_e enType;
    HalSclIrqScTopType_e HVar10;
    u8 u8MutexWord[14] = "_SCLIRQ_Mutex";

    if (_SCLIRQ_Mutex == -1)
    {
        uVar2 = DrvSclOsInit();
        if (uVar2 == 0)
        {
            CamOsPrintf("\0014\x1b[1;31m[%s] [%s @ %d] DrvSclOsInit Fail\n\x1b[m","DRV_SCL_IRQ", __FUNCTION__,0x453);
            uVar2 = 0;
            goto LAB_00018130;
        }
        _SCLIRQ_Mutex = DrvSclOsCreateMutex(E_DRV_SCLOS_FIFO,u8MutexWord,1);
        if (_SCLIRQ_Mutex == -1)
        {
            uVar2 = 0;
            CamOsPrintf("\0014\x1b[1;31m[%s] [%s @ %d] DrvSclOsCreateMutex Fail\n\x1b[m","DRV_SCL_IRQ", __FUNCTION__,0x45b);
            goto LAB_00018130;
        }
        enType = E_HAL_SCLIRQ_SCTOP_0;
        do
        {
            HVar10 = enType + E_HAL_SCLIRQ_SCTOP_1;
            _DrvSclIrqInterruptDisable(enType,0xffffffffffff);
            enType = HVar10;
        } while (HVar10 != E_HAL_SCLIRQ_SCTOP_NUM);
        _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_0,DRV_SCL_IRQ_ALL_CMDQ_INT);
        _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_1,DRV_SCL_IRQ_ALL_CMDQ_INT);
        _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_2,DRV_SCL_IRQ_ALL_CMDQ_INT);
        _geIrqEnableMode[0] = E_HAL_SCL_IRQ_OFF;
        gstTimeStampBuffer[0][0].memVirAddr = (DrvSclOsDmemBusType_t)DrvSclOsMemalloc(0x1900,0xd0);
        if ((void *)gstTimeStampBuffer[0][0].memVirAddr != NULL)
        {
            DrvSclOsMemset((void *)gstTimeStampBuffer[0][0].memVirAddr,0,0x1900);
            gstTimeStampBuffer[0][0].u32RPoint = 0;
            gstTimeStampBuffer[0][0].u32WPoint = 0;
            gstTimeStampBuffer[0][0].bLock = 0;
            gstTimeStampBuffer[0][0].bRing = 0;
            pDVar8 = gstTimeStampBuffer[0] + 1;
            do
            {
                DVar5 = (*(DrvSclIrqTimeStampConfig_t (*) [8])(pDVar8 + -1))[0].memVirAddr;
                pDVar9 = pDVar8 + 1;
                pDVar8->u32RPoint = 0;
                pDVar8->u32WPoint = 0;
                pDVar8->bLock = 0;
                pDVar8->memVirAddr = DVar5 + 800;
                pDVar8->bRing = 0;
                pDVar8 = pDVar9;
            } while (pDVar9 != gstTimeStampBuffer[0] + 8);
        }
        DrvSclIrqInitVariable();
        DrvSclIrqSetCMDQIdle(1);
    }
    uVar2 = 1;
LAB_00018130:
    if (0)
    {
    }
    return uVar2;
}

unsigned char DrvSclIrqExit(void)
{



    HalSclIrqScTopType_e enType;
    HalSclIrqScTopType_e HVar1;

    if (_SCLIRQ_Mutex != -1)
    {
        DrvSclOsDeleteMutex(_SCLIRQ_Mutex);
        _SCLIRQ_Mutex = -1;
        enType = E_HAL_SCLIRQ_SCTOP_0;
        do
        {
            HVar1 = enType + E_HAL_SCLIRQ_SCTOP_1;
            _DrvSclIrqInterruptDisable(enType,0xffffffffffff);
            enType = HVar1;
        } while (HVar1 != E_HAL_SCLIRQ_SCTOP_NUM);
        _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_0,0xffff);
        _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_1,0xffff);
        _DrvSclIrqCmdqDisable(E_HAL_SCLIRQ_CMDQ_2,0xffff);
        _geIrqEnableMode[0] = E_HAL_SCL_IRQ_OFF;
        if (gstTimeStampBuffer[0][0].memVirAddr != 0)
        {
            DrvSclOsMemFree((void *)gstTimeStampBuffer[0][0].memVirAddr);
            gstTimeStampBuffer[0][0].memVirAddr = 0;
        }
        DrvSclOsExit();
        return 1;
    }
    return 0;
}
