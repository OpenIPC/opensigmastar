#include "../../../../../../include/common/mhal_common.h"
#include "../../../../../../include/common/mhal_cmdq.h"
#include "../../../common/inc/hal_scl_common_all.h"
#include "../../../../drv/scl/inc/linux/drv_scl_os.h"
#include "../inc/hal_utility.h"
#include "../../../../drv/scl/inc/scl_dbg.h"
#include "../../../common/inc/hal_scl_enum.h"
#include "../inc/hal_scl_st.h"
#include "cam_os_wrapper.h"
#include "../inc/hal_scl_irq.h"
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

#define UTILITY_INQUIRE_TBL_MAX     0x100
#define UTILITY_REG_TYPE_NUM        11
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

static long unsigned int _HalUtilitySwitchBankToType(long unsigned int u32Bank);
static long unsigned int _HalUtilitySwitchTypeToBank(long unsigned int u32Type);
static long unsigned int _HalUtilityGetMaxType(void);
static void *_HalUtilityGetInquireBuffer(HalSclHandlerConfig_t *pCtx);
static void *_HalUtilityGetInquireTblCnt(HalSclHandlerConfig_t *pCtx);
static void _HalUtilityReadBufferCpyToBank(EN_REG_CONFIG_TYPE enType);
static void _HalUtilityInitRegBuffer(void);
static void _HalUtilityDeInitRegBuffer(void);
static void _HalUtilityFillCmdqStruct(HalUtilityInquire_t *pstInq, long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, HalSclHandlerConfig_t *pCtx);
static unsigned char _HalUtilitySetCmdqBufferIdx(short unsigned int u16TblCnt, long unsigned int u32Reg, EN_REG_CONFIG_TYPE enType, long unsigned int u32TypeMax, void *pvRegBuffer);
static unsigned char _HalUtilityWrite1ByteRegBuffer(HalUtilityInquire_t *pstInq);
static short unsigned int _HalUtilityWrite2ByteRegBuffer(HalUtilityInquire_t *pstInq);
static short unsigned int _HalUtilityWrite2ByteInquireBuffer(HalUtilityInquire_t *pstInq);
static short unsigned int _HalUtilityWrite2ByteInquireBufferWithoutRegBuf(HalUtilityInquire_t *pstInq);
void HalUtilityCreateInst(HalUtilityIdType_e enId, void *pvRegBuffer);
void HalUtilityDumpRegBufAll(long unsigned int u32RegAddr, void *pCtx);
void HalUtilityDumpInquireBuf(void *pvCtxIn);
void HalUtilityFilpRegFire(void *pvCtxIn);
short unsigned int HalUtilityR2BYTEDirect(long unsigned int u32Reg);
short unsigned int HalUtilityR2BYTEMaskDirect(long unsigned int u32Reg, short unsigned int u16Mask);
long unsigned int HalUtilityR4BYTEDirect(long unsigned int u32Reg);
short unsigned int HalUtilityR2BYTERegBuf(long unsigned int u32Reg, void *pvCtxIn);
void HalUtilityWBYTEMSKRegBuf(long unsigned int u32Reg, unsigned char u8Val, unsigned char u8Mask, void *pCtx);
void HalUtilityWBYTEMSKInquireBuf(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);
void HalUtilityWBYTEMSKDirect(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);
void HalUtilityWBYTEMSK(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn);
void HalUtilityW2BYTEMSKRegBuf(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);
void HalUtilityW2BYTEInqireBuf(long unsigned int u32Reg, short unsigned int u16Val, void *pvCtxIn);
void HalUtilityW2BYTEDirect(long unsigned int u32Reg, short unsigned int u16Val, void *pCtx);
void HalUtilityW2BYTE(long unsigned int u32Reg, short unsigned int u16Val, void *pvCtxIn);
void HalUtilityW2BYTEMSKInquireBuf(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);
void HalUtilityW2BYTEMSKDirect(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);
void HalUtilityW2BYTEMSK(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn);
void HalUtilityW2BYTEMSKDirectAndNoshadow(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);
void HalUtilityW2BYTEMSKDirectCmdq(void *pvCtxIn, long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);
void HalUtilityW2BYTEMSKDirectCmdqWrite(void *pvCtxIn);
void HalUtilityW2BYTETableBuf(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn);
void HalUtilityW2BYTETbl(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn);
void HalUtilityW4BYTEInquireBuf(long unsigned int u32Reg, long unsigned int u32Val, void *pCtx);
void HalUtilityW4BYTEDirect(long unsigned int u32Reg, long unsigned int u32Val, void *pCtx);
void HalUtilityW4BYTE(long unsigned int u32Reg, long unsigned int u32Val, void *pvCtxIn);
unsigned char HalUtilityAddWaitCmd(void *pvCtxIn);
unsigned char HalUtilityAddDelayCmd(void *pvCtxIn, short unsigned int u16PollingTime);
unsigned char HalUtilitySetDefaultWdrTblBuffer(void *pvDefaultRegBuffer, long unsigned int *pu32DefaultTblCnt);
unsigned char HalUtilitySetDefaultDirectCmdqBuffer(void *pvDefaultBuffer, long unsigned int *pu32DefaultCnt);
unsigned char HalUtilitySetDefaultBuffer(void *pvDefaultRegBuffer, void *pvDefaultInquireBuffer, long unsigned int *pu32DefaultTblCnt);
unsigned char HalUtilityInit(long int s32Mutex);
unsigned char HalUtilityDeInit(void);

static long unsigned int UTILITY_RIU_BASE_Vir;

static long int _UTILITY_Mutex = -1;

void *gpvDefaultWdrTblBuffer;

long unsigned int *gpu32DefaultWdrTblCnt;

void *gpvDefaultRegBuffer;

static void *gpvDefaultSramTblBuffer[9];

static unsigned int *gpu32DefaultSramTblCnt[9];

void *gpvDefaultInquireBuffer;

long unsigned int *gpu32DefaultTblCnt;

void *gpvDefaultDirectCmdqBuffer;

long unsigned int *gpu32DefaultDirectCmdqCnt;

long unsigned int gu32DefaultDirectCmdqCnt;

static long unsigned int _HalUtilitySwitchBankToType(long unsigned int u32Bank)
{
    if (u32Bank != 0x121500)
    {
        if (0x121500 >= u32Bank)
        {
            if (u32Bank != 0x121200)
            {
                if (0x121200 >= u32Bank)
                {
                    if (u32Bank == 0x121000)
                        return 0;
                    if (u32Bank == 0x121100)
                        return 1;
                    if (u32Bank == 0x112000)
                        return 0xc;
                    return 0xb;
                }
                if (u32Bank == 0x121300)
                    return 3;
                if (u32Bank == 0x121400)
                    return 4;
                return 0xb;
            }
            return 2;
        }
        if (u32Bank == 0x121a00)
            return 9;
        if (0x121a00 >= u32Bank)
        {
            if (u32Bank == 0x121800)
                return 7;
            if (u32Bank == 0x121900)
                return 8;
            return 0xb;
        }
        if (u32Bank != 0x122500)
        {
            if (u32Bank == 0x122f00)
                return 6;
            return 0xb;
        }
        return 10;
    }
    return 5;
}

static long unsigned int _HalUtilitySwitchTypeToBank(long unsigned int u32Type)
{
    switch (u32Type)
    {
        case 0:
            return 0x121000;
        case 1:
            return 0x121100;
        case 2:
            return 0x121200;
        case 3:
            return 0x121300;
        case 4:
            return 0x121400;
        case 5:
            return 0x121500;
        case 6:
            return 0x122F00;
        case 7:
            return 0x121800;
        case 8:
            return 0x121900;
        case 9:
            return 0x121A00;
        case 10:
            return 0x122500;
        case 12:
            return 0x112000;
        default:
            return 0;
    }
}

static long unsigned int _HalUtilityGetMaxType(void)
{
    return EN_REG_NUM_CONFIG;
}

static void *_HalUtilityGetInquireBuffer(HalSclHandlerConfig_t *pCtx)
{
    void *pvRegBuffer;

    pvRegBuffer = pCtx ? pCtx->pvInquireTbl : gpvDefaultInquireBuffer;

    return pvRegBuffer;
}

static void *_HalUtilityGetInquireTblCnt(HalSclHandlerConfig_t *pCtx)
{
    void *pvTblCnt;

    pvTblCnt = pCtx ? (void *)&pCtx->u32TblCnt : (void *)gpu32DefaultTblCnt;

    return pvTblCnt;
}

static void _HalUtilityReadBankCpyToBuffer(EN_REG_CONFIG_TYPE enType)
{
    void *            pvBankaddr;
    long unsigned int u32Bank;

    if (gpvDefaultRegBuffer)
    {
        u32Bank    = _HalUtilitySwitchTypeToBank(enType);
        pvBankaddr = (void *)(UTILITY_RIU_BASE_Vir + (u32Bank << 1));
        DrvSclOsObtainMutexIrq(_UTILITY_Mutex);
        DrvSclOsMemcpy((void *)((long unsigned int)gpvDefaultRegBuffer + enType * 0x200), pvBankaddr, 0x200);
        DrvSclOsReleaseMutexIrq(_UTILITY_Mutex);
        HAL_UTI_DBG(HAL_UTI_DBG_LV_INIT, 283, "Type [%d] Bank [%lx] Addr [%lx]\n", enType, u32Bank, (long unsigned int)pvBankaddr);
    }
}

static void _HalUtilityReadBufferCpyToBank(EN_REG_CONFIG_TYPE enType)
{
    void *            pvBankaddr;
    long unsigned int u32Bank;

    if (gpvDefaultRegBuffer)
    {
        u32Bank    = _HalUtilitySwitchTypeToBank(enType);
        pvBankaddr = (void *)(UTILITY_RIU_BASE_Vir + (u32Bank << 1));
        DrvSclOsObtainMutexIrq(_UTILITY_Mutex);
        DrvSclOsMemcpy(pvBankaddr, (void *)((long unsigned int)gpvDefaultRegBuffer + enType * 0x200), 0x200);
        DrvSclOsReleaseMutexIrq(_UTILITY_Mutex);
        HAL_UTI_DBG(HAL_UTI_DBG_LV_INIT, 303, "Type [%d] Bank [%lx] Addr [%lx]\n", enType, u32Bank, (long unsigned int)pvBankaddr);
    }
}

static void _HalUtilityInitRegBuffer(void)
{
    EN_REG_CONFIG_TYPE enType;

    for (enType = 0; enType < UTILITY_REG_TYPE_NUM; enType++)
    {
        _HalUtilityReadBankCpyToBuffer(enType);
    }
}

static void _HalUtilityDeInitRegBuffer(void)
{
    EN_REG_CONFIG_TYPE enType;

    for (enType = 0; enType < UTILITY_REG_TYPE_NUM; enType++)
    {
        _HalUtilityReadBufferCpyToBank(enType);
    }
}

static void _HalUtilityFillCmdqStruct(HalUtilityInquire_t *pstInq, long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, HalSclHandlerConfig_t *pCtx)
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

static unsigned char _HalUtilitySetCmdqBufferIdx(short unsigned int u16TblCnt, long unsigned int u32Reg, EN_REG_CONFIG_TYPE enType, long unsigned int u32TypeMax, void *pvRegBuffer)
{
    u8 uVar1;
    u8 *puVar2;
    int iVar3;

    if (enType < u32TypeMax)
    {
        uVar1 = 0;
        if (pvRegBuffer != NULL)
        {
            iVar3 = enType * 0x200 + 2 + (u32Reg & 0xfe) * 2;
            *(u16 *)((int)pvRegBuffer + iVar3) = u16TblCnt | 0x8000;
            if (gbDbgMessageLv[7] & 0x4)
            {
                if (gbDbgMessageLv[6] == 0)
                {
                    puVar2 = "\0017[%s] SetIdx : Reg [%lx] RegBufAddr [%lx] Val [%hx]\n";
                }
                else
                {
                    puVar2 = "\0014[%s] SetIdx : Reg [%lx] RegBufAddr [%lx] Val [%hx]\n";
                }
                CamOsPrintf(puVar2,"HAL_SCL_UTI",u32Reg,(int)pvRegBuffer + iVar3,u16TblCnt | 0x8000,u32Reg, enType);
            }
            uVar1 = 1;
        }
    }
    else
    {
        uVar1 = 0;
    }
    return uVar1;
}

static unsigned char _HalUtilityWrite1ByteRegBuffer(HalUtilityInquire_t *pstInq)
{
    u8 bVar1;
    u16 uVar2;
    u8 uVar3;
    int iVar5;
    u8 bVar6;
    void **ppvVar7;
    u32 uVar8;
    void *pvVar9;
    u8 *pbVar10;

    ppvVar7 = pstInq->pCtx;
    if (ppvVar7 == NULL)
        ppvVar7 = &gpvDefaultRegBuffer;
    pvVar9 = *ppvVar7;
    uVar3 = 0;
    if (pstInq->bSet != 0)
    {
        if (pvVar9 == NULL)
            return 0;
        uVar8 = (pstInq->stCmd).u32Addr;
        iVar5 = ((uVar8 & 0xff) * 2 - (uVar8 & 1)) + pstInq->enType * 0x200;
        pbVar10 = (u8 *)((int)pvVar9 + iVar5);
        if (gbDbgMessageLv[7] & 0x2)
            CamOsPrintf((gbDbgMessageLv[6] == 0) ? "\0017[%s] W1Byte : Reg [%lx] Val [%hx] Mask [%hx] OriRegVal [%hx]\n" : "\0014[%s] W1Byte : Reg [%lx] Val [%hx] Mask [%hx] OriRegVal [%hx]\n","HAL_SCL_UTI",uVar8,(char)(pstInq->stCmd).u16Data, (char)(pstInq->stCmd).u16Mask,*(u8 *)((int)pvVar9 + iVar5));
        uVar2 = (pstInq->stCmd).u16Mask;
        bVar6 = (u8)(pstInq->stCmd).u16Data;
        uVar3 = 1;
        if (uVar2 != 0xff)
        {
            bVar1 = *pbVar10;
            bVar6 = (bVar6 ^ bVar1) & uVar2 ^ bVar1;
        }
        *pbVar10 = bVar6;
        (pstInq->stCmd).u16Data = *(u16 *)((int)pvVar9 + (uVar8 & 0xfe) * 2 + pstInq->enType * 0x200);
        return uVar3;
    }
    return uVar3;
}

static short unsigned int _HalUtilityWrite2ByteRegBuffer(HalUtilityInquire_t *pstInq)
{
    u16 uVar1;
    u16 uVar2;
    int iVar4;
    u32 uVar5;
    u16 uVar6;
    void **ppvVar7;
    void *pvVar8;
    u16 *puVar9;

    ppvVar7 = pstInq->pCtx;
    if (ppvVar7 == NULL)
        ppvVar7 = &gpvDefaultRegBuffer;
    pvVar8 = *ppvVar7;
    uVar5 = (pstInq->stCmd).u32Addr;
    uVar2 = (pstInq->stCmd).u16Data;
    uVar1 = (pstInq->stCmd).u16Mask;
    if (pstInq->bSet != 0 && pvVar8 != NULL)
    {
        iVar4 = pstInq->enType * 0x200 + (uVar5 & 0xff) * 2;
        puVar9 = (u16 *)((int)pvVar8 + iVar4);
        if ((gbDbgMessageLv[7] & 2) != 0)
            CamOsPrintf((gbDbgMessageLv[6] == 0) ? "\0017[%s] W2Byte : Reg [%lx] Val [%hx] Mask [%hx] OriRegVal [%hx]\n" : "\0014[%s] W2Byte : Reg [%lx] Val [%hx] Mask [%hx] OriRegVal [%hx]\n","HAL_SCL_UTI",uVar5,uVar2,uVar1,*(u16 *)((int)pvVar8 + iVar4));
        uVar1 = (pstInq->stCmd).u16Mask;
        uVar6 = (pstInq->stCmd).u16Data;
        uVar2 = 1;
        if (uVar1 != 0xffff)
            uVar6 = uVar6 & uVar1 | *puVar9 & ~uVar1;
        *puVar9 = uVar6;
        (pstInq->stCmd).u16Data = uVar6;
        return uVar2;
    }
    CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] W2Byte Fail : Type [%d] MaxType [%lu] Reg [%lx] Val [%hx] Mask [%hx]\n\033[m", "HAL_SCL_UTI", __FUNCTION__, 0x1f7, pstInq->enType, pstInq->u32TypeMax, uVar5, uVar2, uVar1);
    return 0;
}

static short unsigned int _HalUtilityWrite2ByteInquireBuffer(HalUtilityInquire_t *pstInq)
{
    u8 *puVar1;
    int iVar2;
    u32 uVar3;
    unsigned long uVar4;
    short *psVar5;
    u32 u32Reg;
    u32 *puVar6;
    unsigned long *puVar7;
    u8 bVar8;
    u32 uVar9;
    u32 uVar10;
    void *pvVar11;
    u16 uVar12;
    u16 uVar13;
    void *local_30;

    puVar6 = pstInq->pCtx;
    if (puVar6 != NULL)
    {
        local_30 = (void *)*puVar6;
        puVar7 = (unsigned long *)(puVar6 + 6);
        pvVar11 = (void *)puVar6[1];
    }
    else
    {
        local_30 = gpvDefaultRegBuffer;
        puVar7 = gpu32DefaultTblCnt;
        pvVar11 = gpvDefaultInquireBuffer;
    }
    uVar10 = (pstInq->stCmd).u32Addr;
    u32Reg = uVar10 & 0xfffffe;
    if (pstInq->enType < pstInq->u32TypeMax)
    {
        if (local_30 == NULL)
        {
            uVar9 = 0;
            goto LAB_0001ffda;
        }
        iVar2 = pstInq->enType * 0x200 + 2 + (uVar10 & 0xfe) * 2;
        psVar5 = (short *)((int)local_30 + iVar2);
        uVar3 = (u32)*(u16 *)((int)local_30 + iVar2);
        uVar9 = uVar3 & 0x7fff;
        if ((gbDbgMessageLv[7] & 4) != 0)
        {
            puVar1 = (gbDbgMessageLv[6] == 0) ? "\0017[%s] GetIdx : Reg [%lx] RegBufAddr [%lx] Val [%hx]\n" : "\0014[%s] GetIdx : Reg [%lx] RegBufAddr [%lx] Val [%hx]\n";
            CamOsPrintf(puVar1,"HAL_SCL_UTI",u32Reg,psVar5,uVar3);
        }
        bVar8 = gbDbgMessageLv[7] & 2;
        if (-1 < *psVar5)
        {
            if ((gbDbgMessageLv[7] & 2) == 0)
                goto LAB_0001ffda;
            puVar1 = (gbDbgMessageLv[6] == 0) ? "\0017[%s] GetIdx : Reg [%lx] Cnt [%hx] not exist\n" : "\0014[%s] GetIdx : Reg [%lx] Cnt [%hx] not exist\n";
            CamOsPrintf(puVar1,"HAL_SCL_UTI",u32Reg,uVar9);
            goto LAB_0001ffda;
        }
        if ((gbDbgMessageLv[7] & 2) != 0)
        {
            if (gbDbgMessageLv[6] == 0)
            {
                CamOsPrintf("\0017[%s] GetIdx : Reg [%lx] Cnt [%hx] already exist\n", "HAL_SCL_UTI", u32Reg, uVar9);
                bVar8 = 0;
            }
            else
            {
                bVar8 = 0;
                CamOsPrintf("\0014[%s] GetIdx : Reg [%lx] Cnt [%hx] already exist\n", "HAL_SCL_UTI", u32Reg, uVar9);
            }
        }
    }
    else
    {
        uVar9 = 0;
    LAB_0001ffda:
        bVar8 = 1;
    }
    if ((pstInq->bSet == 0) || (pvVar11 == NULL))
    {
        CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] W2Byte Fail : Type [%d] MaxType [%lu] Reg [%lx] Val [%hx] Msk [%hx]\n\033[m", "HAL_SCL_UTI", __FUNCTION__, 0x24e, pstInq->enType, pstInq->u32TypeMax, (pstInq->stCmd).u32Addr, (pstInq->stCmd).u16Data, (pstInq->stCmd).u16Mask);
        return 0;
    }
    uVar4 = *puVar7;
    if (0x100 < uVar4)
    {
        CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] InquireBuf Full\n\033[m", "HAL_SCL_UTI", __FUNCTION__, 0x216);
        return 0;
    }
    if (bVar8 != 0)
    {
        if (gbDbgMessageLv[7] & 0x4)
        {
            uVar12 = (pstInq->stCmd).u16Data;
            uVar13 = (pstInq->stCmd).u16Mask;
            puVar1 = (gbDbgMessageLv[6] == 0) ? "\0017[%s] Not exist inquire1 : Cnt [%lu] Reg [%lx] Val [%hx] Msk [%hx]\n" : "\0014[%s] Not exist inquire1 : Cnt [%lu] Reg [%lx] Val [%hx] Msk [%hx]\n";
        LAB_0002001e:
            CamOsPrintf(puVar1,"HAL_SCL_UTI",uVar4,u32Reg,uVar12,uVar13);
        }
    }
    else
    {
        uVar3 = *(u32 *)((int)pvVar11 + uVar9 * 8);
        puVar6 = (u32 *)((int)pvVar11 + uVar9 * 8);
        if (uVar3 == u32Reg)
        {
            *(u16 *)((int)puVar6 + 6) = *(u16 *)((int)puVar6 + 6) | (pstInq->stCmd).u16Mask << ((uVar10 & 1) << 3);
            if (gbDbgMessageLv[7] & 0x4)
            {
                puVar1 = (gbDbgMessageLv[6] != 0) ? "\0014[%s] Exist inquire : Cnt [%hu] Reg [%lx] Val [%hx] Msk [%hx]\n" : "\0017[%s] Exist inquire : Cnt [%hu] Reg [%lx] Val [%hx] Msk [%hx]\n";
                CamOsPrintf(puVar1,"HAL_SCL_UTI",uVar9,(pstInq->stCmd).u32Addr,(pstInq->stCmd).u16Data, (pstInq->stCmd).u16Mask);
                goto LAB_00020050;
            }
            goto LAB_00020050;
        }
        CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Inquire & Reg NOT MATCH [%lx][%lx]\n\033[m", "HAL_SCL_UTI", __FUNCTION__, 0x22e, u32Reg, uVar3) ;
        if (gbDbgMessageLv[7] & 0x4)
        {
            uVar12 = (pstInq->stCmd).u16Data;
            uVar13 = (pstInq->stCmd).u16Mask;
            uVar4 = *puVar7;
            puVar1 = (gbDbgMessageLv[6] == 0) ? "\0017[%s] Not exist inquire2 : Cnt [%lu] Reg [%lx] Val [%hx] Msk [%hx]\n" : "\0014[%s] Not exist inquire2 : Cnt [%lu] Reg [%lx] Val [%hx] Msk [%hx]\n";
            goto LAB_0002001e;
        }
    }
    _HalUtilitySetCmdqBufferIdx((u16)*puVar7,u32Reg,pstInq->enType,pstInq->u32TypeMax,local_30);
    uVar4 = *puVar7;
    *(u32 *)((int)pvVar11 + uVar4 * 8) = u32Reg;
    puVar6 = (u32 *)((int)pvVar11 + uVar4 * 8);
    *(u16 *)((int)puVar6 + 6) = (pstInq->stCmd).u16Mask << ((uVar10 & 1) << 3);
    *puVar7 = *puVar7 + 1;
LAB_00020050:
    uVar12 = (pstInq->stCmd).u16Data;
    *(u16 *)(puVar6 + 1) = uVar12;
    if (gbDbgMessageLv[7] & 0x4)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            puVar1 = "\0017[%s] Real Reg [%lx] Val [%hx] Msk [%hx]\n";
        }
        else
            puVar1 = "\0014[%s] Real Reg [%lx] Val [%hx] Msk [%hx]\n";
        CamOsPrintf(puVar1,"HAL_SCL_UTI",*puVar6,uVar12,*(u16 *)((int)puVar6 + 6));
    }
    return *(u16 *)(puVar6 + 1);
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
        HAL_UTI_ERR(0x265, "InquireBuf Full\n");
        return 0;
    }
    HAL_UTI_DBG_TAG(HAL_UTI_DBG_LV_INQUIRE, "HAL_SCL_UTI", "Exception add : Cnt [%lu] Reg [%lx] Val [%hx] Msk [%hx]\n", *pu32TblCnt, u32LocalReg, pstInq->stCmd.u16Data, pstInq->stCmd.u16Mask);
    pstCmdReg          = (HalUtilityCmdReg_t *)pvInquireBuffer + *pu32TblCnt;
    pstCmdReg->u32Addr = u32LocalReg;
    pstCmdReg->u16Mask = pstInq->stCmd.u16Mask << (bHByte * 8);
    pstCmdReg->u16Data = (pstInq->stCmd.u16Data & pstInq->stCmd.u16Mask) << (bHByte * 8);
    (*pu32TblCnt)++;
    HAL_UTI_DBG_TAG(HAL_UTI_DBG_LV_EXCEPT, "HAL_SCL_UTI", "Exception add : Real Reg [%lx] Val [%hx] Msk [%hx]\n", pstCmdReg->u32Addr, pstCmdReg->u16Data, pstCmdReg->u16Mask);
    return pstCmdReg->u16Data;
}

void HalUtilityCreateInst(HalUtilityIdType_e enId, void *pvRegBuffer)
{
    int iVar1;

    if (enId == E_HAL_SCL_UTI_ID_SC_ALL)
    {
        for (iVar1 = 0; iVar1 < 0x1600; iVar1 += 0x200)
            DrvSclOsMemcpy((void *)((int)pvRegBuffer + iVar1),(void *)((int)gpvDefaultRegBuffer + iVar1),0x200);
        return;
    }
    if (enId == E_HAL_SCL_UTI_ID_SC_DEFAULT)
    {
        DrvSclOsMemcpy(pvRegBuffer,gpvDefaultRegBuffer,0x1600);
        return;
    }
    CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Error UtiId [%d]\n\033[m", "HAL_SCL_UTI", __FUNCTION__, 0x2b3, enId);
    CamOsPrintf("BUG: failure at %s:%d/%s()!\n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/vpe/hal/infinity6e/scl/src/hal_utility.c", 0x2b4, __FUNCTION__);
    CamOsPanic("BUG!");
}

void HalUtilityDumpRegBufAll(long unsigned int u32RegAddr, void *pCtx)
{
    unsigned long uVar1;
    u16 *puVar2;
    void *pvVar3;
    int iVar4;

    uVar1 = _HalUtilitySwitchBankToType(u32RegAddr & 0xffff00);
    if (uVar1 < 0xb)
    {
        pvVar3 = gpvDefaultRegBuffer;
        if (pCtx != NULL)
            pvVar3 = *(void **)pCtx;
        if (pvVar3 != NULL)
        {
            CamOsPrintf("\0017[%s] RegType [%d]\n", "_HalUtilityReadRegBufToDebug", uVar1);
            puVar2 = (u16 *)((int)pvVar3 + uVar1 * 0x200);
            for (iVar4 = 0; iVar4 < 0x80; iVar4 += 8)
            {
                CamOsPrintf("\0017Addr [%2hx] Val (%04hx %04hx %04hx %04hx %04hx %04hx %04hx %04hx)\n", iVar4, *puVar2, puVar2[2], puVar2[4], puVar2[6], puVar2[8], puVar2[10], puVar2[0xc], puVar2[0xe]);
                puVar2 = puVar2 + 0x10;
            }
        }
    }
}

void HalUtilityDumpInquireBuf(void *pvCtxIn)
{
    unsigned long *puVar1;
    u32 *puVar2;
    u32 *puVar3;
    u32 uVar4;

    if (pvCtxIn != NULL)
    {
        puVar3 = *(u32 **)((int)pvCtxIn + 0xc);
        if (*(u32 **)((int)pvCtxIn + 4) != NULL)
        {
            puVar2 = *(u32 **)((int)pvCtxIn + 4);
            puVar1 = (unsigned long *)((int)pvCtxIn + 0x18);
            goto LAB_000204b2;
        }
        if (puVar3 == NULL)
            return;
    }
    else
    {
        puVar2 = gpvDefaultInquireBuffer;
        puVar3 = gpvDefaultWdrTblBuffer;
        puVar1 = gpu32DefaultTblCnt;
        if (gpvDefaultInquireBuffer == NULL)
        {
            puVar1 = gpu32DefaultWdrTblCnt;
            if (gpvDefaultWdrTblBuffer != NULL)
                goto LAB_000204d0;
            return;
        }
    LAB_000204b2:
        for (uVar4 = 0; uVar4 < *puVar1; uVar4 = uVar4 + 1)
        {
            CamOsPrintf("\0017[SCL_UTI_DUMP_INQ] Addr [%lx] Offset [%lx] Data [%hx] Mask [%hx]\n", *puVar2 >> 8, (*puVar2 & 0xff) >> 1, (short)puVar2[1], *(u16 *)((int)puVar2 + 6));
            puVar2 = puVar2 + 2;
        }
        CamOsPrintf("\0017[SCL_UTI_DUMP_INQ] TblCnt [%lu]\n", *puVar1);
        if (puVar3 == NULL)
            return;
        puVar1 = gpu32DefaultWdrTblCnt;
        if (pvCtxIn == NULL)
            goto LAB_000204d0;
    }
    puVar1 = (unsigned long *)((int)pvCtxIn + 0x20);
LAB_000204d0:
    for (uVar4 = 0; uVar4 < *puVar1; uVar4 = uVar4 + 1)
    {
        CamOsPrintf("\0017[SCL_UTI_DUMP_SRAM_TBL] Addr [%lx] Offset [%lx] Data [%hx] Mask [%hx]\n", *puVar3 >> 8, (*puVar3 & 0xff) >> 1, (short)puVar3[1], *(u16 *)((int)puVar3 + 6));
        puVar3 = puVar3 + 2;
    }
    CamOsPrintf("\0017[SCL_UTI_DUMP_SRAM_TBL] TblCnt [%lu]\n", *puVar1);
}

void HalUtilityFilpRegFire(void *pvCtxIn)
{
    u8 *puVar2;
    int iVar3;
    void *pvVar4;
    u16 *puVar5;
    unsigned long *puVar6;
    int iVar7;
    u32 *puVar8;
    int *piVar9;
    u32 *puVar10;
    u32 uVar11;
    u32 local_2c[2];

    piVar9 = *(int **)((int)pvCtxIn + 0x10);
    iVar7 = *piVar9;
    local_2c[0] = 0;
    pvVar4 = gpvDefaultWdrTblBuffer;
    puVar8 = gpvDefaultInquireBuffer;
    if (pvCtxIn != NULL)
    {
        pvVar4 = *(void **)((int)pvCtxIn + 0xc);
        puVar8 = *(u32 **)((int)pvCtxIn + 4);
    }
    if ((DrvSclOsGetAccessRegMode() == E_DRV_SCLOS_AccessReg_CMDQ) && (iVar7 != 0))
    {
        if (gbDbgMessageLv[7] & 0x8)
        {
            puVar2 = (gbDbgMessageLv[6] != 0) ? "\0014[%s] [%s @ %d] Use Cmdq\n" : "\0017[%s] [%s @ %d] Use Cmdq\n";
            CamOsPrintf(puVar2,"HAL_SCL_UTI",__FUNCTION__,0x33b);
        }
        puVar6 = gpu32DefaultTblCnt;
        if (pvCtxIn != NULL)
            puVar6 = (unsigned long *)((int)pvCtxIn + 0x18);
        puVar10 = puVar8;
        for (uVar11 = 0; uVar11 < *puVar6; uVar11 = uVar11 + 1)
        {
            if (gbDbgMessageLv[7] & 0x8)
            {
                puVar2 = (gbDbgMessageLv[6] != 0) ? "\0014[%s] Addr [0x%04lx][0x%02lx] Val [0x%04x] Mask [0x%04x]\n" : "\0017[%s] Addr [0x%04lx][0x%02lx] Val [0x%04x] Mask [0x%04x]\n";
                CamOsPrintf(puVar2,"HAL_SCL_UTI",(*puVar10 & 0xffffff) >> 8,(*puVar10 & 0xff) >> 1, (u16)puVar10[1],*(u16 *)((int)puVar10 + 6));
            }
            puVar10 = puVar10 + 2;
        }
        while (iVar3 = ((int (*)())*(void **)(iVar7 + 0xc))(iVar7,*puVar6 + 10), iVar3 == 0)
        {
            ((int (*)())*(void **)(iVar7 + 0x38))(iVar7,local_2c);
            if (local_2c[0] & 0x1700)
            {
                CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Inst[%d] CmdQ Status Error\r\n\033[m", "HAL_SCL_UTI", __FUNCTION__, 0x354, piVar9[0xda]);
                ((int (*)())*(void **)(iVar7 + 0x34))(iVar7);
            }
            CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Inst[%d] CmdQ is Busy, Retry [%ld]\r\n\033[m", "HAL_SCL_UTI", __FUNCTION__, 0x357, piVar9[0xda], 0);
        }
        if (puVar8 != NULL)
        {
            uVar11 = ((int (*)())*(void **)(iVar7 + 0x1c))(iVar7,puVar8,(u16)*puVar6);
            if (uVar11 < *puVar6)
                CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Inst[%d] InquireTbl CmdQ Write Multi Fail! Ret [%ld] Cnt [%ld]\r\n\033[m", "HAL_SCL_UTI", __FUNCTION__, 0x35f, piVar9[0xda], uVar11, *puVar6);
        }
        if (pvVar4 != NULL)
        {
            puVar6 = gpu32DefaultWdrTblCnt;
            if (pvCtxIn != NULL)
                puVar6 = (unsigned long *)((int)pvCtxIn + 0x20);
            if (*puVar6 == 0)
                return;
            uVar11 = ((int (*)())*(void **)(iVar7 + 0x1c))(iVar7,pvVar4,*puVar6 & 0xffff);
            if (*puVar6 <= uVar11)
                return;
            CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Inst[%d] SramTbl CmdQ Write Multi Fail! Ret [%ld] Cnt [%ld]\r\n\033[m", "HAL_SCL_UTI", __FUNCTION__, 0x36c, piVar9[0xda], uVar11, *puVar6);
            return;
        }
        return;
    }
    if (gbDbgMessageLv[7] & 0x8)
    {
        puVar2 = (gbDbgMessageLv[6] != 0) ? "\0014[%s] [%s @ %d] Use RIU\n" : "\0017[%s] [%s @ %d] Use RIU\n";
        CamOsPrintf(puVar2,"HAL_SCL_UTI","_HalUtilityFilpRIURegFire",0x2fc);
    }
    if (pvCtxIn != NULL)
    {
        puVar8 = *(u32 **)((int)pvCtxIn + 0xc);
        if (*(u32 **)((int)pvCtxIn + 4) != NULL)
        {
            puVar10 = *(u32 **)((int)pvCtxIn + 4);
            puVar6 = (unsigned long *)((int)pvCtxIn + 0x18);
            goto LAB_0002071e;
        }
        if (puVar8 == NULL)
            return;
    }
    else
    {
        puVar8 = gpvDefaultWdrTblBuffer;
        puVar10 = gpvDefaultInquireBuffer;
        puVar6 = gpu32DefaultTblCnt;
        if (gpvDefaultInquireBuffer == NULL)
        {
            puVar6 = gpu32DefaultWdrTblCnt;
            if (gpvDefaultWdrTblBuffer != NULL)
                goto LAB_0002073c;
            return;
        }
    LAB_0002071e:
        for (uVar11 = 0; uVar11 < *puVar6; uVar11 = uVar11 + 1)
        {
            puVar5 = (u16 *)(*puVar10 * 2 + -0x3000000);
            *puVar5 = *puVar5 & ~*(u16 *)((int)puVar10 + 6) | *(u16 *)((int)puVar10 + 6) & (u16)puVar10[1];
            if (gbDbgMessageLv[7] & 0x8)
            {
                puVar2 = (gbDbgMessageLv[6] == 0) ? "\0017[%s] Addr [0x%04lx][0x%02lx] Val [0x%04x] Mask [0x%04x]\n" : "\0014[%s] Addr [0x%04lx][0x%02lx] Val [0x%04x] Mask [0x%04x]\n";
                CamOsPrintf(puVar2,"HAL_SCL_UTI",*puVar10 >> 8,(*puVar10 & 0xff) >> 1,(u16)puVar10[1], *(u16 *)((int)puVar10 + 6));
            }
            puVar10 = puVar10 + 2;
        }
        if (puVar8 == NULL)
            return;
        puVar6 = gpu32DefaultWdrTblCnt;
        if (pvCtxIn == NULL)
            goto LAB_0002073c;
    }
    puVar6 = (unsigned long *)((int)pvCtxIn + 0x20);
LAB_0002073c:
    for (uVar11 = 0; uVar11 < *puVar6; uVar11 = uVar11 + 1)
    {
        puVar5 = (u16 *)(*puVar8 * 2 + -0x3000000);
        *puVar5 = *puVar5 & ~*(u16 *)((int)puVar8 + 6) | *(u16 *)((int)puVar8 + 6) & (u16)puVar8[1];
        if (gbDbgMessageLv[7] & 0x8)
        {
            puVar2 = "\0017[%s] WDR Addr [0x%04lx][0x%02lx] Val [0x%04x] Mask [0x%04x]\n";
            if (gbDbgMessageLv[6] != 0)
                puVar2 = "\0014[%s] WDR Addr [0x%04lx][0x%02lx] Val [0x%04x] Mask [0x%04x]\n";
            CamOsPrintf(puVar2,"HAL_SCL_UTI",*puVar8 >> 8,(*puVar8 & 0xff) >> 1,(u16)puVar8[1], *(u16 *)((int)puVar8 + 6));
        }
        puVar8 = puVar8 + 2;
    }
}

short unsigned int HalUtilityR2BYTEDirect(long unsigned int u32Reg)
{
    short unsigned int u16RetVal;

    u16RetVal = RIU_READ_2BYTE(u32Reg);

    return u16RetVal;
}

short unsigned int HalUtilityR2BYTEMaskDirect(long unsigned int u32Reg, short unsigned int u16Mask)
{
    short unsigned int u16RetVal;

    u16RetVal = RIU_READ_2BYTE(u32Reg) & u16Mask;

    return u16RetVal;
}

long unsigned int HalUtilityR4BYTEDirect(long unsigned int u32Reg)
{
    unsigned int u32RetVal;

    u32RetVal = RIU_READ_2BYTE(u32Reg) | (RIU_READ_2BYTE(u32Reg + 2) << 16);

    return u32RetVal;
}

short unsigned int HalUtilityR2BYTERegBuf(long unsigned int u32Reg, void *pvCtxIn)
{
    u16 uVar1;
    unsigned long uVar2;
    void *pvVar3;

    pvVar3 = gpvDefaultRegBuffer;
    if (pvCtxIn != NULL)
    {
        pvVar3 = *(void **)pvCtxIn;
    }
    if (pvVar3 == NULL)
    {
        uVar1 = 0;
    }
    else
    {
        uVar2 = _HalUtilitySwitchBankToType(u32Reg & 0xffff00);
        if (uVar2 < 0xb)
        {
            uVar1 = *(u16 *)((int)pvVar3 + uVar2 * 0x200 + (u32Reg & 0xff) * 2);
        }
        else
        {
            CamOsPrintf("\0014\x1b[1;31m[%s] [%s @ %d] Type [%ld] Wrong\n\x1b[m","HAL_SCL_UTI","_HalUtilityReadRegBuffer",0x1a6,uVar2);
            uVar1 = 0;
        }
    }
    return uVar1;
}

void HalUtilityWBYTEMSKRegBuf(long unsigned int u32Reg, unsigned char u8Val, unsigned char u8Mask, void *pCtx)
{
    HalUtilityInquire_t stInq;

    _HalUtilityFillCmdqStruct(&stInq,u32Reg,(u16)u8Val,(u16)u8Mask,pCtx);
    _HalUtilityWrite1ByteRegBuffer(&stInq);
}

void HalUtilityWBYTEMSKInquireBuf(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx)
{
    HalUtilityInquire_t stInq;

    _HalUtilityFillCmdqStruct(&stInq, u32Reg, u16Val, u16Mask, (HalSclHandlerConfig_t *)pCtx);

    if (_HalUtilityWrite1ByteRegBuffer(&stInq))
    {
        _HalUtilityWrite2ByteInquireBuffer(&stInq);
    }
    else
    {
        _HalUtilityWrite2ByteInquireBufferWithoutRegBuf(&stInq);
    }
}

void HalUtilityWBYTEMSKDirect(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx)
{
    HalUtilityWBYTEMSKRegBuf(u32Reg, (unsigned char)u16Val, (unsigned char)u16Mask, pCtx);
    RIU_BYTE(u32Reg) = (RIU_BYTE(u32Reg) & ~u16Mask) | (u16Val & u16Mask);
}

void HalUtilityWBYTEMSK(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn)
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

void HalUtilityW2BYTEMSKRegBuf(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx)
{
    HalUtilityInquire_t stInq;

    _HalUtilityFillCmdqStruct(&stInq,u32Reg,u16Val,u16Mask,pCtx);
    _HalUtilityWrite2ByteRegBuffer(&stInq);
}

void HalUtilityW2BYTEInqireBuf(long unsigned int u32Reg, short unsigned int u16Val, void *pvCtxIn)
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

void HalUtilityW2BYTEDirect(long unsigned int u32Reg, short unsigned int u16Val, void *pCtx)
{
    HalUtilityW2BYTEMSKRegBuf(u32Reg, u16Val, 0xFFFF, pCtx);
    RIU_WRITE_2BYTE(u32Reg) = u16Val;
}

void HalUtilityW2BYTE(long unsigned int u32Reg, short unsigned int u16Val, void *pvCtxIn)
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

void HalUtilityW2BYTEMSKInquireBuf(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx)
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

void HalUtilityW2BYTEMSKDirect(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx)
{
    HalUtilityW2BYTEMSKRegBuf(u32Reg, u16Val, u16Mask, pCtx);
    RIU_WRITE_2BYTE(u32Reg) = (RIU_READ_2BYTE(u32Reg) & ~u16Mask) | (u16Val & u16Mask);
}

void HalUtilityW2BYTEMSK(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn)
{
    DrvSclOsAccessRegType_e DVar1;

    DVar1 = DrvSclOsGetAccessRegMode();
    if (DVar1 == E_DRV_SCLOS_AccessReg_CMDQ)
    {
        HalUtilityW2BYTEMSKInquireBuf(u32Reg,u16Val,u16Mask,pvCtxIn);
        return;
    }
    HalUtilityW2BYTEMSKDirect(u32Reg,u16Val,u16Mask,pvCtxIn);
}

void HalUtilityW2BYTEMSKDirectAndNoshadow(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask)
{
    u16 *puVar1;

    puVar1 = (u16 *)(u32Reg * 2 + -0x3000000);
    *puVar1 = u16Mask & u16Val | *puVar1 & ~u16Mask;
}

void HalUtilityW2BYTEMSKDirectCmdq(void *pvCtxIn, long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask)
{
    void *pvVar1;
    unsigned long *puVar2;
    u32 uVar4;
    u16 *puVar5;

    puVar2 = gpu32DefaultDirectCmdqCnt;
    pvVar1 = gpvDefaultDirectCmdqBuffer;
    if (DrvSclOsGetAccessRegMode() == E_DRV_SCLOS_AccessReg_CMDQ)
    {
        uVar4 = *puVar2;
        if (uVar4 >= 0x32)
        {
            CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Cnt [%ld] over max [%d] \n\033[m", "HAL_SCL_UTI", __FUNCTION__, 0x432, uVar4, 0x32);
        }
        else
        {
            *(unsigned long *)((int)pvVar1 + uVar4 * 8) = u32Reg;
            *(u16 *)((int)pvVar1 + uVar4 * 8 + 6) = u16Mask;
            *(u16 *)((int)pvVar1 + uVar4 * 8 + 4) = u16Val;
            *puVar2 = *puVar2 + 1;
        }
    }
    else
    {
        puVar5 = (u16 *)(u32Reg * 2 + -0x3000000);
        *puVar5 = u16Mask & u16Val | *puVar5 & ~u16Mask;
    }
}

void HalUtilityW2BYTEMSKDirectCmdqWrite(void *pvCtxIn)
{
    unsigned long *puVar1;
    u8 *puVar2;
    int iVar3;
    u16 *puVar4;
    u32 *puVar5;
    int iVar6;
    int *piVar7;
    u32 *puVar8;
    u32 uVar9;
    u32 local_2c;

    puVar1 = gpu32DefaultDirectCmdqCnt;
    puVar5 = gpvDefaultDirectCmdqBuffer;
    local_2c = 0;
    if (pvCtxIn == NULL)
    {
        iVar6 = 0;
        piVar7 = NULL;
    }
    else
    {
        piVar7 = *(int **)((int)pvCtxIn + 0x10);
        iVar6 = *piVar7;
    }
    if ((gpvDefaultDirectCmdqBuffer != NULL) && (*gpu32DefaultDirectCmdqCnt != 0))
    {
        if (iVar6 != 0 && *(int *)(iVar6 + 0x1c) != 0)
        {
            if ((gbDbgMessageLv[7] & 8) != 0)
            {
                puVar2 = (gbDbgMessageLv[6] != 0) ? "\0014[%s] [%s @ %d] Direct Cmdq\n" : "\0017[%s] [%s @ %d] Direct Cmdq\n";
                CamOsPrintf(puVar2,"HAL_SCL_UTI",__FUNCTION__,0x45c);
            }
            puVar8 = puVar5;
            for (uVar9 = 0; uVar9 < *puVar1; uVar9 = uVar9 + 1)
            {
                if (gbDbgMessageLv[7] & 0x8)
                {
                    puVar2 = (gbDbgMessageLv[6] != 0) ? "\0014[%s] Addr [0x%04lx][0x%02lx] Val [0x%04x] Mask [0x%04x]\n" : "\0017[%s] Addr [0x%04lx][0x%02lx] Val [0x%04x] Mask [0x%04x]\n";
                    CamOsPrintf(puVar2,"HAL_SCL_UTI",(*puVar8 & 0xffffff) >> 8,(*puVar8 & 0xff) >> 1, (u16)puVar8[1],*(u16 *)((int)puVar8 + 6));
                }
                puVar8 = puVar8 + 2;
            }
            while (iVar3 = ((int (*)())*(void **)(iVar6 + 0xc))(iVar6,*puVar1 + 10), iVar3 == 0)
            {
                ((int (*)())*(void **)(iVar6 + 0x38))(iVar6,&local_2c);
                if (local_2c & 0x1700)
                {
                    CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Inst[%d] CmdQ Status Error\r\n\033[m", "HAL_SCL_UTI", __FUNCTION__, 0x473, piVar7[0xda]);
                    ((int (*)())*(void **)(iVar6 + 0x34))(iVar6);
                }
                CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Inst[%d] CmdQ is Busy, Retry [%ld]\r\n\033[m", "HAL_SCL_UTI", __FUNCTION__, 0x477, piVar7[0xda], 0);
            }
            uVar9 = ((int (*)())*(void **)(iVar6 + 0x1c))(iVar6,puVar5,(u16)*puVar1);
            if (uVar9 < *puVar1)
                CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Inst[%d] DirectCmdqTbl CmdQ Write Multi Fail, Ret [%ld] Cnt [%ld]\r\n\033[m", "HAL_SCL_UTI", __FUNCTION__, 0x47f, piVar7[0xda], uVar9, *puVar1);
        }
        else
        {
            if ((gbDbgMessageLv[7] & 8) != 0)
            {
                puVar2 = (gbDbgMessageLv[6] != 0) ? "\0014[%s] [%s @ %d] Use RIU\n" : "\0017[%s] [%s @ %d] Use RIU\n";
                CamOsPrintf(puVar2,"HAL_SCL_UTI",__FUNCTION__,0x484);
            }
            for (uVar9 = 0; uVar9 < *puVar1; uVar9 = uVar9 + 1)
            {
                if (gbDbgMessageLv[7] & 0x8)
                {
                    puVar2 = "\0017[%s] Addr [0x%04lx][0x%02lx] Val [0x%04x] Mask [0x%04x]\n";
                    if (gbDbgMessageLv[6] != 0)
                        puVar2 = "\0014[%s] Addr [0x%04lx][0x%02lx] Val [0x%04x] Mask [0x%04x]\n";
                    CamOsPrintf(puVar2,"HAL_SCL_UTI",(*puVar5 & 0xffffff) >> 8,(*puVar5 & 0xff) >> 1, (u16)puVar5[1],*(u16 *)((int)puVar5 + 6));
                }
                puVar4 = (u16 *)(*puVar5 * 2 + -0x3000000);
                *puVar4 = *puVar4 & ~*(u16 *)((int)puVar5 + 6) | *(u16 *)((int)puVar5 + 6) & (u16)puVar5[1];
                puVar5 = puVar5 + 2;
            }
        }
        *puVar1 = 0;
    }
}

void HalUtilityW2BYTETableBuf(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn)
{
    u16 *puVar1;
    u32 uVar2;
    unsigned long *puVar3;
    void *pvVar4;

    if (pvCtxIn == NULL)
    {
        puVar3 = gpu32DefaultWdrTblCnt;
        pvVar4 = gpvDefaultWdrTblBuffer;
        if (gpvDefaultWdrTblBuffer != NULL)
            goto LAB_00020d1e;
    }
    else if (*(void **)((int)pvCtxIn + 0xc) != NULL)
    {
        puVar3 = (unsigned long *)((int)pvCtxIn + 0x20);
        pvVar4 = *(void **)((int)pvCtxIn + 0xc);
    LAB_00020d1e:
        uVar2 = *puVar3;
        if (uVar2 >= 0x101)
        {
            CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] SramTblBuf Full\n\033[m", "HAL_SCL_UTI", "_HalUtilityWrite2ByteTblBuffer", 0x28a);
            return;
        }
        *(unsigned long *)((int)pvVar4 + uVar2 * 8) = u32Reg & 0xfffffe;
        *(u16 *)((int)pvVar4 + uVar2 * 8 + 4) = u16Val;
        *(u16 *)((int)pvVar4 + uVar2 * 8 + 6) = 0xffff;
        *puVar3 = *puVar3 + 1;
        return;
    }
    puVar1 = (u16 *)(u32Reg * 2 + -0x3000000);
    *puVar1 = u16Mask & u16Val | *puVar1 & ~u16Mask;
}

void HalUtilityW2BYTETbl(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn)
{
    DrvSclOsAccessRegType_e DVar1;

    DVar1 = DrvSclOsGetAccessRegMode();
    if (DVar1 == E_DRV_SCLOS_AccessReg_CMDQ)
    {
        HalUtilityW2BYTETableBuf(u32Reg,u16Val,u16Mask,pvCtxIn);
        return;
    }
    HalUtilityW2BYTEMSKDirect(u32Reg,u16Val,u16Mask,pvCtxIn);
}

void HalUtilityW4BYTEInquireBuf(long unsigned int u32Reg, long unsigned int u32Val, void *pCtx)
{
    u16 uVar1;
    u16 u16Val;
    HalUtilityInquire_t stInq;

    _HalUtilityFillCmdqStruct(&stInq,u32Reg,u32Val,0xffff,pCtx);
    uVar1 = _HalUtilityWrite2ByteRegBuffer(&stInq);
    u16Val = (u16)(u32Val >> 0x10);
    if (uVar1 == 0)
    {
        _HalUtilityWrite2ByteInquireBufferWithoutRegBuf(&stInq);
        _HalUtilityFillCmdqStruct(&stInq,u32Reg + 2,u16Val,0xffff,pCtx);
        _HalUtilityWrite2ByteInquireBufferWithoutRegBuf(&stInq);
    }
    else
    {
        _HalUtilityWrite2ByteInquireBuffer(&stInq);
        _HalUtilityFillCmdqStruct(&stInq,u32Reg + 2,u16Val,0xffff,pCtx);
        _HalUtilityWrite2ByteRegBuffer(&stInq);
        _HalUtilityWrite2ByteInquireBuffer(&stInq);
    }
}

void HalUtilityW4BYTEDirect(long unsigned int u32Reg, long unsigned int u32Val, void *pCtx)
{
    HalUtilityW2BYTEMSKRegBuf(u32Reg, (short unsigned int)(u32Val & 0xFFFF), 0xFFFF, pCtx);
    HalUtilityW2BYTEMSKRegBuf(u32Reg, (short unsigned int)(u32Val >> 16), 0xFFFF, pCtx);
    RIU_WRITE_2BYTE(u32Reg)     = (short unsigned int)(u32Val & 0xFFFF);
    RIU_WRITE_2BYTE(u32Reg + 2) = (short unsigned int)(u32Val >> 16);
}

void HalUtilityW4BYTE(long unsigned int u32Reg, long unsigned int u32Val, void *pvCtxIn)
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

unsigned char HalUtilityAddPollCmd(void *pvCtxIn, unsigned long u32Reg, unsigned short u16Msk)
{
    HalSclHandlerConfig_t *pstCtx = pvCtxIn;
    void *pvCmdq = NULL;
    unsigned int (*pfnPoll)(void *, unsigned long, unsigned short, unsigned short, unsigned int) = NULL;
    int s32Cnt = 201;

    if (pstCtx)
        pvCmdq = *(void **)pstCtx->pvSclMhalCtx;
    if (pvCmdq)
        pfnPoll = *(void **)((int)pvCmdq + 0x28);
    if (pfnPoll)
    {
        if (pfnPoll(pvCmdq, 0x12183e, 8, 8, 1))
            CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] CmdqPollRegBits Fail\r\n\033[m", "HAL_SCL_UTI", "_HalUtilityPollWait", 1282);
        return 0;
    }
    while (!(*(volatile u16 *)0xFD24307C & 8))
    {
        if (--s32Cnt == 0)
        {
            CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Wait vsync Time Out\n\033[m", "HAL_SCL_UTI", "HalUtilityAddPollCmd", 1303);
            break;
        }
        DrvSclOsDelayTask(1);
    }
    return 0;
}

unsigned char HalUtilityAddWaitCmd(void *pvCtxIn)
{
    u16 uVar1;
    u8 *puVar2;
    char *pcVar3;
    u32 uVar4;
    int *piVar5;
    int iVar6;

    if (pvCtxIn != NULL)
    {
        piVar5 = *(int **)((int)pvCtxIn + 0x10);
        iVar6 = *piVar5;
        if (iVar6 == 0)
        {
            if (piVar5 == NULL)
                goto LAB_00020ee0;
        LAB_00020eca:
            if (piVar5[0xdc] != 0)
            {
                if (piVar5[0xdc] == 1)
                {
                    uVar1 = HalSclIrqGetM2MCmdqIrqCheckFrmEndBit (*(unsigned long *)(*(int *)((int)pvCtxIn + 0x14) + 0x428));
                    goto LAB_00020edc;
                }
                piVar5 = NULL;
            }
            else
            {
                uVar1 = HalSclIrqGetRtCmdqIrqCheckFrmEndBit (*(unsigned long *)(*(int *)((int)pvCtxIn + 0x14) + 0x428));
            LAB_00020edc:
                piVar5 = (int *)(u32)uVar1;
            }
            if (iVar6 == 0)
                goto LAB_00020ee0;
        }
        else
        {
            if (*(void **)(iVar6 + 0x2c) != NULL)
            {
                iVar6 = ((int (*)())*(void **)(iVar6 + 0x2c))(iVar6, (piVar5 != NULL && piVar5[0xdc] == 1) ? 23 : 24);
                if (iVar6 == 0)
                    return 0;
                piVar5 = (int *)piVar5[0xda];
                pcVar3 = __FUNCTION__;
                puVar2 = "\0014\033[1;31m[%s] [%s @ %d] Inst[%d] CmdqAddWaitEventCmd Fail\n\033[m";
                uVar4 = 0x534;
                CamOsPrintf(puVar2,"HAL_SCL_UTI",pcVar3,uVar4,piVar5);
                return 0;
            }
            if (piVar5 != NULL)
                goto LAB_00020eca;
        }
        if (*(int *)(iVar6 + 0x28) != 0)
        {
            iVar6 = ((int (*)())*(void **)(iVar6 + 0x58))(iVar6,0x12183e,piVar5,piVar5,1,100000);
            if (iVar6 != 0)
            {
                pcVar3 = "_HalUtilityPollWait";
                uVar4 = 0x4fa;
                puVar2 = "\0014\033[1;31m[%s] [%s @ %d] CmdqPollRegBits_ByTime [%lu] Fail\r\n\033[m";
                piVar5 = (int *)0x186a0;
                CamOsPrintf(puVar2,"HAL_SCL_UTI",pcVar3,uVar4,piVar5);
                return 0;
            }
            return 0;
        }
    }
    else
        piVar5 = NULL;
LAB_00020ee0:
    iVar6 = 0xc9;
    while ( true )
    {
        if (((u32)piVar5 & (u32)(*(volatile u16 *)0xFD24307C)) != 0)
            return 0;
        iVar6 = iVar6 + -1;
        if (iVar6 == 0)
            break;
        DrvSclOsDelayTask(10);
    }
    pcVar3 = __FUNCTION__;
    uVar4 = 0x54a;
    puVar2 = "\0014\033[1;31m[%s] [%s @ %d] Wait Int[0x%x] Time Out\n\033[m";
    CamOsPrintf(puVar2,"HAL_SCL_UTI",pcVar3,uVar4,piVar5);
    return 0;
}

unsigned char HalUtilityAddDelayCmd(void *pvCtxIn, short unsigned int u16PollingTime)
{
    return FALSE;
}

unsigned char HalUtilitySetDefaultWdrTblBuffer(void *pvDefaultRegBuffer, long unsigned int *pu32DefaultTblCnt)
{
    if (pvDefaultRegBuffer != NULL)
    {
        gpvDefaultWdrTblBuffer = pvDefaultRegBuffer;
        gpu32DefaultWdrTblCnt = pu32DefaultTblCnt;
        return pvDefaultRegBuffer != NULL;
    }
    return pvDefaultRegBuffer != NULL;
}

unsigned char HalUtilitySetDefaultDirectCmdqBuffer(void *pvDefaultBuffer, long unsigned int *pu32DefaultCnt)
{
    unsigned char bRet = FALSE;

    if (pvDefaultBuffer)
    {
        gpvDefaultDirectCmdqBuffer = pvDefaultBuffer;
        gpu32DefaultDirectCmdqCnt  = pu32DefaultCnt;
        bRet                       = TRUE;
        return bRet;
    }
    return bRet;
}

unsigned char HalUtilitySetDefaultBuffer(void *pvDefaultRegBuffer, void *pvDefaultInquireBuffer, long unsigned int *pu32DefaultTblCnt)
{
    if ((pvDefaultRegBuffer != NULL) && (gpvDefaultRegBuffer = pvDefaultRegBuffer, pvDefaultInquireBuffer != NULL))
    {
        gpvDefaultInquireBuffer = pvDefaultInquireBuffer;
        gpu32DefaultTblCnt = pu32DefaultTblCnt;
        return 1;
    }
    return 0;
}

unsigned char HalUtilityInit(long int s32Mutex)
{
    UTILITY_RIU_BASE_Vir = UTILITY_RIU_BASE;
    if (_UTILITY_Mutex != -1)
    {
        HAL_UTI_DBG(HAL_UTI_DBG_LV_INIT, 1457, "Already Init\n");
        return TRUE;
    }
    if (DrvSclOsInit() == FALSE)
    {
        HAL_UTI_ERR(1463, "DrvSclOsInit Fail\n");
        return FALSE;
    }
    _UTILITY_Mutex = s32Mutex;
    HalUtilitySetDefaultBuffer(gpvDefaultRegBuffer, gpvDefaultInquireBuffer, gpu32DefaultTblCnt);
    HalUtilitySetDefaultDirectCmdqBuffer(gpvDefaultDirectCmdqBuffer, gpu32DefaultDirectCmdqCnt);
    HalUtilitySetDefaultWdrTblBuffer(gpvDefaultWdrTblBuffer, gpu32DefaultWdrTblCnt);
    if (gpvDefaultRegBuffer == NULL || gpvDefaultInquireBuffer == NULL)
    {
        HAL_UTI_ERR(1475, "Allocate Buf Fail-1\n");
        return FALSE;
    }
    if (gpvDefaultDirectCmdqBuffer == NULL)
    {
        gpvDefaultDirectCmdqBuffer = DrvSclOsMemalloc(UTILITY_DIRECT_CMDQ_CNT_MAX * sizeof(HalUtilityCmdReg_t), 0xD0);
        gu32DefaultDirectCmdqCnt   = 0;
        gpu32DefaultDirectCmdqCnt  = &gu32DefaultDirectCmdqCnt;
    }
    _HalUtilityInitRegBuffer();
    return TRUE;
}

unsigned char HalUtilityDeInit(void)
{
    _HalUtilityDeInitRegBuffer();
    if (gpvDefaultDirectCmdqBuffer)
        DrvSclOsMemFree(gpvDefaultDirectCmdqBuffer);
    gpvDefaultDirectCmdqBuffer = NULL;
    gu32DefaultDirectCmdqCnt   = 0;
    gpu32DefaultDirectCmdqCnt  = NULL;
    if (_UTILITY_Mutex != -1)
        _UTILITY_Mutex = -1;
    return TRUE;
}
