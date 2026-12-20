#define __HAL_DISP_UTILITY_C__

#include "../../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../drv/disp/inc/drv_disp_os.h"
#include "../../pub/disp_debug.h"
#include "../inc/hal_disp_util.h"

#define HAL_DISP_UTILITY_CMDQ_NUM        3
#define HAL_DISP_UTILITY_REG_BANK_NUM    E_DISP_UTILITY_REG_CONFIG_NUM
#define HAL_DISP_UTILITY_REG_BANK_SIZE   0x100
#define HAL_DISP_UTILITY_DIRECT_CMDQ_CNT 896
#define HAL_DISP_UTILITY_CMDQ_CMD_CNT    32

#define HAL_DISP_UTILITY_CMDQ_DELAY_CMD     0xFFFF02
#define HAL_DISP_UTILITY_CMDQ_WAITDONE_CMD  0xFFFF04

#define HAL_DISP_UTILITY_CMDQ0_WAIT_DONE_EVENT(id) \
    ((id) == 0 ? E_MHAL_CMDQEVE_DISP0_INT : E_MHAL_CMDQEVE_DISP1_INT)

#define MHAL_CMDQ_ERROR_STATUS 0x1700

#define REG_DISP_LPLL_BASE          0x103700UL
#define REG_CLKGEN_BASE             0x103800UL
#define REG_HDMITX_ATOP_BASE        0x145A00UL
#define REG_DISP_DAC_BASE           0x145B00UL
#define REG_DISP_GP_CTRL_BASE       0x113700UL
#define REG_DISP_TOP_0_BASE         0x115000UL
#define REG_DISP_TOP_OP2_0_BASE     0x115100UL
#define REG_DISP_TOP_MACE_BASE      0x115200UL
#define REG_DISP_TOP_GAMMA_0_BASE   0x115300UL
#define REG_LCD_BASE                0x115400UL
#define REG_TVENCODER_BASE          0x115700UL
#define REG_DISP_TOP_1_BASE         0x116000UL
#define REG_DISP_TOP_OP2_1_BASE     0x116100UL
#define REG_DISP_TOP_GAMMA_1_BASE   0x116300UL
#define REG_DISP_HPQ_PEAKING_BASE   0x116F00UL
#define REG_DISP_MOPG_BK00_BASE     0x117000UL
#define REG_DISP_MOPG_BK01_BASE     0x117100UL
#define REG_DISP_MOPG_BK02_BASE     0x117200UL
#define REG_DISP_MOPS_BK0_BASE      0x117300UL
#define REG_DISP_MOP_ROT_BK0_BASE   0x117400UL
#define REG_DISP_MOPG_BK10_BASE     0x117500UL
#define REG_DISP_MOPG_BK11_BASE     0x117600UL
#define REG_DISP_MOPG_BK12_BASE     0x117700UL
#define REG_DISP_MOPS_BK1_BASE      0x117800UL
#define REG_DISP_MOP_ROT_BK1_BASE   0x117900UL
#define REG_LCD_MISC_BASE           0x115600UL
#define REG_DISP_DMA_BASE           0x115800UL

#define RIU_GET_ADDR(addr) ((void *)(gu32DispUtilityRiuBaseVir + ((addr) << 1)))

#define DrvDispOsSprintfStrcat(pDst, _fmt, _args...) \
    do                                               \
    {                                                \
        char tmpstr[1024];                           \
        sprintf(tmpstr, _fmt, ##_args);              \
        strcat((char *)(pDst), tmpstr);              \
    } while (0)

DrvDispOsMutexConfig_t gstDispUtilityMutexCfg;
long unsigned int u32DispUtilityCmdqInitFlag = 0;
HalDispUtilityCmdqContext_t gstDispUtilityCmdqCtx[HAL_DISP_UTILITY_CMDQ_NUM];
HalDispUtilityRegAccessMode_e geDispRegAccessMode[HAL_DISP_UTILITY_CMDQ_NUM] = {
    E_DISP_UTILITY_REG_ACCESS_CMDQ, E_DISP_UTILITY_REG_ACCESS_CMDQ, E_DISP_UTILITY_REG_ACCESS_CMDQ};
void *gpvRegBuffer = NULL;

static long unsigned int gu32DispUtilityRiuBaseVir = 0;

unsigned char HalDispUtilityAddWaitCmd(void *pvCtxIn);
unsigned char HalDispUtilityAddDelayCmd(void *pvCtxIn, short unsigned int u16PollingTime);
long unsigned int HalDispUtilityGetRegAccessMode(long unsigned int u32Id);

void _HalDispUtilitySetInitFlagByIdx(long unsigned int u32CtxId, unsigned char bEnable)
{
    if (bEnable)
    {
        u32DispUtilityCmdqInitFlag |= (1 << u32CtxId);
    }
    else
    {
        u32DispUtilityCmdqInitFlag &= ~(1 << u32CtxId);
    }
}

unsigned char _HalDispUtilityGetInitFlagByIdx(long unsigned int u32CtxId)
{
    return (u32DispUtilityCmdqInitFlag & (1 << u32CtxId)) ? 1 : 0;
}

long unsigned int _HalDispUtilityGetInitFlag(void)
{
    return u32DispUtilityCmdqInitFlag;
}

long unsigned int _HalDispUtilityTransTypeToBank(long unsigned int u32Type)
{
    long unsigned int u32BankAddr = 0;

    switch (u32Type)
    {
        case E_DISP_UTILITY_REG_DISP_DAC_BASE:
            u32BankAddr = REG_DISP_DAC_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_TOP_0_BASE:
            u32BankAddr = REG_DISP_TOP_0_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_TOP_OP2_0_BASE:
            u32BankAddr = REG_DISP_TOP_OP2_0_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_TOP_MACE_BASE:
            u32BankAddr = REG_DISP_TOP_MACE_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_TOP_GAMMA_0_BASE:
            u32BankAddr = REG_DISP_TOP_GAMMA_0_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_TOP_1_BASE:
            u32BankAddr = REG_DISP_TOP_1_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_TOP_OP2_1_BASE:
            u32BankAddr = REG_DISP_TOP_OP2_1_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_TOP_GAMMA_1_BASE:
            u32BankAddr = REG_DISP_TOP_GAMMA_1_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_MOPG_BK00_BASE:
            u32BankAddr = REG_DISP_MOPG_BK00_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_MOPG_BK01_BASE:
            u32BankAddr = REG_DISP_MOPG_BK01_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_MOPG_BK02_BASE:
            u32BankAddr = REG_DISP_MOPG_BK02_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_MOPS_BK0_BASE:
            u32BankAddr = REG_DISP_MOPS_BK0_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_MOP_ROT_BK0_BASE:
            u32BankAddr = REG_DISP_MOP_ROT_BK0_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_MOPG_BK10_BASE:
            u32BankAddr = REG_DISP_MOPG_BK10_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_MOPG_BK11_BASE:
            u32BankAddr = REG_DISP_MOPG_BK11_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_MOPG_BK12_BASE:
            u32BankAddr = REG_DISP_MOPG_BK12_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_MOPS_BK1_BASE:
            u32BankAddr = REG_DISP_MOPS_BK1_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_MOP_ROT_BK1_BASE:
            u32BankAddr = REG_DISP_MOP_ROT_BK1_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_DMA_BASE:
            u32BankAddr = REG_DISP_DMA_BASE;
            break;
        case E_DISP_UTILITY_REG_CLKGEN_BASE:
            u32BankAddr = REG_CLKGEN_BASE;
            break;
        case E_DISP_UTILITY_REG_LCD_MISC_BASE:
            u32BankAddr = REG_LCD_MISC_BASE;
            break;
        case E_DISP_UTILITY_REG_TVENC_BASE:
            u32BankAddr = REG_TVENCODER_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_LPLL_BASE:
            u32BankAddr = REG_DISP_LPLL_BASE;
        case E_DISP_UTILITY_REG_HDMITX_ATOP_BASE:
            u32BankAddr = REG_HDMITX_ATOP_BASE;
            break;
        case E_DISP_UTILITY_REG_DISP_HPQ_PEAKING_BASE:
            u32BankAddr = REG_DISP_HPQ_PEAKING_BASE;
            break;
        default:
            u32BankAddr = 0;
            break;
    }

    return u32BankAddr;
}

long unsigned int _HalDispUtilityTransBankToType(long unsigned int u32Bank, long unsigned int u32CtxId)
{
    HalDispUtilityRegConfigType_e enType = E_DISP_UTILITY_REG_CONFIG_NUM;

    switch (u32Bank)
    {
        case REG_DISP_DAC_BASE:
            enType = E_DISP_UTILITY_REG_DISP_DAC_BASE;
            break;
        case REG_DISP_TOP_0_BASE:
            enType = E_DISP_UTILITY_REG_DISP_TOP_0_BASE;
            break;
        case REG_DISP_TOP_OP2_0_BASE:
            enType = E_DISP_UTILITY_REG_DISP_TOP_OP2_0_BASE;
            break;
        case REG_DISP_TOP_MACE_BASE:
            enType = E_DISP_UTILITY_REG_DISP_TOP_MACE_BASE;
            break;
        case REG_DISP_TOP_GAMMA_0_BASE:
            enType = E_DISP_UTILITY_REG_DISP_TOP_GAMMA_0_BASE;
            break;
        case REG_DISP_TOP_1_BASE:
            enType = E_DISP_UTILITY_REG_DISP_TOP_1_BASE;
            break;
        case REG_DISP_TOP_OP2_1_BASE:
            enType = E_DISP_UTILITY_REG_DISP_TOP_OP2_1_BASE;
            break;
        case REG_DISP_TOP_GAMMA_1_BASE:
            enType = E_DISP_UTILITY_REG_DISP_TOP_GAMMA_1_BASE;
            break;
        case REG_DISP_MOPG_BK00_BASE:
            enType = E_DISP_UTILITY_REG_DISP_MOPG_BK00_BASE;
            break;
        case REG_DISP_MOPG_BK01_BASE:
            enType = E_DISP_UTILITY_REG_DISP_MOPG_BK01_BASE;
            break;
        case REG_DISP_MOPG_BK02_BASE:
            enType = E_DISP_UTILITY_REG_DISP_MOPG_BK02_BASE;
            break;
        case REG_DISP_MOPS_BK0_BASE:
            enType = E_DISP_UTILITY_REG_DISP_MOPS_BK0_BASE;
            break;
        case REG_DISP_MOP_ROT_BK0_BASE:
            enType = E_DISP_UTILITY_REG_DISP_MOP_ROT_BK0_BASE;
            break;
        case REG_DISP_MOPG_BK10_BASE:
            enType = E_DISP_UTILITY_REG_DISP_MOPG_BK10_BASE;
            break;
        case REG_DISP_MOPG_BK11_BASE:
            enType = E_DISP_UTILITY_REG_DISP_MOPG_BK11_BASE;
            break;
        case REG_DISP_MOPG_BK12_BASE:
            enType = E_DISP_UTILITY_REG_DISP_MOPG_BK12_BASE;
            break;
        case REG_DISP_MOPS_BK1_BASE:
            enType = E_DISP_UTILITY_REG_DISP_MOPS_BK1_BASE;
            break;
        case REG_DISP_MOP_ROT_BK1_BASE:
            enType = E_DISP_UTILITY_REG_DISP_MOP_ROT_BK1_BASE;
            break;
        case REG_DISP_DMA_BASE:
            enType = E_DISP_UTILITY_REG_DISP_DMA_BASE;
            break;
        case REG_CLKGEN_BASE:
            enType = E_DISP_UTILITY_REG_CLKGEN_BASE;
            break;
        case REG_LCD_MISC_BASE:
            enType = E_DISP_UTILITY_REG_LCD_MISC_BASE;
            break;
        case REG_TVENCODER_BASE:
            enType = E_DISP_UTILITY_REG_TVENC_BASE;
            break;
        case REG_DISP_LPLL_BASE:
            enType = E_DISP_UTILITY_REG_DISP_LPLL_BASE;
            break;
        case REG_HDMITX_ATOP_BASE:
            enType = E_DISP_UTILITY_REG_HDMITX_ATOP_BASE;
            break;
        case REG_DISP_HPQ_PEAKING_BASE:
            enType = E_DISP_UTILITY_REG_DISP_HPQ_PEAKING_BASE;
            break;
        default:
            enType = E_DISP_UTILITY_REG_CONFIG_NUM;
            DISP_ERR("%s %d, Unknown Bank: %lx\n", __FUNCTION__, 243, u32Bank);
            break;
    }

    return (long unsigned int)enType;
}

void _HalDispUtilityReadBankCpyToBuffer(HalDispUtilityRegConfigType_e enType)
{
    long unsigned int u32Bank = 0;
    void *pvBankAddr = NULL;

    if (gpvRegBuffer)
    {
        u32Bank    = _HalDispUtilityTransTypeToBank(enType);
        pvBankAddr = RIU_GET_ADDR(u32Bank);

        DrvDispOsObtainMutex(&gstDispUtilityMutexCfg);
        memcpy((void *)(gpvRegBuffer + (HAL_DISP_UTILITY_REG_BANK_SIZE * enType)), (void *)pvBankAddr,
               HAL_DISP_UTILITY_REG_BANK_SIZE);
        DrvDispOsReleaseMutex(&gstDispUtilityMutexCfg);

        DISP_DBG(DISP_DBG_LEVEL_UTILITY_CMDQ, "%s %d, Type [%d] Bank [%lx] Addr [%lx]\n", __FUNCTION__, 264,
                 enType, u32Bank, (long unsigned int)pvBankAddr);

        if (DISP_DBG_CHECK(DISP_DBG_LEVEL_UTILITY_CMDQ))
        {
            unsigned char *pu8Src    = DrvDispOsMemAlloc(512 * 8);
            unsigned char *pu8RegBuf = (unsigned char *)(gpvRegBuffer + (HAL_DISP_UTILITY_REG_BANK_SIZE * enType));
            short unsigned int idx;

            if (pu8Src)
            {
                DrvDispOsSprintfStrcat(pu8Src, "Bank:%lx\n", u32Bank);
                for (idx = 0; idx < 0x80; idx++)
                {
                    if ((idx % 8) == 0)
                    {
                        DrvDispOsSprintfStrcat(pu8Src, "%02X: ", idx);
                    }

                    DrvDispOsSprintfStrcat(pu8Src, "0x%02X%02X ", pu8RegBuf[idx * 4 + 1], pu8RegBuf[idx * 4]);

                    if (((idx + 1) % 8) == 0)
                    {
                        DrvDispOsSprintfStrcat(pu8Src, "\n");
                    }
                }
                DISP_DBG(DISP_DBG_LEVEL_UTILITY_CMDQ, "%s\n", pu8Src);
                DrvDispOsMemRelease(pu8Src);
            }
        }
    }
}

void _HalDispUtilityReadBufferCpyToBank(HalDispUtilityRegConfigType_e enType)
{
    long unsigned int u32Bank = 0;
    void *pvBankAddr = NULL;

    if (gpvRegBuffer)
    {
        u32Bank    = _HalDispUtilityTransTypeToBank(enType);
        pvBankAddr = RIU_GET_ADDR(u32Bank);

        DrvDispOsObtainMutex(&gstDispUtilityMutexCfg);
        memcpy((void *)pvBankAddr, (void *)(gpvRegBuffer + (HAL_DISP_UTILITY_REG_BANK_SIZE * enType)),
               HAL_DISP_UTILITY_REG_BANK_SIZE);
        DrvDispOsReleaseMutex(&gstDispUtilityMutexCfg);

        DISP_DBG(DISP_DBG_LEVEL_UTILITY_CMDQ, "%s %d, Type [%d] Bank [%lx] Addr [%lx]\n", __FUNCTION__, 312,
                 enType, u32Bank, (long unsigned int)pvBankAddr);
    }
}

long unsigned int _HalDispUtilityGetMaxType(void)
{
    return (long unsigned int)E_DISP_UTILITY_REG_CONFIG_NUM;
}

void *_HalDispUtilityGetRegBuffer(HalDispUtilityCmdqContext_t *pstCmdqCtx)
{
    return pstCmdqCtx->pvRegBuffer;
}

void *_HalDispUtilityGetDirectCmdqBuffer(HalDispUtilityCmdqContext_t *pstCmdqCtx)
{
    return pstCmdqCtx->pvDirectCmdqBuffer;
}

void *_HalDispUtilityGetDirectCmdqCnt(HalDispUtilityCmdqContext_t *pstCmdqCtx)
{
    return (void *)&pstCmdqCtx->u32DirectCmdqCnt;
}

void *_HalDispUtilityGetCmdqCmdBuffer(HalDispUtilityCmdqContext_t *pstCmdqCtx)
{
    return pstCmdqCtx->pvCmdqCmdBuffer;
}

void *_HalDispUtilityGetCmdqCmdCnt(HalDispUtilityCmdqContext_t *pstCmdqCtx)
{
    return (void *)&pstCmdqCtx->u32CmdqCmdCnt;
}

void _HalDispUtilityFillCmdqStruct(HalDispUtilityInquire_t *pstInq, long unsigned int u32Reg, short unsigned int u16Val,
                                   short unsigned int u16Mask, void *pCtx)
{
    long unsigned int u32Bank = 0;
    HalDispUtilityCmdqContext_t *pvCmdqCtx = (HalDispUtilityCmdqContext_t *)pCtx;

    u32Bank = (u32Reg & 0xFFFF00);

    pstInq->enType        = _HalDispUtilityTransBankToType(u32Bank, (long unsigned int)pvCmdqCtx->s32CmdqId);
    pstInq->u32TypeMax    = _HalDispUtilityGetMaxType();
    pstInq->stCmd.u32Addr = u32Reg;
    pstInq->stCmd.u16Mask = u16Mask;
    pstInq->stCmd.u16Data = u16Val;
    pstInq->bSet          = (pstInq->enType < pstInq->u32TypeMax) ? 1 : 0;
    pstInq->pCtx          = pCtx;
}

short unsigned int _HalDispUtilityReadRegBuffer(long unsigned int u32Reg, void *pvRegBuffer, long unsigned int u32CtxId)
{
    long unsigned int u32Bank = 0;
    short unsigned int u16Addr = 0;
    short unsigned int *pu16BankAddr = NULL;
    long unsigned int u32Type = 0;
    long unsigned int u32TypeMax = 0;

    if (pvRegBuffer)
    {
        u32Bank = (u32Reg & 0xFFFF00);
        u16Addr = (short unsigned int)(u32Reg & 0xFF);

        u32Type    = _HalDispUtilityTransBankToType(u32Bank, u32CtxId);
        u32TypeMax = _HalDispUtilityGetMaxType();

        if (u32Type < u32TypeMax)
        {
            pu16BankAddr = (short unsigned int *)(pvRegBuffer + (HAL_DISP_UTILITY_REG_BANK_SIZE * u32Type) + (u16Addr << 1));
            return *pu16BankAddr;
        }
        else
        {
            DISP_ERR("%s %d, Type [%ld] Wrong\n", __FUNCTION__, 386, u32Type);
            return 0;
        }
    }
    else
    {
        return 0;
    }
}

unsigned char _HalDispUtilityWrite1ByteRegBuffer(HalDispUtilityInquire_t *pstInq)
{
    short unsigned int u16Addr = 0;
    unsigned char *pu8BankAddr = NULL;
    void *pvRegBuffer = NULL;

    pvRegBuffer = _HalDispUtilityGetRegBuffer(((HalDispUtilityCmdqContext_t *)(pstInq->pCtx)));
    u16Addr     = (short unsigned int)(pstInq->stCmd.u32Addr & 0xFF);

    if (pstInq->bSet && pvRegBuffer)
    {
        pu8BankAddr = (unsigned char *)(pvRegBuffer + (HAL_DISP_UTILITY_REG_BANK_SIZE * pstInq->enType) + (u16Addr));
        DISP_DBG(DISP_DBG_LEVEL_UTILITY_CMDQ,
                 "%s %d, W1Byte : Reg [%06lx] Val [%02hx] Mask [%02hx] OriRegVal [%02hx]\n", __FUNCTION__, 409,
                 pstInq->stCmd.u32Addr, (unsigned char)pstInq->stCmd.u16Data, (unsigned char)pstInq->stCmd.u16Mask,
                 (unsigned char)*pu8BankAddr);

        if (pstInq->stCmd.u16Mask == 0xFF)
        {
            *pu8BankAddr = (unsigned char)pstInq->stCmd.u16Data;
        }
        else
        {
            *pu8BankAddr = (unsigned char)(((unsigned char)(pstInq->stCmd.u16Data & pstInq->stCmd.u16Mask))
                                           | (*pu8BankAddr & ((unsigned char)(~pstInq->stCmd.u16Mask))));
        }

        return 1;
    }
    else
    {
        return 0;
    }
}

short unsigned int _HalDispUtilityWrite2ByteRegBuffer(HalDispUtilityInquire_t *pstInq)
{
    short unsigned int u16Addr = 0;
    short unsigned int *pu16BankAddr = NULL;
    void *pvRegBuffer = NULL;

    pvRegBuffer = _HalDispUtilityGetRegBuffer(((HalDispUtilityCmdqContext_t *)(pstInq->pCtx)));
    u16Addr     = (short unsigned int)(pstInq->stCmd.u32Addr & 0xFF);

    if (pstInq->bSet && pvRegBuffer)
    {
        pu16BankAddr = (short unsigned int *)(pvRegBuffer + (HAL_DISP_UTILITY_REG_BANK_SIZE * pstInq->enType) + (u16Addr));
        DISP_DBG(DISP_DBG_LEVEL_UTILITY_CMDQ, "%s %d, W2Byte : Reg [%lx] Val [%04hx] Mask [%04hx] OriRegVal [%04hx]\n",
                 __FUNCTION__, 442, pstInq->stCmd.u32Addr, pstInq->stCmd.u16Data, pstInq->stCmd.u16Mask,
                 *pu16BankAddr);

        if (pstInq->stCmd.u16Mask == 0xFFFF)
        {
            *pu16BankAddr = pstInq->stCmd.u16Data;
        }
        else
        {
            *pu16BankAddr = (short unsigned int)((pstInq->stCmd.u16Data & pstInq->stCmd.u16Mask)
                                                 | (*pu16BankAddr & (~pstInq->stCmd.u16Mask)));
        }

        return 1;
    }
    else
    {
        DISP_ERR("%s %d, W2Byte Fail : Type [%d] MaxType [%lu] Reg [%lx] Val [%hx] Mask [%hx]\n", __FUNCTION__,
                 459, pstInq->enType, pstInq->u32TypeMax, pstInq->stCmd.u32Addr, pstInq->stCmd.u16Data,
                 pstInq->stCmd.u16Mask);
        return 0;
    }
}

unsigned char _HalDispUtilityAddWriteRegCmdqMaskMulti(MHAL_CMDQ_CmdqInterface_t *pstCmdqInf, void *pvCmdqBuffer,
                                                      long unsigned int u32CmdqCmdCnt)
{
    unsigned char bRet = 1;
    long int s32CmdqRet = 0;
    long unsigned int u32CmdqState = 0;
    long unsigned int i = 0;
    HalDispUtilityCmdReg_t *pstCmdReg = NULL;

    if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_ReadStatusCmdq && pvCmdqBuffer && u32CmdqCmdCnt)
    {
        DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP, "%s %d, Cnt:%ld, Buff:%p\n", __FUNCTION__, 476, u32CmdqCmdCnt,
                 pvCmdqBuffer);

        for (i = 0; i < u32CmdqCmdCnt; i++)
        {
            pstCmdReg = (HalDispUtilityCmdReg_t *)(pvCmdqBuffer + (i * sizeof(HalDispUtilityCmdReg_t)));
            DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP, "%s %d, Addr [0x%04lx%02lx] Val [0x%04x] Mask [0x%04x]\n",
                     __FUNCTION__, 482, (pstCmdReg->u32Addr & 0xFFFF00) >> 8, (pstCmdReg->u32Addr & 0xFF) >> 1,
                     pstCmdReg->u16Data, pstCmdReg->u16Mask);
        }

        while (0 == (s32CmdqRet = pstCmdqInf->MHAL_CMDQ_CheckBufAvailable(pstCmdqInf, u32CmdqCmdCnt + 10)))
        {
            s32CmdqRet = pstCmdqInf->MHAL_CMDQ_ReadStatusCmdq(pstCmdqInf, (MS_U32 *)&u32CmdqState);

            if ((u32CmdqState & MHAL_CMDQ_ERROR_STATUS) != 0)
            {
                DISP_ERR("%s %d, Cmdq Status Error\n", __FUNCTION__, 500);
                pstCmdqInf->MHAL_CMDQ_CmdqResetEngine(pstCmdqInf);
            }
        }

        s32CmdqRet = pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti(pstCmdqInf, (MHAL_CMDQ_MultiCmdBufMask_t *)pvCmdqBuffer,
                                                                 u32CmdqCmdCnt);
        if (s32CmdqRet < u32CmdqCmdCnt)
        {
            DISP_ERR("%s %d, DirectCmdqTbl Cmdq Write Multi Fail, Ret [%ld] Cnt [%ld]\n", __FUNCTION__, 511,
                     s32CmdqRet, u32CmdqCmdCnt);
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, pstCmdqInf:%p, CmdqCnt:%ld, Buffer:%p\n", __FUNCTION__, 518, pstCmdqInf, u32CmdqCmdCnt,
                 pvCmdqBuffer);
    }
    return bRet;
}

void _HalDispUtilityDirectCmdqWriteWithCmdqCmd(void *pvCtxIn)
{
    long unsigned int i = 0;
    HalDispUtilityCmdqCmd_t *pstCmdqCmdPre = NULL;
    HalDispUtilityCmdqCmd_t *pstCmdqCmdCur = NULL;
    HalDispUtilityCmdReg_t *pvCmdqBuffer = NULL;
    HalDispUtilityCmdqContext_t *pstCmdqCtx = (HalDispUtilityCmdqContext_t *)pvCtxIn;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf = NULL;
    long unsigned int *pu32DirectCmdqCnt = NULL;
    void *pvDirctCmdqBuffer = NULL;
    long unsigned int *pu32CmdqCmdCnt = NULL;
    void *pvCmdqCmdBuffer = NULL;
    long unsigned int u32CmdqBufferCnt = 0;

    pstCmdqInf = pstCmdqCtx->pvCmdqInf;

    pvDirctCmdqBuffer = _HalDispUtilityGetDirectCmdqBuffer(pstCmdqCtx);
    pu32DirectCmdqCnt = _HalDispUtilityGetDirectCmdqCnt(pstCmdqCtx);

    pvCmdqCmdBuffer = _HalDispUtilityGetCmdqCmdBuffer(pstCmdqCtx);
    pu32CmdqCmdCnt  = _HalDispUtilityGetCmdqCmdCnt(pstCmdqCtx);

    DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP, "%s %d, CmdqCmdCnt:%ld, DirectCmdqCnt:%ld\n", __FUNCTION__, 547,
             *pu32CmdqCmdCnt, *pu32DirectCmdqCnt);

    for (i = 0; i < *pu32CmdqCmdCnt; i++)
    {
        pstCmdqCmdPre = i > 0 ? (HalDispUtilityCmdqCmd_t *)(pvCmdqCmdBuffer + ((i - 1) * sizeof(HalDispUtilityCmdqCmd_t)))
                              : NULL;

        pstCmdqCmdCur = (HalDispUtilityCmdqCmd_t *)(pvCmdqCmdBuffer + (i * sizeof(HalDispUtilityCmdqCmd_t)));

        if (pstCmdqCmdPre)
        {
            u32CmdqBufferCnt = pstCmdqCmdCur->u32CmdqBufIdx - pstCmdqCmdPre->u32CmdqBufIdx;
            pvCmdqBuffer     = (HalDispUtilityCmdReg_t *)(pvDirctCmdqBuffer
                                                      + (pstCmdqCmdPre->u32CmdqBufIdx * sizeof(HalDispUtilityCmdReg_t)));
        }
        else
        {
            u32CmdqBufferCnt = pstCmdqCmdCur->u32CmdqBufIdx;
            pvCmdqBuffer     = (HalDispUtilityCmdReg_t *)pvDirctCmdqBuffer;
        }

        if (u32CmdqBufferCnt)
        {
            _HalDispUtilityAddWriteRegCmdqMaskMulti(pstCmdqInf, (void *)pvCmdqBuffer, u32CmdqBufferCnt);
        }

        if (pstCmdqCmdCur->u32Addr == HAL_DISP_UTILITY_CMDQ_DELAY_CMD)
        {
            HalDispUtilityAddDelayCmd(pvCtxIn, pstCmdqCmdCur->u32Time);
        }
        else if (pstCmdqCmdCur->u32Addr == HAL_DISP_UTILITY_CMDQ_WAITDONE_CMD)
        {
            DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP, "%s %d, WaitDone\n", __FUNCTION__, 582);
            HalDispUtilityAddWaitCmd(pvCtxIn);
        }
        else
        {
            DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP,
                     "%s %d, PollCmd [0x%04lx%02lx] Val [0x%04x] Mask [0x%04x] Time [%lx]\n", __FUNCTION__, 588,
                     (pstCmdqCmdCur->u32Addr & 0xFFFF00) >> 8, (pstCmdqCmdCur->u32Addr & 0xFF) >> 1,
                     pstCmdqCmdCur->u16Data, pstCmdqCmdCur->u16Mask, pstCmdqCmdCur->u32Time);

            HalDispUtilityPollWait((void *)pstCmdqInf, pstCmdqCmdCur->u32Addr, pstCmdqCmdCur->u16Data,
                                   pstCmdqCmdCur->u16Mask, pstCmdqCmdCur->u32Time, pstCmdqCmdCur->bPollEq);
        }
    }

    u32CmdqBufferCnt = *pu32DirectCmdqCnt - pstCmdqCmdCur->u32CmdqBufIdx;
    pvCmdqBuffer = (void *)(pvDirctCmdqBuffer + (pstCmdqCmdCur->u32CmdqBufIdx * sizeof(HalDispUtilityCmdReg_t)));

    if (u32CmdqBufferCnt)
    {
        _HalDispUtilityAddWriteRegCmdqMaskMulti(pstCmdqInf, pvCmdqBuffer, u32CmdqBufferCnt);
    }
}

unsigned char HalDispUtilityInit(long unsigned int u32CtxId)
{
    unsigned char bRet = 1;
    short unsigned int i;

    if (u32CtxId > HAL_DISP_UTILITY_CMDQ_NUM)
    {
        DISP_ERR("%s %d, CtxId(%ld) is bigger than CMDQ NUM (%d)\n", __FUNCTION__, 624, u32CtxId,
                 HAL_DISP_UTILITY_CMDQ_NUM);
    }

    if (_HalDispUtilityGetInitFlagByIdx(u32CtxId))
    {
        DISP_DBG(DISP_DBG_LEVEL_UTILITY_CMDQ, "%s %d, CmdqCtx (%ld) already Init\n", __FUNCTION__, 630, u32CtxId);
        return 1;
    }
    else
    {
        if (_HalDispUtilityGetInitFlag() == 0)
        {
            gu32DispUtilityRiuBaseVir = DISP_OS_VIR_RIUBASE;
            if (DrvDispOsCreateMutex(&gstDispUtilityMutexCfg) == 0)
            {
                DISP_ERR("%s %d, Create Mutex Fail\n", __FUNCTION__, 640);
                return 0;
            }

            gpvRegBuffer = DrvDispOsMemAlloc(HAL_DISP_UTILITY_REG_BANK_NUM * HAL_DISP_UTILITY_REG_BANK_SIZE);
            if (gpvRegBuffer == NULL)
            {
                DISP_ERR("%s %d, Memalloc RegBuffer Fail\n", __FUNCTION__, 647);
                return 0;
            }
        }

        gstDispUtilityCmdqCtx[u32CtxId].s32CmdqId   = u32CtxId;
        gstDispUtilityCmdqCtx[u32CtxId].pvRegBuffer = gpvRegBuffer;

        gstDispUtilityCmdqCtx[u32CtxId].u16RegFlipCnt  = 0;
        gstDispUtilityCmdqCtx[u32CtxId].u16SyncCnt     = 0;
        gstDispUtilityCmdqCtx[u32CtxId].u16WaitDoneCnt = 0;
        gstDispUtilityCmdqCtx[u32CtxId].bEnSyncCnt     = 0;

        memset(gstDispUtilityCmdqCtx[u32CtxId].pvRegBuffer, 0,
               HAL_DISP_UTILITY_REG_BANK_NUM * HAL_DISP_UTILITY_REG_BANK_SIZE);

        gstDispUtilityCmdqCtx[u32CtxId].u32DirectCmdqCnt = 0;
        gstDispUtilityCmdqCtx[u32CtxId].pvDirectCmdqBuffer =
            DrvDispOsMemAlloc(sizeof(HalDispUtilityCmdReg_t) * HAL_DISP_UTILITY_DIRECT_CMDQ_CNT);

        if (gstDispUtilityCmdqCtx[u32CtxId].pvDirectCmdqBuffer == NULL)
        {
            bRet = 0;
            DISP_ERR("%s %d, Cmdq:%ld, DirectCmdqBUffer Memallc Failn", __FUNCTION__, 668, u32CtxId);
        }

        if (DrvDispOsCreateMutex(&gstDispUtilityCmdqCtx[u32CtxId].stMutxCfg) == 0)
        {
            bRet = 0;
            DISP_ERR("%s %d, CreateMutex Fail\n", __FUNCTION__, 674);
        }

        gstDispUtilityCmdqCtx[u32CtxId].u32CmdqCmdCnt = 0;
        gstDispUtilityCmdqCtx[u32CtxId].pvCmdqCmdBuffer =
            DrvDispOsMemAlloc(sizeof(HalDispUtilityCmdqCmd_t) * HAL_DISP_UTILITY_CMDQ_CMD_CNT);

        if (gstDispUtilityCmdqCtx[u32CtxId].pvCmdqCmdBuffer == NULL)
        {
            bRet = 0;
            DISP_ERR("%s %d, Cmdq:%ld, PollCmdq Buffer Memallc Failn", __FUNCTION__, 684, u32CtxId);
        }

        if (_HalDispUtilityGetInitFlag() == 0)
        {
            for (i = 0; i < E_DISP_UTILITY_REG_CONFIG_NUM; i++)
            {
                _HalDispUtilityReadBankCpyToBuffer(i);
            }
        }

        _HalDispUtilitySetInitFlagByIdx(u32CtxId, 1);
    }

    return bRet;
}

unsigned char HalDispUtilityDeInit(long unsigned int u32CtxId)
{
    if (_HalDispUtilityGetInitFlagByIdx(u32CtxId))
    {
        gstDispUtilityCmdqCtx[u32CtxId].s32CmdqId      = -1;
        gstDispUtilityCmdqCtx[u32CtxId].u16RegFlipCnt  = 0;
        gstDispUtilityCmdqCtx[u32CtxId].u16SyncCnt     = 0;
        gstDispUtilityCmdqCtx[u32CtxId].u16WaitDoneCnt = 0;
        gstDispUtilityCmdqCtx[u32CtxId].bEnSyncCnt     = 0;
        gstDispUtilityCmdqCtx[u32CtxId].pvCmdqInf      = NULL;

        gstDispUtilityCmdqCtx[u32CtxId].u32CmdqCmdCnt = 0;
        DrvDispOsMemRelease(gstDispUtilityCmdqCtx[u32CtxId].pvCmdqCmdBuffer);

        gstDispUtilityCmdqCtx[u32CtxId].u32DirectCmdqCnt = 0;
        DrvDispOsMemRelease(gstDispUtilityCmdqCtx[u32CtxId].pvDirectCmdqBuffer);

        _HalDispUtilitySetInitFlagByIdx(u32CtxId, 0);
        DrvDispOsDestroyMutex(&gstDispUtilityCmdqCtx[u32CtxId].stMutxCfg);
    }

    if (_HalDispUtilityGetInitFlag() == 0)
    {
        DrvDispOsMemRelease(gpvRegBuffer);
        DrvDispOsDestroyMutex(&gstDispUtilityMutexCfg);
    }

    return 1;
}

unsigned char HalDispUtilityGetCmdqContext(void **pvCtx, long unsigned int u32CtxId)
{
    unsigned char bRet = 1;

    if (u32DispUtilityCmdqInitFlag)
    {
        *pvCtx = (void *)&gstDispUtilityCmdqCtx[u32CtxId];
    }
    else
    {
        *pvCtx = NULL;
        bRet   = 0;
        DISP_ERR("%s %d, No Disp Utility Init\n", __FUNCTION__, 744);
    }
    return bRet;
}

void HalDispUtilitySetCmdqInf(void *pCmdqInf, long unsigned int u32CtxId)
{
    gstDispUtilityCmdqCtx[u32CtxId].pvCmdqInf = pCmdqInf;
}

short unsigned int HalDispUtilityR2BYTEDirect(long unsigned int u32Reg)
{
    short unsigned int u16RetVal = 0;

    u16RetVal = R2BYTE(u32Reg);
    return u16RetVal;
}

short unsigned int HalDispUtilityR2BYTEMaskDirect(long unsigned int u32Reg, short unsigned int u16Mask)
{
    short unsigned int u16RetVal = 0;

    u16RetVal = R2BYTEMSK(u32Reg, u16Mask);
    return u16RetVal;
}

long unsigned int HalDispUtilityR4BYTEDirect(long unsigned int u32Reg)
{
    long unsigned int u32RetVal = 0;

    u32RetVal = R4BYTE(u32Reg);
    return u32RetVal;
}

short unsigned int HalDispUtilityR2BYTERegBuf(long unsigned int u32Reg, void *pvCtxIn)
{
    short unsigned int u16RetVal = 0;
    void *pvRegBuffer = NULL;
    HalDispUtilityCmdqContext_t *pstCmdqCtx = (HalDispUtilityCmdqContext_t *)pvCtxIn;

    pvRegBuffer = _HalDispUtilityGetRegBuffer(pstCmdqCtx);
    if (pvRegBuffer)
    {
        u16RetVal = _HalDispUtilityReadRegBuffer(u32Reg, pvRegBuffer, (long unsigned int)pstCmdqCtx->s32CmdqId);
    }
    return u16RetVal;
}

void HalDispUtilityWBYTEMSKRegBuf(long unsigned int u32Reg, unsigned char u8Val, unsigned char u8Mask, void *pvCtxIn)
{
    HalDispUtilityInquire_t stInq;
    short unsigned int u16Val = 0, u16Mask = 0;

    u16Val  = u8Val;
    u16Mask = u8Mask;
    _HalDispUtilityFillCmdqStruct(&stInq, u32Reg, u16Val, u16Mask, pvCtxIn);
    _HalDispUtilityWrite1ByteRegBuffer(&stInq);
}

void HalDispUtilityWBYTEMSKInquireBuf(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask,
                                      void *pvCtxIn)
{
    HalDispUtilityInquire_t stInq;

    _HalDispUtilityFillCmdqStruct(&stInq, u32Reg, u16Val, u16Mask, pvCtxIn);

    _HalDispUtilityWrite1ByteRegBuffer(&stInq);

    if (stInq.stCmd.u32Addr & 0x01)
    {
        stInq.stCmd.u32Addr = stInq.stCmd.u32Addr & 0xFFFFFFFE;
        stInq.stCmd.u16Data = stInq.stCmd.u16Data << 8;
        stInq.stCmd.u16Mask = stInq.stCmd.u16Mask << 8;
    }

    HalDispUtilityW2BYTEMSKDirectCmdq(pvCtxIn, stInq.stCmd.u32Addr, stInq.stCmd.u16Data, stInq.stCmd.u16Mask);
}

void HalDispUtilityWBYTEMSKDirect(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask,
                                  void *pvCtxIn)
{
    HalDispUtilityWBYTEMSKRegBuf(u32Reg, (unsigned char)u16Val, (unsigned char)u16Mask, pvCtxIn);
    WBYTEMSK(u32Reg, (unsigned char)u16Val, (unsigned char)u16Mask);
}

void HalDispUtilityWBYTEMSK(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask,
                            void *pvCtxIn)
{
    HalDispUtilityCmdqContext_t *pstCmdqCtx = (HalDispUtilityCmdqContext_t *)pvCtxIn;

    if (HalDispUtilityGetRegAccessMode(pstCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CMDQ)
    {
        HalDispUtilityWBYTEMSKInquireBuf(u32Reg, u16Val, u16Mask, pvCtxIn);
    }
    else
    {
        HalDispUtilityWBYTEMSKDirect(u32Reg, u16Val, u16Mask, pvCtxIn);
    }
}

void HalDispUtilityW2BYTEMSKRegBuf(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask,
                                   void *pvCtxIn)
{
    HalDispUtilityInquire_t stInq;

    _HalDispUtilityFillCmdqStruct(&stInq, u32Reg, u16Val, u16Mask, pvCtxIn);
    _HalDispUtilityWrite2ByteRegBuffer(&stInq);
}

void HalDispUtilityW2BYTEInqireBuf(long unsigned int u32Reg, short unsigned int u16Val, void *pvCtxIn)
{
    HalDispUtilityInquire_t stInq;

    _HalDispUtilityFillCmdqStruct(&stInq, u32Reg, u16Val, 0xFFFF, pvCtxIn);

    _HalDispUtilityWrite2ByteRegBuffer(&stInq);

    HalDispUtilityW2BYTEMSKDirectCmdq(pvCtxIn, stInq.stCmd.u32Addr, stInq.stCmd.u16Data, stInq.stCmd.u16Mask);
}

void HalDispUtilityW2BYTEDirect(long unsigned int u32Reg, short unsigned int u16Val, void *pvCtxIn)
{
    HalDispUtilityW2BYTEMSKRegBuf(u32Reg, u16Val, 0xFFFF, pvCtxIn);
    W2BYTE(u32Reg, u16Val);
}

void HaDisplUtilityW2BYTE(long unsigned int u32Reg, short unsigned int u16Val, void *pvCtxIn)
{
    HalDispUtilityCmdqContext_t *pstCmdqCtx = (HalDispUtilityCmdqContext_t *)pvCtxIn;

    if (HalDispUtilityGetRegAccessMode(pstCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CMDQ)
    {
        HalDispUtilityW2BYTEInqireBuf(u32Reg, u16Val, pvCtxIn);
    }
    else
    {
        HalDispUtilityW2BYTEDirect(u32Reg, u16Val, pvCtxIn);
    }
}

void HalDispUtilityW2BYTEMSKInquireBuf(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask,
                                       void *pvCtxIn)
{
    HalDispUtilityInquire_t stInq;

    _HalDispUtilityFillCmdqStruct(&stInq, u32Reg, u16Val, u16Mask, pvCtxIn);

    _HalDispUtilityWrite2ByteRegBuffer(&stInq);

    HalDispUtilityW2BYTEMSKDirectCmdq(pvCtxIn, stInq.stCmd.u32Addr, stInq.stCmd.u16Data, stInq.stCmd.u16Mask);
}

void HalDispUtilityW2BYTEMSKDirect(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask,
                                   void *pvCtxIn)
{
    HalDispUtilityW2BYTEMSKRegBuf(u32Reg, u16Val, u16Mask, pvCtxIn);
    W2BYTEMSK(u32Reg, u16Val, u16Mask);
}

void HalDispUtilityW2BYTEMSK(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask,
                             void *pvCtxIn)
{
    HalDispUtilityCmdqContext_t *pstCmdqCtx = (HalDispUtilityCmdqContext_t *)pvCtxIn;

    if (HalDispUtilityGetRegAccessMode(pstCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CMDQ)
    {
        HalDispUtilityW2BYTEMSKInquireBuf(u32Reg, u16Val, u16Mask, pvCtxIn);
    }
    else
    {
        HalDispUtilityW2BYTEMSKDirect(u32Reg, u16Val, u16Mask, pvCtxIn);
    }
}

void HalDispUtilityAddW2BYTEMSK(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask,
                                void *pvCtxIn)
{
    HalDispUtilityCmdqContext_t *pstCmdqCtx = (HalDispUtilityCmdqContext_t *)pvCtxIn;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf = NULL;
    HalDispUtilityCmdReg_t stCmdReg;

    if (pstCmdqCtx)
    {
        pstCmdqInf = pstCmdqCtx->pvCmdqInf;
    }

    stCmdReg.u32Addr = u32Reg;
    stCmdReg.u16Data = u16Val;
    stCmdReg.u16Mask = u16Mask;

    if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti)
    {
        _HalDispUtilityAddWriteRegCmdqMaskMulti(pstCmdqInf, (void *)&stCmdReg, 1);
    }
    else
    {
        W2BYTEMSK(u32Reg, u16Val, u16Mask);
    }
}

void HalDispUtilityW2BYTEMSKDirectCmdq(void *pvCtxIn, long unsigned int u32Reg, short unsigned int u16Val,
                                       short unsigned int u16Mask)
{
    HalDispUtilityCmdReg_t *pstCmdReg = NULL;
    long unsigned int *pu32TblCnt = NULL;
    void *pvTblBuffer = NULL;
    HalDispUtilityCmdqContext_t *pstCmdqCtx = (HalDispUtilityCmdqContext_t *)pvCtxIn;

    if (HalDispUtilityGetRegAccessMode(pstCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CMDQ)
    {
        DrvDispOsObtainMutex(&pstCmdqCtx->stMutxCfg);
        pvTblBuffer = _HalDispUtilityGetDirectCmdqBuffer(pstCmdqCtx);
        pu32TblCnt  = _HalDispUtilityGetDirectCmdqCnt(pstCmdqCtx);

        if (*pu32TblCnt >= HAL_DISP_UTILITY_DIRECT_CMDQ_CNT)
        {
            DISP_ERR("%s %d, Cnt [%ld] over max [%d] \n", __FUNCTION__, 956, *pu32TblCnt,
                     HAL_DISP_UTILITY_DIRECT_CMDQ_CNT);
            DrvDispOsReleaseMutex(&pstCmdqCtx->stMutxCfg);
            return;
        }

        pstCmdReg = (HalDispUtilityCmdReg_t *)(pvTblBuffer + ((*pu32TblCnt) * sizeof(HalDispUtilityCmdReg_t)));
        pstCmdReg->u32Addr = u32Reg;
        pstCmdReg->u16Mask = u16Mask;
        pstCmdReg->u16Data = u16Val;
        (*pu32TblCnt)++;
        DrvDispOsReleaseMutex(&pstCmdqCtx->stMutxCfg);
    }
    else
    {
        W2BYTEMSK(u32Reg, u16Val, u16Mask);
    }
}

void HalDispUtilityW2BYTEMSKDirectCmdqWrite(void *pvCtxIn)
{
    long unsigned int i = 0;
    long unsigned int j = 0;
    HalDispUtilityCmdReg_t *pstCmdReg = 0;
    HalDispUtilityCmdqContext_t *pstCmdqCtx = (HalDispUtilityCmdqContext_t *)pvCtxIn;
    HalDispUtilityCmdqCmd_t *pstCmdqCmdCur = NULL;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf = NULL;
    long unsigned int *pu32DirectCmdqCnt = NULL;
    void *pvDirctCmdqBuffer = NULL;
    long unsigned int *pu32CmdqCmdCnt = NULL;
    void *pvCmdqCmdBuffer = NULL;

    if (pstCmdqCtx)
    {
        pstCmdqInf = pstCmdqCtx->pvCmdqInf;
    }

    DrvDispOsObtainMutex(&pstCmdqCtx->stMutxCfg);

    pvDirctCmdqBuffer = _HalDispUtilityGetDirectCmdqBuffer(pstCmdqCtx);
    pu32DirectCmdqCnt = _HalDispUtilityGetDirectCmdqCnt(pstCmdqCtx);

    pvCmdqCmdBuffer = _HalDispUtilityGetCmdqCmdBuffer(pstCmdqCtx);
    pu32CmdqCmdCnt  = _HalDispUtilityGetCmdqCmdCnt(pstCmdqCtx);

    if (pvDirctCmdqBuffer && *pu32DirectCmdqCnt > 0)
    {
        if (HalDispUtilityGetRegAccessMode(pstCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CMDQ && pstCmdqInf
            && pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti)
        {
            DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP, "%s %d, Use Cmdq_%ld \n", __FUNCTION__, 1008,
                     pstCmdqCtx->s32CmdqId);

            if (pvCmdqCmdBuffer && *pu32CmdqCmdCnt)
            {
                _HalDispUtilityDirectCmdqWriteWithCmdqCmd(pvCtxIn);
            }
            else
            {
                _HalDispUtilityAddWriteRegCmdqMaskMulti(pstCmdqInf, pvDirctCmdqBuffer, *pu32DirectCmdqCnt);
            }
        }
        else
        {
            DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP, "%s %d, Use RIU\n", __FUNCTION__, 1022);

            for (i = 0, j = 0; i < *pu32DirectCmdqCnt; i++)
            {
                if (*pu32CmdqCmdCnt)
                {
                    pstCmdqCmdCur = (HalDispUtilityCmdqCmd_t *)(pvCmdqCmdBuffer + (j * sizeof(HalDispUtilityCmdqCmd_t)));

                    if (pstCmdqCmdCur->u32CmdqBufIdx == i)
                    {
                        if (pstCmdqCmdCur->u32Addr == HAL_DISP_UTILITY_CMDQ_DELAY_CMD)
                        {
                            DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP, "%s %d, DelayCmd [%d]\n", __FUNCTION__, 1034,
                                     pstCmdqCmdCur->u32Addr);
                            HalDispUtilityAddDelayCmd(pvCtxIn, pstCmdqCmdCur->u32Time);
                        }
                        else if (pstCmdqCmdCur->u32Addr == HAL_DISP_UTILITY_CMDQ_WAITDONE_CMD)
                        {
                            DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP, "%s %d, WaitDone\n", __FUNCTION__, 1040);
                            HalDispUtilityAddWaitCmd(pvCtxIn);
                        }
                        else
                        {
                            DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP,
                                     "%s %d, Poll [0x%04lx%02lx] Val [0x%04x] Mask [0x%04x]\n", __FUNCTION__, 1046,
                                     (pstCmdqCmdCur->u32Addr & 0xFFFF00) >> 8, (pstCmdqCmdCur->u32Addr & 0xFF) >> 1,
                                     pstCmdqCmdCur->u16Data, pstCmdqCmdCur->u16Mask);

                            HalDispUtilityPollWait(pstCmdqInf, pstCmdqCmdCur->u32Addr, pstCmdqCmdCur->u16Data,
                                                   pstCmdqCmdCur->u16Mask, pstCmdqCmdCur->u32Time,
                                                   pstCmdqCmdCur->bPollEq);
                        }
                        j++;
                    }
                }

                pstCmdReg = (HalDispUtilityCmdReg_t *)(pvDirctCmdqBuffer + (i * sizeof(HalDispUtilityCmdReg_t)));
                DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP, "%s %d, Addr [0x%04lx%02lx] Val [0x%04x] Mask [0x%04x]\n",
                         __FUNCTION__, 1065, (pstCmdReg->u32Addr & 0xFFFF00) >> 8,
                         (pstCmdReg->u32Addr & 0xFF) >> 1, pstCmdReg->u16Data, pstCmdReg->u16Mask);

                W2BYTEMSK(pstCmdReg->u32Addr, pstCmdReg->u16Data, pstCmdReg->u16Mask);
            }
        }

        (*pu32DirectCmdqCnt) = 0;
        (*pu32CmdqCmdCnt)    = 0;
    }

    DrvDispOsReleaseMutex(&pstCmdqCtx->stMutxCfg);
}

void HalDispUtilityW2BYTEMSKDirectAndNoshadow(long unsigned int u32Reg, short unsigned int u16Val,
                                              short unsigned int u16Mask)
{
    W2BYTEMSK(u32Reg, u16Val, u16Mask);
}

void HalDispUtilityWritePollCmd(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask,
                                long unsigned int u32PollTime, unsigned char bPollEq, void *pvCtxIn)
{
    HalDispUtilityCmdqCmd_t *pstCmdqCmd = NULL;
    long unsigned int *pu32DirectCmdqCnt = NULL;
    long unsigned int *pu32CmdqCmdCnt = NULL;
    void *pvTblBuffer = NULL;
    HalDispUtilityCmdqContext_t *pstCmdqCtx = (HalDispUtilityCmdqContext_t *)pvCtxIn;

    pvTblBuffer       = _HalDispUtilityGetCmdqCmdBuffer(pstCmdqCtx);
    pu32DirectCmdqCnt = _HalDispUtilityGetDirectCmdqCnt(pstCmdqCtx);
    pu32CmdqCmdCnt    = _HalDispUtilityGetCmdqCmdCnt(pstCmdqCtx);

    if (HalDispUtilityGetRegAccessMode(pstCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CMDQ)
    {
        if (*pu32CmdqCmdCnt >= HAL_DISP_UTILITY_CMDQ_CMD_CNT)
        {
            DISP_ERR("%s %d, CmdqPollCmd Cnt [%ld] over max [%d] \n", __FUNCTION__, 1104, *pu32CmdqCmdCnt,
                     HAL_DISP_UTILITY_CMDQ_CMD_CNT);

            return;
        }

        pstCmdqCmd = (HalDispUtilityCmdqCmd_t *)(pvTblBuffer + ((*pu32CmdqCmdCnt) * sizeof(HalDispUtilityCmdqCmd_t)));
        pstCmdqCmd->u32CmdqBufIdx = *pu32DirectCmdqCnt;
        pstCmdqCmd->u32Addr       = u32Reg;
        pstCmdqCmd->u16Mask       = u16Mask;
        pstCmdqCmd->u16Data       = u16Val;
        pstCmdqCmd->u32Time       = u32PollTime;
        pstCmdqCmd->bPollEq       = bPollEq;
        (*pu32CmdqCmdCnt)++;
    }
    else
    {
        long unsigned int u32CurTime = DrvDispOsGetSystemTime();

        while (1)
        {
            if (bPollEq)
            {
                if ((R2BYTE(u32Reg) & u16Mask) == (u16Val & u16Mask))
                {
                    break;
                }
            }
            else
            {
                if ((R2BYTE(u32Reg) & u16Mask) != (u16Val & u16Mask))
                {
                    break;
                }
            }

            if (DrvDispOsGetSystemTime() - u32CurTime > u32PollTime / 1000000)
            {
                DISP_ERR("%s %d, Polling TimeOut, reg:%06x, val:%04x, msk:%4x\n", __FUNCTION__, 1142, u32Reg,
                         u16Val, u16Mask);
                break;
            }
        }
    }
}

void HalDispUtilityWriteDelayCmd(short unsigned int u16PollingTime, void *pvCtxIn)
{
    HalDispUtilityCmdqCmd_t *pstCmdqCmd = NULL;
    long unsigned int *pu32DirectCmdqCnt = NULL;
    long unsigned int *pu32CmdqCmdCnt = NULL;
    void *pvTblBuffer = NULL;
    HalDispUtilityCmdqContext_t *pstCmdqCtx = (HalDispUtilityCmdqContext_t *)pvCtxIn;

    pvTblBuffer       = _HalDispUtilityGetCmdqCmdBuffer(pstCmdqCtx);
    pu32DirectCmdqCnt = _HalDispUtilityGetDirectCmdqCnt(pstCmdqCtx);
    pu32CmdqCmdCnt    = _HalDispUtilityGetCmdqCmdCnt(pstCmdqCtx);

    if (HalDispUtilityGetRegAccessMode(pstCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CMDQ)
    {
        if (*pu32CmdqCmdCnt >= HAL_DISP_UTILITY_CMDQ_CMD_CNT)
        {
            DISP_ERR("%s %d, CmdqPollCmd Cnt [%ld] over max [%d] \n", __FUNCTION__, 1165, *pu32CmdqCmdCnt,
                     HAL_DISP_UTILITY_CMDQ_CMD_CNT);

            return;
        }

        pstCmdqCmd = (HalDispUtilityCmdqCmd_t *)(pvTblBuffer + ((*pu32CmdqCmdCnt) * sizeof(HalDispUtilityCmdqCmd_t)));
        pstCmdqCmd->u32CmdqBufIdx = *pu32DirectCmdqCnt;
        pstCmdqCmd->u32Addr       = HAL_DISP_UTILITY_CMDQ_DELAY_CMD;
        pstCmdqCmd->u16Mask       = 0xFFFF;
        pstCmdqCmd->u16Data       = 0xFFFF;
        pstCmdqCmd->u32Time       = u16PollingTime;
        pstCmdqCmd->bPollEq       = 0;
        (*pu32CmdqCmdCnt)++;
    }
    else
    {
        DrvDispOsMsDelay(u16PollingTime);
    }
}

void HalDispUtilityWriteWaitDoneCmd(void *pvCtxIn)
{
    HalDispUtilityCmdqCmd_t *pstCmdqCmd = NULL;
    long unsigned int *pu32DirectCmdqCnt = NULL;
    long unsigned int *pu32CmdqCmdCnt = NULL;
    void *pvTblBuffer = NULL;
    HalDispUtilityCmdqContext_t *pstCmdqCtx = (HalDispUtilityCmdqContext_t *)pvCtxIn;

    pvTblBuffer       = _HalDispUtilityGetCmdqCmdBuffer(pstCmdqCtx);
    pu32DirectCmdqCnt = _HalDispUtilityGetDirectCmdqCnt(pstCmdqCtx);
    pu32CmdqCmdCnt    = _HalDispUtilityGetCmdqCmdCnt(pstCmdqCtx);

    if (HalDispUtilityGetRegAccessMode(pstCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CMDQ)
    {
        if (*pu32CmdqCmdCnt >= HAL_DISP_UTILITY_CMDQ_CMD_CNT)
        {
            DISP_ERR("%s %d, CmdqPollCmd Cnt [%ld] over max [%d] \n", __FUNCTION__, 1203, *pu32CmdqCmdCnt,
                     HAL_DISP_UTILITY_CMDQ_CMD_CNT);

            return;
        }

        pstCmdqCmd = (HalDispUtilityCmdqCmd_t *)(pvTblBuffer + ((*pu32CmdqCmdCnt) * sizeof(HalDispUtilityCmdqCmd_t)));
        pstCmdqCmd->u32CmdqBufIdx = *pu32DirectCmdqCnt;
        pstCmdqCmd->u32Addr       = HAL_DISP_UTILITY_CMDQ_WAITDONE_CMD;
        pstCmdqCmd->u16Mask       = 0xFFFF;
        pstCmdqCmd->u16Data       = 0xFFFF;
        pstCmdqCmd->u32Time       = 0xFFFF;
        pstCmdqCmd->bPollEq       = 0;
        (*pu32CmdqCmdCnt)++;
    }
}

unsigned char HalDispUtilityPollWait(void *pvCmdqInf, long unsigned int u32Reg, short unsigned int u16Val,
                                     short unsigned int u16Mask, long unsigned int u32PollTime, unsigned char bPollEq)
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf = (MHAL_CMDQ_CmdqInterface_t *)pvCmdqInf;
    long int s32CmdqRet = 0;
    long unsigned int u32WaitCnt = 0;
    unsigned char bRet = 1;

    DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP, "%s %d, Poll [0x%04lx%02lx] Val [0x%04x] Mask [0x%04x] Time:%d, PollEq:%d\n",
             __FUNCTION__, 1230, (u32Reg & 0xFFFF00) >> 8, (u32Reg & 0xFF) >> 1, u16Val, u16Mask, u32PollTime,
             bPollEq);

    if (pstCmdqInf == NULL || pstCmdqInf->MHAL_CMDQ_CmdqPollRegBits == NULL)
    {
        while (!(HalDispUtilityR2BYTEDirect(u32Reg) & (u16Mask & u16Val)))
        {
            if (++u32WaitCnt > 200)
            {
                return 1;
            }
            DrvDispOsUsSleep(((u32PollTime / 10000) ? (u32PollTime / 10000) : 1));
        }
    }
    else
    {
        if (u32PollTime)
        {
            s32CmdqRet = pstCmdqInf->MHAL_CMDQ_CmdqPollRegBits_ByTime(pstCmdqInf, u32Reg, u16Val, u16Mask, bPollEq,
                                                                       u32PollTime);
            if (s32CmdqRet != 0)
            {
                bRet = 0;
                DISP_ERR("%s %d, CmdqPollRegBits_ByTime [%lu] Fail\n", __FUNCTION__, 1255, u32PollTime);
            }
        }
        else
        {
            s32CmdqRet = pstCmdqInf->MHAL_CMDQ_CmdqPollRegBits(pstCmdqInf, u32Reg, u16Val, u16Mask, bPollEq);
            if (s32CmdqRet != 0)
            {
                bRet = 0;
                DISP_ERR("%s %d, MHAL_CMDQ_CmdqPollRegBits Fail\n", __FUNCTION__, 1264);
            }
        }
    }
    return bRet;
}

unsigned char HalDispUtilityAddWaitCmd(void *pvCtxIn)
{
    HalDispUtilityCmdqContext_t *pstCmdqCtx = (HalDispUtilityCmdqContext_t *)pvCtxIn;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf = NULL;
    MHAL_CMDQ_EventId_e enCmdqEvent = 0;
    long int s32CmdqRet = 0;
    unsigned char bRet = 1;

    if (HalDispUtilityGetRegAccessMode(pstCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CMDQ)
    {
        if (pstCmdqCtx)
        {
            pstCmdqInf = pstCmdqCtx->pvCmdqInf;
        }

        if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_CmdqAddWaitEventCmd)
        {
            enCmdqEvent = HAL_DISP_UTILITY_CMDQ0_WAIT_DONE_EVENT(pstCmdqCtx->s32CmdqId);
            s32CmdqRet  = pstCmdqInf->MHAL_CMDQ_CmdqAddWaitEventCmd(pstCmdqInf, enCmdqEvent);
            if (s32CmdqRet != 0)
            {
                bRet = 0;
                DISP_ERR("%s %d, CmdqAddWaitEventCmd Fail\n", __FUNCTION__, 1293);
            }
            else
            {
                DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP, "%s %d\n", __FUNCTION__, 1297);
            }
        }
        else
        {
            DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP, "%s %d, NULL CmdqInf\n", __FUNCTION__, 1302);
        }
    }
    return bRet;
}

unsigned char HalDispUtilityAddDelayCmd(void *pvCtxIn, short unsigned int u16PollingTime)
{
    HalDispUtilityCmdqContext_t *pstCmdqCtx = (HalDispUtilityCmdqContext_t *)pvCtxIn;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf = NULL;
    long int s32CmdqRet = 0;
    unsigned char bRet = 1;

    if (pstCmdqCtx)
    {
        pstCmdqInf = pstCmdqCtx->pvCmdqInf;
    }

    DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP, "%s %d, DelayCmd Time [%d]\n", __FUNCTION__, 1320, u16PollingTime);

    if (HalDispUtilityGetRegAccessMode(pstCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CMDQ && pstCmdqInf
        && pstCmdqInf->MHAL_CMDQ_CmdDelay)
    {
        s32CmdqRet = pstCmdqInf->MHAL_CMDQ_CmdDelay(pstCmdqInf, 1000 * u16PollingTime);
        if (s32CmdqRet != 0)
        {
            bRet = 0;
            DISP_ERR("%s %d, CmdDelay Fail\r\n", __FUNCTION__, 1330);
        }
    }
    else
    {
        bRet = 0;
    }

    return bRet;
}

void HalDispUtilitySetRegAccessMode(long unsigned int u32Id, long unsigned int u32Mode)
{
    geDispRegAccessMode[u32Id] = u32Mode;
}

long unsigned int HalDispUtilityGetRegAccessMode(long unsigned int u32Id)
{
    return (long unsigned int)geDispRegAccessMode[u32Id];
}

void HalDispUtilityResetCmdqCnt(void *pvCtxIn)
{
    HalDispUtilityCmdqContext_t *pstCmdqCtx = (HalDispUtilityCmdqContext_t *)pvCtxIn;

    pstCmdqCtx->u16RegFlipCnt  = 0;
    pstCmdqCtx->u16SyncCnt     = 0;
    pstCmdqCtx->u16WaitDoneCnt = 0;
    pstCmdqCtx->bEnSyncCnt     = 0;
}
