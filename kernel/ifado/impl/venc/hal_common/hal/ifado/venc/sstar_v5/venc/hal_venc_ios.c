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

static E_CODEC_RET _HalVencIosRiuWriteReg(ST_HalVencIos *pstVencIos, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    ST_VencBuf *pstVencBuf;
    uint32     u32Addr;
    uint32     u32Size;

    if (pstSeqParam->stInputRing.eInputRingBufMode == 5)
    {
        if (pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC)
        {
            pstVencBuf = &pstFrameParam->stInputCompressHeaderBuf[0];
            u32Size    = pstVencBuf->u32Size;
            u32Addr    = VEN_ADDR_LOW(pstVencBuf->u64PhyAddr + u32Size - 1);
            VEN_WRITE_REG(pstVencIos->pVenUdmaBase, 0x08, u32Addr);
            VEN_WRITE_REG(pstVencIos->pVenUdmaBase, 0x0c, u32Size >> 4);
            pstVencBuf = &pstFrameParam->stInputCompressHeaderBuf[1];
            u32Size    = pstVencBuf->u32Size;
            u32Addr    = VEN_ADDR_LOW(pstVencBuf->u64PhyAddr + u32Size - 1);
            VEN_WRITE_REG(pstVencIos->pVenUdmaBase, 0x14, u32Addr);
            VEN_WRITE_REG(pstVencIos->pVenUdmaBase, 0x18, u32Size >> 4);
        }
        pstVencBuf = &pstFrameParam->stInputBuf[0];
        u32Size    = pstVencBuf->u32Size;
        u32Addr    = VEN_ADDR_LOW(pstVencBuf->u64PhyAddr + u32Size - 1);
        VEN_WRITE_REG(pstVencIos->pVenUdmaBase, 0x20, u32Addr);
        VEN_WRITE_REG(pstVencIos->pVenUdmaBase, 0x24, u32Size >> 4);
        pstVencBuf = &pstFrameParam->stInputBuf[1];
        u32Size    = pstVencBuf->u32Size;
        u32Addr    = VEN_ADDR_LOW(pstVencBuf->u64PhyAddr + u32Size - 1);
        VEN_WRITE_REG(pstVencIos->pVenUdmaBase, 0x2c, u32Addr);
        VEN_WRITE_REG(pstVencIos->pVenUdmaBase, 0x30, u32Size >> 4);
        if (pstVencIos->u8VenBlockScl)
        {
            VEN_WRITE_REG(pstVencIos->pVenUdmaCtrlBase, 0x00, pstVencIos->u16CHeaderSafetySize | (pstVencIos->u16YHeaderSafetySize << 12));
            VEN_WRITE_REG(pstVencIos->pVenUdmaCtrlBase, 0x04, (pstVencIos->u16YPayloadSafetySize >> 1) | (pstVencIos->u16YPayloadSafetySize << 12));
            VEN_WRITE_REG(pstVencIos->pVenUdmaCtrlBase, 0x4c, 0xa4cb800);
            VEN_WRITE_REG(pstVencIos->pVenUdmaCtrlBase, 0x48, 0xe);
        }
        else
        {
            VEN_WRITE_REG(pstVencIos->pVenUdmaCtrlBase, 0x00, 0);
            VEN_WRITE_REG(pstVencIos->pVenUdmaCtrlBase, 0x04, 0);
        }
    }
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalVencSetRiskCmd(ST_FwRiscvCmd *pstRiskCmd, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalVencIos *pstVencIos, ST_HalVencHwReg *pstHwReg)
{
    U_VEN_BLOCK_SCL_REG uSafetySize;

    pstRiskCmd->u32EncBasicInfo  = 0;
    pstRiskCmd->u32DependInfo    = 0;
    pstRiskCmd->u32Vaild         = 1;
    pstRiskCmd->u32RingMode      = pstSeqParam->stInputRing.eInputRingBufMode == 5;
    pstRiskCmd->u32InputIfc      = pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC;
    pstRiskCmd->u32SclChannelIdx = pstFrameParam->u16InputRingIdx >> 8;
    pstRiskCmd->u32SclFrameIdx   = pstFrameParam->u16InputRingIdx & 0xff;
    pstRiskCmd->u32CtxIdx        = pstSeqParam->u8CtxId;
    pstRiskCmd->u32ScdnOutput    = pstFrameParam->u8OutputYuv ? 1 : 0;
    pstRiskCmd->u32CtrlId        = pstHwReg->stRegVen0.reg_ven_ctrl_id;
    pstRiskCmd->u32CtxFrames     = pstHwReg->stRegVen0.reg_ven_frame_id >> 6;
    pstRiskCmd->u32PrevCtxIdx    = pstSeqParam->u8PrevCtxId;
    pstRiskCmd->u32FrameRate     = pstSeqParam->u8RealTimeFps;
    pstRiskCmd->u32FlushReg      = pstFrameParam->u8FlushReg ? 1 : 0;

    uSafetySize.u32Data       = 0;
    uSafetySize.u32BlockSclEn = pstVencIos->u8VenBlockScl;
    uSafetySize.u32RingChnIfc = pstVencIos->u8VenBlockWithIfc;
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x74, uSafetySize.u32Data);
    return E_CODEC_RET_SUCCESS;
}

static void _HalVencIosCheckSclTimeout(ST_HalVencIos *pstVencIos)
{
    uint32 u32State;
    uint32 u32Wait;
    uint8  u8Idle;

    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x00, 8);
    if ((VEN_READ_REG(pstVencIos->pVenUdmaCtrlBase, 0x08) & VEN_RING_WAIT_SCL) && VEN_READ_REG(pstVencIos->pEncGpCtrlBase, 0x00) == 8)
    {
        u32State = VEN_READ_REG(pstVencIos->pEncGpCtrlBase, 0x60);
        u32Wait  = VEN_READ_REG(pstVencIos->pEncGpCtrlBase, 0x64);
        u8Idle   = (u32State >> 14) & 1;
        switch (u32State & 0xf)
        {
            case 2:
            case 5:
            case 8:
            case 11:
                if (!u8Idle && (u32Wait & 0x80))
                {
                    VenLogW("*** SCL block VENC timeout, please check scl first ***\n");
                }
                break;
            default:
                break;
        }
    }
}

static E_CODEC_RET _HalVencIosGetRegMapEntry(ST_HalVencIos *pstVencIos, uint8 *u8ValidWriteIdx)
{
    E_CODEC_RET eRet     = E_CODEC_RET_SUCCESS;
    uint32      u32Valid = VEN_READ_REG(pstVencIos->pVen0BankBase, g_u16MutiCmdRegOffset[pstVencIos->u8WriteIdx]);

    if (u32Valid & 1)
    {
        VenLogE("%s %d. reg map idx %d is not valid\n", VENC_FILE_NAME, 162, pstVencIos->u8WriteIdx);
        eRet = E_CODEC_RET_FAIL;
    }
    else
    {
        *u8ValidWriteIdx       = pstVencIos->u8WriteIdx;
        pstVencIos->u8WriteIdx = (pstVencIos->u8WriteIdx + 1) & 7;
    }
    return eRet;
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
    CamOsUsDelay(10);
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x84, 0);
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x00, 8);
    u16RegVal = VEN_READ_REG(pstVencIos->pEncGpCtrlBase, 0x10);
    u16RegVal |= 0x8000;
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x10, u16RegVal);
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x88, 0xfe);
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x1c, 0x7f);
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
    ST_HalVencHwReg *pstHwReg          = pstDefaultRegBuf;
    uint32          u32ReservedRegAddr = VEN_RESERVED_REG_ADDR;
    int             s32Pos;
    uint32          *ps32Ptr;
    uint32          u32Offset;
    uint32          u32BankSize;

    ps32Ptr     = (uint32 *)&pstHwReg->stRegVen0;
    u32BankSize = sizeof(pstHwReg->stRegVen0) / 2;
    u32Offset   = 0;
    for (s32Pos = 0; s32Pos != u32BankSize; s32Pos += 4)
    {
        ps32Ptr[0] = VEN_READ_REG(pstVencIos->pVen0BankBase, s32Pos);
        ps32Ptr[1] = s32Pos + u32Offset;
        ps32Ptr += 2;
    }
    ps32Ptr     = (uint32 *)&pstHwReg->stRegVen1;
    u32BankSize = sizeof(pstHwReg->stRegVen1) / 2;
    u32Offset   = VEN_BANK_OFFSET_VEN1;
    for (s32Pos = 0; s32Pos != u32BankSize; s32Pos += 4)
    {
        ps32Ptr[0] = VEN_READ_REG(pstVencIos->pVen1BankBase, s32Pos);
        ps32Ptr[1] = s32Pos + u32Offset;
        ps32Ptr += 2;
    }
    ps32Ptr     = (uint32 *)&pstHwReg->stRegHevc;
    u32BankSize = sizeof(pstHwReg->stRegHevc) / 2;
    u32Offset   = VEN_BANK_OFFSET_HEVC;
    for (s32Pos = 0; s32Pos != u32BankSize; s32Pos += 4)
    {
        ps32Ptr[0] = VEN_READ_REG(pstVencIos->pHevcBankBase, s32Pos);
        ps32Ptr[1] = s32Pos + u32Offset;
        ps32Ptr += 2;
    }
    ps32Ptr     = (uint32 *)&pstHwReg->stRegAvc;
    u32BankSize = sizeof(pstHwReg->stRegAvc) / 2;
    u32Offset   = VEN_BANK_OFFSET_AVC;
    for (s32Pos = 0; s32Pos != u32BankSize; s32Pos += 4)
    {
        ps32Ptr[0] = VEN_READ_REG(pstVencIos->pAvcBankBase, s32Pos);
        ps32Ptr[1] = s32Pos + u32Offset;
        ps32Ptr += 2;
    }
    ps32Ptr     = (uint32 *)&pstHwReg->stRegAv1;
    u32BankSize = sizeof(pstHwReg->stRegAv1) / 2;
    u32Offset   = VEN_BANK_OFFSET_AV1;
    for (s32Pos = 0; s32Pos != u32BankSize; s32Pos += 4)
    {
        ps32Ptr[0] = VEN_READ_REG(pstVencIos->pAv1BankBase, s32Pos);
        ps32Ptr[1] = s32Pos + u32Offset;
        ps32Ptr += 2;
    }
    ps32Ptr     = (uint32 *)&pstHwReg->stRegUdma;
    u32BankSize = sizeof(pstHwReg->stRegUdma) / 2;
    u32Offset   = VEN_BANK_OFFSET_UDMA;
    for (s32Pos = 0; s32Pos != u32BankSize; s32Pos += 4)
    {
        ps32Ptr[0] = VEN_READ_REG(pstVencIos->pVenUdmaBase, s32Pos);
        ps32Ptr[1] = s32Pos + u32Offset;
        ps32Ptr += 2;
    }
    ps32Ptr     = (uint32 *)&pstHwReg->stRegUdmaCtrl;
    u32BankSize = sizeof(pstHwReg->stRegUdmaCtrl) / 2;
    for (s32Pos = 0; s32Pos != u32BankSize; s32Pos += 4)
    {
        ps32Ptr[0] = VEN_READ_REG(pstVencIos->pVenUdmaCtrlBase, s32Pos);
        ps32Ptr[1] = u32ReservedRegAddr;
        ps32Ptr += 2;
    }
    pstHwReg->stRegVen0.reserved_0_addr      = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_1_addr      = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_2_addr      = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_3_addr      = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_4_addr      = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_5_addr      = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_6_addr      = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_7_addr      = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_8_addr      = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_9_addr      = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_10_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_11_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_12_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_13_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_14_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_15_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_16_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_17_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_18_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_19_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_20_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_21_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_22_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_23_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_24_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_25_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_26_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_27_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_28_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_29_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_30_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.reserved_31_addr     = u32ReservedRegAddr;
    pstHwReg->stRegVen0.start_ctrl_0_addr    = u32ReservedRegAddr;
    pstHwReg->stRegUdma.reg_08_addr          = u32ReservedRegAddr;
    pstHwReg->stRegUdma.reg_09_addr          = u32ReservedRegAddr;
    pstHwReg->stRegUdma.reg_0b_addr          = u32ReservedRegAddr;
    pstHwReg->stRegUdma.reg_0c_addr          = u32ReservedRegAddr;
    pstHwReg->stRegUdma.reg_02_addr          = u32ReservedRegAddr;
    pstHwReg->stRegUdma.reg_03_addr          = u32ReservedRegAddr;
    pstHwReg->stRegUdma.reg_05_addr          = u32ReservedRegAddr;
    pstHwReg->stRegUdma.reg_06_addr          = u32ReservedRegAddr;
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
    {
        VEN_WRITE_REG(pstVencIos->pVen0BankBase, i * 4, 0);
    }
    pstVen0Reg->reg_ven_ctrl_0_mode = 2;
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
    VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x84, pstVen1Reg->rsv_dump_0);
    VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x94, pstVen1Reg->rsv_dump_4);
    pstVen1Reg->reg_ven_rsv_dump0_clr       = 0;
    pstVen1Reg->reg_ven_sub_frm_sync_on_reg = 1;
    VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x250, pstVen1Reg->to_ven_top_wp_1);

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
        {
            VenLogE("%s %d. fw init failed\n", VENC_FILE_NAME, 959);
        }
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
        {
            VenLogE("%s %d. fw init failed, Status 0x%x\n", VENC_FILE_NAME, 974, stFwRiscStatus.eFwRiscvStatus);
        }
        CamOsUsSleep(10);
    }
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0xb4, pstVen0Reg->inst_init_1);
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0xd0, 0);
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0xdc, 0);
    return eRet;
}

E_CODEC_RET HalVencIosFirmWareDeInit(ST_HalVencIos *pstVencIos)
{
    E_CODEC_RET     eRet       = E_CODEC_RET_FAIL;
    int             i;
    int             s32TimeOut = 100000;
    ST_FwRiscStatus stFwRiscStatus;

    VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x70, 0);
    VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x248, 1);
    for (i = 0; i <= s32TimeOut; i++)
    {
        stFwRiscStatus.u32Value = VEN_READ_REG(pstVencIos->pVen0BankBase, 0x78);
        if (stFwRiscStatus.eFwRiscvStatus == E_FW_RISCV_STATUS_PRE_RESET)
        {
            eRet = E_CODEC_RET_SUCCESS;
            break;
        }
        if (i == s32TimeOut)
        {
            VenLogE("%s %d. fw deinit failed, Status 0x%x\n", VENC_FILE_NAME, 1008, stFwRiscStatus.eFwRiscvStatus);
        }
        CamOsUsSleep(10);
    }
    CamOsUsSleep(10);
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x80, 0x1000);
    VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x248, 0);
    return eRet;
}

E_CODEC_RET HalVencIosFire(ST_HalVencIos *pstVencIos, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    E_CODEC_RET     eRet            = E_CODEC_RET_SUCCESS;
    uint8           u8ValidWriteIdx = 0xff;
    ST_HalVencHwReg *pstHwReg       = pstSeqParam->stRegMapBuf.pVirtAddr;
    ST_FwRiscvCmd   stRiskCmd;

    eRet = _HalVencIosGetRegMapEntry(pstVencIos, &u8ValidWriteIdx);
    if (eRet == E_CODEC_RET_SUCCESS)
    {
        pstVencIos->u8AbortFrameDone = 0;
        _HalVencSetRiskCmd(&stRiskCmd, pstSeqParam, pstFrameParam, pstVencIos, pstHwReg);
        if (!pstFrameParam->u8FlushReg)
        {
            _HalVencIosRiuWriteReg(pstVencIos, pstSeqParam, pstFrameParam);
        }
        VEN_WRITE_REG(pstVencIos->pVen0BankBase, g_u16MutiCmdRegOffset[u8ValidWriteIdx] + 8, pstHwReg->stRegVen0.reg_init_0);
        VEN_WRITE_REG(pstVencIos->pVen0BankBase, g_u16MutiCmdRegOffset[u8ValidWriteIdx] + 4, stRiskCmd.u32DependInfo);
        VEN_WRITE_REG(pstVencIos->pVen0BankBase, g_u16MutiCmdRegOffset[u8ValidWriteIdx], stRiskCmd.u32EncBasicInfo);
    }
    else
    {
        VenLogE("%s %d. cann't get valid reg map entry\n", VENC_FILE_NAME, 1061);
        eRet = E_CODEC_RET_FAIL;
    }
    return eRet;
}

E_CODEC_RET HalVencIosRelease(ST_HalVencIos *pstVencIos)
{
    E_CODEC_RET eRet = E_CODEC_RET_FAIL;

    if (pstVencIos == NULL)
    {
        VenLogE("[%s_%d]release, pstVencIos = 0\n", __FUNCTION__, 1081);
        return eRet;
    }
    CamOsMemRelease(pstVencIos);
    g_s32VenMemAllcReleaseCnt--;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIosStreamOff(ST_HalVencIos *pstVencIos)
{
    uint32 u32RegValue = VEN_READ_REG(pstVencIos->pVenUdmaCtrlBase, 0x08);

    if (!pstVencIos->u8VenBlockScl && (u32RegValue & VEN_RING_HSK_EN))
    {
        VEN_WRITE_REG(pstVencIos->pVenUdmaCtrlBase, 0x08, u32RegValue & ~VEN_RING_HSK_EN);
        VEN_WRITE_REG(pstVencIos->pVenUdmaCtrlBase, 0x00, 0);
        VEN_WRITE_REG(pstVencIos->pVenUdmaCtrlBase, 0x04, 0);
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIosAcquire(ST_HalVencIos **ppstVencIos)
{
    E_CODEC_RET   eRet        = E_CODEC_RET_FAIL;
    ST_HalVencIos *pstVencIos = NULL;

    VEN_MEM_ALLOC(pstVencIos, sizeof(ST_HalVencIos), 1117);
    if (pstVencIos == NULL)
    {
        VenLogE("[%s_%d]memory alloc pstVencIos fail\n", __FUNCTION__, 1120);
        return eRet;
    }
    *ppstVencIos = pstVencIos;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIsrHandlerPartA(ST_HalVencIos *pstVencIos, ST_HalVencIsrStatus *pstStatus)
{
    E_CODEC_RET eRet        = E_CODEC_RET_SUCCESS;
    uint32      u32RegValue = VEN_READ_REG(pstVencIos->pVen1BankBase, 0x60);

    if (u32RegValue & VEN_IRQ_ILLEGAL_ACCESS)
    {
        pstStatus->eCodecStatus = CODEC_STATE_OTHERS;
        VenLogE("hardware illegal access, irq src: 0x%x\n", u32RegValue);
        VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x64, VEN_IRQ_ILLEGAL_ACCESS);
    }
    if (u32RegValue & VEN_IRQ_RE_ENCODE)
    {
        pstStatus->eCodecStatus     = CODEC_STATE_RE_ENCODE;
        pstStatus->u32InstId        = (VEN_READ_REG(pstVencIos->pVen0BankBase, 0x88) >> 8) & 0x3f;
        pstStatus->u64CurrInBuf     = (uint64)VEN_READ_REG(pstVencIos->pVen1BankBase, 0x258) << 4;
        pstStatus->u64CurrOutBuf    = (uint64)VEN_READ_REG(pstVencIos->pVen0BankBase, 0x208) << 4;
        pstStatus->u32CurrOutBufSize = VEN_READ_REG(pstVencIos->pVen0BankBase, 0x210);
        VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x64, VEN_IRQ_RE_ENCODE);
    }
    else if (u32RegValue & VEN_IRQ_FRAME_ABORT)
    {
        pstVencIos->u8AbortFrameDone = 1;
        pstStatus->u32InstId         = (VEN_READ_REG(pstVencIos->pVen0BankBase, 0x88) >> 8) & 0x3f;
        pstStatus->eCodecStatus      = CODEC_STATE_DROP_FRAME;
        VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x64, VEN_IRQ_FRAME_ABORT);
    }
    else if (u32RegValue & VEN_IRQ_BSP_EMPTY)
    {
        pstStatus->eCodecStatus      = CODEC_STATE_BSBUF_EMPTY;
        pstStatus->u32InstId         = (VEN_READ_REG(pstVencIos->pVen0BankBase, 0x88) >> 8) & 0x3f;
        pstStatus->u64CurrInBuf      = (uint64)VEN_READ_REG(pstVencIos->pVen1BankBase, 0x258) << 4;
        pstStatus->u64CurrOutBuf     = (uint64)VEN_READ_REG(pstVencIos->pVen0BankBase, 0x208) << 4;
        pstStatus->u32CurrOutBufSize = VEN_READ_REG(pstVencIos->pVen0BankBase, 0x210);
        VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x64, VEN_IRQ_BSP_EMPTY);
    }
    else if (u32RegValue & VEN_IRQ_TIMEOUT)
    {
        uint64 u64TimeOutSrc;

        pstStatus->eCodecStatus = CODEC_STATE_HW_TIMEOUT;
        pstStatus->u32InstId    = (VEN_READ_REG(pstVencIos->pVen0BankBase, 0x88) >> 8) & 0x3f;
        u64TimeOutSrc           = VEN_READ_REG(pstVencIos->pVen1BankBase, 0x78) | ((uint64)VEN_READ_REG(pstVencIos->pVen1BankBase, 0x7c) << 32);
        VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x70, 0);
        VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x6c, VEN_IRQ_TIMEOUT);
        VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x70, VEN_READ_REG(pstVencIos->pVen1BankBase, 0x70) | 0x1000);
        VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x64, VEN_IRQ_TIMEOUT);
        _HalVencIosCheckSclTimeout(pstVencIos);
        VenLogW("%s %d. irq 0x4 timeout, src = 0x%llx\n", VENC_FILE_NAME, 1273, u64TimeOutSrc);
        HalVencIosDebugDumpDebugReg(pstVencIos);
    }
    else if (u32RegValue & VEN_IRQ_SLICE_DONE)
    {
        pstStatus->eCodecStatus      = CODEC_STATE_SLICE_DONE;
        pstStatus->u32InstId         = (VEN_READ_REG(pstVencIos->pVen0BankBase, 0x88) >> 8) & 0x3f;
        pstStatus->u64CurrInBuf      = (uint64)VEN_READ_REG(pstVencIos->pVen1BankBase, 0x258) << 4;
        pstStatus->u64CurrOutBuf     = (uint64)VEN_READ_REG(pstVencIos->pVen0BankBase, 0x208) << 4;
        pstStatus->u32CurrOutBufSize = VEN_READ_REG(pstVencIos->pVen0BankBase, 0x210);
        VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x64, VEN_IRQ_SLICE_DONE);
    }
    else if (u32RegValue & VEN_IRQ_FRAME_DONE)
    {
        pstStatus->eCodecStatus = CODEC_STATE_DONE;
        VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x64, VEN_IRQ_FRAME_DONE);
    }
    else if (u32RegValue & VEN_IRQ_HSK_TIMEOUT)
    {
        VenLogW("%s %d. hsk timeout interrupt \n", VENC_FILE_NAME, 1298);
        VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x64, VEN_IRQ_HSK_TIMEOUT);
    }
    else if (u32RegValue & VEN_IRQ_OTP_HEVC)
    {
        VenLogW("%s %d. otp hevc error interrupt \n", VENC_FILE_NAME, 1303);
        VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x64, VEN_IRQ_OTP_HEVC);
    }
    else if (u32RegValue & VEN_IRQ_ERROR)
    {
        VenLogE("%s %d. error interrupt %d\n", VENC_FILE_NAME, 1309, u32RegValue);
        VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x64, u32RegValue & VEN_IRQ_ERROR);
        eRet = E_CODEC_RET_FAIL;
    }
    u32RegValue = VEN_READ_REG(pstVencIos->pEncGpCtrlBase, 0x8c);
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x8c, u32RegValue | 1);
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x8c, u32RegValue & ~1);
    return eRet;
}

E_CODEC_RET HalVencIsrHandlerPartB(ST_HalVencIos *pstVencIos, ST_HalVencIsrStatus stStatus, ST_VencBuf *pstReEncodeRegMapBuf)
{
    E_CODEC_RET eRet = E_CODEC_RET_SUCCESS;

    if (stStatus.eCodecStatus == CODEC_STATE_RE_ENCODE)
    {
        ST_FwRiscStatus stFwRiscStatus;

        stFwRiscStatus.u32Value     = VEN_READ_REG(pstVencIos->pVen0BankBase, 0x78);
        stFwRiscStatus.u8StatusSync = 1;
        if (pstReEncodeRegMapBuf != NULL && stFwRiscStatus.u8ReEncodeTimes >= 1 && stFwRiscStatus.u8ReEncodeTimes <= VEN_RE_ENCODE_TIMES)
        {
            VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x6c, VEN_ADDR_LOW(pstReEncodeRegMapBuf[stFwRiscStatus.u8ReEncodeTimes - 1].u64PhyAddr));
        }
        VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x78, stFwRiscStatus.u32Value);
    }
    return eRet;
}

E_CODEC_RET HalVencIosAddOutBuffer(ST_HalVencIos *pstVencIos, ST_VencBuf *pstBspBufferInfo)
{
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x20c, (pstBspBufferInfo->u32Size >> 4) - 1);
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x208, VEN_ADDR_LOW(pstBspBufferInfo->u64PhyAddr));
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x204, 1);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIosResetMiu(ST_HalVencIos *pstVencIos)
{
    int i;
    int s32TimeOut = 50000;

    if (pstVencIos->pMiuNormalWayBase != NULL)
    {
        VEN_WRITE_REG(pstVencIos->pMiuNormalWayBase, 0x34, 0x70);
        for (i = 0; i <= s32TimeOut; i++)
        {
            if ((VEN_READ_REG(pstVencIos->pMiuNormalWayBase, 0x38) & 0x2000) == 0)
            {
                break;
            }
            if (i == s32TimeOut)
            {
                VenLogE("%s %d. reset timeout\n", VENC_FILE_NAME, 1373);
            }
            CamOsUsSleep(10);
        }
        CamOsMsSleep(1);
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencPreReset(ST_HalVencIos *pstVencIos)
{
    pstVencIos->u8WriteIdx = 0;
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x8c, 0xff);
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x88, 0xff);
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x84, 0x3ff);
    HalVencIosResetMiu(pstVencIos);
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x84, 0);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIosAbortFrame(ST_HalVencIos *pstVencIos, uint8 u8AbortFrameId, ST_HalFrameParam *pstFrameParam)
{
    uint32 u32RegValue;
    int    i;
    int    s32TimeOut        = 100000;
    int    s32TimeToCheckMiu = 50000;

    if (pstFrameParam == NULL)
    {
        VenLogE("%s %d. pstFrameParam is 0\n", VENC_FILE_NAME, 1410);
        return E_CODEC_RET_FAIL;
    }
    if (VEN_READ_REG(pstVencIos->pVen0BankBase, 0x80) & 2)
    {
        VenLogW("%s %d. abort with frame done\n", VENC_FILE_NAME, 1416);
        return E_CODEC_RET_SUCCESS;
    }
    u32RegValue = (VEN_READ_REG(pstVencIos->pVen0BankBase, 0x88) >> 8) & 0xff;
    if (u8AbortFrameId != u32RegValue)
    {
        VenLogE("%s %d. FramId %d not equal to AbortId %d!\n", VENC_FILE_NAME, 1426, u32RegValue, u8AbortFrameId);
    }
    u32RegValue = VEN_READ_REG(pstVencIos->pVen0BankBase, 0x98);
    u32RegValue = (u32RegValue & 0xfff) | (u8AbortFrameId << 12);
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x98, u32RegValue);
    u32RegValue = VEN_READ_REG(pstVencIos->pVen0BankBase, 0x80);
    u32RegValue = (u32RegValue & ~0x11) | 0x10;
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x80, u32RegValue);
    for (i = 0; i <= s32TimeOut; i++)
    {
        if (pstVencIos->u8AbortFrameDone == 1)
        {
            pstVencIos->u8AbortFrameDone = 0;
            goto ABORT_DONE;
        }
        if (i == s32TimeToCheckMiu)
        {
            VenLogW("%s %d. abort frame, src %d\n", VENC_FILE_NAME, 1448, u32RegValue);
            VEN_READ_REG(pstVencIos->pEncGpCtrlBase, 0xdc);
            VEN_READ_REG(pstVencIos->pEncGpCtrlBase, 0xe0);
            u32RegValue = VEN_READ_REG(pstVencIos->pEncGpCtrlBase, 0xd4) & 0xffff;
            u32RegValue |= VEN_READ_REG(pstVencIos->pEncGpCtrlBase, 0xd8) << 16;
            if (u32RegValue != 0)
            {
                HalVencIosResetMiu(pstVencIos);
            }
        }
        else if (i == s32TimeOut)
        {
            VenLogE("%s %d. abort frame dead, src %d\n", VENC_FILE_NAME, 1465, u32RegValue);
            if (VEN_READ_REG(pstVencIos->pVen0BankBase, 0x80) & 2)
            {
                goto ABORT_DONE;
            }
            u32RegValue = VEN_READ_REG(pstVencIos->pEncGpCtrlBase, 0xdc) & 0xffff;
            u32RegValue |= VEN_READ_REG(pstVencIos->pEncGpCtrlBase, 0xe0) << 16;
        }
        CamOsUsSleep(10);
    }
    return E_CODEC_RET_FAIL;
ABORT_DONE:
    VEN_WRITE_REG(pstVencIos->pVenUdmaCtrlBase, 0x00, 0);
    VEN_WRITE_REG(pstVencIos->pVenUdmaCtrlBase, 0x04, 0);
    VEN_WRITE_REG(pstVencIos->pVenUdmaCtrlBase, 0x08, VEN_READ_REG(pstVencIos->pVenUdmaCtrlBase, 0x08) & ~VEN_RING_HSK_EN);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIosEnableHskMode(ST_HalVencIos *pstVencIos, uint8 u8EnableHskMode)
{
    uint32 u32RegValue = VEN_READ_REG(pstVencIos->pVenUdmaCtrlBase, 0x08);

    if (!u8EnableHskMode)
    {
        VEN_WRITE_REG(pstVencIos->pVenUdmaCtrlBase, 0x08, u32RegValue & ~VEN_RING_HSK_EN);
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIosDebugDumpDbgWriteFile(char *u8FileName, uint32 u32DumpLen, ST_HalVencIos *pstVencIos, uint32 u32BaseValue)
{
    CamFsFd pu8Fd       = NULL;
    uint32  u32RegValue = 0;
    uint32  u32Ven0StarCtrl;
    int32   i;

    if (u8FileName == NULL)
    {
        VenLogE("File path NULL\n");
        return E_CODEC_RET_FAIL;
    }
    if (u32DumpLen == 0)
    {
        VenLogE("the DumpLen is invalid\n");
        return E_CODEC_RET_FAIL;
    }
    if (CamFsOpen(&pu8Fd, u8FileName, CAM_FS_O_RDWR | CAM_FS_O_CREAT, 0644) != CAM_FS_OK)
    {
        VenLogE("Open %s FAIL\n", u8FileName);
        return E_CODEC_RET_FAIL;
    }
    u32Ven0StarCtrl = VEN_READ_REG(pstVencIos->pVen0BankBase, 0x80);
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x80, u32Ven0StarCtrl | 0x1000);
    u32RegValue = VEN_READ_REG(pstVencIos->pVen0BankBase, 0x88);
    u32RegValue |= 1;
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x88, u32RegValue);
    for (i = u32BaseValue; i != u32BaseValue + u32DumpLen; i++)
    {
        u32RegValue = i;
        VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0xc4, u32RegValue);
        VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0xc0, 0x10);
        u32RegValue = VEN_READ_REG(pstVencIos->pVen1BankBase, 0xcc);
        CamFsWrite(pu8Fd, &u32RegValue, sizeof(u32RegValue));
    }
    u32RegValue = VEN_READ_REG(pstVencIos->pVen0BankBase, 0x88);
    u32RegValue &= ~1;
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x88, u32RegValue);
    if (CamFsClose(pu8Fd) != CAM_FS_OK)
    {
        VenLogE("Close %s FAIL\n", u8FileName);
    }
    VEN_WRITE_REG(pstVencIos->pVen0BankBase, 0x80, u32Ven0StarCtrl);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIosDebugDumpRiscReg(ST_HalVencIos *pstVencIos)
{
    VenLogOut("====risc-v general purpose register status====\n");
    VenLogOut("PC=0x%x, RA=0x%x, SP=0x%x, GP=0x%x, TP=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x224),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x178),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x17c),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x180),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x184));
    VenLogOut("t0=0x%x, t1=0x%x, t2=0x%x, s0/fp=0x%x, s1=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x188),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x18c),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x190),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x194),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x198));
    VenLogOut("a0=0x%x, a1=0x%x, a2=0x%x, a3=0x%x, a4=0x%x, a5=0x%x, a6=0x%x, a7=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x19c),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1a0),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1a4),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1a8),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1ac),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1b0),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1b4),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1b8));
    VenLogOut("s2=0x%x, s3=0x%x, s4=0x%x, s5=0x%x, s6=0x%x, s7=0x%x, s8=0x%x, s9=0x%x, s10=0x%x, s11=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1bc),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1c0),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1c4),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1c8),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1cc),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1d0),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1d4),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1d8),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1dc),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1e0));
    VenLogOut("t3=0x%x, t4=0x%x, t5=0x%x, t6=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1e4),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1e8),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1ec),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1f0));
    VenLogOut("mstatus=0x%x, mie=0x%x, mtvec=0x%x, mscratch=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1f4),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1f8),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x1fc),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x200));
    VenLogOut("mepc=0x%x, mcause=0x%x, mtval=0x%x, mip=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x204),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x208),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x20c),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x210));
    VenLogOut("mcycle=0x%x, mcycleh=0x%x, minstret=0x%x, minstreth=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x214),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x218),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x21c),
              VEN_READ_REG(pstVencIos->pVen1BankBase, 0x220));
    VenLogOut("commit_instr1_pc=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x224));
    VenLogOut("lsu_state=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x228));
    VenLogOut("issue_state=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x22c));
    VenLogOut("control_state=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x230));
    VenLogOut("latest_target_addr=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x234));
    VenLogOut("current_commit_pc=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x238));
    VenLogOut("commit_ack=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x23c) & 0xf);
    VenLogOut("tcm_state=0x%x\n", (VEN_READ_REG(pstVencIos->pVen1BankBase, 0x23c) >> 4) & 0x3);
    VenLogOut("ro_riscv_trigger_id=0x%x\n", VEN_READ_REG(pstVencIos->pVen1BankBase, 0x240));
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencIosDebugDumpDebugReg(ST_HalVencIos *pstVencIos)
{
    uint32 i;
    uint32 u32BaseAddr;
    uint32 u32RegValue[16];

    VenLogOut(VEN_LOG_LINE);
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x00, 8);
    VenLogOut("VENC5_ENC_GP_CTRL_BASE 0x0 :0x%08x\n", VEN_READ_REG(pstVencIos->pEncGpCtrlBase, 0x00));
    HalVcodecDumpRegx16(pstVencIos->pEncGpCtrlBase, "dump gp ctrl");
    VenLogOut(VEN_LOG_LINE);
    VEN_WRITE_REG(pstVencIos->pEncGpCtrlBase, 0x00, 0x408);
    VenLogOut("VENC5_ENC_GP_CTRL_BASE  0x0 :0x%08x\n", VEN_READ_REG(pstVencIos->pEncGpCtrlBase, 0x00));
    HalVcodecDumpRegx16(pstVencIos->pEncGpCtrlBase, "dump gp ctrl");
    VenLogOut(VEN_LOG_LINE);
    VenLogOut("VENC5_ENC_BRG_SEC_A2M_BASE 0x0 :0x%08x\n", VEN_READ_REG(pstVencIos->pBrgSecA2mBase, 0x00));
    HalVcodecDumpRegx16(pstVencIos->pBrgSecA2mBase, "dump BrgSecA2m");
    VenLogOut(VEN_LOG_LINE);
    HalVcodecDumpRegx32(pstVencIos->pVen0BankBase, "dump ven0 low reg");
    HalVcodecDumpRegx32((uint8 *)pstVencIos->pVen0BankBase + 0x200, "dump ven0 high reg");
    HalVcodecDumpRegx32(pstVencIos->pVen1BankBase, "dump ven1 low reg");
    HalVcodecDumpRegx32((uint8 *)pstVencIos->pVen1BankBase + 0x200, "dump ven1 high reg");
    HalVcodecDumpRegx32(pstVencIos->pAv1BankBase, "dump av1 base");
    HalVcodecDumpRegx32(pstVencIos->pAvcBankBase, "dump avc/hevc base");
    HalVcodecDumpRegx32(pstVencIos->pVenUdmaBase, "dump wrap base");
    HalVcodecDumpRegx32(pstVencIos->pVenUdmaCtrlBase, "dump ring base");
    for (u32BaseAddr = 0; u32BaseAddr < 0x50; u32BaseAddr += 16)
    {
        for (i = 0; i < 16; i++)
        {
            VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x13c, u32BaseAddr + i);
            u32RegValue[i] = VEN_READ_REG(pstVencIos->pVen1BankBase, 0x140);
        }
        VenLogOut("debug bus[0x%04x] %08x %08x %08x %08x %08x %08x %08x %08x\n", u32BaseAddr, u32RegValue[0], u32RegValue[1], u32RegValue[2], u32RegValue[3], u32RegValue[4], u32RegValue[5], u32RegValue[6], u32RegValue[7]);
        VenLogOut("debug bus[0x%04x] %08x %08x %08x %08x %08x %08x %08x %08x\n", u32BaseAddr + 8, u32RegValue[8], u32RegValue[9], u32RegValue[10], u32RegValue[11], u32RegValue[12], u32RegValue[13], u32RegValue[14], u32RegValue[15]);
    }
    for (u32BaseAddr = 0x100; u32BaseAddr < 0x170; u32BaseAddr += 16)
    {
        for (i = 0; i < 16; i++)
        {
            VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x13c, u32BaseAddr + i);
            u32RegValue[i] = VEN_READ_REG(pstVencIos->pVen1BankBase, 0x140);
        }
        VenLogOut("debug bus[0x%04x] %08x %08x %08x %08x %08x %08x %08x %08x\n", u32BaseAddr, u32RegValue[0], u32RegValue[1], u32RegValue[2], u32RegValue[3], u32RegValue[4], u32RegValue[5], u32RegValue[6], u32RegValue[7]);
        VenLogOut("debug bus[0x%04x] %08x %08x %08x %08x %08x %08x %08x %08x\n", u32BaseAddr + 8, u32RegValue[8], u32RegValue[9], u32RegValue[10], u32RegValue[11], u32RegValue[12], u32RegValue[13], u32RegValue[14], u32RegValue[15]);
    }
    VEN_WRITE_REG(pstVencIos->pVen1BankBase, 0x13c, 0x200);
    VenLogOut("scl frmidx(0x%x) = 0x%x\n", VEN_RIU_ADDR(0x1213, 0x3d), VEN_READ_REG(VEN_RIU_REG(0x1213, 0x3d), 0));
    VenLogOut("scl linecnt(0x%x) = 0x%x\n", VEN_RIU_ADDR(0x1215, 0x20), VEN_READ_REG(VEN_RIU_REG(0x1215, 0x20), 0));
    VenLogOut("scl frmidx(0x%x) = 0x%x\n", VEN_RIU_ADDR(0x1213, 0x3d), VEN_READ_REG(VEN_RIU_REG(0x1213, 0x3d), 0));
    VenLogOut("scl linecnt(0x%x) = 0x%x\n", VEN_RIU_ADDR(0x1215, 0x20), VEN_READ_REG(VEN_RIU_REG(0x1215, 0x20), 0));
    VenLogOut("scl frmidx(0x%x) = 0x%x\n", VEN_RIU_ADDR(0x1213, 0x3d), VEN_READ_REG(VEN_RIU_REG(0x1213, 0x3d), 0));
    VenLogOut("scl linecnt(0x%x) = 0x%x\n", VEN_RIU_ADDR(0x1215, 0x20), VEN_READ_REG(VEN_RIU_REG(0x1215, 0x20), 0));
    return E_CODEC_RET_SUCCESS;
}
