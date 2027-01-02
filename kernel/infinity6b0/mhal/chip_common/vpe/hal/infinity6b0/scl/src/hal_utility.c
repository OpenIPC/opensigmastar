#include "../../../../../../include/common/mhal_common.h"
#include "../../../../../../include/common/mhal_cmdq.h"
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

#define RIU_READ_2BYTE(u32Reg)  (*(volatile short unsigned int *)(0xFD000000 + ((u32Reg) << 1)))
#define RIU_WRITE_2BYTE(u32Reg) (*(volatile short unsigned int *)(0xFD000000 + ((u32Reg) << 1)))
#define RIU_BYTE(u32Reg)        (*(volatile unsigned char *)(0xFD000000 + ((u32Reg) << 1) - ((u32Reg) & 1)))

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

#define HAL_UTI_LOG(lv, fmt, args...)                                                                        \
    do                                                                                                       \
    {                                                                                                        \
        if (gbDbgMessageLv[7] & (lv))                                                                        \
            CamOsPrintf(gbDbgMessageLv[6] ? KERN_WARNING "[SCLUTILITY]" fmt : KERN_DEBUG "[SCLUTILITY]" fmt, \
                        ##args);                                                                             \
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

long unsigned int _HalUtilitySwitchBankDefaultToType(long unsigned int u32Bank);
inline long unsigned int _HalUtilitySwitchDefaultTypeToBank(EN_REG_CONFIG_TYPE enType);
inline long unsigned int _HalUtilitySwitchBankToType(long unsigned int u32Bank);
inline long unsigned int _HalUtilitySwitchTypeToBank(long unsigned int enType);
void *_HalUtilityGetRegBuffer(HalSclHandlerConfig_t *pCtx);
void *_HalUtilityGetInquireBuffer(HalSclHandlerConfig_t *pCtx);
inline void *_HalUtilityGetInquireTblCnt(HalSclHandlerConfig_t *pCtx);
inline void *_HalUtilityGetSRAMTblCnt(HalSclHandlerConfig_t *pCtx, HalSclCtxCMDBufType_e enType);
inline void *_HalUtilityGetSRAMTblBuffer(HalSclHandlerConfig_t *pCtx, HalSclCtxCMDBufType_e enType);
void _HalUtilityReadBufferToDebug(EN_REG_CONFIG_TYPE enType, HalSclHandlerConfig_t *pCtx);
void _HalUtilityReadBankCpyToBuffer(EN_REG_CONFIG_TYPE enType);
void _HalUtilityReadBufferCpyToBank(EN_REG_CONFIG_TYPE enType);
void _HalUtilityDeInitRegBuffer(void);
void _HalUtilityInitRegBuffer(void);
inline long unsigned int _HalUtilityGetMax(void);
void _HalUtilityFillCmdqStruct(HalUtilityInquire_t *pstInq, long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, HalSclHandlerConfig_t *pCtx);
unsigned char _HalUtilitySetCmdqBufferIdx(short unsigned int u16Val, long unsigned int u32Reg, EN_REG_CONFIG_TYPE enType, long unsigned int u32TypeMax, void *pvRegBuffer);
unsigned char _HalUtilityGetCmdqBufferIdx(short unsigned int *u16Val, long unsigned int u32Reg, EN_REG_CONFIG_TYPE enType, long unsigned int u32TypeMax, void *pvRegBuffer);
short unsigned int _HalUtilityWrite2ByteRegBuffer(HalUtilityInquire_t *pstInq);
short unsigned int _HalUtilityReadRegBuffer(long unsigned int u32Reg, EN_REG_CONFIG_TYPE enType, long unsigned int u32TypeMax, void *pvRegBuffer);
short unsigned int _HalUtilityWrite2ByteInquireBuffer(HalUtilityInquire_t *pstInq);
short unsigned int _HalUtilityWrite2ByteInquireBufferWithoutRegBuf(HalUtilityInquire_t *pstInq);
short unsigned int _HalUtilityWrite2ByteTblBuffer(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, HalSclHandlerConfig_t *pCtx);
unsigned char _HalUtilityWriteByteRegBuffer(HalUtilityInquire_t *pstInq);
void HalUtilityDumpRegBufAll(long unsigned int u32RegAddr, void *pCtx);
long unsigned int HalUtilityR4BYTEDirect(long unsigned int u32Reg);
inline short unsigned int HalUtilityR2BYTEDirect(long unsigned int u32Reg);
short unsigned int HalUtilityR2BYTEMaskDirect(long unsigned int u32Reg, short unsigned int u16Mask);
void _HalUtilityCreateSclInst(void *pvRegBuffer);
void HalUtilityCreateInst(HalUtilityIdType_e enId, void *pvRegBuffer);
void HalUtilityDumpInquireBuf(void *pCtxin);
void HalUtilityFilpRIURegFire(void *pCtxin);
void HalUtilityFilpRegFire(void *pCtxin);
short unsigned int HalUtilityR2BYTE(long unsigned int u32Reg, void *pCtxin);
void HalUtilityW2BYTECmdq(long unsigned int u32Reg, short unsigned int u16Val, void *pCtxin);
void HalUtilityW2BYTEDirect(long unsigned int u32Reg, short unsigned int u16Val, void *pCtx);
void HalUtilityW2BYTE(long unsigned int u32Reg, short unsigned int u16Val, void *pCtx);
void HalUtilityW4BYTECmdq(long unsigned int u32Reg, long unsigned int u32Val, void *pCtx);
void HalUtilityW4BYTEDirect(long unsigned int u32Reg, long unsigned int u32Val, void *pCtx);
void HalUtilityW4BYTE(long unsigned int u32Reg, long unsigned int u32Val, void *pCtx);
void HalUtilityW2BYTEMSKCmdq(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);
void HalUtilityW2BYTEMSKDirect(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);
void HalUtilityW2BYTEMSKDirectAndNoshadow(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);
void HalUtilityW2BYTEMSKDirectCmdqWrite(void *pCtxin);
unsigned char HalUtilityAddWaitCmd(void *pcmdqCtx);
unsigned char HalUtilityAddDelayCmd(void *pcmdqCtx, short unsigned int u16pollingTime);
unsigned char HalUtilityPollWait(void *pcmdqCtx, long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, long unsigned int u32PollTime);
void HalUtilityW2BYTEMSKDirectCmdq(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);
void _HalUtilityW2BYTETbl(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtxin);
void HalUtilityW2BYTETbl(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);
void HalUtilityW2BYTEMSK(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);
void HalUtilityW2BYTEMSKBuffer(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);
void HalUtilityWBYTEMSKCmdq(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);
void HalUtilityWBYTEMSKDirect(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);
void HalUtilityWBYTEMSK(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);
void HalUtilityWBYTEMSKBuffer(long unsigned int u32Reg, unsigned char u8Val, unsigned char u8Mask, void *pCtx);
unsigned char HalUtilitySetDefaultWdrTblBuffer(void *pvDefaultRegBuffer, long unsigned int *p32DefaultTblCnt);
unsigned char HalUtilitySetDefaultBuffer(void *pvDefaultRegBuffer, void *pvDefaultInquireBuffer, long unsigned int *p32DefaultTblCnt);
unsigned char HalUtilityDeInit(void);
unsigned char HalUtilityInit(long int s32Mutex);
static void _HalUtilityReadRegBufToDebug(EN_REG_CONFIG_TYPE enType, HalSclHandlerConfig_t *pCtx);
static void _HalUtilityFilpRIURegFire(void *pvCtxIn);

long unsigned int UTILITY_RIU_BASE;

long unsigned int gu32DirectCmdqCnt[1];

void *gpvDirectCmdqBuffer[1];

long unsigned int *gu32DefaultTblCnt;

long unsigned int *gp32DefaultWdrTblCnt;

long unsigned int UTILITY_RIU_BASE_Vir;

long int _UTILITY_Mutex = -1;

void *gpvDefaultWdrTblBuffer;

void *gpvDefaultRegBuffer;

void *gpvDefaultInquireBuffer;

long unsigned int _HalUtilitySwitchBankDefaultToType(long unsigned int u32Bank)
{
    if (u32Bank == 0x121400)
    {
        return 4;
    }
    if (u32Bank < 0x121401)
    {
        if (u32Bank == 0x121100)
        {
            return 1;
        }
        if (u32Bank < 0x121101)
        {
            if (u32Bank == 0x112000)
            {
                return 0xc;
            }
            if (u32Bank == 0x121000)
            {
                return 0;
            }
        }
        else
        {
            if (u32Bank == 0x121200)
            {
                return 2;
            }
            if (u32Bank == 0x121300)
            {
                return 3;
            }
        }
    }
    else
    {
        if (u32Bank == 0x121900)
        {
            return 8;
        }
        if (u32Bank < 0x121901)
        {
            if (u32Bank == 0x121500)
            {
                return 5;
            }
            if (u32Bank == 0x121800)
            {
                return 7;
            }
        }
        else
        {
            if (u32Bank == 0x122500)
            {
                return 10;
            }
            if (u32Bank == 0x122f00)
            {
                return 6;
            }
            if (u32Bank == 0x121a00)
            {
                return 9;
            }
        }
    }
    return 0xb;
}

inline long unsigned int _HalUtilitySwitchDefaultTypeToBank(EN_REG_CONFIG_TYPE enType)
{
    return _HalUtilitySwitchTypeToBank(enType);
}

inline long unsigned int _HalUtilitySwitchBankToType(long unsigned int u32Bank)
{
    unsigned long uVar1;

    uVar1 = _HalUtilitySwitchBankDefaultToType(u32Bank);
    return uVar1;
}

inline long unsigned int _HalUtilitySwitchTypeToBank(long unsigned int enType)
{
    switch (enType)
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

void *_HalUtilityGetRegBuffer(HalSclHandlerConfig_t *pCtx)
{
    if (pCtx != NULL)
    {
        return pCtx->pvValueIdxTbl;
    }
    return gpvDefaultRegBuffer;
}

void *_HalUtilityGetInquireBuffer(HalSclHandlerConfig_t *pCtx)
{
    void *pvRegBuffer;

    pvRegBuffer = pCtx ? pCtx->pvInquireTbl : gpvDefaultInquireBuffer;

    return pvRegBuffer;
}

inline void *_HalUtilityGetInquireTblCnt(HalSclHandlerConfig_t *pCtx)
{
    if (pCtx != NULL)
    {
        return &pCtx->u32TblCnt;
    }
    return gu32DefaultTblCnt;
}

inline void *_HalUtilityGetSRAMTblCnt(HalSclHandlerConfig_t *pCtx, HalSclCtxCMDBufType_e enType)
{
    if (pCtx != NULL)
    {
        return pCtx->u32SramTblCnt + enType;
    }
    return gp32DefaultWdrTblCnt;
}

inline void *_HalUtilityGetSRAMTblBuffer(HalSclHandlerConfig_t *pCtx, HalSclCtxCMDBufType_e enType)
{
    void *pvVar1;

    pvVar1 = NULL;
    if (pCtx != NULL)
    {
        pvVar1 = pCtx->pvSramTbl[enType];
    }
    return pvVar1;
}

void _HalUtilityReadBufferToDebug(EN_REG_CONFIG_TYPE enType, HalSclHandlerConfig_t *pCtx)
{
    void *pvVar1;
    void *pvVar2;
    int iVar3;
    int iVar4;

    pvVar1 = _HalUtilityGetRegBuffer(pCtx);
    if (pvVar1 != NULL)
    {
        CamOsPrintf("\0014\x1b[1;31menType:%d\n\x1b[m",enType);
        pvVar1 = (void *)((int)pvVar1 + enType * 0x200);
        pvVar2 = pvVar1;
        iVar3 = 0;
        do
        {
            iVar4 = iVar3 + 8;
            CamOsPrintf("\0014\x1b[1;31maddr:%2hx  %04hx %04hx %04hx %04hx %04hx %04hx %04hx %04hx\n\x1b[m",iVar3,*(u16 *)((int)pvVar1 + iVar3 * 4), *(u16 *)((int)pvVar2 + 4),*(u16 *)((int)pvVar2 + 8), *(u16 *)((int)pvVar2 + 0xc),*(u16 *)((int)pvVar2 + 0x10), *(u16 *)((int)pvVar2 + 0x14),*(u16 *)((int)pvVar2 + 0x18), *(u16 *)((int)pvVar2 + 0x1c));
            pvVar2 = (void *)((int)pvVar2 + 0x20);
            iVar3 = iVar4;
        } while (iVar4 != 0x80);
    }
}

void _HalUtilityReadBankCpyToBuffer(EN_REG_CONFIG_TYPE enType)
{
    long unsigned int u32Bank;
    void *pvBankaddr;

    if (gpvDefaultRegBuffer)
    {
        u32Bank = _HalUtilitySwitchTypeToBank(enType);
        pvBankaddr = (void *)(UTILITY_RIU_BASE_Vir + (u32Bank << 1));
        DrvSclOsObtainMutexIrq(_UTILITY_Mutex);
        DrvSclOsMemcpy(gpvDefaultRegBuffer + enType * 0x200, pvBankaddr, 0x200);
        DrvSclOsReleaseMutexIrq(_UTILITY_Mutex);
        HAL_UTI_LOG(HAL_UTI_DBG_LV_INIT, "%s(%d)::%d:%lx, @(%lx)\n", __FUNCTION__, 234, enType, u32Bank,
                    (long unsigned int)pvBankaddr);
    }
}

void _HalUtilityReadBufferCpyToBank(EN_REG_CONFIG_TYPE enType)
{
    long unsigned int u32Bank;
    void *pvBankaddr;

    if (gpvDefaultRegBuffer)
    {
        u32Bank = _HalUtilitySwitchTypeToBank(enType);
        pvBankaddr = (void *)(UTILITY_RIU_BASE_Vir + (u32Bank << 1));
        DrvSclOsObtainMutexIrq(_UTILITY_Mutex);
        DrvSclOsMemcpy(pvBankaddr, gpvDefaultRegBuffer + enType * 0x200, 0x200);
        DrvSclOsReleaseMutexIrq(_UTILITY_Mutex);
        HAL_UTI_LOG(HAL_UTI_DBG_LV_INIT, "%s(%d)::%d:%lx, @(%lx)\n", __FUNCTION__, 249, enType, u32Bank,
                    (long unsigned int)pvBankaddr);
    }
}

void _HalUtilityInitRegBuffer(void)
{
    EN_REG_CONFIG_TYPE enType;

    for (enType = 0; enType < UTILITY_REG_TYPE_NUM; enType++)
    {
        _HalUtilityReadBankCpyToBuffer(enType);
    }
}

inline long unsigned int _HalUtilityGetMax(void)
{
    return 0xb;
}

void _HalUtilityDeInitRegBuffer(void)
{
    EN_REG_CONFIG_TYPE enType;

    for (enType = 0; enType < UTILITY_REG_TYPE_NUM; enType++)
    {
        _HalUtilityReadBufferCpyToBank(enType);
    }
}

void _HalUtilityFillCmdqStruct(HalUtilityInquire_t *pstInq, long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, HalSclHandlerConfig_t *pCtx)
{
    EN_REG_CONFIG_TYPE EVar1;

    EVar1 = _HalUtilitySwitchBankDefaultToType(u32Reg & 0xffff00);
    pstInq->u32TypeMax = 0xb;
    (pstInq->stCmd).u32Addr = u32Reg;
    (pstInq->stCmd).u16Mask = u16Mask;
    (pstInq->stCmd).u16Data = u16Val;
    pstInq->enType = EVar1;
    pstInq->bSet = EVar1 < EN_REG_NUM_CONFIG;
    pstInq->pCtx = pCtx;
}

unsigned char _HalUtilitySetCmdqBufferIdx(short unsigned int u16Val, long unsigned int u32Reg, EN_REG_CONFIG_TYPE enType, long unsigned int u32TypeMax, void *pvRegBuffer)
{
    char *a0;
    int iVar1;

    if ((enType < u32TypeMax) && (pvRegBuffer != NULL))
    {
        iVar1 = enType * 0x200 + 2 + (u32Reg & 0xfe) * 2;
        *(short *)((int)pvRegBuffer + iVar1) = (short)(u16Val | 0x8000);
        if ((int)((u32)gbDbgMessageLv[7] << 0x1d) < 0)
        {
            if (gbDbgMessageLv[6] == 0)
            {
                a0 = "\0017[SCLUTILITY]CMDQ 2ByteReg:%lx pvBankaddr:%lx val:%hx\n";
            }
            else
            {
                a0 = "\0014[SCLUTILITY]CMDQ 2ByteReg:%lx pvBankaddr:%lx val:%hx\n";
            }
            CamOsPrintf(a0,u32Reg,(int)pvRegBuffer + iVar1,u16Val | 0x8000);
        }
        return 1;
    }
    return 0;
}

unsigned char _HalUtilityGetCmdqBufferIdx(short unsigned int *u16Val, long unsigned int u32Reg, EN_REG_CONFIG_TYPE enType, long unsigned int u32TypeMax, void *pvRegBuffer)
{
    u8 *puVar1;
    int iVar2;

    if ((enType < u32TypeMax) && (pvRegBuffer != NULL))
    {
        iVar2 = enType * 0x200 + 2 + (u32Reg & 0xfe) * 2;
        *u16Val = (u16)(((u32)*(u16 *)((int)pvRegBuffer + iVar2) << 0x11) >> 0x11);
        if ((int)((u32)gbDbgMessageLv[7] << 0x1d) < 0)
        {
            if (gbDbgMessageLv[6] == 0)
            {
                puVar1 = "\0017[SCLUTILITY]CMDQ 2ByteReg:%lx pvBankaddr:%lx val:%hx\n";
            }
            else
            {
                puVar1 = "\0014[SCLUTILITY]CMDQ 2ByteReg:%lx pvBankaddr:%lx val:%hx\n";
            }
            CamOsPrintf(puVar1,u32Reg,(int)pvRegBuffer + iVar2,*(u16 *)((int)pvRegBuffer + iVar2));
        }
        if (*(short *)((int)pvRegBuffer + iVar2) < 0)
        {
            if ((gbDbgMessageLv[7] & 2) == 0)
            {
                return gbDbgMessageLv[7] & 2;
            }
            if (gbDbgMessageLv[6] != 0)
            {
                CamOsPrintf("\0014[SCLUTILITY]CMDQ 2ByteReg:%lx val:%hx already exist CMDQ\n",u32Reg,*u16Val);
                return 0;
            }
            CamOsPrintf("\0017[SCLUTILITY]CMDQ 2ByteReg:%lx val:%hx already exist CMDQ\n",u32Reg,*u16Val);
            return 0;
        }
        if ((int)((u32)gbDbgMessageLv[7] << 0x1e) < 0)
        {
            if (gbDbgMessageLv[6] == 0)
            {
                puVar1 = "\0017[SCLUTILITY]CMDQ 2ByteReg:%lx val:%hx not ready exist CMDQ\n";
            }
            else
            {
                puVar1 = "\0014[SCLUTILITY]CMDQ 2ByteReg:%lx val:%hx not ready exist CMDQ\n";
            }
            CamOsPrintf(puVar1,u32Reg,*u16Val);
        }
    }
    return 1;
}

short unsigned int _HalUtilityWrite2ByteRegBuffer(HalUtilityInquire_t *pstInq)
{
    unsigned short u16Addr;
    unsigned short *pvBankaddr;
    void *pvRegBuffer;

    u16Addr     = (unsigned short)((pstInq->stCmd.u32Addr & 0xFF) * 2);
    pvRegBuffer = _HalUtilityGetRegBuffer(pstInq->pCtx);
    if (pstInq->bSet && pvRegBuffer)
    {
        pvBankaddr = (unsigned short *)((long unsigned int)pvRegBuffer + pstInq->enType * 0x200 + u16Addr);
        if (gbDbgMessageLv[7] & 2)
            CamOsPrintf(gbDbgMessageLv[6] ? "\0014[SCLUTILITY]2ByteReg:%lx val:%hx mask:%hx pvBankaddr:%lx val:%hx\n" : "\0017[SCLUTILITY]2ByteReg:%lx val:%hx mask:%hx pvBankaddr:%lx val:%hx\n", pstInq->stCmd.u32Addr, pstInq->stCmd.u16Data, pstInq->stCmd.u16Mask, (long unsigned int)pvBankaddr, *pvBankaddr);
        if (pstInq->stCmd.u16Mask == 0xFFFF)
            *pvBankaddr = pstInq->stCmd.u16Data;
        else
            *pvBankaddr = (*pvBankaddr & ~pstInq->stCmd.u16Mask) | (pstInq->stCmd.u16Data & pstInq->stCmd.u16Mask);
        pstInq->stCmd.u16Data = *pvBankaddr;
        return 1;
    }
    CamOsPrintf("\0017[SCLUTILITY]gpvRegBuffer:%lx \n", (long unsigned int)pvRegBuffer);
    CamOsPrintf("\0017[SCLUTILITY]enType %d Over 2ByteReg:%lx val:%hx mask:%hx max:%lu\n", pstInq->enType, pstInq->stCmd.u32Addr, pstInq->stCmd.u16Data, pstInq->stCmd.u16Mask, pstInq->u32TypeMax);
    return 0;
}

short unsigned int _HalUtilityReadRegBuffer(long unsigned int u32Reg, EN_REG_CONFIG_TYPE enType, long unsigned int u32TypeMax, void *pvRegBuffer)
{
    if (pvRegBuffer == NULL)
    {
        return 0;
    }
    if ((enType == EN_REG_SCL_HVSP0_BASE) && (u32TypeMax == 0))
    {
        enType = _HalUtilitySwitchBankDefaultToType(u32Reg & 0xffff00);
        u32TypeMax = EN_REG_NUM_CONFIG;
    }
    if (enType < u32TypeMax)
    {
        return *(u16 *)((int)pvRegBuffer + enType * 0x200 + (u32Reg & 0xff) * 2);
    }
    CamOsPrintf("\0014\x1b[1;31m[BUG]%s\n\x1b[m",__FUNCTION__);
    return 0;
}

short unsigned int _HalUtilityWrite2ByteInquireBuffer(HalUtilityInquire_t *pstInq)
{
    u16 uVar1;
    u8 uVar2;
    void *pvRegBuffer;
    void *a6;
    char *pcVar3;
    u32 a4;
    u32 a2;
    unsigned long uVar4;
    HalSclHandlerConfig_t *pCtx;
    unsigned long *puVar5;
    u32 u32Reg;
    u32 uVar6;
    u32 *puVar7;
    u16 local_2a[3];

    pCtx = pstInq->pCtx;
    pvRegBuffer = _HalUtilityGetRegBuffer(pCtx);
    a6 = _HalUtilityGetInquireBuffer(pCtx);
    puVar5 = gu32DefaultTblCnt;
    if (pCtx != NULL)
    {
        puVar5 = &pCtx->u32TblCnt;
    }
    uVar6 = (pstInq->stCmd).u32Addr;
    u32Reg = uVar6 & 0xfffffe;
    uVar2 = _HalUtilityGetCmdqBufferIdx(local_2a,u32Reg,pstInq->enType,pstInq->u32TypeMax,pvRegBuffer) ;
    if ((pstInq->bSet == 0) || (a6 == NULL))
    {
        CamOsPrintf("\0014\x1b[1;31m[SCLUTILITY]enType Not true 2ByteInquire:%lx val:%hx mask:%hx \n\x1b[m" ,(pstInq->stCmd).u32Addr,(u32)(pstInq->stCmd).u16Data,(u32)(pstInq->stCmd).u16Mask );
        CamOsPrintf("BUG: failure at %s:%d/%s()!\n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/vpe/hal/infinity6b0/scl/src/hal_utility.c" ,0x1cd,__FUNCTION__);
        CamOsPanic("BUG!");
        return 0;
    }
    if (0x600 < *puVar5)
    {
        CamOsPrintf("\0014\x1b[1;31m[SCLUTILITY]InquireBuffer Full\n\x1b[m");
        return 0;
    }
    uVar6 = uVar6 & 1;
    if (uVar2 == 0)
    {
        a4 = (u32)local_2a[0];
        a2 = *(u32 *)((int)a6 + a4 * 8);
        puVar7 = (u32 *)((int)a6 + a4 * 8);
        if (a2 == u32Reg)
        {
            *(u16 *)((int)puVar7 + 6) = (pstInq->stCmd).u16Mask << (uVar6 << 3) | *(u16 *)((int)puVar7 + 6);
            if ((int)((u32)gbDbgMessageLv[7] << 0x1d) < 0)
            {
                if (gbDbgMessageLv[6] == 0)
                {
                    pcVar3 = "\0017[SCLUTILITY]%s:%lx val:%hx already exist CMDQ Cnt:%hu\n";
                }
                else
                {
                    pcVar3 = "\0014[SCLUTILITY]%s:%lx val:%hx already exist CMDQ Cnt:%hu\n";
                }
                CamOsPrintf(pcVar3,__FUNCTION__,(pstInq->stCmd).u32Addr, (u32)(pstInq->stCmd).u16Data,a4);
            }
            goto LAB_0001efea;
        }
        CamOsPrintf("\0014\x1b[1;31m[SCLUTILITY]Inquire & Reg NOT MATCH :%lx,%lx\n\x1b[m",u32Reg,a2);
        _HalUtilitySetCmdqBufferIdx ((u16)*puVar5,u32Reg,pstInq->enType,pstInq->u32TypeMax,pvRegBuffer);
        uVar4 = *puVar5;
        *(u32 *)((int)a6 + uVar4 * 8) = u32Reg;
        puVar7 = (u32 *)((int)a6 + uVar4 * 8);
        *(u16 *)((int)puVar7 + 6) = (pstInq->stCmd).u16Mask << (uVar6 << 3);
        if ((int)((u32)gbDbgMessageLv[7] << 0x1d) < 0)
        {
            if (gbDbgMessageLv[6] == 0)
            {
                pcVar3 = "\0017[SCLUTILITY]%s:not ready exist CMDQ ,so add Cnt:%lu Reg:%lx val:%hx Msk:%hx \n";
            }
            else
            {
                pcVar3 = "\0014[SCLUTILITY]%s:not ready exist CMDQ ,so add Cnt:%lu Reg:%lx val:%hx Msk:%hx \n";
            }
            CamOsPrintf(pcVar3,__FUNCTION__,*puVar5,u32Reg, (u32)(pstInq->stCmd).u16Data,(u32)(pstInq->stCmd).u16Mask);
        }
    }
    else
    {
        if ((int)((u32)gbDbgMessageLv[7] << 0x1d) < 0)
        {
            if (gbDbgMessageLv[6] == 0)
            {
                pcVar3 = "\0017[SCLUTILITY]%s:not ready exist CMDQ ,so add Cnt:%lu Reg:%lx val:%hx Msk:%hx @%lx\n";
            }
            else
            {
                pcVar3 = "\0014[SCLUTILITY]%s:not ready exist CMDQ ,so add Cnt:%lu Reg:%lx val:%hx Msk:%hx @%lx\n";
            }
            CamOsPrintf(pcVar3,__FUNCTION__,*puVar5,u32Reg, (u32)(pstInq->stCmd).u16Data,(u32)(pstInq->stCmd).u16Mask,(u32)a6);
        }
        _HalUtilitySetCmdqBufferIdx ((u16)*puVar5,u32Reg,pstInq->enType,pstInq->u32TypeMax,pvRegBuffer);
        puVar7 = (u32 *)((int)a6 + *puVar5 * 8);
        *(u32 *)((int)a6 + *puVar5 * 8) = u32Reg;
        *(u16 *)((int)puVar7 + 6) = (pstInq->stCmd).u16Mask << (uVar6 << 3);
    }
    *puVar5 = *puVar5 + 1;
LAB_0001efea:
    uVar1 = (pstInq->stCmd).u16Data;
    *(u16 *)(puVar7 + 1) = uVar1;
    if ((int)((u32)gbDbgMessageLv[7] << 0x1d) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            pcVar3 = "\0017[SCLUTILITY]%s:Real Reg:%lx val:%hx\n";
        }
        else
        {
            pcVar3 = "\0014[SCLUTILITY]%s:Real Reg:%lx val:%hx\n";
        }
        CamOsPrintf(pcVar3,__FUNCTION__,*puVar7,(u32)uVar1);
    }
    return (u16)puVar7[1];
}

short unsigned int _HalUtilityWrite2ByteInquireBufferWithoutRegBuf(HalUtilityInquire_t *pstInq)
{
    u16 uVar1;
    HalSclHandlerConfig_t *pCtx;
    void *pvVar2;
    u8 *puVar3;
    HalUtilityInquire_t *pHVar4;
    u32 uVar5;
    int iVar6;
    u32 uVar7;
    unsigned long *puVar8;
    unsigned long uVar9;

    pCtx = pstInq->pCtx;
    puVar8 = gu32DefaultTblCnt;
    if (pCtx != NULL)
    {
        puVar8 = &pCtx->u32TblCnt;
    }
    pHVar4 = pstInq;
    pvVar2 = _HalUtilityGetInquireBuffer(pCtx);
    uVar5 = (pstInq->stCmd).u32Addr;
    uVar7 = uVar5 & 0xfffffe;
    if (*puVar8 < 0x601)
    {
        if ((int)((u32)gbDbgMessageLv[7] << 0x1d) < 0)
        {
            pHVar4 = (HalUtilityInquire_t *)(u32)(pstInq->stCmd).u16Data;
            if (gbDbgMessageLv[6] == 0)
            {
                puVar3 = "\0017[SCLUTILITY]%s:Exception add Cnt:%lu Reg:%lx val:%hx Msk:%hx @%lx\n";
            }
            else
            {
                puVar3 = "\0014[SCLUTILITY]%s:Exception add Cnt:%lu Reg:%lx val:%hx Msk:%hx @%lx\n";
            }
            CamOsPrintf(puVar3,__FUNCTION__,*puVar8,uVar7,pHVar4, (pstInq->stCmd).u16Mask,pvVar2);
        }
        uVar9 = *puVar8;
        iVar6 = (uVar5 & 1) << 3;
        *(u32 *)((int)pvVar2 + uVar9 * 8) = uVar7;
        *(u16 *)((int)pvVar2 + uVar9 * 8 + 6) = (pstInq->stCmd).u16Mask << iVar6;
        *(u16 *)((int)pvVar2 + uVar9 * 8 + 4) = ((pstInq->stCmd).u16Data & (pstInq->stCmd).u16Mask) << iVar6;
        *puVar8 = *puVar8 + 1;
        if ((int)((u32)gbDbgMessageLv[7] << 0x1e) < 0)
        {
            if (gbDbgMessageLv[6] == 0)
            {
                puVar3 = "\0017[SCLUTILITY]%s:Real Reg:%lx val:%hx\n";
            }
            else
            {
                puVar3 = "\0014[SCLUTILITY]%s:Real Reg:%lx val:%hx\n";
            }
            CamOsPrintf(puVar3,__FUNCTION__, *(u32 *)((int)pvVar2 + uVar9 * 8), *(u16 *)((int)pvVar2 + uVar9 * 8 + 4),pHVar4);
        }
        uVar1 = *(u16 *)((int)pvVar2 + uVar9 * 8 + 4);
    }
    else
    {
        CamOsPrintf("\0014\x1b[1;31m[SCLUTILITY]InquireBuffer Full WithoutRegBuf\n\x1b[m");
        uVar1 = 0;
    }
    return uVar1;
}

short unsigned int _HalUtilityWrite2ByteTblBuffer(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, HalSclHandlerConfig_t *pCtx)
{
    void *pvVar1;
    u32 uVar2;

    if ((pCtx != NULL) && (pvVar1 = pCtx->pvSramTbl[0], pvVar1 != NULL) )
    {
        uVar2 = pCtx->u32SramTblCnt[0];
        if (uVar2 < 0x601)
        {
            *(unsigned long *)((int)pvVar1 + uVar2 * 8) = u32Reg & 0xfffffe;
            *(u16 *)((int)pvVar1 + uVar2 * 8 + 4) = u16Val;
            *(u16 *)((int)pvVar1 + uVar2 * 8 + 6) = 0xffff;
            pCtx->u32SramTblCnt[0] = pCtx->u32SramTblCnt[0] + 1;
            return 1;
        }
        CamOsPrintf("\0014\x1b[1;31m[SCLUTILITY]TblBuffer Full\n\x1b[m");
    }
    return 0;
}

unsigned char _HalUtilityWriteByteRegBuffer(HalUtilityInquire_t *pstInq)
{
    u16 uVar1;
    u8 bVar2;
    u8 uVar3;
    void *pvVar4;
    char *pcVar5;
    u8 bVar6;
    int iVar7;
    u32 a1;

    pvVar4 = _HalUtilityGetRegBuffer(pstInq->pCtx);
    a1 = (pstInq->stCmd).u32Addr;
    uVar3 = 0;
    if (pstInq->bSet != 0)
    {
        if (pvVar4 == NULL)
        {
            uVar3 = 0;
        }
        else
        {
            iVar7 = ((a1 & 0xff) * 2 - (a1 & 1)) + pstInq->enType * 0x200;
            if ((gbDbgMessageLv[7] & 2) != 0)
            {
                if (gbDbgMessageLv[6] == 0)
                {
                    pcVar5 = "\0017[SCLUTILITY]ByteReg:%lx val:%hhx mask:%hhx pvBankaddr:%lx val:%hx\n";
                }
                else
                {
                    pcVar5 = "\0014[SCLUTILITY]ByteReg:%lx val:%hhx mask:%hhx pvBankaddr:%lx val:%hx\n";
                }
                CamOsPrintf(pcVar5,a1,(u32)(u8)(pstInq->stCmd).u16Data, (u32)(u8)(pstInq->stCmd).u16Mask,(int)pvVar4 + iVar7, (u32)*(u8 *)((int)pvVar4 + iVar7));
            }
            uVar1 = (pstInq->stCmd).u16Mask;
            bVar6 = (u8)(pstInq->stCmd).u16Data;
            if (uVar1 != 0xff)
            {
                bVar2 = (u8)uVar1;
                bVar6 = bVar6 & bVar2 | *(u8 *)((int)pvVar4 + iVar7) & ~bVar2;
            }
            *(u8 *)((int)pvVar4 + iVar7) = bVar6;
            (pstInq->stCmd).u16Data = *(u16 *)((int)pvVar4 + pstInq->enType * 0x200 + (a1 & 0xfe) * 2);
            if ((int)((u32)gbDbgMessageLv[7] << 0x1d) < 0)
            {
                if (gbDbgMessageLv[6] == 0)
                {
                    pcVar5 = "\0017[SCLUTILITY]ByteRegval:%hhx\n";
                }
                else
                {
                    pcVar5 = "\0014[SCLUTILITY]ByteRegval:%hhx\n";
                }
                CamOsPrintf(pcVar5,(u32)*(u8 *)((int)pvVar4 + iVar7));
            }
            uVar3 = 1;
        }
    }
    return uVar3;
}

void HalUtilityCreateInst(HalUtilityIdType_e enId, void *pvRegBuffer)
{
    if (enId == E_HAL_SCL_UTI_ID_SC_ALL)
    {
        _HalUtilityCreateSclInst(pvRegBuffer);
        return;
    }
    if (enId == E_HAL_SCL_UTI_ID_SC_DEFAULT)
    {
        DrvSclOsMemcpy(pvRegBuffer,gpvDefaultRegBuffer,0x1600);
        return;
    }
    CamOsPrintf("\0014\x1b[1;31m[BUG]%s %d\n\x1b[m",__FUNCTION__,enId);
    CamOsPrintf("BUG: failure at %s:%d/%s()!\n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/vpe/hal/infinity6b0/scl/src/hal_utility.c" ,0x264,__FUNCTION__);
    CamOsPanic("BUG!");
}

void HalUtilityDumpRegBufAll(long unsigned int u32RegAddr, void *pCtx)
{
    EN_REG_CONFIG_TYPE enType;

    enType = _HalUtilitySwitchBankDefaultToType(u32RegAddr & 0xffff00);
    if (enType != 0xff)
    {
        _HalUtilityReadBufferToDebug(enType,pCtx);
        return;
    }
}

void HalUtilityDumpInquireBuf(void *pCtxin)
{
    u32 *puVar1;
    unsigned long *puVar2;
    u32 *puVar3;
    u32 uVar4;

    puVar2 = gu32DefaultTblCnt;
    if (pCtxin != NULL)
    {
        puVar2 = (unsigned long *)((int)pCtxin + 0x18);
    }
    puVar1 = _HalUtilityGetInquireBuffer(pCtxin);
    if (pCtxin == NULL)
    {
        puVar3 = NULL;
    }
    else
    {
        puVar3 = *(u32 **)((int)pCtxin + 8);
    }
    for (uVar4 = 0; uVar4 < *puVar2; uVar4 = uVar4 + 1)
    {
        CamOsPrintf("\0017[SCLUTILITY]%s::u32Addr:%lx Offset:%lx u16Data:%hx u16Mask:%hx\n",__FUNCTION__,*puVar1 >> 8,(*puVar1 & 0xff) >> 1, (short)puVar1[1],*(u16 *)((int)puVar1 + 6));
        puVar1 = puVar1 + 2;
    }
    CamOsPrintf("\0017[SCLUTILITY]InstTblCnt:%lu\n",*puVar2);
    if (puVar3 == NULL)
    {
        return;
    }
    puVar2 = gp32DefaultWdrTblCnt;
    if (pCtxin != NULL)
    {
        puVar2 = (unsigned long *)((int)pCtxin + 0x1c);
    }
    for (uVar4 = 0; uVar4 < *puVar2; uVar4 = uVar4 + 1)
    {
        CamOsPrintf("\0017[SCLUTILITY]WdrTbl %s::u32Addr:%lx Offset:%lx u16Data:%hx u16Mask:%hx\n",__FUNCTION__,*puVar3 >> 8,(*puVar3 & 0xff) >> 1, (short)puVar3[1],*(u16 *)((int)puVar3 + 6));
        puVar3 = puVar3 + 2;
    }
    CamOsPrintf("\0017[SCLUTILITY]WdrTblCnt:%lu\n",*puVar2);
}

void HalUtilityFilpRIURegFire(void *pCtxin)
{
    u8 *puVar1;
    void *pvVar2;
    volatile u16 *puVar3;
    u32 uVar4;
    unsigned long *puVar5;
    void *pvVar6;
    int iVar7;
    int iVar8;
    u32 uVar9;

    if ((int)((u32)gbDbgMessageLv[7] << 0x1c) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            puVar1 = "\0017[SCLUTILITY]%s::Use RIU\n";
        }
        else
        {
            puVar1 = "\0014[SCLUTILITY]%s::Use RIU\n";
        }
        CamOsPrintf(puVar1,__FUNCTION__,gbDbgMessageLv[6],pCtxin);
    }
    pvVar2 = _HalUtilityGetInquireBuffer(pCtxin);
    if (pCtxin == NULL)
    {
        iVar8 = 0;
        puVar5 = gu32DefaultTblCnt;
    }
    else
    {
        iVar8 = *(int *)((int)pCtxin + 8);
        puVar5 = (unsigned long *)((int)pCtxin + 0x18);
    }
    pvVar6 = pvVar2;
    for (uVar9 = 0; uVar9 < *puVar5; uVar9 = uVar9 + 1)
    {
        puVar3 = (u16 *)(*(int *)((int)pvVar2 + uVar9 * 8) * 2 + -0x3000000);
        *puVar3 = *(u16 *)((int)pvVar6 + 6) & *(u16 *)((int)pvVar6 + 4) | *puVar3 & ~*(u16 *)((int)pvVar6 + 6);
        if ((int)((u32)gbDbgMessageLv[7] << 0x1c) < 0)
        {
            uVar4 = *(u32 *)((int)pvVar2 + uVar9 * 8);
            if (gbDbgMessageLv[6] == 0)
            {
                puVar1 = "\0017[SCLUTILITY]%s::u32Addr:%lx Offset:%lx u16Data:%hx u16Mask:%hx\n";
            }
            else
            {
                puVar1 = "\0014[SCLUTILITY]%s::u32Addr:%lx Offset:%lx u16Data:%hx u16Mask:%hx\n";
            }
            CamOsPrintf(puVar1,__FUNCTION__,uVar4 >> 8,(uVar4 & 0xff) >> 1, *(u16 *)((int)pvVar6 + 4),*(u16 *)((int)pvVar6 + 6));
        }
        pvVar6 = (void *)((int)pvVar6 + 8);
    }
    if (iVar8 != 0)
    {
        puVar5 = gp32DefaultWdrTblCnt;
        if (pCtxin != NULL)
        {
            puVar5 = (unsigned long *)((int)pCtxin + 0x1c);
        }
        iVar7 = iVar8;
        for (uVar9 = 0; uVar9 < *puVar5; uVar9 = uVar9 + 1)
        {
            puVar3 = (u16 *)(*(int *)(iVar8 + uVar9 * 8) * 2 + -0x3000000);
            *puVar3 = *(u16 *)(iVar7 + 6) & *(u16 *)(iVar7 + 4) | *puVar3 & ~*(u16 *)(iVar7 + 6);
            if ((int)((u32)gbDbgMessageLv[7] << 0x1c) < 0)
            {
                uVar4 = *(u32 *)(iVar8 + uVar9 * 8);
                if (gbDbgMessageLv[6] == 0)
                {
                    puVar1 = "\0017[SCLUTILITY]WDR %s::u32Addr:%lx Offset:%lx u16Data:%hx u16Mask:%hx\n";
                }
                else
                {
                    puVar1 = "\0014[SCLUTILITY]WDR %s::u32Addr:%lx Offset:%lx u16Data:%hx u16Mask:%hx\n";
                }
                CamOsPrintf(puVar1,__FUNCTION__,uVar4 >> 8,(uVar4 & 0xff) >> 1, *(u16 *)(iVar7 + 4),*(u16 *)(iVar7 + 6));
            }
            iVar7 = iVar7 + 8;
        }
    }
}

void HalUtilityFilpRegFire(void *pCtxin)
{
    HalSclHandlerConfig_t *pCtx = pCtxin;
    DrvSclOsCmdqInterface_t *pstCmdqInf = *(DrvSclOsCmdqInterface_t **)pCtx->pvSclMhalCtx;
    void *pvInqBuffer = _HalUtilityGetInquireBuffer(pCtx);
    void *pvSramBuffer = pCtx ? pCtx->pvSramTbl[0] : NULL;
    long unsigned int *pu32Cnt;

    if (DrvSclOsGetAccessRegMode() == E_DRV_SCLOS_AccessReg_CMDQ && pstCmdqInf)
    {
        HAL_UTI_LOG(HAL_UTI_DBG_LV_FIRE, "%s::Use CMDQ\n", __FUNCTION__);
        pu32Cnt = _HalUtilityGetInquireTblCnt(pCtx);
        pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti(pstCmdqInf, pvInqBuffer, *pu32Cnt);
        HAL_UTI_LOG(HAL_UTI_DBG_LV_FIRE | HAL_UTI_DBG_LV_INQUIRE, "%s::Cnt:%lu\n", __FUNCTION__, *pu32Cnt);
        if (pvSramBuffer)
        {
            pu32Cnt = pCtx ? &pCtx->u32SramTblCnt[0] : gp32DefaultWdrTblCnt;
            if (*pu32Cnt)
                pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti(pstCmdqInf, pvSramBuffer, *pu32Cnt);
        }
    }
    else
    {
        HalUtilityFilpRIURegFire(pCtxin);
    }
}

short unsigned int HalUtilityR2BYTE(long unsigned int u32Reg, void *pCtxin)
{
    u16 uVar1;
    void *pvRegBuffer;

    pvRegBuffer = _HalUtilityGetRegBuffer(pCtxin);
    if (pvRegBuffer != NULL)
    {
        uVar1 = _HalUtilityReadRegBuffer(u32Reg,EN_REG_SCL_HVSP0_BASE,0,pvRegBuffer);
        return uVar1;
    }
    return 0;
}

void HalUtilityW2BYTECmdq(long unsigned int u32Reg, short unsigned int u16Val, void *pCtxin)
{
    u16 uVar1;
    HalUtilityInquire_t stInq;

    _HalUtilityFillCmdqStruct(&stInq,u32Reg,u16Val,0xffff,pCtxin);
    uVar1 = _HalUtilityWrite2ByteRegBuffer(&stInq);
    if (uVar1 == 0)
    {
        _HalUtilityWrite2ByteInquireBufferWithoutRegBuf(&stInq);
    }
    else
    {
        _HalUtilityWrite2ByteInquireBuffer(&stInq);
    }
}

inline short unsigned int HalUtilityR2BYTEDirect(long unsigned int u32Reg)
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

void _HalUtilityCreateSclInst(void *pvRegBuffer)
{
    void *pstCfg;
    void *pstInformCfg;
    int iVar1;

    iVar1 = 0;
    do
    {
        pstCfg = (void *)((int)pvRegBuffer + iVar1);
        pstInformCfg = (void *)((int)gpvDefaultRegBuffer + iVar1);
        iVar1 = iVar1 + 0x200;
        DrvSclOsMemcpy(pstCfg,pstInformCfg,0x200);
    } while (iVar1 != 0x1600);
}

long unsigned int HalUtilityR4BYTEDirect(long unsigned int u32Reg)
{
    unsigned int u32RetVal;

    u32RetVal = RIU_READ_2BYTE(u32Reg) | (RIU_READ_2BYTE(u32Reg + 2) << 16);

    return u32RetVal;
}

void HalUtilityWBYTEMSKDirect(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx)
{
    u8 u8Mask;
    volatile u8 *pbVar1;

    u8Mask = (u8)u16Mask;
    HalUtilityWBYTEMSKBuffer(u32Reg,(u8)u16Val,u8Mask,pCtx);
    pbVar1 = (volatile u8 *)((u32Reg * 2 + -0x3000000) - (u32Reg & 1));
    *pbVar1 = u8Mask & (u8)u16Val | *pbVar1 & ~u8Mask;
}

void HalUtilityWBYTEMSK(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx)
{
    DrvSclOsAccessRegType_e DVar1;

    DVar1 = DrvSclOsGetAccessRegMode();
    if (DVar1 == E_DRV_SCLOS_AccessReg_CMDQ)
    {
        HalUtilityWBYTEMSKCmdq(u32Reg,u16Val,u16Mask,pCtx);
        return;
    }
    HalUtilityWBYTEMSKDirect(u32Reg,u16Val,u16Mask,pCtx);
}

void HalUtilityWBYTEMSKBuffer(long unsigned int u32Reg, unsigned char u8Val, unsigned char u8Mask, void *pCtx)
{
    HalUtilityInquire_t stInq;

    _HalUtilityFillCmdqStruct(&stInq,u32Reg,(u16)u8Val,(u16)u8Mask,pCtx);
    _HalUtilityWriteByteRegBuffer(&stInq);
}

void HalUtilityW2BYTEDirect(long unsigned int u32Reg, short unsigned int u16Val, void *pCtx)
{
    HalUtilityW2BYTEMSKBuffer(u32Reg,u16Val,0xffff,pCtx);
    *(volatile u16 *)(u32Reg * 2 + -0x3000000) = u16Val;
}

void HalUtilityW2BYTE(long unsigned int u32Reg, short unsigned int u16Val, void *pCtx)
{
    DrvSclOsAccessRegType_e DVar1;

    DVar1 = DrvSclOsGetAccessRegMode();
    if (DVar1 == E_DRV_SCLOS_AccessReg_CMDQ)
    {
        HalUtilityW2BYTECmdq(u32Reg,u16Val,pCtx);
        return;
    }
    HalUtilityW2BYTEDirect(u32Reg,u16Val,pCtx);
}

void HalUtilityW4BYTECmdq(long unsigned int u32Reg, long unsigned int u32Val, void *pCtx)
{
    u16 uVar1;
    u16 u16Val;
    HalUtilityInquire_t stInq;

    _HalUtilityFillCmdqStruct(&stInq,u32Reg,(u16)u32Val,0xffff,pCtx);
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

void HalUtilityW2BYTEMSKDirect(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx)
{
    volatile u16 *puVar1;

    HalUtilityW2BYTEMSKBuffer(u32Reg,u16Val,u16Mask,pCtx);
    puVar1 = (u16 *)(u32Reg * 2 + -0x3000000);
    *puVar1 = u16Mask & u16Val | *puVar1 & ~u16Mask;
}

void HalUtilityW2BYTEMSK(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx)
{
    DrvSclOsAccessRegType_e DVar1;

    DVar1 = DrvSclOsGetAccessRegMode();
    if (DVar1 == E_DRV_SCLOS_AccessReg_CMDQ)
    {
        HalUtilityW2BYTEMSKCmdq(u32Reg,u16Val,u16Mask,pCtx);
        return;
    }
    HalUtilityW2BYTEMSKDirect(u32Reg,u16Val,u16Mask,pCtx);
}

void HalUtilityW2BYTEMSKBuffer(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx)
{
    HalUtilityInquire_t stInq;

    _HalUtilityFillCmdqStruct(&stInq,u32Reg,u16Val,u16Mask,pCtx);
    _HalUtilityWrite2ByteRegBuffer(&stInq);
}

void HalUtilityWBYTEMSKCmdq(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx)
{
    u8 uVar1;
    HalUtilityInquire_t stInq;

    _HalUtilityFillCmdqStruct(&stInq,u32Reg,u16Val,u16Mask,pCtx);
    uVar1 = _HalUtilityWriteByteRegBuffer(&stInq);
    if (uVar1 == 0)
    {
        _HalUtilityWrite2ByteInquireBufferWithoutRegBuf(&stInq);
    }
    else
    {
        _HalUtilityWrite2ByteInquireBuffer(&stInq);
    }
}

void HalUtilityW2BYTEMSKDirectAndNoshadow(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask)
{
    volatile u16 *puVar1;

    puVar1 = (u16 *)(u32Reg * 2 + -0x3000000);
    *puVar1 = u16Mask & u16Val | *puVar1 & ~u16Mask;
}

void HalUtilityW2BYTEMSKDirectCmdq(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask)
{
    unsigned long auVar1[1];
    void *apvVar2[1];
    DrvSclOsAccessRegType_e DVar3;
    volatile u16 *puVar4;

    if (99 < gu32DirectCmdqCnt[0])
    {
        CamOsPrintf("\0014\x1b[1;31mgu32DirectCmdqCnt > MAXDIRECTCMDQCNT \n\x1b[m");
        CamOsPrintf("BUG: failure at %s:%d/%s()!\n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/vpe/hal/infinity6b0/scl/src/hal_utility.c" ,0x3b2,__func__);
        CamOsPanic("BUG!");
    }
    DVar3 = DrvSclOsGetAccessRegMode();
    apvVar2[0] = gpvDirectCmdqBuffer[0];
    auVar1[0] = gu32DirectCmdqCnt[0];
    if (DVar3 == E_DRV_SCLOS_AccessReg_CMDQ)
    {
        *(unsigned long *)((int)gpvDirectCmdqBuffer[0] + gu32DirectCmdqCnt[0] * 8) = u32Reg;
        *(u16 *)((int)apvVar2[0] + auVar1[0] * 8 + 6) = u16Mask;
        *(u16 *)((int)apvVar2[0] + auVar1[0] * 8 + 4) = u16Val;
        gu32DirectCmdqCnt[0] = gu32DirectCmdqCnt[0] + 1;
        return;
    }
    puVar4 = (u16 *)(u32Reg * 2 + -0x3000000);
    *puVar4 = u16Val & u16Mask | *puVar4 & ~u16Mask;
}

void _HalUtilityW2BYTETbl(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtxin)
{
    volatile u16 *puVar1;

    if ((pCtxin != NULL) && (*(int *)((int)pCtxin + 8) != 0))
    {
        _HalUtilityWrite2ByteTblBuffer(u32Reg,u16Val,u16Mask,pCtxin);
        return;
    }
    puVar1 = (u16 *)(u32Reg * 2 + -0x3000000);
    *puVar1 = u16Mask & u16Val | *puVar1 & ~u16Mask;
}

void HalUtilityW2BYTEMSKDirectCmdqWrite(void *pCtxin)
{
    HalSclHandlerConfig_t *pCtx = pCtxin;
    DrvSclOsCmdqInterface_t *pstCmdqInf = *(DrvSclOsCmdqInterface_t **)pCtx->pvSclMhalCtx;
    long unsigned int i;

    if (gu32DirectCmdqCnt[0])
    {
        if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti)
        {
            pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti(pstCmdqInf, gpvDirectCmdqBuffer[0], gu32DirectCmdqCnt[0]);
        }
        else
        {
            for (i = 0; i < gu32DirectCmdqCnt[0]; i++)
            {
                HalUtilityW2BYTEMSKDirectAndNoshadow(((MHAL_CMDQ_MultiCmdBufMask_t *)gpvDirectCmdqBuffer[0])[i].u32RegAddr,
                                                     ((MHAL_CMDQ_MultiCmdBufMask_t *)gpvDirectCmdqBuffer[0])[i].u16RegValue,
                                                     ((MHAL_CMDQ_MultiCmdBufMask_t *)gpvDirectCmdqBuffer[0])[i].u16Mask);
            }
        }
        gu32DirectCmdqCnt[0] = 0;
    }
}

void HalUtilityW2BYTETbl(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx)
{
    DrvSclOsAccessRegType_e DVar1;

    DVar1 = DrvSclOsGetAccessRegMode();
    if (DVar1 == E_DRV_SCLOS_AccessReg_CMDQ)
    {
        _HalUtilityW2BYTETbl(u32Reg,u16Val,u16Mask,pCtx);
        return;
    }
    HalUtilityW2BYTEMSKDirect(u32Reg,u16Val,u16Mask,pCtx);
}

void HalUtilityW4BYTEDirect(long unsigned int u32Reg, long unsigned int u32Val, void *pCtx)
{
    u16 u16Val;

    HalUtilityW2BYTEMSKBuffer(u32Reg,(u16)u32Val,0xffff,pCtx);
    u16Val = (u16)(u32Val >> 0x10);
    HalUtilityW2BYTEMSKBuffer(u32Reg,u16Val,0xffff,pCtx);
    *(volatile u16 *)(u32Reg * 2 + -0x3000000) = (u16)u32Val;
    *(volatile u16 *)(u32Reg * 2 + -0x2fffffc) = u16Val;
}

void HalUtilityW4BYTE(long unsigned int u32Reg, long unsigned int u32Val, void *pCtx)
{
    DrvSclOsAccessRegType_e DVar1;

    DVar1 = DrvSclOsGetAccessRegMode();
    if (DVar1 == E_DRV_SCLOS_AccessReg_CMDQ)
    {
        HalUtilityW4BYTECmdq(u32Reg,u32Val,pCtx);
        return;
    }
    HalUtilityW4BYTEDirect(u32Reg,u32Val,pCtx);
}

void HalUtilityW2BYTEMSKCmdq(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx)
{
    u16 uVar1;
    HalUtilityInquire_t stInq;

    _HalUtilityFillCmdqStruct(&stInq,u32Reg,u16Val,u16Mask,pCtx);
    uVar1 = _HalUtilityWrite2ByteRegBuffer(&stInq);
    if (uVar1 == 0)
    {
        _HalUtilityWrite2ByteInquireBufferWithoutRegBuf(&stInq);
    }
    else
    {
        _HalUtilityWrite2ByteInquireBuffer(&stInq);
    }
}

unsigned char HalUtilityAddWaitCmd(void *pcmdqCtx)
{
    DrvSclOsCmdqInterface_t *pstCmdqInf = pcmdqCtx;

    if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_CmdqAddWaitEventCmd)
        pstCmdqInf->MHAL_CMDQ_CmdqAddWaitEventCmd(pstCmdqInf, 0x18);
    return 0;
}

unsigned char HalUtilityAddDelayCmd(void *pcmdqCtx, short unsigned int u16pollingTime)
{
    if ((pcmdqCtx != NULL) && (*(void **)((int)pcmdqCtx + 0x50) != NULL))
    {
        ((int (*)())*(void **)((int)pcmdqCtx + 0x50))(pcmdqCtx,(u32)u16pollingTime * 1000);
    }
    return 0;
}

unsigned char HalUtilityPollWait(void *pcmdqCtx, long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, long unsigned int u32PollTime)
{
    DrvSclOsCmdqInterface_t *pstCmdqInf = pcmdqCtx;
    long unsigned int u32Delay;
    int s32Cnt = 200;

    if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_CmdqPollRegBits)
    {
        pstCmdqInf->MHAL_CMDQ_CmdqPollRegBits_ByTime(pstCmdqInf, u32Reg, u16Val, u16Mask, 1, u32PollTime);
        return 0;
    }
    u32Delay = u32PollTime >= 10000 ? u32PollTime / 10000 : 1;
    while (!(RIU_READ_2BYTE(u32Reg) & u16Mask & u16Val))
    {
        if (s32Cnt-- == 0)
            return 1;
        DrvSclOsDelayTask(u32Delay);
    }
    return 0;
}

unsigned char HalUtilitySetDefaultWdrTblBuffer(void *pvDefaultRegBuffer, long unsigned int *p32DefaultTblCnt)
{
    if (pvDefaultRegBuffer != NULL)
    {
        gp32DefaultWdrTblCnt = p32DefaultTblCnt;
        gpvDefaultWdrTblBuffer = pvDefaultRegBuffer;
    }
    return pvDefaultRegBuffer != NULL;
}

unsigned char HalUtilitySetDefaultBuffer(void *pvDefaultRegBuffer, void *pvDefaultInquireBuffer, long unsigned int *p32DefaultTblCnt)
{
    if ((pvDefaultRegBuffer != NULL) && (gpvDefaultRegBuffer = pvDefaultRegBuffer, pvDefaultInquireBuffer != NULL))
    {
        gpvDefaultInquireBuffer = pvDefaultInquireBuffer;
        gu32DefaultTblCnt = p32DefaultTblCnt;
        return 1;
    }
    return 0;
}

unsigned char HalUtilityInit(long int s32Mutex)
{
    u8 uVar1;
    u8 *puVar2;

    UTILITY_RIU_BASE_Vir = 0xfd000000;
    gu32DirectCmdqCnt[0] = 0;
    gpvDirectCmdqBuffer[0] = DrvSclOsMemalloc(800,0xd0);
    if (_UTILITY_Mutex == -1)
    {
        uVar1 = DrvSclOsInit();
        if (uVar1 == 0)
        {
            CamOsPrintf("\0014\x1b[1;31m[SCLUTILITY]%s(%d)::MsOS_Init Fail\n\x1b[m",__FUNCTION__,0x467);
            return 0;
        }
        _UTILITY_Mutex = s32Mutex;
        HalUtilitySetDefaultBuffer(gpvDefaultRegBuffer,gpvDefaultInquireBuffer,gu32DefaultTblCnt);
        HalUtilitySetDefaultWdrTblBuffer(gpvDefaultWdrTblBuffer,gp32DefaultWdrTblCnt);
        if ((gpvDefaultRegBuffer == NULL) || (gpvDefaultInquireBuffer == NULL))
        {
            CamOsPrintf("\0014\x1b[1;31m[SCLUTILITY]%s(%d)::Allocate Fail\n\x1b[m",__FUNCTION__,0x470);
            return 0;
        }
        CamOsPrintf("\0017[SCLUTILITY]%s(%d)::Allocate Success!\n",__FUNCTION__,0x475);
        _HalUtilityInitRegBuffer();
    }
    else if ((int)((u32)gbDbgMessageLv[7] << 0x1f) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            puVar2 = "\0017[SCLUTILITY]%s(%d)::Already Done\n";
        }
        else
        {
            puVar2 = "\0014[SCLUTILITY]%s(%d)::Already Done\n";
        }
        CamOsPrintf(puVar2,__FUNCTION__,0x462);
    }
    return 1;
}

unsigned char HalUtilityDeInit(void)
{
    _HalUtilityDeInitRegBuffer();
    if (_UTILITY_Mutex != -1)
    {
        _UTILITY_Mutex = -1;
    }
    if (gpvDirectCmdqBuffer[0] != NULL)
    {
        DrvSclOsMemFree(gpvDirectCmdqBuffer[0]);
    }
    gpvDirectCmdqBuffer[0] = NULL;
    gu32DirectCmdqCnt[0] = 0;
    return 1;
}
