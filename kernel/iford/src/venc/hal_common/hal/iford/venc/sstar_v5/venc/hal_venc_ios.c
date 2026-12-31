#include "drv_miu.h"
#include <linux/string.h>
#include "inc/hal_venc_ios.h"

#include "../../../../common/inc/hal_vcodec_common.h"
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"

#define VENC_FILE_NAME "hal_venc_ios.c"

#define VEN_READ_REG(base, offset)                                        \
    ({                                                                    \
        u32 u32Vaule = *(volatile u32 *)((unsigned long)(base) + (offset)); \
        u32Vaule;                                                         \
    })

#define VEN_WRITE_REG(base, offset, value) (*(volatile u32 *)((unsigned long)(base) + (offset)) = (value))

#define VEN_READ_REG16(addr) (*(volatile u16 *)(addr))

#define VEN_WRITE_REG16(addr, value) (*(volatile u16 *)(addr) = (value))

#define VEN_RIU_BASE            0xfd000000
#define VEN_RIU_REG(bank, reg)  (VEN_RIU_BASE + (bank) * 0x200 + (reg) * 4)
#define VEN_RIU_ADDR(bank, reg) (VEN_RIU_BASE + (bank) * 0x200 + (reg) * 2)

#define VEN_BANK_OFFSET_VEN1      0x1000
#define VEN_BANK_OFFSET_AV1       0x2000
#define VEN_BANK_OFFSET_AVC       0x3000
#define VEN_BANK_OFFSET_HEVC      0x4000
#define VEN_BANK_OFFSET_UDMA      0xb000
#define VEN_RESERVED_REG_ADDR     0x7c
#define VEN_IRQ_ILLEGAL_ACCESS    0x1ffff80
#define VEN_IRQ_FRAME_DONE        (1 << 0)
#define VEN_IRQ_FRAME_ABORT       (1 << 1)
#define VEN_IRQ_TIMEOUT           (1 << 2)
#define VEN_IRQ_HSK_TIMEOUT       (1 << 4)
#define VEN_IRQ_BSP_EMPTY         (1 << 5)
#define VEN_IRQ_SLICE_DONE        (1 << 6)
#define VEN_IRQ_RE_ENCODE         (1 << 25)
#define VEN_IRQ_OTP_HEVC          (1 << 26)
#define VEN_IRQ_ERROR             0xf8000000
#define VEN_RE_ENCODE_TIMES       4
#define VEN_RING_HSK_EN           (1 << 19)
#define VEN_RING_WAIT_SCL         (1 << 24)

#define VEN_LOG_LINE "---------------------------------------------------------------------------\n"

#define VEN_ADDR_LOW(addr) ((uint32)((addr) >> 4))

static const short unsigned int g_u16MutiCmdRegOffset[8] = {0x00, 0x0c, 0x18, 0x24, 0x30, 0x3c, 0x48, 0x54};

static E_CODEC_RET _HalVencCmdRegFire(ST_HalSeqParam *pstSeqParam)
{
    uint32 uVar1;
    int *piVar2;
    unsigned char bVar3;

    uVar1 = pstSeqParam->stCmdqBufInfo.u32CmdCnt;
    piVar2 = pstSeqParam->stCmdqBufInfo.stCmdqBuf.pVirtAddr;
    while (bVar3 = uVar1 != 0, uVar1 = uVar1 - 1, bVar3)
    {
        *(u32 *)(*piVar2 * 2 + -0x3000000) = (u32)*(u16 *)(piVar2 + 1);
        piVar2 = piVar2 + 2;
    }
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalVencIosRiuWriteReg(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    int iVar1;
    u32 uVar2;
    u32 uVar3;
    int iVar4;
    u32 uVar5;

    if (pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA)
    {
        if (pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC)
        {
            iVar1 = (int)pstFrameParam->stInputCompressHeaderBuf[0].u64PhyAddr;
            uVar5 = pstFrameParam->stInputCompressHeaderBuf[0].u32Size;
            uVar2 = iVar1 - 1;
            iVar4 = *(int *)((int)&pstFrameParam->stInputCompressHeaderBuf[0].u64PhyAddr + 4);
            uVar3 = uVar2 + uVar5;
            *(volatile short *)((int)pstSeqParam->pVenSadFbcdRingBase + 0x50) = (short)(uVar3 >> 4);
            *(volatile u16 *)((int)pstSeqParam->pVenSadFbcdRingBase + 0x54) = (u16)(uVar3 >> 0x14) | (u16)((iVar4 + -1 + (u32)(iVar1 != 0) + (u32)((u32)(uVar2) + (u32)(uVar5) < (u32)(uVar2))) * 0x10000000 >> 0x10);
            *(volatile short *)((int)pstSeqParam->pVenSadFbcdRingBase + 0x58) = (short)((uVar5 << 0xc) >> 0x10);
            *(volatile u16 *)((int)pstSeqParam->pVenSadFbcdRingBase + 0x5c) = (u16)(uVar5 >> 0x14);
            iVar1 = (int)pstFrameParam->stInputCompressHeaderBuf[1].u64PhyAddr;
            iVar4 = *(int *)((int)&pstFrameParam->stInputCompressHeaderBuf[1].u64PhyAddr + 4);
            uVar5 = pstFrameParam->stInputCompressHeaderBuf[1].u32Size;
            uVar2 = iVar1 - 1;
            uVar3 = uVar2 + uVar5;
            *(volatile short *)((int)pstSeqParam->pVenSadFbcdRingBase + 0x68) = (short)(uVar3 >> 4);
            *(volatile u16 *)((int)pstSeqParam->pVenSadFbcdRingBase + 0x6c) = (u16)(uVar3 >> 0x14) | (u16)((iVar4 + -1 + (u32)(iVar1 != 0) + (u32)((u32)(uVar2) + (u32)(uVar5) < (u32)(uVar2))) * 0x10000000 >> 0x10);
            *(volatile short *)((int)pstSeqParam->pVenSadFbcdRingBase + 0x70) = (short)((uVar5 << 0xc) >> 0x10);
            *(volatile u16 *)((int)pstSeqParam->pVenSadFbcdRingBase + 0x74) = (u16)(uVar5 >> 0x14);
        }
        iVar4 = (int)pstFrameParam->stInputBuf[0].u64PhyAddr;
        iVar1 = *(int *)((int)&pstFrameParam->stInputBuf[0].u64PhyAddr + 4);
        uVar2 = pstFrameParam->stInputBuf[0].u32Size;
        uVar3 = iVar4 - 1;
        uVar5 = uVar3 + uVar2;
        *(volatile short *)((int)pstSeqParam->pVenSadFbcdRingBase + 0x88) = (short)(uVar5 >> 4);
        *(volatile u16 *)((int)pstSeqParam->pVenSadFbcdRingBase + 0x8c) = (u16)(uVar5 >> 0x14) | (u16)((iVar1 + -1 + (u32)(iVar4 != 0) + (u32)((u32)(uVar3) + (u32)(uVar2) < (u32)(uVar3))) * 0x10000000 >> 0x10 );
        *(volatile short *)((int)pstSeqParam->pVenSadFbcdRingBase + 0x90) = (short)((uVar2 << 0xc) >> 0x10);
        *(volatile u16 *)((int)pstSeqParam->pVenSadFbcdRingBase + 0x94) = (u16)(uVar2 >> 0x14);
        uVar2 = pstFrameParam->stInputBuf[1].u32Size;
        iVar4 = (int)pstFrameParam->stInputBuf[1].u64PhyAddr;
        iVar1 = *(int *)((int)&pstFrameParam->stInputBuf[1].u64PhyAddr + 4);
        uVar3 = iVar4 - 1;
        uVar5 = uVar3 + uVar2;
        *(volatile short *)((int)pstSeqParam->pVenSadFbcdRingBase + 0xa8) = (short)(uVar5 >> 4);
        *(volatile u16 *)((int)pstSeqParam->pVenSadFbcdRingBase + 0xac) = (u16)(uVar5 >> 0x14) | (u16)((iVar1 + -1 + (u32)(iVar4 != 0) + (u32)((u32)(uVar3) + (u32)(uVar2) < (u32)(uVar3))) * 0x10000000 >> 0x10 );
        *(volatile short *)((int)pstSeqParam->pVenSadFbcdRingBase + 0xb0) = (short)((uVar2 << 0xc) >> 0x10);
        *(volatile u16 *)((int)pstSeqParam->pVenSadFbcdRingBase + 0xb4) = (u16)(uVar2 >> 0x14);
    }
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalVencSetRiskCmd(ST_FwRiscvCmd *pstRiskCmd, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalVencIos *pstVencIos, ST_HalVencHwReg *pstHwReg)
{
    u8 bVar1;
    u8 bVar2;

    pstRiskCmd->u32EncBasicInfo = 1;
    pstRiskCmd->u32DependInfo = 0;
    bVar2 = *(u8 *)&pstRiskCmd->u32EncBasicInfo;
    bVar1 = (pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA) << 1;
    *(u8 *)&pstRiskCmd->u32EncBasicInfo = (bVar2 & 0xfd) | bVar1;
    *(u8 *)&pstRiskCmd->u32EncBasicInfo = (bVar2 & 0xf9) | bVar1 | (pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC) << 2;
    *(u8 *)((int)&pstRiskCmd->u32EncBasicInfo + 2) = (*(u8 *)((int)&pstRiskCmd->u32EncBasicInfo + 2) & 3) | (u8)((pstFrameParam->u16InputRingIdx >> 8 & 0x3f) << 2);
    pstRiskCmd->u32SclFrameIdx = (u8)pstFrameParam->u16InputRingIdx;
    *(u8 *)((int)&pstRiskCmd->u32EncBasicInfo + 3) = (*(u8 *)((int)&pstRiskCmd->u32EncBasicInfo + 3) & 0xc0) | (pstSeqParam->u8CtxId & 0x3f);
    bVar1 = *(u8 *)&pstRiskCmd->u32EncBasicInfo;
    bVar2 = (pstFrameParam->u8OutputYuv != 0) << 3;
    *(u8 *)&pstRiskCmd->u32EncBasicInfo = (bVar1 & 0xf7) | bVar2;
    *(u8 *)&pstRiskCmd->u32EncBasicInfo = (bVar1 & 7) | bVar2 | (*(u8 *)((int)&pstHwReg->stRegVen0.start_ctrl_0 + 2) & 0xf0);
    *(u8 *)((int)&pstRiskCmd->u32EncBasicInfo + 2) = (*(u8 *)((int)&pstRiskCmd->u32EncBasicInfo + 2) & 0xfc) | pstHwReg->stRegVen0.reg_ven_frame_id >> 6;
    pstRiskCmd->u32PrevCtxIdx = pstSeqParam->u8PrevCtxId;
    bVar2 = pstSeqParam->u8RealTimeFps;
    if (bVar2 < 3)
        bVar2 = 3;
    *(u8 *)((int)&pstRiskCmd->u32DependInfo + 1) = (*(u8 *)((int)&pstRiskCmd->u32DependInfo + 1) & 0x80) | (bVar2 & 0x7f);
    *(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x74) = (pstVencIos->u16YPayloadSafetySize & 0xfff) << 1 | (u32)(u8)pstVencIos->u16YHeaderSafetySize << 0xd | (pstVencIos->u16CHeaderSafetySize & 0x3f) << 0x15 | (pstVencIos->u8VenBlockWithIfc & 1) << 0x1b;
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalVencIosGetRegMapEntry(ST_HalVencIos *pstVencIos, uint8 *u8ValidWriteIdx)
{
    u8 bVar1;
    E_CODEC_RET EVar2;

    bVar1 = pstVencIos->u8WriteIdx;
    EVar2 = *(E_CODEC_RET *)((int)pstVencIos->pVen0BankBase + (u32)g_u16MutiCmdRegOffset[bVar1]) & E_CODEC_RET_FAIL;
    if (EVar2 == E_CODEC_RET_SUCCESS)
    {
        *u8ValidWriteIdx = bVar1;
        pstVencIos->u8WriteIdx = (bVar1 + 1) & 7;
    }
    else
        VenLogE("%s %d. reg map idx %d is not valid\n","hal_venc_ios.c",0xa2,bVar1);
    return EVar2;
}

static E_CODEC_RET _HalVencIosResetMiu(void)
{
    sstar_miu_module_reset_byid(0x11,1);
    sstar_miu_module_reset_byid(0x11,0);
    sstar_miu_module_reset_byid(0x12,1);
    sstar_miu_module_reset_byid(0x12,0);
    VenLogOut("%s %d. reset ven miu SUCESS\n","hal_venc_ios.c",0xb9);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIosEncGpCtrlInit(ST_HalVencIos *pstVencIos)
{
    uint16 u16RegVal;

    if (VEN_READ_REG(pstVencIos->pChipTopBase, 0x88) & 1)
    {
        VenLogW("0x101e 0x22 bit0(VEN IMI SEL) must be 0\n");
    }
    if (VEN_READ_REG(pstVencIos->pBrgSecA2mBase, 0x24) & 0x100)
    {
        VenLogE("check miu imi sel error\n");
        return E_CODEC_RET_FAIL;
    }
    VEN_WRITE_REG16(VEN_RIU_REG(0x1140, 0x00), 0xf0);
    VEN_WRITE_REG16(VEN_RIU_REG(0x1654, 0x59), VEN_READ_REG16(VEN_RIU_REG(0x1654, 0x59)) & 0x3fff);
    u16RegVal = VEN_READ_REG(pstVencIos->pChipTopBase, 0x7c);
    VEN_WRITE_REG(pstVencIos->pChipTopBase, 0x7c, u16RegVal | 0x400);
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x84, 0x3ff);
    CamOsUsSleep(10);
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x84, 0);
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x00, 8);
    u16RegVal = VEN_READ_REG(pstVencIos->pEncGpCtrlBase, 0x10);
    u16RegVal |= 0x8000;
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x10, u16RegVal);
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x88, 0xfe);
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x1c, 0xff);
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x04, 0x4080);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIosEncGpCtrlDeInit(ST_HalVencIos *pstVencIos)
{
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x88, 0xff);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIosGetDefaultRegValue(ST_HalVencIos *pstVencIos, void *pstDefaultRegBuf)
{
    u32 *puVar1;
    int iVar2;
    int iVar3;

    for (iVar2 = 0; iVar2 != 0x3ac; iVar2 = iVar2 + 4)
    {
        *(u32 *)((int)pstDefaultRegBuf + iVar2 * 2) = *(volatile u32 *)((int)pstVencIos->pVen0BankBase + iVar2);
        *(int *)((int)pstDefaultRegBuf + iVar2 * 2 + 4) = iVar2;
    }
    iVar2 = 0;
    puVar1 = (u32 *)((int)pstDefaultRegBuf + 0x758);
    do
    {
        *puVar1 = *(volatile u32 *)((int)pstVencIos->pVen1BankBase + iVar2);
        iVar3 = iVar2 + 0x1000;
        iVar2 = iVar2 + 4;
        puVar1[1] = iVar3;
        puVar1 = puVar1 + 2;
    } while (iVar2 != 0x26c);
    iVar2 = 0;
    puVar1 = (u32 *)((int)pstDefaultRegBuf + 0xd00);
    do
    {
        *puVar1 = *(volatile u32 *)((int)pstVencIos->pHevcBankBase + iVar2);
        iVar3 = iVar2 + 0x4000;
        iVar2 = iVar2 + 4;
        puVar1[1] = iVar3;
        puVar1 = puVar1 + 2;
    } while (iVar2 != 0x14);
    *(u32 *)((int)pstDefaultRegBuf + 0xce8) = *(volatile u32 *)pstVencIos->pAvcBankBase;
    *(u32 *)((int)pstDefaultRegBuf + 0xcec) = 0x3000;
    *(u32 *)((int)pstDefaultRegBuf + 0xcf0) = *(volatile u32 *)((int)pstVencIos->pAvcBankBase + 4);
    *(u32 *)((int)pstDefaultRegBuf + 0xcf4) = 0x3004;
    *(u32 *)((int)pstDefaultRegBuf + 0xcf8) = *(volatile u32 *)((int)pstVencIos->pAvcBankBase + 8);
    *(u32 *)((int)pstDefaultRegBuf + 0xcfc) = 0x3008;
    iVar2 = 0;
    puVar1 = (u32 *)((int)pstDefaultRegBuf + 0xc30);
    do
    {
        *puVar1 = *(volatile u32 *)((int)pstVencIos->pAv1BankBase + iVar2);
        iVar3 = iVar2 + 0x2000;
        iVar2 = iVar2 + 4;
        puVar1[1] = iVar3;
        puVar1 = puVar1 + 2;
    } while (iVar2 != 0x5c);
    *(u32 *)((int)pstDefaultRegBuf + 4) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0xc) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0x14) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0x1c) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0x24) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0x2c) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0x34) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0x3c) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0x44) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0x4c) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0x54) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0x5c) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 100) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0x6c) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0x74) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0x7c) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0x84) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0x8c) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0x94) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0x9c) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0xa4) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0xac) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0xb4) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0xbc) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0xc4) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0xcc) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0xd4) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0xdc) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0xe4) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0xec) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0xf4) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0xfc) = 0x7c;
    *(u32 *)((int)pstDefaultRegBuf + 0x104) = 0x7c;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIosFirmWareInit(ST_HalVencIos *pstVencIos, ST_VencBuf *pstVencCtrlBuf, ST_VencBuf *pstRiskItcmBuf, ST_VencBuf *pstRiskDtcmBuf, ST_VencBuf *pstVencRamLogBuf, void *pstVencDefaultBuf, uint32 u32LoadVencCtrlLength)
{
    E_CODEC_RET     eRet       = E_CODEC_RET_FAIL;
    int             i;
    int             s32TimeOut = 1000;
    ST_HalVencHwReg *pstHwReg  = pstVencDefaultBuf;
    reg_reg_ven0    *pstVen0Reg = &pstHwReg->stRegVen0;
    reg_reg_ven1    *pstVen1Reg = &pstHwReg->stRegVen1;
    ST_FwRiscStatus stFwRiscStatus;
    for (i = 0; i < 32; i++)
        VEN_WRITE_REG(pstVencIos->pVen0BankBase, i * 4, 0);
    pstVen0Reg->reg_ven_enc_mode = 2;
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x88, pstVen0Reg->ctrl_0);
    pstVen0Reg->reg_ven_inst_init_adr = VEN_ADDR_LOW(pstVencCtrlBuf->u64PhyAddr);
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0xb0, pstVen0Reg->inst_init_0);
    pstVen0Reg->reg_ven_inst_init_len_min1  = u32LoadVencCtrlLength - 1;
    pstVen0Reg->reg_ven_inst_init_en        = 1;
    pstVen0Reg->reg_ven_init_burst_len_min1 = 15;
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0xb4, pstVen0Reg->inst_init_1);
    pstVen0Reg->reg_ven_inst_init_en = 0;
    pstVen0Reg->reg_ven_itcm_init_adr = VEN_ADDR_LOW(pstRiskItcmBuf->u64PhyAddr);
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0xcc, pstVen0Reg->itcm_init_0);
    pstVen0Reg->reg_ven_itcm_init_len_min1 = (pstRiskItcmBuf->u32Size >> 2) - 1;
    pstVen0Reg->reg_ven_itcm_init_en       = 1;
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0xd0, pstVen0Reg->itcm_init_1);
    pstVen0Reg->reg_ven_itcm_init_en = 0;
    pstVen0Reg->reg_ven_dtcm0_init_emi_adr = VEN_ADDR_LOW(pstRiskDtcmBuf->u64PhyAddr);
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0xd4, pstVen0Reg->dtcm0_init_0);
    pstVen0Reg->reg_ven_dtcm0_init_mem_adr = 0;
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0xd8, pstVen0Reg->dtcm0_init_1);
    pstVen0Reg->reg_ven_dtcm0_init_len_min1 = (pstRiskDtcmBuf->u32Size >> 2) - 1;
    pstVen0Reg->reg_ven_dtcm0_init_en       = 1;
    pstVen0Reg->reg_ven_dtcm0_init_step     = 0;
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0xdc, pstVen0Reg->dtcm0_init_2);
    pstVen0Reg->reg_ven_dtcm0_init_en = 0;
    pstVen1Reg->reg_ven_dump_en               = 0x1000;
    pstVen1Reg->reg_ven_dump_burst_len        = 8;
    pstVen1Reg->reg_ven_rsv_dump0_start_addr  = VEN_ADDR_LOW(pstVencRamLogBuf->u64PhyAddr);
    pstVen1Reg->reg_ven_rsv_dump0_buf_len_m1  = (pstVencRamLogBuf->u32Size >> 12) - 1;
    pstVen1Reg->reg_ven_rsv_dump0_clr         = 1;
    VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x80, pstVen1Reg->dump_en);
    VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x70, pstVen1Reg->rsv_dump_0);
    VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x80, pstVen1Reg->rsv_dump_4);
    pstVen1Reg->reg_ven_rsv_dump0_clr       = 0;
    pstVen1Reg->reg_ven_sub_frm_sync_on_reg = 1;
    VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x208, pstVen1Reg->to_ven_top_wp_1);
    pstVen0Reg->reg_ven_clk_set_0 = 0xffffffff;
    pstVen0Reg->reg_ven_clk_set_1 = 0xffffffff;
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x36c, pstVen0Reg->clk_set_0);
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x370, pstVen0Reg->clk_set_1);
    pstVen0Reg->reg_ven_frame_start = 1;
    pstVen0Reg->reg_ven_rsv_reset   = 1;
    pstVen0Reg->reg_ven_ctrl_id     = 0xb;
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x80, pstVen0Reg->start_ctrl_0);
    pstVen0Reg->reg_ven_frame_start = 0;
    pstVen0Reg->reg_ven_rsv_reset   = 0;
    pstVen0Reg->reg_ven_ctrl_id     = 0;
    for (i = 0; i <= s32TimeOut; i++)
    {
        pstVen0Reg->break_point = VEN_READ_REG(pstVencIos->pVen0BankBase, 0x134);
        if (pstVen0Reg->ro_ven_wft_flag)
        {
            VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x80, pstVen0Reg->start_ctrl_0);
            pstVen0Reg->reg_ven_wft_trig = 1;
            VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x134, pstVen0Reg->break_point);
            pstVen0Reg->reg_ven_wft_trig = 0;
            break;
        }
        if (i == s32TimeOut)
            VenLogE("%s %d. fw init failed\n", VENC_FILE_NAME, 0x3db);
        CamOsUsSleep(10);
    }
    for (; i <= s32TimeOut; i++)
    {
        stFwRiscStatus.u32Value = VEN_READ_REG(pstVencIos->pVen0BankBase, 0x78);
        if ((VEN_READ_REG(pstVencIos->pVen0BankBase, 0x80) & 2) && stFwRiscStatus.eFwRiscvStatus == E_FW_RISCV_STATUS_ININ)
        {
            eRet = E_CODEC_RET_SUCCESS;
            break;
        }
        if (i == s32TimeOut)
            VenLogE("%s %d. fw init failed, Status 0x%x\n", VENC_FILE_NAME, 0x3ea, stFwRiscStatus.eFwRiscvStatus);
        CamOsUsSleep(10);
    }
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0xb4, pstVen0Reg->inst_init_1);
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0xd0, 0);
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0xdc, 0);
    return eRet;
}

E_CODEC_RET HalVencIosFirmWareDeInit(ST_HalVencIos *pstVencIos)
{
    u32 v2;
    int iVar1;
    E_CODEC_RET EVar2;

    iVar1 = 0;
    *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x5c) = 0;
    *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x200) = 1;
    do
    {
        v2 = *(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x78) & 0xf;
        if (v2 == 8)
        {
            EVar2 = E_CODEC_RET_SUCCESS;
            goto LAB_60022610;
        }
        if (iVar1 == 1000)
            VenLogE("%s %d. fw deinit failed, Status 0x%x\n","hal_venc_ios.c",0x40c,v2);
        iVar1 = iVar1 + 1;
        CamOsUsSleep(10);
    } while (iVar1 != 0x3e9);
    EVar2 = E_CODEC_RET_FAIL;
LAB_60022610:
    CamOsUsSleep(10);
    *(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x80) = 0x1000;
    *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x200) = 0;
    return EVar2;
}

E_CODEC_RET HalVencIosFire(ST_HalVencIos *pstVencIos, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    E_CODEC_RET EVar1;
    ST_HalVencHwReg *pstHwReg;
    uint8 u8ValidWriteIdx;
    ST_FwRiscvCmd stRiskCmd;

    u8ValidWriteIdx = 0xff;
    pstHwReg = pstSeqParam->stRegMapBuf.pVirtAddr;
    EVar1 = _HalVencIosGetRegMapEntry(pstVencIos,&u8ValidWriteIdx);
    if (EVar1 == E_CODEC_RET_SUCCESS)
    {
        _HalVencSetRiskCmd(&stRiskCmd,pstSeqParam,pstFrameParam,pstVencIos,pstHwReg);
        if ((pstFrameParam->u32MemCmdqStartAddr == 0) || (pstFrameParam->u32MemCmdqEndAddr == 0))
            _HalVencCmdRegFire(pstSeqParam);
        _HalVencIosRiuWriteReg(pstSeqParam,pstFrameParam);
        *(__typeof__(((struct _reg_reg_ven0_ *)0)->reg_init_0) *) ((int)pstVencIos->pVen0BankBase + g_u16MutiCmdRegOffset[u8ValidWriteIdx] + 8) = pstHwReg->stRegVen0.reg_init_0;
        *(__typeof__(((ST_FwRiscvCmd *)0)->u32DependInfo) *) ((int)pstVencIos->pVen0BankBase + g_u16MutiCmdRegOffset[u8ValidWriteIdx] + 4) = stRiskCmd.u32DependInfo;
        *(__typeof__(((ST_FwRiscvCmd *)0)->u32EncBasicInfo) *) ((int)pstVencIos->pVen0BankBase + (u32)g_u16MutiCmdRegOffset[u8ValidWriteIdx]) = stRiskCmd.u32EncBasicInfo;
        EVar1 = E_CODEC_RET_SUCCESS;
    }
    else
    {
        EVar1 = E_CODEC_RET_FAIL;
        VenLogE("%s %d. cann\'t get valid reg map entry\n","hal_venc_ios.c",0x43d);
    }
    return EVar1;
}

E_CODEC_RET HalVencIosRelease(ST_HalVencIos *pstVencIos)
{
    E_CODEC_RET eRet = E_CODEC_RET_FAIL;

    if (pstVencIos == NULL)
    {
        VenLogE("[%s_%d]release, pstVencIos = 0\n", __FUNCTION__, 0x450);
        return eRet;
    }
    CamOsMemRelease(pstVencIos);
    g_s32VenMemAllcReleaseCnt--;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIosStreamOff(ST_HalVencIos *pstVencIos)
{
    if (pstVencIos->u8VenBlockScl == 0)
    {
        *(volatile u16 *)((int)pstVencIos->pVenSadFbcdRingBase + 0x148) = 0;
        *(volatile u16 *)((int)pstVencIos->pVenSadFbcdRingBase + 0x130) = 0;
        *(volatile u16 *)((int)pstVencIos->pVenSadFbcdRingBase + 0x134) = 0;
        *(volatile u16 *)((int)pstVencIos->pVenSadFbcdRingBase + 0x138) = 0;
        *(volatile u16 *)((int)pstVencIos->pVenSadFbcdRingBase + 0x13c) = 0;
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIosAcquire(ST_HalVencIos **ppstVencIos)
{
    ST_HalVencIos *p0;

    p0 = CamOsMemCalloc(1,0x38);
    if (p0 == NULL)
    {
        CamOsPrintf("[%s:%u] MemAlloc ERR\n","HalVencIosAcquire",0x473);
        VenLogE("[%s_%d]memory alloc pstVencIos fail\n","HalVencIosAcquire",0x476);
    }
    else
    {
        g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + 1;
        CamOsMemset(p0,0,0x38);
        *ppstVencIos = p0;
    }
    return (u32)(p0 == NULL);
}

E_CODEC_RET HalVencIsrHandlerPartA(ST_HalVencIos *pstVencIos, ST_HalVencIsrStatus *pstStatus)
{
    u32 uVar1;
    void *pvVar2;
    u32 uVar3;
    E_CODEC_RET EVar4;

    uVar3 = *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x4c);
    if ((uVar3 & 0x1ffff80) != 0)
    {
        pstStatus->eCodecStatus = CODEC_STATE_OTHERS;
        VenLogE("hardware illegal access, irq src: 0x%x\n",uVar3);
        *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x50) = 0x1ffff80;
    }
    if ((uVar3 & 0x2000000) == 0)
    {
        if ((uVar3 & 2) != 0)
        {
            pstVencIos->u8AbortFrameDone = 1;
            uVar1 = 2;
            pstStatus->u32InstId = (*(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x88) & 0x3fff) >> 8;
            pstStatus->eCodecStatus = CODEC_STATE_DROP_FRAME;
            pvVar2 = pstVencIos->pVen1BankBase;
        LAB_60022f8a:
            EVar4 = E_CODEC_RET_SUCCESS;
            *(u32 *)((int)pvVar2 + 0x50) = uVar1;
            goto LAB_60022f4c;
        }
        if ((uVar3 & 0x20) == 0)
        {
            if ((uVar3 & 4) != 0)
            {
                pstStatus->eCodecStatus = CODEC_STATE_HW_TIMEOUT;
                pstStatus->u32InstId = (*(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x88) & 0x3fff) >> 8;
                VenLogW("%s %d. irq 0x4 timeout, src = 0x%llx\n", "hal_venc_ios.c", 0x501, *(u64 *)((int)pstVencIos->pVen1BankBase + 100));
                *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x5c) = 0;
                *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x58) = 4;
                *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x5c) = *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x5c) | 0x1000;
                *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x50) = 4;
                HalVencIosDebugDumpDebugReg(pstVencIos);
                EVar4 = E_CODEC_RET_SUCCESS;
                goto LAB_60022f4c;
            }
            if ((uVar3 & 0x40) == 0)
            {
                if (-1 < (int)(uVar3 << 0x1f))
                {
                    EVar4 = E_CODEC_RET_SUCCESS;
                    if ((uVar3 & 0xfc000000) != 0)
                    {
                        VenLogE("%s %d. error interrupt %d\n","hal_venc_ios.c",0x526,uVar3);
                        EVar4 = E_CODEC_RET_FAIL;
                    }
                    goto LAB_60022f4c;
                }
                uVar1 = 1;
                pstStatus->eCodecStatus = CODEC_STATE_DONE;
                pvVar2 = pstVencIos->pVen1BankBase;
                goto LAB_60022f8a;
            }
            pstStatus->eCodecStatus = CODEC_STATE_SLICE_DONE;
            pstStatus->u32InstId = (*(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x88) & 0x3fff) >> 8;
            uVar3 = *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x210);
            *(u32 *)&pstStatus->u64CurrInBuf = uVar3 << 4;
            *(u32 *)((int)&pstStatus->u64CurrInBuf + 4) = uVar3 >> 0x1c;
            uVar3 = *(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x208);
            *(u32 *)&pstStatus->u64CurrOutBuf = uVar3 << 4;
            *(u32 *)((int)&pstStatus->u64CurrOutBuf + 4) = uVar3 >> 0x1c;
            uVar1 = 0x40;
            pstStatus->u32CurrOutBufSize = *(volatile uint32 *)((int)pstVencIos->pVen0BankBase + 0x210);
            pvVar2 = pstVencIos->pVen1BankBase;
        }
        else
        {
            pstStatus->eCodecStatus = CODEC_STATE_BSBUF_EMPTY;
            pstStatus->u32InstId = (*(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x88) & 0x3fff) >> 8;
            uVar3 = *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x210);
            *(u32 *)&pstStatus->u64CurrInBuf = uVar3 << 4;
            *(u32 *)((int)&pstStatus->u64CurrInBuf + 4) = uVar3 >> 0x1c;
            uVar3 = *(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x208);
            *(u32 *)&pstStatus->u64CurrOutBuf = uVar3 << 4;
            *(u32 *)((int)&pstStatus->u64CurrOutBuf + 4) = uVar3 >> 0x1c;
            uVar1 = 0x20;
            pstStatus->u32CurrOutBufSize = *(volatile uint32 *)((int)pstVencIos->pVen0BankBase + 0x210);
            pvVar2 = pstVencIos->pVen1BankBase;
        }
        *(u32 *)((int)pvVar2 + 0x50) = uVar1;
    }
    else
    {
        uVar3 = *(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x88);
        pstStatus->eCodecStatus = CODEC_STATE_RE_ENCODE;
        pstStatus->u32InstId = (uVar3 & 0x3fff) >> 8;
        uVar3 = *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x210);
        *(u32 *)&pstStatus->u64CurrInBuf = uVar3 << 4;
        *(u32 *)((int)&pstStatus->u64CurrInBuf + 4) = uVar3 >> 0x1c;
        uVar3 = *(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x208);
        *(u32 *)&pstStatus->u64CurrOutBuf = uVar3 << 4;
        *(u32 *)((int)&pstStatus->u64CurrOutBuf + 4) = uVar3 >> 0x1c;
        pstStatus->u32CurrOutBufSize = *(volatile uint32 *)((int)pstVencIos->pVen0BankBase + 0x210);
        *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x50) = 0x2000000;
    }
    EVar4 = E_CODEC_RET_SUCCESS;
LAB_60022f4c:
    uVar3 = *(volatile u32 *)((int)pstVencIos->pEncGpCtrlBase + 0x8c);
    *(volatile u32 *)((int)pstVencIos->pEncGpCtrlBase + 0x8c) = uVar3 | 1;
    *(volatile u32 *)((int)pstVencIos->pEncGpCtrlBase + 0x8c) = uVar3 & 0xfffffffe;
    return EVar4;
}

E_CODEC_RET HalVencIsrHandlerPartB(ST_HalVencIos *pstVencIos, ST_HalVencIsrStatus stStatus)
{
    unsigned char bVar1;

    bVar1 = stStatus.eCodecStatus == CODEC_STATE_RE_ENCODE;
    if (bVar1)
    {
        stStatus.eCodecStatus = (codec_status_e)pstVencIos->pVen0BankBase;
        stStatus.u32InstId = *(u32 *)(stStatus.eCodecStatus + 0x78) | 0x80;
    }
    if (bVar1)
        *(uint32 *)(stStatus.eCodecStatus + 0x78) = stStatus.u32InstId;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIosAddOutBuffer(ST_HalVencIos *pstVencIos, ST_VencBuf *pstBspBufferInfo)
{
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x20c, (pstBspBufferInfo->u32Size >> 4) - 1);
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x208, VEN_ADDR_LOW(pstBspBufferInfo->u64PhyAddr));
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x204, 1);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencPreReset(ST_HalVencIos *pstVencIos)
{
    pstVencIos->u8WriteIdx = 0;
    *(volatile u32 *)((int)pstVencIos->pEncGpCtrlBase + 0x8c) = 0xff;
    *(volatile u32 *)((int)pstVencIos->pEncGpCtrlBase + 0x88) = 0xff;
    *(volatile u32 *)((int)pstVencIos->pEncGpCtrlBase + 0x84) = 0x3ff;
    _HalVencIosResetMiu();
    *(volatile u32 *)((int)pstVencIos->pEncGpCtrlBase + 0x84) = 0;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIosAbortFrame(ST_HalVencIos *pstVencIos, uint8 u8AbortFrameId, ST_HalFrameParam *pstFrameParam)
{
    u32 v2;
    u32 uVar1;
    int iVar2;

    uVar1 = (u32)u8AbortFrameId;
    if (pstFrameParam == NULL)
    {
        VenLogE("%s %d. pstFrameParam is 0\n","hal_venc_ios.c",0x567);
    }
    else
    {
        if ((*(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x80) & 2) != 0)
        {
            VenLogW("%s %d. abort with frame done\n","hal_venc_ios.c",0x56d);
            return E_CODEC_RET_SUCCESS;
        }
        v2 = (*(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x88) & 0xffff) >> 8;
        if (uVar1 != v2)
            VenLogE("%s %d. FramId %d not equal to AbortId %d!\n","hal_venc_ios.c",0x577,v2,uVar1);
        iVar2 = 0;
        *(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x98) = (*(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x98) & 0xfff) | uVar1 << 0xc;
        uVar1 = (*(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x80) & 0xffffffee) | 0x10;
        *(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x80) = uVar1;
        do
        {
            if (pstVencIos->u8AbortFrameDone == 1)
            {
                pstVencIos->u8AbortFrameDone = 0;
            LAB_600228b0:
                *(volatile u16 *)((int)pstVencIos->pVenSadFbcdRingBase + 0x130) = 0;
                *(volatile u16 *)((int)pstVencIos->pVenSadFbcdRingBase + 0x138) = 0;
                *(volatile u16 *)((int)pstVencIos->pVenSadFbcdRingBase + 0x134) = 0;
                *(volatile u16 *)((int)pstVencIos->pVenSadFbcdRingBase + 0x13c) = 0;
                *(volatile u16 *)((int)pstVencIos->pVenSadFbcdRingBase + 0x148) = *(volatile u16 *)((int)pstVencIos->pVenSadFbcdRingBase + 0x148) & 0xffdf;
                return E_CODEC_RET_SUCCESS;
            }
            if (iVar2 == 50000)
            {
                VenLogW("%s %d. abort frame, src %d\n","hal_venc_ios.c",0x58d,uVar1);
                *(volatile u32 *)((int)pstVencIos->pEncGpCtrlBase + 0xdc);
                *(volatile u32 *)((int)pstVencIos->pEncGpCtrlBase + 0xe0);
                uVar1 = (*(volatile u32 *)((int)pstVencIos->pEncGpCtrlBase + 0xd4) & 0xffff) | *(volatile int *)((int)pstVencIos->pEncGpCtrlBase + 0xd8) << 0x10;
                if (uVar1 != 0)
                    _HalVencIosResetMiu();
            }
            else if (iVar2 == 100000)
            {
                VenLogE("%s %d. abort frame dead, src %d\n","hal_venc_ios.c",0x59c,uVar1);
                if (*(volatile int *)((int)pstVencIos->pVen0BankBase + 0x80) << 0x1e < 0)
                    goto LAB_600228b0;
                uVar1 = (*(volatile u32 *)((int)pstVencIos->pEncGpCtrlBase + 0xdc) & 0xffff) | *(volatile int *)((int)pstVencIos->pEncGpCtrlBase + 0xe0) << 0x10;
            }
            iVar2 = iVar2 + 1;
            CamOsUsSleep(10);
        } while (iVar2 != 0x186a1);
    }
    return E_CODEC_RET_FAIL;
}

E_CODEC_RET HalVencIosEnableHskMode(ST_HalVencIos *pstVencIos, uint8 u8EnableHskMode)
{
    if (u8EnableHskMode == 0)
        *(volatile u16 *)((int)pstVencIos->pVenSadFbcdRingBase + 0x148) = *(volatile u16 *)((int)pstVencIos->pVenSadFbcdRingBase + 0x148) & 0xffdf;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIosDebugDumpDbgWriteFile(char *u8FileName, uint32 u32DumpLen, ST_HalVencIos *pstVencIos, uint32 u32BaseValue)
{
    char *pu8Fmt;
    E_CODEC_RET EVar1;
    u32 uVar2;
    u32 uVar3;
    uint32 uVar4;
    CamFsFd pu8Fd;
    uint32 u32RegValue;

    pu8Fd = (CamFsFd)0x0;
    u32RegValue = 0;
    if (u8FileName == NULL)
    {
        pu8Fmt = "File path NULL\n";
    LAB_600229aa:
        VenLogE(pu8Fmt);
    }
    else
    {
        if (u32DumpLen == 0)
        {
            pu8Fmt = "the DumpLen is invalid\n";
            goto LAB_600229aa;
        }
        uVar2 = CamFsOpen(&pu8Fd,u8FileName,0xc000c,0x1a4);
        if (uVar2 == 0)
        {
            uVar4 = u32DumpLen + u32BaseValue;
            uVar2 = *(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x80);
            *(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x80) = uVar2 | 0x1000;
            *(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x88) = *(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x88) | 1;
            for (; uVar4 != u32BaseValue; u32BaseValue = u32BaseValue + 1)
            {
                *(volatile uint32 *)((int)pstVencIos->pVen1BankBase + 0xb0) = u32BaseValue;
                *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0xac) = 0x10;
                u32RegValue = *(volatile uint32 *)((int)pstVencIos->pVen1BankBase + 0xb8);
                CamFsWrite(pu8Fd,&u32RegValue,4);
            }
            u32RegValue = *(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x88) & 0xfffffffe;
            *(volatile uint32 *)((int)pstVencIos->pVen0BankBase + 0x88) = u32RegValue;
            uVar3 = CamFsClose(pu8Fd);
            if (uVar3 != 0)
                VenLogE("Close %s FAIL\n",u8FileName);
            EVar1 = E_CODEC_RET_SUCCESS;
            *(volatile u32 *)((int)pstVencIos->pVen0BankBase + 0x80) = uVar2;
            goto LAB_600229b0;
        }
        VenLogE("Open %s FAIL\n",u8FileName);
    }
    EVar1 = E_CODEC_RET_FAIL;
LAB_600229b0:
    return EVar1;
}

E_CODEC_RET HalVencIosDebugDumpRiscReg(ST_HalVencIos *pstVencIos)
{
    VenLogOut("====risc-v general purpose register status====\n");
    VenLogOut("PC=0x%x, RA=0x%x, SP=0x%x, GP=0x%x, TP=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1d8),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x12c),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x130),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x134),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x138));
    VenLogOut("t0=0x%x, t1=0x%x, t2=0x%x, s0/fp=0x%x, s1=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x13c),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x140),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x144),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x148),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x14c));
    VenLogOut("a0=0x%x, a1=0x%x, a2=0x%x, a3=0x%x, a4=0x%x, a5=0x%x, a6=0x%x, a7=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x150),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x154),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x158),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x15c),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x160),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x164),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x168),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x16c));
    VenLogOut("s2=0x%x, s3=0x%x, s4=0x%x, s5=0x%x, s6=0x%x, s7=0x%x, s8=0x%x, s9=0x%x, s10=0x%x, s11=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x170),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x174),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x178),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x17c),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x180),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x184),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x188),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x18c),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x190),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x194));
    VenLogOut("t3=0x%x, t4=0x%x, t5=0x%x, t6=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x198),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x19c),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1a0),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1a4));
    VenLogOut("mstatus=0x%x, mie=0x%x, mtvec=0x%x, mscratch=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1a8),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1ac),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1b0),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1b4));
    VenLogOut("mepc=0x%x, mcause=0x%x, mtval=0x%x, mip=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1b8),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1bc),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1c0),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1c4));
    VenLogOut("mcycle=0x%x, mcycleh=0x%x, minstret=0x%x, minstreth=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1c8),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1cc),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1d0),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1d4));
    VenLogOut("commit_instr1_pc=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1d8));
    VenLogOut("lsu_state=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1dc));
    VenLogOut("issue_state=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1e0));
    VenLogOut("control_state=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1e4));
    VenLogOut("latest_target_addr=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1e8));
    VenLogOut("current_commit_pc=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1ec));
    VenLogOut("commit_ack=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1f0) & 0xf);
    VenLogOut("tcm_state=0x%x\n", (VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1f0) >> 4) & 0x3);
    VenLogOut("ro_riscv_trigger_id=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1f4));
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIosDebugDumpDebugReg(ST_HalVencIos *pstVencIos)
{
    int iVar1;
    u32 uVar2;
    uint32 *puVar3;
    int iVar4;
    u32 uVar5;
    uint32 u32RegValue[16];

    VenLogOut("---------------------------------------------------------------------------\n");
    uVar5 = 0;
    VenLogOut("VENC5_ENC_GP_CTRL_BASE 0x0 :0x%08x\n",*(volatile u32 *)pstVencIos->pEncGpCtrlBase);
    *(volatile u32 *)pstVencIos->pEncGpCtrlBase = 8;
    HalVcodecDumpRegx16(pstVencIos->pEncGpCtrlBase,"dump gp ctrl");
    VenLogOut("---------------------------------------------------------------------------\n");
    *(volatile u32 *)pstVencIos->pEncGpCtrlBase = 0x408;
    VenLogOut("VENC5_ENC_GP_CTRL_BASE  0x0 :0x%08x\n",*(volatile u32 *)pstVencIos->pEncGpCtrlBase);
    HalVcodecDumpRegx16(pstVencIos->pEncGpCtrlBase,"dump gp ctrl");
    VenLogOut("---------------------------------------------------------------------------\n");
    VenLogOut("VENC5_ENC_BRG_SEC_A2M_BASE 0x0 :0x%08x\n",*(volatile u32 *)pstVencIos->pBrgSecA2mBase);
    HalVcodecDumpRegx16(pstVencIos->pBrgSecA2mBase,"dump BrgSecA2m");
    VenLogOut("---------------------------------------------------------------------------\n");
    VenLogOut("VENC5_ENC_SAD_FBCD_RING_BASE 0x52 :0x%08x\n", *(volatile u32 *)((int)pstVencIos->pVenSadFbcdRingBase + 0x148));
    *(volatile u32 *)((int)pstVencIos->pVenSadFbcdRingBase + 0x148) = 0;
    HalVcodecDumpRegx16(pstVencIos->pVenSadFbcdRingBase,"dump fbcd");
    VenLogOut("---------------------------------------------------------------------------\n");
    *(volatile u32 *)((int)pstVencIos->pVenSadFbcdRingBase + 0x148) = 0x40;
    VenLogOut("VENC5_ENC_SAD_FBCD_RING_BASE 0x52 :0x%08x\n", *(volatile u32 *)((int)pstVencIos->pVenSadFbcdRingBase + 0x148));
    HalVcodecDumpRegx16(pstVencIos->pVenSadFbcdRingBase,"dump fbcd");
    VenLogOut("---------------------------------------------------------------------------\n");
    HalVcodecDumpRegx32(pstVencIos->pVen0BankBase,"dump ven0 low reg");
    HalVcodecDumpRegx32((void *)((int)pstVencIos->pVen0BankBase + 0x200),"dump ven0 high reg");
    HalVcodecDumpRegx32(pstVencIos->pVen1BankBase,"dump ven1 low reg");
    HalVcodecDumpRegx32((void *)((int)pstVencIos->pVen1BankBase + 0x200),"dump ven1 high reg");
    HalVcodecDumpRegx32(pstVencIos->pAv1BankBase,"dump av1 base");
    HalVcodecDumpRegx32(pstVencIos->pAvcBankBase,"dump avc/hevc base");
    HalVcodecDumpRegx16(pstVencIos->pVenScndBase,"dump scdn base");
    do
    {
        iVar4 = 0;
        puVar3 = u32RegValue;
        do
        {
            iVar1 = uVar5 + iVar4;
            iVar4 = iVar4 + 1;
            *(volatile int *)((int)pstVencIos->pVen1BankBase + 0xf4) = iVar1;
            *puVar3 = *(volatile uint32 *)((int)pstVencIos->pVen1BankBase + 0xf8);
            puVar3 = puVar3 + 1;
        } while (iVar4 != 0x10);
        VenLogOut("debug bus[0x%04x] %08x %08x %08x %08x %08x %08x %08x %08x\n",uVar5,u32RegValue[0], u32RegValue[1],u32RegValue[2],u32RegValue[3],u32RegValue[4],u32RegValue[5], u32RegValue[6],u32RegValue[7]);
        uVar2 = uVar5 + 8;
        uVar5 = uVar5 + 0x10;
        VenLogOut("debug bus[0x%04x] %08x %08x %08x %08x %08x %08x %08x %08x\n",uVar2,u32RegValue[8], u32RegValue[9],u32RegValue[10],u32RegValue[0xb],u32RegValue[0xc],u32RegValue[0xd], u32RegValue[0xe],u32RegValue[0xf]);
    } while (uVar5 != 0x50);
    uVar5 = 0x100;
    do
    {
        iVar4 = 0;
        puVar3 = u32RegValue;
        do
        {
            iVar1 = uVar5 + iVar4;
            iVar4 = iVar4 + 1;
            *(volatile int *)((int)pstVencIos->pVen1BankBase + 0xf4) = iVar1;
            *puVar3 = *(volatile uint32 *)((int)pstVencIos->pVen1BankBase + 0xf8);
            puVar3 = puVar3 + 1;
        } while (iVar4 != 0x10);
        VenLogOut("debug bus[0x%04x] %08x %08x %08x %08x %08x %08x %08x %08x\n",uVar5,u32RegValue[0], u32RegValue[1],u32RegValue[2],u32RegValue[3],u32RegValue[4],u32RegValue[5], u32RegValue[6],u32RegValue[7]);
        uVar2 = uVar5 + 8;
        uVar5 = uVar5 + 0x10;
        VenLogOut("debug bus[0x%04x] %08x %08x %08x %08x %08x %08x %08x %08x\n",uVar2,u32RegValue[8], u32RegValue[9],u32RegValue[10],u32RegValue[0xb],u32RegValue[0xc],u32RegValue[0xd], u32RegValue[0xe],u32RegValue[0xf]);
    } while (uVar5 != 0x160);
    *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0xf4) = 0x200;
    VenLogOut("scl frmidx(0x%x) = 0x%x\n",0xfd24267a,(*(volatile u32 *)0xFD2426F4));
    VenLogOut("scl linecnt(0x%x) = 0x%x\n",0xfd242a40,(*(volatile u32 *)0xFD242A80));
    VenLogOut("scl frmidx(0x%x) = 0x%x\n",0xfd24267a,(*(volatile u32 *)0xFD2426F4));
    VenLogOut("scl linecnt(0x%x) = 0x%x\n",0xfd242a40,(*(volatile u32 *)0xFD242A80));
    VenLogOut("scl frmidx(0x%x) = 0x%x\n",0xfd24267a,(*(volatile u32 *)0xFD2426F4));
    VenLogOut("scl linecnt(0x%x) = 0x%x\n",0xfd242a40,(*(volatile u32 *)0xFD242A80));
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIosSetTraceDumpParams(ST_HalVencIos *pstVencIos, uint8 u8DumpBusEnable, uint64 u64Event, uint32 u32WrapEvent, ST_VencBuf *pstBusDumpBuf, ST_VencBuf *pstEventDumpBuf, void *pDefRegBuf)
{
    E_CODEC_RET EVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    int iVar5;

    uVar3 = (u32)(u64Event >> 0x20);
    if (((u8DumpBusEnable == 0) && (u64Event == 0)) && (u32WrapEvent == 0))
    {
        *(u32 *)((int)pDefRegBuf + 0xbc8) = 0;
        *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x238) = 0;
        *(u32 *)((int)pDefRegBuf + 0xc00) = 0;
        *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x254) = 0;
        *(u32 *)((int)pDefRegBuf + 0xc08) = 0;
        *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 600) = 0;
        *(volatile u32 *)((int)pstVencIos->pEncGpCtrlBase + 200) = 0;
        EVar1 = E_CODEC_RET_SUCCESS;
    }
    else
    {
        if (((pstBusDumpBuf != NULL) && (pstBusDumpBuf->u64PhyAddr != 0)) && (pstEventDumpBuf != NULL))
        {
            uVar2 = (u32)pstEventDumpBuf->u64PhyAddr;
            iVar5 = *(int *)((int)&pstEventDumpBuf->u64PhyAddr + 4);
            if (uVar2 != 0 || iVar5 != 0)
            {
                uVar2 = uVar2 >> 4 | iVar5 << 0x1c;
                *(u32 *)((int)pDefRegBuf + 0xbd0) = uVar2;
                *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x23c) = uVar2;
                uVar2 = (u32)pstEventDumpBuf->u64PhyAddr;
                iVar5 = ((uVar2 + pstEventDumpBuf->u32Size) >> 4 | (*(int *)((int)&pstEventDumpBuf->u64PhyAddr + 4) + (u32)((u32)(uVar2) + (u32)(pstEventDumpBuf->u32Size) < (u32)(uVar2))) * 0x10000000) - 1;
                *(int *)((int)pDefRegBuf + 0xbe0) = iVar5;
                *(volatile int *)((int)pstVencIos->pVen1BankBase + 0x244) = iVar5;
                uVar2 = (u32)pstBusDumpBuf->u64PhyAddr >> 4 | *(int *)((int)&pstBusDumpBuf->u64PhyAddr + 4) << 0x1c;
                *(u32 *)((int)pDefRegBuf + 0xbe8) = uVar2;
                *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x248) = uVar2;
                iVar5 = ((u32)pstBusDumpBuf->u64PhyAddr >> 4 | *(int *)((int)&pstBusDumpBuf->u64PhyAddr + 4) << 0x1c) - 1;
                *(int *)((int)pDefRegBuf + 0xbf8) = iVar5;
                *(volatile int *)((int)pstVencIos->pVen1BankBase + 0x250) = iVar5;
                if (u32WrapEvent != 0)
                {
                    *(volatile uint32 *)((int)pstVencIos->pEncGpCtrlBase + 200) = u32WrapEvent | 1;
                    *(volatile u32 *)((int)pstVencIos->pEncGpCtrlBase + 0xcc) = 0x1c50;
                    *(volatile u32 *)((int)pstVencIos->pEncGpCtrlBase + 0xd0) = 7;
                }
                if (u8DumpBusEnable == 0)
                {
                    uVar4 = 1;
                }
                else
                    uVar4 = 3;
                *(u32 *)((int)pDefRegBuf + 0xbc8) = uVar4;
                *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x238) = uVar4;
                *(int *)((int)pDefRegBuf + 0xc00) = (int)u64Event;
                *(volatile int *)((int)pstVencIos->pVen1BankBase + 0x254) = (int)u64Event;
                *(u32 *)((int)pDefRegBuf + 0xc08) = uVar3;
                *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 600) = uVar3;
                return E_CODEC_RET_SUCCESS;
            }
        }
        VenLogE("invalid trace buf \n");
        EVar1 = E_CODEC_RET_FAIL;
    }
    return EVar1;
}

E_CODEC_RET HalVencIosDumpBufToFile(ST_HalVencIos *pstVencIos, char *u8FileName, void *pStartVirAddr, uint32 u32Size)
{
    E_CODEC_RET EVar1;
    u32 uVar2;
    int iVar3;
    CamFsFd pu8Fd;

    pu8Fd = (CamFsFd)0x0;
    if (((u8FileName == NULL) || (pStartVirAddr == NULL)) || (u32Size == 0))
    {
        VenLogE("error dumpBuf %s start:0x%px size:0x%x\n",u8FileName,pStartVirAddr,u32Size);
    }
    else
    {
        uVar2 = CamFsOpen(&pu8Fd,u8FileName,0xc000c,0x1a4);
        if (uVar2 == 0)
        {
            iVar3 = CamFsWrite(pu8Fd,pStartVirAddr,u32Size);
            if (0 < iVar3)
            {
                CamFsClose(pu8Fd);
                EVar1 = E_CODEC_RET_SUCCESS;
                goto LAB_600231de;
            }
            VenLogE("Write %s FAIL\n",u8FileName);
            CamFsClose(pu8Fd);
        }
        else
            VenLogE("Open %s FAIL\n",u8FileName);
    }
    EVar1 = E_CODEC_RET_FAIL;
LAB_600231de:
    return EVar1;
}

E_CODEC_RET HalVencIosGetTraceDumpReg(ST_HalVencIos *pstVencIos, char *u8FileName)
{
    CamFsFd pvVar1;
    u32 uVar2;
    CamFsFd pu8Fd;
    char u8TempBuf[128];

    pu8Fd = (CamFsFd)0x0;
    u8TempBuf[0] = 0;
    u8TempBuf[1] = 0;
    u8TempBuf[2] = 0;
    u8TempBuf[3] = 0;
    memset(u8TempBuf + 4,0,0x7c);
    if (u8FileName == NULL)
    {
        VenLogE("filename is NULL\n");
    }
    else
    {
        uVar2 = CamFsOpen(&pu8Fd,u8FileName,0xc000c,0x1a4);
        if (uVar2 == 0)
        {
            CamOsMemset(u8TempBuf,0,0x80);
            CamOsSnprintf(u8TempBuf,0x80,"ven1[0x%x] = 0x%x \n",0x238, *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x238));
            pvVar1 = pu8Fd;
            uVar2 = CamOsStrlen(u8TempBuf);
            CamFsWrite(pvVar1,u8TempBuf,uVar2);
            CamOsMemset(u8TempBuf,0,0x80);
            CamOsSnprintf(u8TempBuf,0x80,"ven1[0x%x] = 0x%x \n",0x254, *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x254));
            pvVar1 = pu8Fd;
            uVar2 = CamOsStrlen(u8TempBuf);
            CamFsWrite(pvVar1,u8TempBuf,uVar2);
            CamOsMemset(u8TempBuf,0,0x80);
            CamOsSnprintf(u8TempBuf,0x80,"ven1[0x%x] = 0x%x \n",600, *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 600));
            pvVar1 = pu8Fd;
            uVar2 = CamOsStrlen(u8TempBuf);
            CamFsWrite(pvVar1,u8TempBuf,uVar2);
            CamOsMemset(u8TempBuf,0,0x80);
            CamOsSnprintf(u8TempBuf,0x80,"ven1[0x%x] = 0x%x \n",0x23c, *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x23c));
            pvVar1 = pu8Fd;
            uVar2 = CamOsStrlen(u8TempBuf);
            CamFsWrite(pvVar1,u8TempBuf,uVar2);
            CamOsMemset(u8TempBuf,0,0x80);
            CamOsSnprintf(u8TempBuf,0x80,"ven1[0x%x] = 0x%x \n",0x240, *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x240));
            pvVar1 = pu8Fd;
            uVar2 = CamOsStrlen(u8TempBuf);
            CamFsWrite(pvVar1,u8TempBuf,uVar2);
            CamOsMemset(u8TempBuf,0,0x80);
            CamOsSnprintf(u8TempBuf,0x80,"ven1[0x%x] = 0x%x \n",0x244, *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x244));
            pvVar1 = pu8Fd;
            uVar2 = CamOsStrlen(u8TempBuf);
            CamFsWrite(pvVar1,u8TempBuf,uVar2);
            CamOsMemset(u8TempBuf,0,0x80);
            CamOsSnprintf(u8TempBuf,0x80,"ven1[0x%x] = 0x%x \n",0x248, *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x248));
            pvVar1 = pu8Fd;
            uVar2 = CamOsStrlen(u8TempBuf);
            CamFsWrite(pvVar1,u8TempBuf,uVar2);
            CamOsMemset(u8TempBuf,0,0x80);
            CamOsSnprintf(u8TempBuf,0x80,"ven1[0x%x] = 0x%x \n",0x24c, *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x24c));
            pvVar1 = pu8Fd;
            uVar2 = CamOsStrlen(u8TempBuf);
            CamFsWrite(pvVar1,u8TempBuf,uVar2);
            CamOsMemset(u8TempBuf,0,0x80);
            CamOsSnprintf(u8TempBuf,0x80,"ven1[0x%x] = 0x%x \n",0x250, *(volatile u32 *)((int)pstVencIos->pVen1BankBase + 0x250));
            pvVar1 = pu8Fd;
            uVar2 = CamOsStrlen(u8TempBuf);
            CamFsWrite(pvVar1,u8TempBuf,uVar2);
            CamFsClose(pu8Fd);
            return E_CODEC_RET_SUCCESS;
        }
        VenLogE("Open %s FAIL\n",u8FileName);
    }
    return E_CODEC_RET_FAIL;
}

