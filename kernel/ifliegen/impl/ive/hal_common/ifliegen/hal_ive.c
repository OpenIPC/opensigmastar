#include "cam_os_wrapper.h"
#include "drv_ive_st.h"
#include "drv_miu.h"
#include "hal_ive.h"
#include "hal_ive_common.h"
#include "hal_ive_reg.h"
#include "ive_macros.h"

#define IVE_BANK0_WRITE(reg, field) OUTREG16(handle->base_addr0 + ((reg) << 2), handle->reg_bank0.field)
#define IVE_BANK0_READ(reg)         INREG16(handle->base_addr0 + ((reg) << 2))
#define IVE_BANK1_WRITE(reg, field) OUTREG16(handle->base_addr1 + ((reg) << 2), handle->reg_bank1.field)

#define IVE_MIN_WIDTH  16
#define IVE_MIN_HEIGHT 4

u32 g_u32BurstOutstanding;

void HAL_IVE_Init(HAL_IVE_HANDLE *handle, ss_phys_addr_t *u64BankBase)
{
    CamOsMemset(handle, 0, sizeof(HAL_IVE_HANDLE));
    handle->base_addr0 = u64BankBase[0];
    handle->base_addr1 = u64BankBase[1];
}

void HAL_IVE_SetIrqMask(HAL_IVE_HANDLE *handle, HAL_IVE_IRQ_MASK_e mask)
{
    handle->reg_bank0.irq_mask = ~mask;
}

void HAL_IVE_ClearIrq(HAL_IVE_HANDLE *handle, HAL_IVE_IRQ_MASK_e mask)
{
    handle->reg_bank0.woc_irq_clr = mask;
    IVE_BANK0_WRITE(0x15, reg15);
}

HAL_IVE_IRQ_MASK_e HAL_IVE_GetIrqCheck(HAL_IVE_HANDLE *handle, HAL_IVE_IRQ_MASK_e mask)
{
    handle->reg_bank0.irq_final_status = IVE_BANK0_READ(0x13);
    return handle->reg_bank0.irq_final_status & mask;
}

u16 HAL_IVE_GetIrq(HAL_IVE_HANDLE *handle)
{
    handle->reg_bank0.irq_final_status = IVE_BANK0_READ(0x13);
    return handle->reg_bank0.irq_final_status;
}

void HAL_IVE_SetOperation(HAL_IVE_HANDLE *handle, DRV_IVE_IOC_OP_TYPE_e op_type)
{
    handle->reg_bank1.op_type = op_type;
}

void HAL_IVE_McmBusyOnOff(HAL_IVE_HANDLE *handle, u8 u8Enable)
{
}

void HAL_IVE_PaddingModeSet(HAL_IVE_HANDLE *handle, int padding_mode)
{
    handle->reg_bank1.padding_mode = padding_mode;
}

void HAL_IVE_SetImages(HAL_IVE_HANDLE *handle, DRV_IVE_IOC_CONFIG *config)
{
    u64 u64InputAddr0  = config->input.address[0];
    u64 u64InputAddr1  = config->input.address[1];
    u64 u64InputAddr2  = config->input.address[2];
    u64 u64OutputAddr0 = config->output.address[0];
    u64 u64OutputAddr1 = config->output.address[1];
    u64 u64OutputAddr2 = config->output.address[2];

    handle->reg_bank1.infmt  = config->input.format;
    handle->reg_bank1.outfmt = config->output.format;

    if (config->op_type == E_DRV_IVE_IOC_OP_TYPE_SAD)
    {
        u8 u8Alignment = 1 << (config->coeff_sad.block_mode + 2);

        handle->reg_bank1.frame_width  = config->input.width / u8Alignment * u8Alignment - 1;
        handle->reg_bank1.frame_height = config->input.height / u8Alignment * u8Alignment - 1;
    }
    else
    {
        handle->reg_bank1.frame_width  = config->input.width - 1;
        handle->reg_bank1.frame_height = config->input.height - 1;
    }

    handle->reg_bank1.src1_addr_low  = u64InputAddr0 & 0xffff;
    handle->reg_bank1.src1_addr_high = (u64InputAddr0 >> 16) & 0xffff;
    handle->reg_bank1.src2_addr_low  = u64InputAddr1 & 0xffff;
    handle->reg_bank1.src2_addr_high = (u64InputAddr1 >> 16) & 0xffff;
    handle->reg_bank1.src3_addr_low  = u64InputAddr2 & 0xffff;
    handle->reg_bank1.src3_addr_high = (u64InputAddr2 >> 16) & 0xffff;
    handle->reg_bank1.src1_stride    = config->input.stride[0] - 1;
    handle->reg_bank1.src2_stride    = config->input.stride[1] - 1;
    handle->reg_bank1.src3_stride    = config->input.stride[2] - 1;

    handle->reg_bank1.dst1_addr_low  = u64OutputAddr0 & 0xffff;
    handle->reg_bank1.dst1_addr_high = (u64OutputAddr0 >> 16) & 0xffff;
    handle->reg_bank1.dst2_addr_low  = u64OutputAddr1 & 0xffff;
    handle->reg_bank1.dst2_addr_high = (u64OutputAddr1 >> 16) & 0xffff;
    handle->reg_bank1.dst3_addr_low  = u64OutputAddr2 & 0xffff;
    handle->reg_bank1.dst3_addr_high = (u64OutputAddr2 >> 16) & 0xffff;
    handle->reg_bank1.dst1_stride    = config->output.stride[0] - 1;
    handle->reg_bank1.dst2_stride    = config->output.stride[1] - 1;
    handle->reg_bank1.dst3_stride    = config->output.stride[2] - 1;
}

static void _HAL_IVE_SetCoeffThresh(HAL_IVE_HANDLE *handle, DRV_IVE_IOC_COEFF_THRESH *coeff)
{
    handle->reg_bank1.op_mode        = coeff->mode;
    handle->reg_bank1.mask0          = coeff->min;
    handle->reg_bank1.mask1          = coeff->mid;
    handle->reg_bank1.mask2          = coeff->max;
    handle->reg_bank1.thresh_16bit_1 = coeff->low;
    handle->reg_bank1.thresh_16bit_2 = coeff->high;
}

static void _HAL_IVE_SetCoeffThreshS16(HAL_IVE_HANDLE *handle, DRV_IVE_IOC_COEFF_THRESH_S16 *coeff)
{
    handle->reg_bank1.op_mode        = coeff->mode;
    handle->reg_bank1.mask0          = coeff->min;
    handle->reg_bank1.mask1          = coeff->mid;
    handle->reg_bank1.mask2          = coeff->max;
    handle->reg_bank1.thresh_16bit_1 = coeff->low;
    handle->reg_bank1.thresh_16bit_2 = coeff->high;
}

static void _HAL_IVE_SetCoeffThreshU16(HAL_IVE_HANDLE *handle, DRV_IVE_IOC_COEFF_THRESH_U16 *coeff)
{
    handle->reg_bank1.op_mode        = coeff->mode;
    handle->reg_bank1.mask0          = coeff->min;
    handle->reg_bank1.mask1          = coeff->mid;
    handle->reg_bank1.mask2          = coeff->max;
    handle->reg_bank1.thresh_16bit_1 = coeff->low;
    handle->reg_bank1.thresh_16bit_2 = coeff->high;
}

static void _HAL_IVE_SetCoeffAdd(HAL_IVE_HANDLE *handle, DRV_IVE_IOC_COEFF_ADD *coeff)
{
    handle->reg_bank1.op_mode      = coeff->mode;
    handle->reg_bank1.add_weight_x = coeff->weight_x;
    handle->reg_bank1.add_weight_y = coeff->weight_y;
}

static void _HAL_IVE_SetCoeffSub(HAL_IVE_HANDLE *handle, DRV_IVE_IOC_COEFF_SUB *coeff)
{
    handle->reg_bank1.op_mode = coeff->mode;
}

static void _HAL_IVE_SetCoeffSad(HAL_IVE_HANDLE *handle, DRV_IVE_IOC_COEFF_SAD *coeff)
{
    handle->reg_bank1.op_mode        = coeff->block_mode;
    handle->reg_bank1.outfmt         = coeff->out_mode;
    handle->reg_bank1.mask0          = coeff->min;
    handle->reg_bank1.mask1          = coeff->max;
    handle->reg_bank1.thresh_16bit_1 = coeff->thresh;
}

void HAL_IVE_SetBurst(HAL_IVE_HANDLE *handle)
{
}

static void _HAL_IVE_WriteParamsReg(HAL_IVE_HANDLE *handle)
{
    IVE_BANK0_WRITE(0x10, reg10);
    IVE_BANK1_WRITE(0x03, reg03);
    IVE_BANK1_WRITE(0x04, reg04);
    IVE_BANK1_WRITE(0x05, reg05);
    IVE_BANK1_WRITE(0x06, reg06);
    IVE_BANK1_WRITE(0x07, reg07);
    IVE_BANK1_WRITE(0x08, reg08);
    IVE_BANK1_WRITE(0x09, reg09);
    IVE_BANK1_WRITE(0x0a, reg0A);
    IVE_BANK1_WRITE(0x0b, reg0B);
    IVE_BANK1_WRITE(0x0c, reg0C);
    IVE_BANK1_WRITE(0x0d, reg0D);
    IVE_BANK1_WRITE(0x0e, reg0E);
    IVE_BANK1_WRITE(0x0f, reg0F);
    IVE_BANK1_WRITE(0x10, reg10);
    IVE_BANK1_WRITE(0x11, reg11);
    IVE_BANK1_WRITE(0x12, reg12);
    IVE_BANK1_WRITE(0x13, reg13);
    IVE_BANK1_WRITE(0x14, reg14);
    IVE_BANK1_WRITE(0x15, reg15);
    IVE_BANK1_WRITE(0x16, reg16);
    IVE_BANK1_WRITE(0x17, reg17);
    IVE_BANK1_WRITE(0x18, reg18);
    IVE_BANK1_WRITE(0x19, reg19);
    IVE_BANK1_WRITE(0x1a, reg1A);
    IVE_BANK1_WRITE(0x1b, reg1B);
    IVE_BANK1_WRITE(0x28, reg28);
    IVE_BANK1_WRITE(0x29, reg29);
    IVE_BANK1_WRITE(0x2b, reg2B);
    IVE_BANK1_WRITE(0x2c, reg2C);
}

void HAL_IVE_Start(HAL_IVE_HANDLE *handle)
{
    _HAL_IVE_WriteParamsReg(handle);

    handle->reg_bank0.sw_fire = 1;
    IVE_BANK0_WRITE(0x00, reg00);
    handle->reg_bank0.sw_fire = 0;
}

void HAL_IVE_SwReset(HAL_IVE_HANDLE *handle, u8 u8MiuResetSwitch)
{
    handle->reg_bank0.sw_rst = 1;
    IVE_BANK0_WRITE(0x02, reg02);

    if (u8MiuResetSwitch && drv_miu_module_reset_byid(MIU_CLIENTW_IVE, 1))
    {
        IVE_MSG(IVE_MSG_ERR, "reset wcmd port failed\n");
    }

    handle->reg_bank0.sw_rst = 0;
    IVE_BANK0_WRITE(0x02, reg02);

    CamOsMemset(&handle->reg_bank0, 0, sizeof(HAL_IVE_REG_BANK0));
    CamOsMemset(&handle->reg_bank1, 0, sizeof(HAL_IVE_REG_BANK1));
}

HAL_IVE_RET_e HAL_IVE_GetCheckParams(DRV_IVE_IOC_OP_TYPE_e eOpType, HAL_IVE_CONFIG_WH_CHECK_e *peCheckFlag, u16 *pu16MaxW, u16 *pu16MaxH, u16 *pu16MinW, u16 *pu16MinH)
{
    switch (eOpType)
    {
        case E_DRV_IVE_IOC_OP_TYPE_SAD:
            *peCheckFlag = E_HAL_IVE_CONFIG_WH_CHECK_INPUT;
            *pu16MinW    = IVE_MIN_WIDTH;
            *pu16MinH    = IVE_MIN_HEIGHT;
            break;
        case E_DRV_IVE_IOC_OP_TYPE_THRESH:
        case E_DRV_IVE_IOC_OP_TYPE_THRESH_S16:
        case E_DRV_IVE_IOC_OP_TYPE_THRESH_U16:
        case E_DRV_IVE_IOC_OP_TYPE_AND:
        case E_DRV_IVE_IOC_OP_TYPE_OR:
        case E_DRV_IVE_IOC_OP_TYPE_XOR:
        case E_DRV_IVE_IOC_OP_TYPE_ADD:
        case E_DRV_IVE_IOC_OP_TYPE_SUB:
            *peCheckFlag = E_HAL_IVE_CONFIG_WH_CHECK_MATCH | E_HAL_IVE_CONFIG_WH_CHECK_INPUT;
            *pu16MinW    = IVE_MIN_WIDTH;
            *pu16MinH    = IVE_MIN_HEIGHT;
            break;
        default:
            IVE_MSG(IVE_MSG_ERR, "op(%d) is not supported\n", eOpType);
            return (HAL_IVE_RET_e)E_DRV_IVE_IOC_ERROR_PROC_CONFIG;
    }
    return E_HAL_IVE_SUCCESS;
}

void HAL_IVE_SetOpParams(HAL_IVE_HANDLE *pstHandle, DRV_IVE_IOC_CONFIG *pstConfig)
{
    switch (pstConfig->op_type)
    {
        case E_DRV_IVE_IOC_OP_TYPE_THRESH:
            _HAL_IVE_SetCoeffThresh(pstHandle, &pstConfig->coeff_thresh);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_THRESH_S16:
            _HAL_IVE_SetCoeffThreshS16(pstHandle, &pstConfig->coeff_thresh_s16);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_THRESH_U16:
            _HAL_IVE_SetCoeffThreshU16(pstHandle, &pstConfig->coeff_thresh_u16);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_ADD:
            _HAL_IVE_SetCoeffAdd(pstHandle, &pstConfig->coeff_add);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_SUB:
            _HAL_IVE_SetCoeffSub(pstHandle, &pstConfig->coeff_sub);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_SAD:
            _HAL_IVE_SetCoeffSad(pstHandle, &pstConfig->coeff_sad);
            break;
        default:
            break;
    }
}

void HAL_IVE_RegDump(ss_phys_addr_t u64BankBase)
{
    int i;

    for (i = 0; i < 0x80; i += 8)
    {
        IVE_MSG(IVE_MSG_WRN, "%x:%02x %04x %04x %04x %04x %04x %04x %04x\n", i, INREG16(u64BankBase + (i << 2)), INREG16(u64BankBase + ((i + 1) << 2)),
                INREG16(u64BankBase + ((i + 2) << 2)), INREG16(u64BankBase + ((i + 3) << 2)), INREG16(u64BankBase + ((i + 4) << 2)),
                INREG16(u64BankBase + ((i + 5) << 2)), INREG16(u64BankBase + ((i + 6) << 2)), INREG16(u64BankBase + ((i + 7) << 2)));
    }
}

static void _HAL_IVE_DbgSelSet(HAL_IVE_HANDLE *handle, int sel_idx)
{
    handle->reg_bank0.dbg_sel = sel_idx;
    IVE_BANK0_WRITE(0x43, reg43);
}

static void _HAL_IVE_AxiSelSet(HAL_IVE_HANDLE *handle, int sel_idx)
{
    handle->reg_bank0.reg_axi_test_bus_sel = sel_idx;
    IVE_BANK0_WRITE(0x48, reg48);
}

void HAL_IVE_DebugRegDump(HAL_IVE_HANDLE *pstHandle)
{
    int i;

    CamOsPrintf("----------------------IVE Debug Reg Info----------------------\n");
    CamOsPrintf("%12s%24s\n", "DbgSel(0x43)", "DbgStatus(0x44~0x45)");
    for (i = 1; i < 32; i++)
    {
        _HAL_IVE_DbgSelSet(pstHandle, i);
        CamOsPrintf("%12d%24x\n", i,
                    ((INREG16(pstHandle->base_addr0 + (0x45 << 2)) & 0xff) << 16) | INREG16(pstHandle->base_addr0 + (0x44 << 2)));
    }

    CamOsPrintf("----------------------AXI Debug Reg Info----------------------\n");
    CamOsPrintf("%12s%24s%24s\n", "DbgSel(0x48)", "DbgRdOut(0x49~0x4a)", "DbgWrOut(0x4b~0x4c)");
    for (i = 0; i < 4; i++)
    {
        _HAL_IVE_AxiSelSet(pstHandle, i);
        CamOsPrintf("%12d%24x%24x\n", i,
                    ((INREG16(pstHandle->base_addr0 + (0x4a << 2)) & 0xff) << 16) | INREG16(pstHandle->base_addr0 + (0x49 << 2)),
                    ((INREG16(pstHandle->base_addr0 + (0x4c << 2)) & 0xff) << 16) | INREG16(pstHandle->base_addr0 + (0x4b << 2)));
    }
}
