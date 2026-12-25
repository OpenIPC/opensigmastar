#include "../hal_ive_common.h"
#include "hal_ive_reg.h"
#include "../drv_ive_st.h"
#include "hal_ive.h"
#include "cam_os_wrapper.h"

#define IVE_BANK0_WRITE(reg, field) OUTREG16(handle->base_addr0 + ((reg) << 2), handle->reg_bank0.field)
#define IVE_BANK0_READ(reg)         INREG16(handle->base_addr0 + ((reg) << 2))
#define IVE_BANK1_WRITE(reg, field) OUTREG16(handle->base_addr1 + ((reg) << 2), handle->reg_bank1.field)

#define IVE_MCM_BUSY_REG    0x1f202434
#define IVE_MCM_STATUS_REG  0x1f202438
#define IVE_MCM_BUSY_ON     0x8070
#define IVE_MCM_LAST_DONE_Z 0x100

#define IVE_MIN_WIDTH  16
#define IVE_MIN_HEIGHT 4

void ive_hal_init(ive_hal_handle *handle, ss_phys_addr_t *u64BankBase)
{
    CamOsMemset(handle, 0, sizeof(ive_hal_handle));
    handle->base_addr0 = u64BankBase[0];
    handle->base_addr1 = u64BankBase[1];
}

void ive_hal_set_irq_mask(ive_hal_handle *handle, IVE_HAL_IRQ_MASK mask)
{
    handle->reg_bank0.irq_mask = ~mask;
    IVE_BANK0_WRITE(0x10, reg10);
}

void ive_hal_clear_irq(ive_hal_handle *handle, IVE_HAL_IRQ_MASK mask)
{
    handle->reg_bank0.woc_irq_clr = mask;
    IVE_BANK0_WRITE(0x15, reg15);
}

IVE_HAL_IRQ_MASK ive_hal_get_irq_check(ive_hal_handle *handle, IVE_HAL_IRQ_MASK mask)
{
    handle->reg_bank0.irq_final_status = IVE_BANK0_READ(0x13);
    return handle->reg_bank0.irq_final_status & mask;
}

u16 ive_hal_get_irq(ive_hal_handle *handle)
{
    handle->reg_bank0.irq_final_status = IVE_BANK0_READ(0x13);
    return handle->reg_bank0.irq_final_status;
}

void ive_hal_set_operation(ive_hal_handle *handle, IVE_IOC_OP_TYPE op_type)
{
    handle->reg_bank1.op_type = op_type;
    IVE_BANK1_WRITE(0x04, reg04);
}

void ive_hal_mcm_busy_on_off(ive_hal_handle *handle, u8 u8Enable)
{
}

void ive_hal_padding_mode_set(ive_hal_handle *handle, int padding_mode)
{
    handle->reg_bank1.padding_mode = padding_mode;
    IVE_BANK1_WRITE(0x03, reg03);
}

void ive_hal_set_images(ive_hal_handle *handle, ive_ioc_config *config)
{
    u8 u8BlockSize;

    handle->reg_bank1.infmt  = config->input.format;
    handle->reg_bank1.outfmt = config->output.format;

    if (config->op_type == IVE_IOC_OP_TYPE_SAD)
    {
        u8BlockSize                    = 1 << (config->coeff_sad.block_mode + 2);
        handle->reg_bank1.frame_width  = config->input.width / u8BlockSize * u8BlockSize - 1;
        handle->reg_bank1.frame_height = config->input.height / u8BlockSize * u8BlockSize - 1;
    }
    else
    {
        handle->reg_bank1.frame_width  = config->input.width - 1;
        handle->reg_bank1.frame_height = config->input.height - 1;
    }

    handle->reg_bank1.src1_addr_low  = (u32)config->input.address[0] & 0xffff;
    handle->reg_bank1.src1_addr_high = (u32)config->input.address[0] >> 16;
    handle->reg_bank1.dst1_addr_low  = (u32)config->output.address[0] & 0xffff;
    handle->reg_bank1.dst1_addr_high = (u32)config->output.address[0] >> 16;
    handle->reg_bank1.src2_addr_low  = (u32)config->input.address[1] & 0xffff;
    handle->reg_bank1.src2_addr_high = (u32)config->input.address[1] >> 16;
    handle->reg_bank1.dst2_addr_low  = (u32)config->output.address[1] & 0xffff;
    handle->reg_bank1.dst2_addr_high = (u32)config->output.address[1] >> 16;
    handle->reg_bank1.src3_addr_low  = (u32)config->input.address[2] & 0xffff;
    handle->reg_bank1.src3_addr_high = (u32)config->input.address[2] >> 16;
    handle->reg_bank1.dst3_addr_low  = (u32)config->output.address[2] & 0xffff;
    handle->reg_bank1.dst3_addr_high = (u32)config->output.address[2] >> 16;

    handle->reg_bank1.src1_stride = config->input.stride[0] - 1;
    handle->reg_bank1.dst1_stride = config->output.stride[0] - 1;
    handle->reg_bank1.src2_stride = config->input.stride[1] - 1;
    handle->reg_bank1.dst2_stride = config->output.stride[1] - 1;
    handle->reg_bank1.src3_stride = config->input.stride[2] - 1;
    handle->reg_bank1.dst3_stride = config->output.stride[2] - 1;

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
}

static void _ive_hal_set_coeff_thresh(ive_hal_handle *handle, ive_ioc_coeff_thresh *coeff)
{
    handle->reg_bank1.op_mode        = coeff->mode;
    handle->reg_bank1.mask0          = coeff->min;
    handle->reg_bank1.mask1          = coeff->mid;
    handle->reg_bank1.mask2          = coeff->max;
    handle->reg_bank1.thresh_16bit_1 = coeff->low;
    handle->reg_bank1.thresh_16bit_2 = coeff->high;

    IVE_BANK1_WRITE(0x04, reg04);
    IVE_BANK1_WRITE(0x1a, reg1A);
    IVE_BANK1_WRITE(0x1b, reg1B);
    IVE_BANK1_WRITE(0x28, reg28);
    IVE_BANK1_WRITE(0x29, reg29);
}

static void _ive_hal_set_coeff_thresh_s16(ive_hal_handle *handle, ive_ioc_coeff_thresh_s16 *coeff)
{
    handle->reg_bank1.op_mode        = coeff->mode;
    handle->reg_bank1.mask0          = coeff->min;
    handle->reg_bank1.mask1          = coeff->mid;
    handle->reg_bank1.mask2          = coeff->max;
    handle->reg_bank1.thresh_16bit_1 = coeff->low;
    handle->reg_bank1.thresh_16bit_2 = coeff->high;

    IVE_BANK1_WRITE(0x04, reg04);
    IVE_BANK1_WRITE(0x1a, reg1A);
    IVE_BANK1_WRITE(0x1b, reg1B);
    IVE_BANK1_WRITE(0x28, reg28);
    IVE_BANK1_WRITE(0x29, reg29);
}

static void _ive_hal_set_coeff_thresh_u16(ive_hal_handle *handle, ive_ioc_coeff_thresh_u16 *coeff)
{
    handle->reg_bank1.op_mode        = coeff->mode;
    handle->reg_bank1.mask0          = coeff->min;
    handle->reg_bank1.mask1          = coeff->mid;
    handle->reg_bank1.mask2          = coeff->max;
    handle->reg_bank1.thresh_16bit_1 = coeff->low;
    handle->reg_bank1.thresh_16bit_2 = coeff->high;

    IVE_BANK1_WRITE(0x04, reg04);
    IVE_BANK1_WRITE(0x1a, reg1A);
    IVE_BANK1_WRITE(0x1b, reg1B);
    IVE_BANK1_WRITE(0x28, reg28);
    IVE_BANK1_WRITE(0x29, reg29);
}

static void _ive_hal_set_coeff_add(ive_hal_handle *handle, ive_ioc_coeff_add *coeff)
{
    handle->reg_bank1.op_mode      = coeff->mode;
    handle->reg_bank1.add_weight_x = coeff->weight_x;
    handle->reg_bank1.add_weight_y = coeff->weight_y;

    IVE_BANK1_WRITE(0x04, reg04);
    IVE_BANK1_WRITE(0x2b, reg2B);
    IVE_BANK1_WRITE(0x2c, reg2C);
}

static void _ive_hal_set_coeff_sub(ive_hal_handle *handle, ive_ioc_coeff_sub *coeff)
{
    handle->reg_bank1.op_mode = coeff->mode;

    IVE_BANK1_WRITE(0x04, reg04);
}

static void _ive_hal_set_coeff_sad(ive_hal_handle *handle, ive_ioc_coeff_sad *coeff)
{
    handle->reg_bank1.op_mode        = coeff->block_mode;
    handle->reg_bank1.outfmt         = coeff->out_mode;
    handle->reg_bank1.mask0          = coeff->min;
    handle->reg_bank1.mask1          = coeff->max;
    handle->reg_bank1.thresh_16bit_1 = coeff->thresh;

    IVE_BANK1_WRITE(0x04, reg04);
    IVE_BANK1_WRITE(0x05, reg05);
    IVE_BANK1_WRITE(0x1a, reg1A);
    IVE_BANK1_WRITE(0x28, reg28);
}

void ive_hal_set_burst(ive_hal_handle *handle)
{
}

void ive_hal_start(ive_hal_handle *handle)
{
    handle->reg_bank0.sw_fire = 1;
    IVE_BANK0_WRITE(0x00, reg00);
    handle->reg_bank0.sw_fire = 0;
}

void ive_hal_sw_reset(ive_hal_handle *handle, u8 u8WaitDone)
{
    u16 u16Retry = 11;

    handle->reg_bank0.sw_rst = 1;
    IVE_BANK0_WRITE(0x02, reg02);

    if (u8WaitDone)
    {
        OUTREG16(IVE_MCM_BUSY_REG, IVE_MCM_BUSY_ON);
        while (--u16Retry && (INREG16(IVE_MCM_STATUS_REG) & IVE_MCM_LAST_DONE_Z))
        {
            CamOsUsDelay(1);
        }
        if (INREG16(IVE_MCM_STATUS_REG) & IVE_MCM_LAST_DONE_Z)
        {
            IVE_MSG(IVE_MSG_ERR, "wait ive last done z reset timeout\n");
        }
        CamOsUsDelay(1);
    }

    handle->reg_bank0.sw_rst = 0;
    IVE_BANK0_WRITE(0x02, reg02);

    CamOsMemset(&handle->reg_bank0, 0, sizeof(ive_hal_reg_bank0));
    CamOsMemset(&handle->reg_bank1, 0, sizeof(ive_hal_reg_bank1));
}

IVE_HAL_RET_E ive_hal_get_check_params(IVE_IOC_OP_TYPE eOpType, IVE_CONFIG_WH_CHECK_E *peCheckFlag, u16 *pu16MaxW, u16 *pu16MaxH, u16 *pu16MinW, u16 *pu16MinH)
{
    switch (eOpType)
    {
        case IVE_IOC_OP_TYPE_THRESH:
        case IVE_IOC_OP_TYPE_THRESH_S16:
        case IVE_IOC_OP_TYPE_THRESH_U16:
        case IVE_IOC_OP_TYPE_AND:
        case IVE_IOC_OP_TYPE_OR:
        case IVE_IOC_OP_TYPE_XOR:
        case IVE_IOC_OP_TYPE_ADD:
        case IVE_IOC_OP_TYPE_SUB:
            *peCheckFlag = IVE_CONFIG_WH_CHECK_MATCH | IVE_CONFIG_WH_CHECK_INPUT;
            *pu16MinW    = IVE_MIN_WIDTH;
            *pu16MinH    = IVE_MIN_HEIGHT;
            break;
        case IVE_IOC_OP_TYPE_SAD:
            *peCheckFlag = IVE_CONFIG_WH_CHECK_INPUT;
            *pu16MinW    = IVE_MIN_WIDTH;
            *pu16MinH    = IVE_MIN_HEIGHT;
            break;
        default:
            IVE_MSG(IVE_MSG_ERR, "op(%d) is not supported\n", eOpType);
            return (IVE_HAL_RET_E)IVE_IOC_ERROR_PROC_CONFIG;
    }
    return IVE_HAL_SUCCESS;
}

void ive_hal_set_op_params(ive_hal_handle *pstHandle, ive_ioc_config *pstConfig)
{
    switch (pstConfig->op_type)
    {
        case IVE_IOC_OP_TYPE_THRESH:
            _ive_hal_set_coeff_thresh(pstHandle, &pstConfig->coeff_thresh);
            break;
        case IVE_IOC_OP_TYPE_THRESH_S16:
            _ive_hal_set_coeff_thresh_s16(pstHandle, &pstConfig->coeff_thresh_s16);
            break;
        case IVE_IOC_OP_TYPE_THRESH_U16:
            _ive_hal_set_coeff_thresh_u16(pstHandle, &pstConfig->coeff_thresh_u16);
            break;
        case IVE_IOC_OP_TYPE_ADD:
            _ive_hal_set_coeff_add(pstHandle, &pstConfig->coeff_add);
            break;
        case IVE_IOC_OP_TYPE_SUB:
            _ive_hal_set_coeff_sub(pstHandle, &pstConfig->coeff_sub);
            break;
        case IVE_IOC_OP_TYPE_SAD:
            _ive_hal_set_coeff_sad(pstHandle, &pstConfig->coeff_sad);
            break;
        default:
            break;
    }
}

void ive_hal_reg_dump(ss_phys_addr_t u64BankBase)
{
    int i;

    for (i = 0; i < 0x80; i += 8)
    {
        IVE_MSG(IVE_MSG_WRN, "%x:%02x %04x %04x %04x %04x %04x %04x %04x\n", i, INREG16(u64BankBase + (i << 2)), INREG16(u64BankBase + ((i + 1) << 2)),
                INREG16(u64BankBase + ((i + 2) << 2)), INREG16(u64BankBase + ((i + 3) << 2)), INREG16(u64BankBase + ((i + 4) << 2)),
                INREG16(u64BankBase + ((i + 5) << 2)), INREG16(u64BankBase + ((i + 6) << 2)), INREG16(u64BankBase + ((i + 7) << 2)));
    }
}
