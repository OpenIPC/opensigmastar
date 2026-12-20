#include "../../../../../../include/common/mhal_common.h"
#include "../../../../../../include/common/mhal_cmdq.h"
#include "../../../common/inc/hal_scl_common_all.h"
#include "../../../../drv/scl/inc/linux/drv_scl_os.h"
#include "../inc/hal_utility.h"
#include "../../../../drv/scl/inc/scl_dbg.h"
#include "../../../common/inc/hal_scl_enum.h"
#include "../inc/hal_scl_st.h"
#include "cam_os_wrapper.h"
#include "../inc/hal_scl.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define UTILITY_RIU_BASE 0xFD000000

#define RIU_READ_2BYTE(u32Reg)  (*(volatile short unsigned int *)(UTILITY_RIU_BASE + ((u32Reg) << 1)))
#define RIU_WRITE_2BYTE(u32Reg) (*(volatile short unsigned int *)(UTILITY_RIU_BASE + ((u32Reg) << 1)))
#define RIU_BYTE(u32Reg)        (*(volatile unsigned char *)(UTILITY_RIU_BASE + ((u32Reg) << 1) - ((u32Reg) & 1)))

#define REG_SC_TOP_BASE       0x121000
#define REG_SC_TOP1_BASE      0x121100
#define REG_SC_RDMA0_BASE     0x121200
#define REG_SC_RDMA1_BASE     0x121300
#define REG_SCL0_BASE         0x121400
#define REG_SCL1_BASE         0x121500
#define REG_SCL2_BASE         0x121600
#define REG_SCL3_BASE         0x121700
#define REG_SCL4_BASE         0x121800
#define REG_SCL5_BASE         0x121900
#define REG_SCL_HVSP0_BASE    0x121A00
#define REG_SCL_HVSP1_BASE    0x121B00
#define REG_SCL_HVSP2_BASE    0x121C00
#define REG_SCL_HVSP3_BASE    0x121D00
#define REG_SCL_HVSP4_BASE    0x121E00
#define REG_SCL_HVSP5_BASE    0x121F00
#define REG_SCL_WDMA0_BASE    0x122000
#define REG_SCL_WDMA1_BASE    0x122100
#define REG_SCL_WDMA2_BASE    0x122200
#define REG_SCL_WDMA3_BASE    0x122300
#define REG_SCL_WDMA4_BASE    0x122400
#define REG_SCL_WDMA5_BASE    0x122500
#define REG_SCL_ROT_BASE      0x122600
#define REG_SCL_DBG_BANK_END  0x122700

#define REG_SC_TOP_INT_ISP    0x121044
#define REG_SC_TOP_INT_VIF    0x12104C
#define REG_SC_TOP_INT_RDMA   0x121054
#define REG_SC_TOP_INT_DIP    0x12105C
#define REG_SCL_ROT_DONE_CTRL 0x12263C

#define UTILITY_INQUIRE_TBL_MAX     0x180
#define UTILITY_DIRECT_CMDQ_CNT_MAX 50
#define UTILITY_CMDQ_STATUS_BUSY    0x1700
#define UTILITY_CMDQ_STATUS_WAIT    0x0400

#define HAL_UTI_DBG_LV_INIT    0x01
#define HAL_UTI_DBG_LV_EXCEPT  0x02
#define HAL_UTI_DBG_LV_INQUIRE 0x04
#define HAL_UTI_DBG_LV_FIRE    0x08

#define HAL_UTI_MSG_PREFIX "[%s] [%s @ %d] "

#define HAL_UTI_DBG(lv, line, fmt, args...)                                                          \
    do                                                                                               \
    {                                                                                                \
        if (gbDbgMessageLv[7] & (lv))                                                                \
        {                                                                                            \
            CamOsPrintf(gbDbgMessageLv[6] ? KERN_WARNING HAL_UTI_MSG_PREFIX fmt                      \
                                          : KERN_DEBUG HAL_UTI_MSG_PREFIX fmt,                       \
                        "HAL_SCL_UTI", __FUNCTION__, line, ##args);                                  \
        }                                                                                            \
    } while (0)

#define HAL_UTI_DBG_TAG(lv, tag, fmt, args...)                                                   \
    do                                                                                           \
    {                                                                                            \
        if (gbDbgMessageLv[7] & (lv))                                                            \
        {                                                                                        \
            CamOsPrintf(gbDbgMessageLv[6] ? KERN_WARNING "[%s] " fmt : KERN_DEBUG "[%s] " fmt,   \
                        tag, ##args);                                                            \
        }                                                                                        \
    } while (0)

#define HAL_UTI_ERR(line, fmt, args...) \
    CamOsPrintf(KERN_WARNING "\033[1;31m" HAL_UTI_MSG_PREFIX fmt "\033[m", "HAL_SCL_UTI", __FUNCTION__, line, ##args)

#define SCL_ERR(fmt, args...) CamOsPrintf(KERN_WARNING "\033[1;31m" fmt "\033[m", ##args)

#define HAL_UTI_DBG_CMD(pstCmdReg)                                                                   \
    HAL_UTI_DBG_TAG(HAL_UTI_DBG_LV_FIRE, "HAL_SCL_UTI", "Addr [0x%04lx][0x%02lx] Val [0x%04x] Mask [0x%04x]\n", \
                    ((pstCmdReg)->u32Addr & 0xFFFFFF) >> 8, ((pstCmdReg)->u32Addr & 0xFF) >> 1,      \
                    (pstCmdReg)->u16Data, (pstCmdReg)->u16Mask)

#define HAL_UTI_DBG_CMD_NOMASK(pstCmdReg)                                                            \
    HAL_UTI_DBG_TAG(HAL_UTI_DBG_LV_FIRE, "HAL_SCL_UTI", "Addr [0x%04lx][0x%02lx] Val [0x%04x] Mask [0x%04x]\n", \
                    (pstCmdReg)->u32Addr >> 8, ((pstCmdReg)->u32Addr & 0xFF) >> 1, (pstCmdReg)->u16Data,     \
                    (pstCmdReg)->u16Mask)

static unsigned int _HalUtilitySwitchBankToType(unsigned int u32Bank);
static inline unsigned int _HalUtilityGetMaxType(void);
static inline void *_HalUtilityGetInquireBuffer(HalSclHandlerConfig_t *pCtx);
static inline void *_HalUtilityGetDirectCmdqBuffer(HalSclHandlerConfig_t *pCtx);
static inline void *_HalUtilityGetInquireTblCnt(HalSclHandlerConfig_t *pCtx);
static inline void *_HalUtilityGetDirectCmdqCnt(HalSclHandlerConfig_t *pCtx);
static inline void *_HalUtilityGetSramTblBuffer(HalSclHandlerConfig_t *pCtx, HalSclCtxCMDBufType_e enType);
static inline void *_HalUtilityGetSramTblCnt(HalSclHandlerConfig_t *pCtx, HalSclCtxCMDBufType_e enType);
static inline void _HalUtilityFillCmdqStruct(HalUtilityInquire_t *pstInq, unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, HalSclHandlerConfig_t *pCtx);
void _HalUtilityReadBufferToDebug(unsigned int u32Bank, void *pvBuf);
void _HalUtilityReadBankCpyToBuffer(unsigned int u32Bank);
void HalUtilityReadBankDbg(void);
static inline unsigned char _HalUtilityGetCmdqBufferIdx(short unsigned int *pu16TblCnt, unsigned int u32Reg, void *pvInquireBuffer, unsigned int u32TblCnt);
void _HalUtilityReadCmdqStatus(DrvSclOsCmdqInterface_t *pstCmdqInf, HalSclHandlerConfig_t *pCtx);
static inline short unsigned int _HalUtilityWrite2ByteRegBuffer(HalUtilityInquire_t *pstInq);
static short unsigned int _HalUtilityWrite2ByteInquireBuffer(HalUtilityInquire_t *pstInq);
static short unsigned int _HalUtilityWrite2ByteInquireBufferWithoutRegBuf(HalUtilityInquire_t *pstInq);
static inline short unsigned int _HalUtilityWrite2ByteTblBuffer(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, HalSclHandlerConfig_t *pCtx, HalSclCtxCMDBufType_e enType);
void HalUtilityDumpInquireBuf(void *pvCtxIn);
static inline void _HalUtilityFilpRIURegFire(void *pvCtxIn);
void HalUtilityFilpRegFire(void *pvCtxIn);
inline short unsigned int HalUtilityR2BYTEDirect(unsigned int u32Reg);
short unsigned int HalUtilityR2BYTEMaskDirect(unsigned int u32Reg, short unsigned int u16Mask);
unsigned int HalUtilityR4BYTEDirect(unsigned int u32Reg);
void HalUtilityWBYTEMSKInquireBuf(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);
void HalUtilityWBYTEMSKDirect(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);
void HalUtilityWBYTEMSK(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn);
void HalUtilityW2BYTEInqireBuf(unsigned int u32Reg, short unsigned int u16Val, void *pvCtxIn);
inline void HalUtilityW2BYTEDirect(unsigned int u32Reg, short unsigned int u16Val, void *pCtx);
void HalUtilityW2BYTE(unsigned int u32Reg, short unsigned int u16Val, void *pvCtxIn);
void HalUtilityW2BYTEMSKInquireBuf(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);
inline void HalUtilityW2BYTEMSKDirect(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);
void HalUtilityW2BYTEMSK(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn);
inline void HalUtilityW2BYTEMSKDirectCmdq(void *pvCtxIn, unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);
void HalUtilityW4BYTEDirectCmdq(void *pvCtxIn, unsigned int u32Reg, unsigned int u32Val);
void HalUtilityW2BYTEMSKDirectCmdqWrite(void *pvCtxIn);
void HalUtilityW2BYTEMSKTblWrite(void *pvCtxIn, void *pvTblBuffer, unsigned int u32Cnt);
void HalUtilityW2BYTETableBuf(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn, HalSclCtxCMDBufType_e enType);
void HalUtilityW2BYTETbl(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn, HalSclCtxCMDBufType_e enType);
void HalUtilityW4BYTEInquireBuf(unsigned int u32Reg, unsigned int u32Val, void *pCtx);
void HalUtilityW4BYTEDirect(unsigned int u32Reg, unsigned int u32Val, void *pCtx);
void HalUtilityW4BYTE(unsigned int u32Reg, unsigned int u32Val, void *pvCtxIn);
static inline unsigned char _HalUtilityPollWait(void *pvCmdqInf, unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, unsigned int u32PollTime);
unsigned char HalUtilityAddWaitCmd(void *pvCtxIn);
unsigned char HalUtilityAddDelayCmd(void *pvCtxIn, short unsigned int u16PollingTime);
unsigned char HalUtilitySetDefaultSramTblBuffer(HalSclCtxCMDBufType_e entype, void *pvDefaultRegBuffer, unsigned int *pu32DefaultTblCnt);
unsigned char HalUtilitySetDefaultDirectCmdqBuffer(void *pvDefaultBuffer, unsigned int *pu32DefaultCnt);
unsigned char HalUtilitySetDefaultBuffer(void *pvDefaultInquireBuffer, unsigned int *pu32DefaultTblCnt);
void *HalUtilityPrepareSRAMTbl(HalVpeDmaPort_e enPortId, HalSclCtxCMDBufType_e enType, unsigned int *u32Cnt);
void HalUtilityW2BYTEMSKByType(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn, HalSclWriteRegModeType_e enType);
unsigned char HalUtilityInit(int s32Mutex);
unsigned char HalUtilityDeInit(void);

static unsigned int UTILITY_RIU_BASE_Vir;

static int _UTILITY_Mutex = -1;

void *gpvDefaultSramTblBuffer[9];

unsigned int *gpu32DefaultSramTblCnt[9];

void *gpvDefaultInquireBuffer;

unsigned int *gpu32DefaultTblCnt;

void *gpvDefaultDirectCmdqBuffer;

unsigned int *gpu32DefaultDirectCmdqCnt;

unsigned int gu32DefaultDirectCmdqCnt;

static unsigned int _HalUtilitySwitchBankToType(unsigned int u32Bank)
{
    EN_REG_CONFIG_TYPE enType;

    switch (u32Bank)
    {
        case REG_SCL_HVSP0_BASE:
            enType = EN_REG_SCL_HVSP0_BASE;
            break;
        case REG_SCL_HVSP1_BASE:
            enType = EN_REG_SCL_HVSP1_BASE;
            break;
        case REG_SCL_HVSP2_BASE:
            enType = EN_REG_SCL_HVSP2_BASE;
            break;
        case REG_SCL_HVSP3_BASE:
            enType = EN_REG_SCL_HVSP3_BASE;
            break;
        case REG_SCL_HVSP4_BASE:
            enType = EN_REG_SCL_HVSP4_BASE;
            break;

        case REG_SCL_WDMA0_BASE:
            enType = EN_REG_SCL_WDMA0_BASE;
            break;
        case REG_SCL_WDMA1_BASE:
            enType = EN_REG_SCL_WDMA1_BASE;
            break;
        case REG_SCL_WDMA2_BASE:
            enType = EN_REG_SCL_WDMA2_BASE;
            break;
        case REG_SCL_WDMA3_BASE:
            enType = EN_REG_SCL_WDMA3_BASE;
            break;
        case REG_SCL_WDMA4_BASE:
            enType = EN_REG_SCL_WDMA4_BASE;
            break;

        case REG_SCL0_BASE:
            enType = EN_REG_SCL0_BASE;
            break;
        case REG_SCL1_BASE:
            enType = EN_REG_SCL1_BASE;
            break;
        case REG_SCL2_BASE:
            enType = EN_REG_SCL2_BASE;
            break;
        case REG_SCL3_BASE:
            enType = EN_REG_SCL3_BASE;
            break;
        case REG_SCL4_BASE:
            enType = EN_REG_SCL4_BASE;
            break;

        case REG_SC_TOP_BASE:
            enType = EN_REG_SC_TOP_BASE;
            break;
        case REG_SC_TOP1_BASE:
            enType = EN_REG_SC_TOP1_BASE;
            break;

        case REG_SC_RDMA0_BASE:
            enType = EN_REG_SC_RDMA0_BASE;
            break;
        case REG_SCL5_BASE:
            enType = EN_REG_SCL5_BASE;
            break;
        case REG_SCL_WDMA5_BASE:
            enType = EN_REG_SCL_WDMA5_BASE;
            break;
        case REG_SCL_HVSP5_BASE:
            enType = EN_REG_SCL_HVSP5_BASE;
            break;
        case REG_SC_RDMA1_BASE:
            enType = EN_REG_SC_RDMA1_BASE;
            break;
        case REG_SCL_ROT_BASE:
            enType = EN_REG_SCL_ROT_BASE;
            break;
        default:
            enType = EN_REG_NUM_CONFIG;
            break;
    }

    return enType;
}

static inline unsigned int _HalUtilityGetMaxType(void)
{
    return EN_REG_NUM_CONFIG;
}

static inline void *_HalUtilityGetInquireBuffer(HalSclHandlerConfig_t *pCtx)
{
    void *pvRegBuffer;

    pvRegBuffer = pCtx ? pCtx->pvInquireTbl : gpvDefaultInquireBuffer;

    return pvRegBuffer;
}

static inline void *_HalUtilityGetDirectCmdqBuffer(HalSclHandlerConfig_t *pCtx)
{
    void *pvBuffer;

    pvBuffer = gpvDefaultDirectCmdqBuffer;

    return pvBuffer;
}

static inline void *_HalUtilityGetInquireTblCnt(HalSclHandlerConfig_t *pCtx)
{
    void *pvTblCnt;

    pvTblCnt = pCtx ? (void *)&pCtx->u32TblCnt : (void *)gpu32DefaultTblCnt;

    return pvTblCnt;
}

static inline void *_HalUtilityGetDirectCmdqCnt(HalSclHandlerConfig_t *pCtx)
{
    void *pvTblCnt;

    pvTblCnt = gpu32DefaultDirectCmdqCnt;

    return pvTblCnt;
}

static inline void *_HalUtilityGetSramTblBuffer(HalSclHandlerConfig_t *pCtx, HalSclCtxCMDBufType_e enType)
{
    void *pvTblBuffer = NULL;

    if (enType < E_HAL_SCL_CTX_CMDBUF_NUM)
    {
        pvTblBuffer = pCtx ? pCtx->pvSramTbl[enType] : gpvDefaultSramTblBuffer[enType];
    }

    return pvTblBuffer;
}

static inline void *_HalUtilityGetSramTblCnt(HalSclHandlerConfig_t *pCtx, HalSclCtxCMDBufType_e enType)
{
    void *pvTblCnt = NULL;

    if (enType < E_HAL_SCL_CTX_CMDBUF_NUM)
    {
        pvTblCnt = pCtx ? (void *)&pCtx->u32SramTblCnt[enType] : (void *)gpu32DefaultSramTblCnt[enType];
    }

    return pvTblCnt;
}

static inline void _HalUtilityFillCmdqStruct(HalUtilityInquire_t *pstInq, unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, HalSclHandlerConfig_t *pCtx)
{
    unsigned int u32Bank = u32Reg & 0xFFFF00;

    pstInq->enType        = _HalUtilitySwitchBankToType(u32Bank);
    pstInq->u32TypeMax    = _HalUtilityGetMaxType();
    pstInq->stCmd.u32Addr = u32Reg;
    pstInq->stCmd.u16Mask = u16Mask;
    pstInq->stCmd.u16Data = u16Val;
    pstInq->bSet          = (pstInq->enType < pstInq->u32TypeMax) ? TRUE : FALSE;
    pstInq->pCtx          = pCtx;
}

void _HalUtilityReadBufferToDebug(unsigned int u32Bank, void *pvBuf)
{
    short unsigned int *p16buffer = (short unsigned int *)pvBuf;
    short unsigned int  u16idx;

    SCL_ERR("enType:%x @:%p\n", u32Bank, pvBuf);
    for (u16idx = 0; u16idx < 0x80; u16idx += 8)
    {
        SCL_ERR("addr:%2hx  %04hx %04hx %04hx %04hx %04hx %04hx %04hx %04hx\n", u16idx, p16buffer[(u16idx + 0) * 2],
                p16buffer[(u16idx + 1) * 2], p16buffer[(u16idx + 2) * 2], p16buffer[(u16idx + 3) * 2],
                p16buffer[(u16idx + 4) * 2], p16buffer[(u16idx + 5) * 2], p16buffer[(u16idx + 6) * 2],
                p16buffer[(u16idx + 7) * 2]);
    }
}

void _HalUtilityReadBankCpyToBuffer(unsigned int u32Bank)
{
    unsigned char u8BankaddrVal[512];
    void *        pvBankaddr = (void *)(UTILITY_RIU_BASE_Vir + (u32Bank << 1));

    DrvSclOsObtainMutexIrq(_UTILITY_Mutex);
    DrvSclOsMemcpy(u8BankaddrVal, pvBankaddr, 512);
    DrvSclOsReleaseMutexIrq(_UTILITY_Mutex);
    _HalUtilityReadBufferToDebug(u32Bank, u8BankaddrVal);
    if (gbDbgMessageLv[7] & HAL_UTI_DBG_LV_INIT)
    {
        CamOsPrintf(gbDbgMessageLv[6] ? KERN_WARNING "[SCLUTILITY]%s(%d)::%x, @(%x)\n"
                                      : KERN_DEBUG "[SCLUTILITY]%s(%d)::%x, @(%x)\n",
                    __FUNCTION__, 254, u32Bank, (unsigned int)pvBankaddr);
    }
}

void HalUtilityReadBankDbg(void)
{
    unsigned int u32Bank;

    for (u32Bank = REG_SC_TOP_BASE; u32Bank < REG_SCL_DBG_BANK_END; u32Bank += 0x100)
    {
        _HalUtilityReadBankCpyToBuffer(u32Bank);
    }
}

static inline unsigned char _HalUtilityGetCmdqBufferIdx(short unsigned int *pu16TblCnt, unsigned int u32Reg, void *pvInquireBuffer, unsigned int u32TblCnt)
{
    static short unsigned int u16lastTimeCnt = 0;
    short unsigned int        u16CntNum      = 0;
    short unsigned int        u16Cnt         = u16lastTimeCnt;
    HalUtilityCmdReg_t *      pstCmdReg;

    if (u32TblCnt)
    {
        for (u16CntNum = 0; u16CntNum < u32TblCnt + 6; u16CntNum++)
        {
            pstCmdReg = (HalUtilityCmdReg_t *)pvInquireBuffer + u16Cnt;
            if (pstCmdReg->u32Addr == u32Reg)
            {
                u16lastTimeCnt = u16Cnt;
                *pu16TblCnt    = u16Cnt;
                HAL_UTI_DBG_TAG(HAL_UTI_DBG_LV_INQUIRE, __FUNCTION__, "FindCnt [%u] FindIdx [%u]\n", u16CntNum, u16Cnt);
                return FALSE;
            }

            if (u16CntNum == 5)
            {
                if (u16lastTimeCnt >= 5)
                {
                    u16Cnt = u16lastTimeCnt - 5;
                }
                else
                {
                    u16Cnt = 0;
                }
            }
            else
            {
                u16Cnt++;
            }

            if (u16Cnt == u16lastTimeCnt)
            {
                u16Cnt = u16lastTimeCnt + 5;
                if (u16Cnt >= u32TblCnt)
                {
                    u16Cnt = u16lastTimeCnt + 5 - u32TblCnt;
                }
            }
            if (u16Cnt >= u32TblCnt)
            {
                u16Cnt = 0;
            }
        }
    }

    return TRUE;
}

void _HalUtilityReadCmdqStatus(DrvSclOsCmdqInterface_t *pstCmdqInf, HalSclHandlerConfig_t *pCtx)
{
    MhalSclHandleConfig_t *pstMhalCtx   = (MhalSclHandleConfig_t *)pCtx->pvSclMhalCtx;
    unsigned int           u32CmdQState = 0;
    int                    s32CmdQRet;
    unsigned int           u32Cnt = 0;

    s32CmdQRet = pstCmdqInf->MHAL_CMDQ_ReadStatusCmdq(pstCmdqInf, &u32CmdQState);

    while (u32CmdQState & UTILITY_CMDQ_STATUS_BUSY)
    {
        u32Cnt++;
        CamOsMsSleep(100);
        s32CmdQRet = pstCmdqInf->MHAL_CMDQ_ReadStatusCmdq(pstCmdqInf, &u32CmdQState);
        if (u32CmdQState & UTILITY_CMDQ_STATUS_BUSY)
        {
            if (u32Cnt > 10)
            {
                HAL_UTI_ERR(342, "Inst[%d] CmdQ Status Error %x\r\n", pstMhalCtx->eInst, u32CmdQState);
                HalUtilityReadBankDbg();
                if (u32CmdQState & UTILITY_CMDQ_STATUS_WAIT)
                {
                    HalSclForceCmdqIrq(pCtx, E_HAL_SCL_CMDQ_FORCE_TOGGLE);
                }
                else
                {
                    s32CmdQRet = pstCmdqInf->MHAL_CMDQ_CmdqResetEngine(pstCmdqInf);
                }
                break;
            }
        }
    }
}

static inline short unsigned int _HalUtilityWrite2ByteRegBuffer(HalUtilityInquire_t *pstInq)
{
    if (pstInq->bSet)
    {
        return TRUE;
    }

    HAL_UTI_ERR(367, "W2Byte Fail : Type [%d] MaxType [%u] Reg [%x] Val [%hx] Mask [%hx]\n", pstInq->enType,
                pstInq->u32TypeMax, pstInq->stCmd.u32Addr, pstInq->stCmd.u16Data, pstInq->stCmd.u16Mask);
    return 0;
}

static short unsigned int _HalUtilityWrite2ByteInquireBuffer(HalUtilityInquire_t *pstInq)
{
    HalUtilityCmdReg_t *pstCmdReg;
    short unsigned int  u16BufferCnt = 0;
    unsigned char       bNewBufferCnt;
    unsigned char       bHByte;
    unsigned int        u32LocalReg;
    void *              pvInquireBuffer = _HalUtilityGetInquireBuffer(pstInq->pCtx);
    unsigned int *      pu32TblCnt      = _HalUtilityGetInquireTblCnt(pstInq->pCtx);

    u32LocalReg   = pstInq->stCmd.u32Addr & 0xFFFFFE;
    bHByte        = (pstInq->stCmd.u32Addr & 0x1) ? TRUE : FALSE;
    bNewBufferCnt = _HalUtilityGetCmdqBufferIdx(&u16BufferCnt, u32LocalReg, pvInquireBuffer, *pu32TblCnt);

    if (pstInq->bSet && pvInquireBuffer)
    {
        if (*pu32TblCnt > UTILITY_INQUIRE_TBL_MAX)
        {
            HAL_UTI_ERR(394, "InquireBuf Full\n");
            return 0;
        }

        if (bNewBufferCnt)
        {
            HAL_UTI_DBG_TAG(HAL_UTI_DBG_LV_INQUIRE, "HAL_SCL_UTI",
                            "Not exist inquire1 : Cnt [%u] Reg [%x] Val [%hx] Msk [%hx]\n", *pu32TblCnt, u32LocalReg,
                            pstInq->stCmd.u16Data, pstInq->stCmd.u16Mask);
        }
        else
        {
            pstCmdReg = (HalUtilityCmdReg_t *)pvInquireBuffer + u16BufferCnt;
            if (pstCmdReg->u32Addr == u32LocalReg)
            {
                pstCmdReg->u16Mask |= pstInq->stCmd.u16Mask << (bHByte * 8);
                pstCmdReg->u16Data = (pstInq->stCmd.u16Data << (bHByte * 8))
                                     | (pstCmdReg->u16Data & ~(pstInq->stCmd.u16Mask << (bHByte * 8)));
                HAL_UTI_DBG_TAG(HAL_UTI_DBG_LV_INQUIRE, "HAL_SCL_UTI",
                                "Exist inquire : Cnt [%hu] Reg [%x] Val [%hx] Msk [%hx]\n", u16BufferCnt,
                                pstInq->stCmd.u32Addr, pstInq->stCmd.u16Data, pstInq->stCmd.u16Mask);
            }
            else
            {
                HAL_UTI_ERR(416, "Inquire & Reg NOT MATCH [%x][%x]\n", u32LocalReg, pstCmdReg->u32Addr);
                HAL_UTI_DBG_TAG(HAL_UTI_DBG_LV_INQUIRE, "HAL_SCL_UTI",
                                "Not exist inquire2 : Cnt [%u] Reg [%x] Val [%hx] Msk [%hx]\n", *pu32TblCnt,
                                u32LocalReg, pstInq->stCmd.u16Data, pstInq->stCmd.u16Mask);
            }
        }

        if (bNewBufferCnt || pstCmdReg->u32Addr != u32LocalReg)
        {
            pstCmdReg          = (HalUtilityCmdReg_t *)pvInquireBuffer + *pu32TblCnt;
            pstCmdReg->u32Addr = u32LocalReg;
            pstCmdReg->u16Mask = pstInq->stCmd.u16Mask << (bHByte * 8);
            pstCmdReg->u16Data = pstInq->stCmd.u16Data << (bHByte * 8);
            (*pu32TblCnt)++;
        }

        HAL_UTI_DBG_TAG(HAL_UTI_DBG_LV_INQUIRE, "HAL_SCL_UTI",
                        "Real Reg [%x] Val [%hx] Msk [%hx] Idx [%hx] new [%hhx]\n", pstCmdReg->u32Addr,
                        pstCmdReg->u16Data, pstCmdReg->u16Mask, u16BufferCnt, bNewBufferCnt);

        return pstCmdReg->u16Data;
    }
    else
    {
        HAL_UTI_ERR(445, "W2Byte Fail : Type [%d] MaxType [%u] Reg [%x] Val [%hx] Msk [%hx]\n", pstInq->enType,
                    pstInq->u32TypeMax, pstInq->stCmd.u32Addr, pstInq->stCmd.u16Data, pstInq->stCmd.u16Mask);
    }

    return 0;
}

static short unsigned int _HalUtilityWrite2ByteInquireBufferWithoutRegBuf(HalUtilityInquire_t *pstInq)
{
    HalUtilityCmdReg_t *pstCmdReg;
    unsigned char       bHByte;
    unsigned int        u32LocalReg;
    unsigned int *      pu32TblCnt      = _HalUtilityGetInquireTblCnt(pstInq->pCtx);
    void *              pvInquireBuffer = _HalUtilityGetInquireBuffer(pstInq->pCtx);

    u32LocalReg = pstInq->stCmd.u32Addr & 0xFFFFFE;
    bHByte      = (pstInq->stCmd.u32Addr & 0x1) ? TRUE : FALSE;

    if (*pu32TblCnt > UTILITY_INQUIRE_TBL_MAX)
    {
        HAL_UTI_ERR(468, "InquireBuf Full\n");
        return 0;
    }

    HAL_UTI_DBG_TAG(HAL_UTI_DBG_LV_INQUIRE, "HAL_SCL_UTI", "Exception add : Cnt [%u] Reg [%x] Val [%hx] Msk [%hx]\n",
                    *pu32TblCnt, u32LocalReg, pstInq->stCmd.u16Data, pstInq->stCmd.u16Mask);

    pstCmdReg          = (HalUtilityCmdReg_t *)pvInquireBuffer + *pu32TblCnt;
    pstCmdReg->u32Addr = u32LocalReg;
    pstCmdReg->u16Mask = pstInq->stCmd.u16Mask << (bHByte * 8);
    pstCmdReg->u16Data = (pstInq->stCmd.u16Data & pstInq->stCmd.u16Mask) << (bHByte * 8);
    (*pu32TblCnt)++;

    HAL_UTI_DBG_TAG(HAL_UTI_DBG_LV_EXCEPT, "HAL_SCL_UTI", "Exception add : Real Reg [%x] Val [%hx] Msk [%hx]\n",
                    pstCmdReg->u32Addr, pstCmdReg->u16Data, pstCmdReg->u16Mask);

    return pstCmdReg->u16Data;
}

static inline short unsigned int _HalUtilityWrite2ByteTblBuffer(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, HalSclHandlerConfig_t *pCtx, HalSclCtxCMDBufType_e enType)
{
    HalUtilityCmdReg_t *pstCmdReg;
    unsigned int        u32LocalReg;
    unsigned int *      pu32TblCnt   = _HalUtilityGetSramTblCnt(pCtx, enType);
    void *              pvSramBuffer = _HalUtilityGetSramTblBuffer(pCtx, enType);

    u32LocalReg = u32Reg & 0xFFFFFE;

    if (pu32TblCnt == NULL)
    {
        return 0;
    }

    if (*pu32TblCnt > UTILITY_INQUIRE_TBL_MAX)
    {
        HAL_UTI_ERR(505, "SramTblBuf Full\n");
        return 0;
    }

    pstCmdReg          = (HalUtilityCmdReg_t *)pvSramBuffer + *pu32TblCnt;
    pstCmdReg->u32Addr = u32LocalReg;
    pstCmdReg->u16Data = u16Val;
    pstCmdReg->u16Mask = u16Mask;
    (*pu32TblCnt)++;

    return pstCmdReg->u16Data;
}

void HalUtilityDumpInquireBuf(void *pvCtxIn)
{
    unsigned int *         pu32TblCnt;
    unsigned int           i;
    HalUtilityCmdReg_t *   pstCmdReg;
    HalSclHandlerConfig_t *pCtx            = (HalSclHandlerConfig_t *)pvCtxIn;
    void *                 pvInquireBuffer = _HalUtilityGetInquireBuffer(pCtx);

    if (pvInquireBuffer)
    {
        pu32TblCnt = _HalUtilityGetInquireTblCnt(pCtx);
        for (i = 0; i < *pu32TblCnt; i++)
        {
            pstCmdReg = (HalUtilityCmdReg_t *)pvInquireBuffer + i;
            CamOsPrintf(KERN_DEBUG "[SCL_UTI_DUMP_INQ] Addr [%x] Offset [%x] Data [%hx] Mask [%hx]\n",
                        pstCmdReg->u32Addr >> 8, (pstCmdReg->u32Addr & 0xFF) >> 1, pstCmdReg->u16Data,
                        pstCmdReg->u16Mask);
        }
        CamOsPrintf(KERN_DEBUG "[SCL_UTI_DUMP_INQ] TblCnt [%u]\n", *pu32TblCnt);
    }
}

static inline void _HalUtilityFilpRIURegFire(void *pvCtxIn)
{
    unsigned int *         pu32TblCnt;
    unsigned int           u32Idx;
    HalSclHandlerConfig_t *pCtx = (HalSclHandlerConfig_t *)pvCtxIn;
    HalUtilityCmdReg_t *   pstCmdReg;
    void *                 pvInquireBuffer;

    HAL_UTI_DBG(HAL_UTI_DBG_LV_FIRE, 560, "Use RIU\n");

    pvInquireBuffer = _HalUtilityGetInquireBuffer(pCtx);
    if (pvInquireBuffer)
    {
        pu32TblCnt = _HalUtilityGetInquireTblCnt(pCtx);
        for (u32Idx = 0; u32Idx < *pu32TblCnt; u32Idx++)
        {
            pstCmdReg = (HalUtilityCmdReg_t *)pvInquireBuffer + u32Idx;
            HalUtilityW2BYTEMSKDirect(pstCmdReg->u32Addr, pstCmdReg->u16Data, pstCmdReg->u16Mask);
            HAL_UTI_DBG_CMD_NOMASK(pstCmdReg);
        }
    }
}

void HalUtilityFilpRegFire(void *pvCtxIn)
{
    HalSclHandlerConfig_t *  pCtx       = (HalSclHandlerConfig_t *)pvCtxIn;
    MhalSclHandleConfig_t *  pstMhalCtx = (MhalSclHandleConfig_t *)pCtx->pvSclMhalCtx;
    DrvSclOsCmdqInterface_t *pstCmdqInf = (DrvSclOsCmdqInterface_t *)pstMhalCtx->CmdqHandler;
    void *                   pvInquireBuffer = _HalUtilityGetInquireBuffer(pCtx);
    unsigned int *           pu32TblCnt;
    int                      s32CmdQRet;
    unsigned int             u32CmdQInfRetryCnt = 0;
    unsigned int             i;
    HalUtilityCmdReg_t *     pstCmdReg;

    if (DrvSclOsGetAccessRegMode() == E_DRV_SCLOS_AccessReg_CMDQ && pstCmdqInf)
    {
        HAL_UTI_DBG(HAL_UTI_DBG_LV_FIRE, 601, "Use Cmdq\n");

        pu32TblCnt = _HalUtilityGetInquireTblCnt(pCtx);
        if (gbDbgMessageLv[7] & HAL_UTI_DBG_LV_FIRE)
        {
            for (i = 0; i < *pu32TblCnt; i++)
            {
                pstCmdReg = (HalUtilityCmdReg_t *)pvInquireBuffer + i;
                HAL_UTI_DBG_CMD(pstCmdReg);
            }
        }

        s32CmdQRet = pstCmdqInf->MHAL_CMDQ_CheckBufAvailable(pstCmdqInf, *pu32TblCnt + 10);
        if (s32CmdQRet == 0)
        {
            _HalUtilityReadCmdqStatus(pstCmdqInf, pCtx);
            HAL_UTI_ERR(621, "Inst[%d] CmdQ is Busy, Retry [%d]\r\n", pstMhalCtx->eInst, u32CmdQInfRetryCnt);
        }
        else
        {
            _HalUtilityReadCmdqStatus(pstCmdqInf, pCtx);
        }

        if (pvInquireBuffer)
        {
            s32CmdQRet = pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti(pstCmdqInf, pvInquireBuffer, *pu32TblCnt);
            if (s32CmdQRet < *pu32TblCnt)
            {
                HAL_UTI_ERR(633, "Inst[%d] InquireTbl CmdQ Write Multi Fail! Ret [%d] Cnt [%d]\r\n", pstMhalCtx->eInst,
                            s32CmdQRet, *pu32TblCnt);
            }
        }
    }
    else
    {
        _HalUtilityFilpRIURegFire(pCtx);
    }
}

inline short unsigned int HalUtilityR2BYTEDirect(unsigned int u32Reg)
{
    short unsigned int u16RetVal;

    u16RetVal = RIU_READ_2BYTE(u32Reg);

    return u16RetVal;
}

short unsigned int HalUtilityR2BYTEMaskDirect(unsigned int u32Reg, short unsigned int u16Mask)
{
    short unsigned int u16RetVal;

    u16RetVal = RIU_READ_2BYTE(u32Reg) & u16Mask;

    return u16RetVal;
}

unsigned int HalUtilityR4BYTEDirect(unsigned int u32Reg)
{
    unsigned int u32RetVal;

    u32RetVal = RIU_READ_2BYTE(u32Reg) | (RIU_READ_2BYTE(u32Reg + 2) << 16);

    return u32RetVal;
}

void HalUtilityWBYTEMSKInquireBuf(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx)
{
    HalUtilityInquire_t stInq;

    _HalUtilityFillCmdqStruct(&stInq, u32Reg, u16Val, u16Mask, (HalSclHandlerConfig_t *)pCtx);

    if (_HalUtilityWrite2ByteRegBuffer(&stInq))
    {
        _HalUtilityWrite2ByteInquireBuffer(&stInq);
    }
    else
    {
        _HalUtilityWrite2ByteInquireBufferWithoutRegBuf(&stInq);
    }
}

void HalUtilityWBYTEMSKDirect(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx)
{
    RIU_BYTE(u32Reg) = (RIU_BYTE(u32Reg) & ~u16Mask) | (u16Val & u16Mask);
}

void HalUtilityWBYTEMSK(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn)
{
    HalSclHandlerConfig_t *pCtx = (HalSclHandlerConfig_t *)pvCtxIn;

    if (DrvSclOsGetAccessRegMode() == E_DRV_SCLOS_AccessReg_CMDQ)
    {
        HalUtilityWBYTEMSKInquireBuf(u32Reg, u16Val, u16Mask, pCtx);
    }
    else
    {
        HalUtilityWBYTEMSKDirect(u32Reg, u16Val, u16Mask, pCtx);
    }
}

void HalUtilityW2BYTEInqireBuf(unsigned int u32Reg, short unsigned int u16Val, void *pvCtxIn)
{
    HalUtilityInquire_t    stInq;
    HalSclHandlerConfig_t *pCtx = (HalSclHandlerConfig_t *)pvCtxIn;

    _HalUtilityFillCmdqStruct(&stInq, u32Reg, u16Val, 0xFFFF, pCtx);

    if (_HalUtilityWrite2ByteRegBuffer(&stInq))
    {
        _HalUtilityWrite2ByteInquireBuffer(&stInq);
    }
    else
    {
        _HalUtilityWrite2ByteInquireBufferWithoutRegBuf(&stInq);
    }
}

inline void HalUtilityW2BYTEDirect(unsigned int u32Reg, short unsigned int u16Val, void *pCtx)
{
    RIU_WRITE_2BYTE(u32Reg) = u16Val;
}

void HalUtilityW2BYTE(unsigned int u32Reg, short unsigned int u16Val, void *pvCtxIn)
{
    HalSclHandlerConfig_t *pCtx = (HalSclHandlerConfig_t *)pvCtxIn;

    if (DrvSclOsGetAccessRegMode() == E_DRV_SCLOS_AccessReg_CMDQ)
    {
        HalUtilityW2BYTEInqireBuf(u32Reg, u16Val, pCtx);
    }
    else
    {
        HalUtilityW2BYTEDirect(u32Reg, u16Val, pCtx);
    }
}

void HalUtilityW2BYTEMSKInquireBuf(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx)
{
    HalUtilityInquire_t stInq;

    _HalUtilityFillCmdqStruct(&stInq, u32Reg, u16Val, u16Mask, (HalSclHandlerConfig_t *)pCtx);

    if (_HalUtilityWrite2ByteRegBuffer(&stInq))
    {
        _HalUtilityWrite2ByteInquireBuffer(&stInq);
    }
    else
    {
        _HalUtilityWrite2ByteInquireBufferWithoutRegBuf(&stInq);
    }
}

inline void HalUtilityW2BYTEMSKDirect(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask)
{
    RIU_WRITE_2BYTE(u32Reg) = (RIU_READ_2BYTE(u32Reg) & ~u16Mask) | (u16Val & u16Mask);
}

void HalUtilityW2BYTEMSK(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn)
{
    HalSclHandlerConfig_t *pCtx = (HalSclHandlerConfig_t *)pvCtxIn;

    if (DrvSclOsGetAccessRegMode() == E_DRV_SCLOS_AccessReg_CMDQ)
    {
        HalUtilityW2BYTEMSKInquireBuf(u32Reg, u16Val, u16Mask, pCtx);
    }
    else
    {
        HalUtilityW2BYTEMSKDirect(u32Reg, u16Val, u16Mask);
    }
}

inline void HalUtilityW2BYTEMSKDirectCmdq(void *pvCtxIn, unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask)
{
    HalUtilityCmdReg_t *   pstCmdReg;
    HalSclHandlerConfig_t *pCtx        = (HalSclHandlerConfig_t *)pvCtxIn;
    unsigned int *         pu32TblCnt  = _HalUtilityGetDirectCmdqCnt(pCtx);
    void *                 pvTblBuffer = _HalUtilityGetDirectCmdqBuffer(pCtx);

    if (DrvSclOsGetAccessRegMode() == E_DRV_SCLOS_AccessReg_CMDQ)
    {
        if (*pu32TblCnt < UTILITY_DIRECT_CMDQ_CNT_MAX)
        {
            pstCmdReg          = (HalUtilityCmdReg_t *)pvTblBuffer + *pu32TblCnt;
            pstCmdReg->u32Addr = u32Reg;
            pstCmdReg->u16Mask = u16Mask;
            pstCmdReg->u16Data = u16Val;
            (*pu32TblCnt)++;
        }
        else
        {
            HAL_UTI_ERR(791, "Cnt [%d] over max [%d] \n", *pu32TblCnt, UTILITY_DIRECT_CMDQ_CNT_MAX);
        }
    }
    else
    {
        HalUtilityW2BYTEMSKDirect(u32Reg, u16Val, u16Mask);
    }
}

void HalUtilityW4BYTEDirectCmdq(void *pvCtxIn, unsigned int u32Reg, unsigned int u32Val)
{
    HalUtilityW2BYTEMSKDirectCmdq(pvCtxIn, u32Reg, (short unsigned int)(u32Val & 0xFFFF), 0xFFFF);
    HalUtilityW2BYTEMSKDirectCmdq(pvCtxIn, u32Reg + 2, (short unsigned int)(u32Val >> 16), 0xFFFF);
}

void HalUtilityW2BYTEMSKDirectCmdqWrite(void *pvCtxIn)
{
    unsigned int             i;
    HalUtilityCmdReg_t *     pstCmdReg;
    HalSclHandlerConfig_t *  pCtx       = (HalSclHandlerConfig_t *)pvCtxIn;
    MhalSclHandleConfig_t *  pstMhalCtx = NULL;
    DrvSclOsCmdqInterface_t *pstCmdqInf = NULL;
    unsigned int *           pu32TblCnt;
    void *                   pvTblBuffer;
    int                      s32CmdQRet;
    unsigned int             u32CmdQInfRetryCnt = 0;

    if (pCtx)
    {
        pstMhalCtx = (MhalSclHandleConfig_t *)pCtx->pvSclMhalCtx;
        pstCmdqInf = (DrvSclOsCmdqInterface_t *)pstMhalCtx->CmdqHandler;
    }
    pvTblBuffer = _HalUtilityGetDirectCmdqBuffer(pCtx);
    pu32TblCnt  = _HalUtilityGetDirectCmdqCnt(pCtx);

    if (pvTblBuffer && *pu32TblCnt)
    {
        if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti)
        {
            HAL_UTI_DBG(HAL_UTI_DBG_LV_FIRE, 837, "Direct Cmdq\n");
            if (gbDbgMessageLv[7] & HAL_UTI_DBG_LV_FIRE)
            {
                for (i = 0; i < *pu32TblCnt; i++)
                {
                    pstCmdReg = (HalUtilityCmdReg_t *)pvTblBuffer + i;
                    HAL_UTI_DBG_CMD(pstCmdReg);
                }
            }

            while ((s32CmdQRet = pstCmdqInf->MHAL_CMDQ_CheckBufAvailable(pstCmdqInf, *pu32TblCnt + 10)) == 0)
            {
                _HalUtilityReadCmdqStatus(pstCmdqInf, pCtx);
                HAL_UTI_ERR(858, "Inst[%d] CmdQ is Busy, Retry [%d]\r\n", pstMhalCtx->eInst, u32CmdQInfRetryCnt);
            }

            s32CmdQRet = pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti(pstCmdqInf, pvTblBuffer, *pu32TblCnt);

            if (s32CmdQRet < *pu32TblCnt)
            {
                HAL_UTI_ERR(866, "Inst[%d] DirectCmdqTbl CmdQ Write Multi Fail, Ret [%d] Cnt [%d]\r\n",
                            pstMhalCtx->eInst, s32CmdQRet, *pu32TblCnt);
            }
        }
        else
        {
            HAL_UTI_DBG(HAL_UTI_DBG_LV_FIRE, 871, "Use RIU\n");
            for (i = 0; i < *pu32TblCnt; i++)
            {
                pstCmdReg = (HalUtilityCmdReg_t *)pvTblBuffer + i;
                HAL_UTI_DBG_CMD(pstCmdReg);
                HalUtilityW2BYTEMSKDirect(pstCmdReg->u32Addr, pstCmdReg->u16Data, pstCmdReg->u16Mask);
            }
        }
        *pu32TblCnt = 0;
    }
}

void HalUtilityW2BYTEMSKTblWrite(void *pvCtxIn, void *pvTblBuffer, unsigned int u32Cnt)
{
    unsigned int             i;
    HalUtilityCmdReg_t *     pstCmdReg;
    HalSclHandlerConfig_t *  pCtx       = (HalSclHandlerConfig_t *)pvCtxIn;
    MhalSclHandleConfig_t *  pstMhalCtx = NULL;
    DrvSclOsCmdqInterface_t *pstCmdqInf = NULL;
    int                      s32CmdQRet;
    unsigned int             u32CmdQInfRetryCnt = 0;

    if (pCtx)
    {
        pstMhalCtx = (MhalSclHandleConfig_t *)pCtx->pvSclMhalCtx;
        pstCmdqInf = (DrvSclOsCmdqInterface_t *)pstMhalCtx->CmdqHandler;
    }

    if (pvTblBuffer && u32Cnt)
    {
        if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti)
        {
            HAL_UTI_DBG(HAL_UTI_DBG_LV_FIRE, 915, "Direct Cmdq Tbl\n");
            if (gbDbgMessageLv[7] & HAL_UTI_DBG_LV_FIRE)
            {
                for (i = 0; i < u32Cnt; i++)
                {
                    pstCmdReg = (HalUtilityCmdReg_t *)pvTblBuffer + i;
                    CamOsPrintf(KERN_DEBUG "[SCLUTILITY]%s::u32Addr:%x Offset:%x u16Data:%hx u16Mask:%hx\n",
                                __FUNCTION__, pstCmdReg->u32Addr >> 8, (pstCmdReg->u32Addr & 0xFF) >> 1,
                                pstCmdReg->u16Data, pstCmdReg->u16Mask);
                    HAL_UTI_DBG_CMD(pstCmdReg);
                }
            }

            while ((s32CmdQRet = pstCmdqInf->MHAL_CMDQ_CheckBufAvailable(pstCmdqInf, u32Cnt + 10)) == 0)
            {
                _HalUtilityReadCmdqStatus(pstCmdqInf, pCtx);
                HAL_UTI_ERR(936, "Inst[%d] CmdQ is Busy, Retry [%d]\r\n", pstMhalCtx->eInst, u32CmdQInfRetryCnt);
            }

            s32CmdQRet = pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti(pstCmdqInf, pvTblBuffer, u32Cnt);

            if (s32CmdQRet < u32Cnt)
            {
                HAL_UTI_ERR(944, "Inst[%d] DirectCmdqTbl CmdQ Write Multi Fail, Ret [%d] Cnt [%d]\r\n",
                            pstMhalCtx->eInst, s32CmdQRet, u32Cnt);
            }
        }
        else
        {
            HAL_UTI_DBG(HAL_UTI_DBG_LV_FIRE, 949, "Use RIU\n");
            for (i = 0; i < u32Cnt; i++)
            {
                pstCmdReg = (HalUtilityCmdReg_t *)pvTblBuffer + i;
                HAL_UTI_DBG_CMD(pstCmdReg);
                HalUtilityW2BYTEMSKDirect(pstCmdReg->u32Addr, pstCmdReg->u16Data, pstCmdReg->u16Mask);
            }
        }
    }
}

void HalUtilityW2BYTETableBuf(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn, HalSclCtxCMDBufType_e enType)
{
    HalSclHandlerConfig_t *pCtx      = (HalSclHandlerConfig_t *)pvCtxIn;
    void *                 pvSRAMTbl = _HalUtilityGetSramTblBuffer(pCtx, enType);

    if (pvSRAMTbl)
    {
        _HalUtilityWrite2ByteTblBuffer(u32Reg, u16Val, u16Mask, pCtx, enType);
    }
}

void HalUtilityW2BYTETbl(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn, HalSclCtxCMDBufType_e enType)
{
    HalSclHandlerConfig_t *pCtx = (HalSclHandlerConfig_t *)pvCtxIn;

    if (DrvSclOsGetAccessRegMode() == E_DRV_SCLOS_AccessReg_CMDQ)
    {
        HalUtilityW2BYTETableBuf(u32Reg, u16Val, u16Mask, pCtx, enType);
    }
    else
    {
        HalUtilityW2BYTEMSKDirect(u32Reg, u16Val, u16Mask);
    }
}

void HalUtilityW4BYTEInquireBuf(unsigned int u32Reg, unsigned int u32Val, void *pCtx)
{
    HalUtilityInquire_t stInq;

    _HalUtilityFillCmdqStruct(&stInq, u32Reg, (short unsigned int)(u32Val & 0xFFFF), 0xFFFF, (HalSclHandlerConfig_t *)pCtx);

    if (_HalUtilityWrite2ByteRegBuffer(&stInq))
    {
        _HalUtilityWrite2ByteInquireBuffer(&stInq);
        _HalUtilityFillCmdqStruct(&stInq, u32Reg + 2, (short unsigned int)(u32Val >> 16), 0xFFFF,
                                  (HalSclHandlerConfig_t *)pCtx);
        _HalUtilityWrite2ByteInquireBuffer(&stInq);
    }
    else
    {
        _HalUtilityWrite2ByteInquireBufferWithoutRegBuf(&stInq);
        _HalUtilityFillCmdqStruct(&stInq, u32Reg + 2, (short unsigned int)(u32Val >> 16), 0xFFFF,
                                  (HalSclHandlerConfig_t *)pCtx);
        _HalUtilityWrite2ByteInquireBufferWithoutRegBuf(&stInq);
    }
}

void HalUtilityW4BYTEDirect(unsigned int u32Reg, unsigned int u32Val, void *pCtx)
{
    RIU_WRITE_2BYTE(u32Reg)     = (short unsigned int)(u32Val & 0xFFFF);
    RIU_WRITE_2BYTE(u32Reg + 2) = (short unsigned int)(u32Val >> 16);
}

void HalUtilityW4BYTE(unsigned int u32Reg, unsigned int u32Val, void *pvCtxIn)
{
    HalSclHandlerConfig_t *pCtx = (HalSclHandlerConfig_t *)pvCtxIn;

    if (DrvSclOsGetAccessRegMode() == E_DRV_SCLOS_AccessReg_CMDQ)
    {
        HalUtilityW4BYTEInquireBuf(u32Reg, u32Val, pCtx);
    }
    else
    {
        HalUtilityW4BYTEDirect(u32Reg, u32Val, pCtx);
    }
}

static inline unsigned char _HalUtilityPollWait(void *pvCmdqInf, unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, unsigned int u32PollTime)
{
    DrvSclOsCmdqInterface_t *pstCmdqInf = (DrvSclOsCmdqInterface_t *)pvCmdqInf;
    int                      s32CmdQRet;
    unsigned int             u32WaitCnt = 0;

    if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_CmdqPollRegBits)
    {
        s32CmdQRet = pstCmdqInf->MHAL_CMDQ_CmdqPollRegBits_ByTime(pstCmdqInf, u32Reg, u16Val, u16Mask, TRUE, u32PollTime);
        if (s32CmdQRet)
        {
            HAL_UTI_ERR(1061, "CmdqPollRegBits_ByTime [%u] Fail\r\n", u32PollTime);
        }
    }
    else
    {
        while ((HalUtilityR2BYTEDirect(u32Reg) & u16Mask) == 0)
        {
            if (++u32WaitCnt > 200)
            {
                return FALSE;
            }
            DrvSclOsDelayTask(10);
        }
    }

    return TRUE;
}

unsigned char HalUtilityAddWaitCmd(void *pvCtxIn)
{
    HalSclHandlerConfig_t *  pCtx       = (HalSclHandlerConfig_t *)pvCtxIn;
    MhalSclHandleConfig_t *  pstMhalCtx = NULL;
    DrvSclOsCmdqInterface_t *pstCmdqInf = NULL;
    MHAL_CMDQ_EventId_e      enCmdqEvent;
    short unsigned int       u16WaitBit;
    int                      s32CmdQRet;
    unsigned int             u32Reg;

    if (pCtx)
    {
        pstMhalCtx = (MhalSclHandleConfig_t *)pCtx->pvSclMhalCtx;
        pstCmdqInf = (DrvSclOsCmdqInterface_t *)pstMhalCtx->CmdqHandler;
    }

    if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_CmdqAddWaitEventCmd)
    {
        enCmdqEvent = pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ISP    ? E_MHAL_CMDQEVE_WDMA0_DONE
                      : pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_VIF  ? E_MHAL_CMDQEVE_WDMA1_DONE
                      : pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA ? E_MHAL_CMDQEVE_WDMA2_DONE
                      : (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT)
                          ? E_MHAL_CMDQEVE_WDMA3_DONE
                          : 0;
        s32CmdQRet = pstCmdqInf->MHAL_CMDQ_CmdqAddWaitEventCmd(pstCmdqInf, enCmdqEvent);
        if (s32CmdQRet)
        {
            HAL_UTI_ERR(1091, "Inst[%d] CmdqAddWaitEventCmd Fail\n", pstMhalCtx->eInst);
        }
    }
    else
    {
        if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT)
        {
            u16WaitBit = 0x8000;
        }
        else
        {
            u16WaitBit = pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ISP    ? 0x0100
                         : pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_VIF  ? 0x0200
                         : pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA ? 0x0400
                         : (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT)
                             ? 0x0800
                             : 0x0100;
        }

        u32Reg = pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ISP    ? REG_SC_TOP_INT_ISP
                 : pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_VIF  ? REG_SC_TOP_INT_VIF
                 : pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA ? REG_SC_TOP_INT_RDMA
                 : (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT)
                     ? REG_SC_TOP_INT_DIP
                     : REG_SC_TOP_INT_ISP;

        if (_HalUtilityPollWait(pstCmdqInf, u32Reg, u16WaitBit, u16WaitBit, 100000) == FALSE)
        {
            HAL_UTI_ERR(1107, "Wait Int[0x%x] Time Out\n", u16WaitBit);
        }
        else if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT)
        {
            HalUtilityW2BYTEMSKDirect(REG_SCL_ROT_DONE_CTRL, 0x0300, 0x0300);
        }
    }

    return FALSE;
}

unsigned char HalUtilityAddDelayCmd(void *pvCtxIn, short unsigned int u16PollingTime)
{
    return FALSE;
}

unsigned char HalUtilitySetDefaultSramTblBuffer(HalSclCtxCMDBufType_e entype, void *pvDefaultRegBuffer, unsigned int *pu32DefaultTblCnt)
{
    unsigned char bRet;

    if (pvDefaultRegBuffer && entype < E_HAL_SCL_CTX_CMDBUF_NUM)
    {
        gpvDefaultSramTblBuffer[entype] = pvDefaultRegBuffer;
        gpu32DefaultSramTblCnt[entype]  = pu32DefaultTblCnt;
        bRet                            = TRUE;
    }
    else
    {
        bRet = FALSE;
    }

    return bRet;
}

unsigned char HalUtilitySetDefaultDirectCmdqBuffer(void *pvDefaultBuffer, unsigned int *pu32DefaultCnt)
{
    unsigned char bRet = FALSE;

    if (pvDefaultBuffer)
    {
        gpvDefaultDirectCmdqBuffer = pvDefaultBuffer;
        gpu32DefaultDirectCmdqCnt  = pu32DefaultCnt;
        bRet                       = TRUE;
    }

    return bRet;
}

unsigned char HalUtilitySetDefaultBuffer(void *pvDefaultInquireBuffer, unsigned int *pu32DefaultTblCnt)
{
    unsigned char bRet = FALSE;

    if (pvDefaultInquireBuffer)
    {
        gpvDefaultInquireBuffer = pvDefaultInquireBuffer;
        gpu32DefaultTblCnt      = pu32DefaultTblCnt;
        bRet                    = TRUE;
    }

    return bRet;
}

void *HalUtilityPrepareSRAMTbl(HalVpeDmaPort_e enPortId, HalSclCtxCMDBufType_e enType, unsigned int *u32Cnt)
{
    HalUtilityCmdReg_t *pvBuf = gpvDefaultSramTblBuffer[E_HAL_SCL_CTX_CMDBUF_OPR];
    unsigned int        u32idx;

    if (enType < E_HAL_SCL_CTX_CMDBUF_NUM)
    {
        DrvSclOsMemcpy(pvBuf, gpvDefaultSramTblBuffer[enType], *gpu32DefaultSramTblCnt[enType] * sizeof(HalUtilityCmdReg_t));
        for (u32idx = 0; u32idx < *gpu32DefaultSramTblCnt[enType]; u32idx++)
        {
            pvBuf[u32idx].u32Addr += (enPortId << 8);
        }
        *gpu32DefaultSramTblCnt[E_HAL_SCL_CTX_CMDBUF_OPR] = *gpu32DefaultSramTblCnt[enType];
        *u32Cnt                                           = *gpu32DefaultSramTblCnt[enType];
    }
    else
    {
        pvBuf = NULL;
    }

    return pvBuf;
}

void HalUtilityW2BYTEMSKByType(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn, HalSclWriteRegModeType_e enType)
{
    if (enType == E_HAL_SCL_WRITE_REG_MODE_DIRECT_CMDQ_BUF)
    {
        HalUtilityW2BYTEMSKDirectCmdq(pvCtxIn, u32Reg, u16Val, u16Mask);
    }
    else if (enType == E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU)
    {
        HalUtilityW2BYTEMSKDirect(u32Reg, u16Val, u16Mask);
    }
    else
    {
        HalUtilityW2BYTEMSK(u32Reg, u16Val, u16Mask, pvCtxIn);
    }
}

unsigned char HalUtilityInit(int s32Mutex)
{
    UTILITY_RIU_BASE_Vir = UTILITY_RIU_BASE;

    if (_UTILITY_Mutex != -1)
    {
        HAL_UTI_DBG(HAL_UTI_DBG_LV_INIT, 1241, "Already Init\n");
        return TRUE;
    }

    if (DrvSclOsInit() == FALSE)
    {
        HAL_UTI_ERR(1247, "DrvSclOsInit Fail\n");
        return FALSE;
    }

    _UTILITY_Mutex = s32Mutex;

    HalUtilitySetDefaultBuffer(gpvDefaultInquireBuffer, gpu32DefaultTblCnt);
    HalUtilitySetDefaultDirectCmdqBuffer(gpvDefaultDirectCmdqBuffer, gpu32DefaultDirectCmdqCnt);
    if (gpvDefaultInquireBuffer == NULL)
    {
        HAL_UTI_ERR(1258, "Allocate Buf Fail-1\n");
        return FALSE;
    }

    if (gpvDefaultDirectCmdqBuffer == NULL)
    {
        gpvDefaultDirectCmdqBuffer = DrvSclOsMemalloc(UTILITY_DIRECT_CMDQ_CNT_MAX * sizeof(HalUtilityCmdReg_t), GFP_KERNEL);
        gu32DefaultDirectCmdqCnt   = 0;
        gpu32DefaultDirectCmdqCnt  = &gu32DefaultDirectCmdqCnt;
    }

    return TRUE;
}

unsigned char HalUtilityDeInit(void)
{
    if (gpvDefaultDirectCmdqBuffer)
    {
        DrvSclOsMemFree(gpvDefaultDirectCmdqBuffer);
    }
    gpvDefaultDirectCmdqBuffer = NULL;
    gu32DefaultDirectCmdqCnt   = 0;
    gpu32DefaultDirectCmdqCnt  = NULL;

    if (_UTILITY_Mutex != -1)
    {
        _UTILITY_Mutex = -1;
    }

    return TRUE;
}
