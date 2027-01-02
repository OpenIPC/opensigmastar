#include "drv_miu.h"
#include "../hal_ive_common.h"
#include "hal_ive_reg.h"
#include "../drv_ive_st.h"
#include "hal_ive.h"
#include "cam_os_wrapper.h"

static void _ive_hal_set_coeff_adp_thresh(ive_hal_handle *handle, ive_ioc_coeff_adp_thresh *coeff);
static void _ive_hal_set_coeff_matrix_transform(ive_hal_handle *handle, ive_ioc_coeff_matrix_transform *coeff);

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
    u32 uVar1;

    CamOsMemset(handle,0,0x1a8);
    uVar1 = *(u32 *)((int)u64BankBase + 4);
    *(int *)&handle->base_addr0 = (int)*u64BankBase;
    *(u32 *)((int)&handle->base_addr0 + 4) = uVar1;
    uVar1 = *(u32 *)((int)u64BankBase + 0xc);
    *(int *)&handle->base_addr1 = (int)u64BankBase[1];
    *(u32 *)((int)&handle->base_addr1 + 4) = uVar1;
    uVar1 = *(u32 *)((int)u64BankBase + 0x14);
    *(int *)&handle->base_addr3 = (int)u64BankBase[2];
    *(u32 *)((int)&handle->base_addr3 + 4) = uVar1;
}

void ive_hal_set_irq_mask(ive_hal_handle *handle, IVE_HAL_IRQ_MASK mask)
{
    handle->reg_bank0.irq_mask = ~(u8)mask;
}

void ive_hal_set_bgblur_irq_mask(ive_hal_handle *handle, IVE_HAL_IRQ_MASK mask)
{
    *(u8 *)&handle->reg_bank3.reg02 = (*(u8 *)&handle->reg_bank3.reg02 & 0xf0) | (~(u8)mask & 0xf);
}

void ive_hal_clear_irq(ive_hal_handle *handle, IVE_HAL_IRQ_MASK mask)
{
    handle->reg_bank0.woc_irq_clr = mask;
    IVE_BANK0_WRITE(0x15, reg15);
}

void ive_hal_clear_bgblur_irq(ive_hal_handle *handle, IVE_HAL_IRQ_MASK mask)
{
    *(u8 *)&handle->reg_bank3.reg07 = (*(u8 *)&handle->reg_bank3.reg07 & 0xf0) | ((u8)mask & 0xf);
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg07) *)((int)handle->base_addr3 + -0x21ffffe4) = handle->reg_bank3.reg07;
}

IVE_HAL_IRQ_MASK ive_hal_get_irq_check(ive_hal_handle *handle, IVE_HAL_IRQ_MASK mask)
{
    handle->reg_bank0.irq_final_status = IVE_BANK0_READ(0x13);
    return handle->reg_bank0.irq_final_status & mask;
}

IVE_HAL_IRQ_MASK ive_hal_get_bgblur_irq_check(ive_hal_handle *handle, IVE_HAL_IRQ_MASK mask)
{
    IVE_HAL_IRQ_MASK IVar1;

    IVar1 = *(u16 *)((int)handle->base_addr3 + -0x21ffffec) & (IVE_HAL_IRQ_MASK_Y_CNT_HIT_2|IVE_HAL_IRQ_MASK_Y_CNT_HIT_1|IVE_HAL_IRQ_MASK_Y_CNT_HIT_0| IVE_HAL_IRQ_MASK_FRAME_DONE);
    *(u8 *)&handle->reg_bank3.reg05 = (*(u8 *)&handle->reg_bank3.reg05 & 0xf0) | (u8)IVar1 ;
    return IVar1 & mask;
}

u16 ive_hal_get_irq(ive_hal_handle *handle)
{
    handle->reg_bank0.irq_final_status = IVE_BANK0_READ(0x13);
    return handle->reg_bank0.irq_final_status;
}

u16 ive_hal_get_bgblur_irq(ive_hal_handle *handle)
{
    u16 uVar1;

    uVar1 = *(u16 *)((int)handle->base_addr3 + -0x21ffffec);
    *(u8 *)&handle->reg_bank3.reg05 = (*(u8 *)&handle->reg_bank3.reg05 & 0xf0) | ((u8)uVar1 & 0xf);
    return uVar1 & 0xf;
}

void ive_hal_set_operation(ive_hal_handle *handle, IVE_IOC_OP_TYPE op_type)
{
    handle->reg_bank1.op_type = (u8)op_type;
}

void ive_hal_mcm_busy_on_off(ive_hal_handle *handle, u8 u8Enable)
{
    *(u8 *)&handle->reg_bank0.reg42 = (*(u8 *)&handle->reg_bank0.reg42 & 0xfe) | (u8Enable & 1);
}

void ive_hal_bgblur_mcm_busy_on_off(ive_hal_handle *handle, u8 u8Enable)
{
    *(u8 *)&handle->reg_bank3.reg13 = (*(u8 *)&handle->reg_bank3.reg13 & 0xfe) | (u8Enable & 1);
}

void ive_hal_padding_mode_set(ive_hal_handle *handle, int padding_mode)
{
    *(u8 *)&handle->reg_bank1.reg03 = (*(u8 *)&handle->reg_bank1.reg03 & 0xfc) | ((u8)padding_mode & 3);
}

void ive_hal_set_images(ive_hal_handle *handle, ive_ioc_config *config)
{
    u16 uVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    u32 uVar9;
    u32 uVar10;
    u32 uVar11;
    u32 uVar12;
    u32 uVar13;

    uVar3 = (u32)config->output.address[2];
    uVar4 = *(u32 *)((int)config->output.address + 0x14);
    uVar5 = (u32)config->output.address[0];
    uVar9 = *(u32 *)((int)config->output.address + 4);
    uVar2 = (u32)config->output.address[1];
    uVar13 = *(u32 *)((int)config->output.address + 0xc);
    uVar8 = (u32)config->input.address[0];
    uVar12 = *(u32 *)((int)config->input.address + 4);
    uVar7 = (u32)config->input.address[1];
    uVar11 = *(u32 *)((int)config->input.address + 0xc);
    uVar6 = (u32)config->input.address[2];
    uVar10 = *(u32 *)((int)config->input.address + 0x14);
    handle->reg_bank1.infmt = (u8)config->input.format;
    handle->reg_bank1.outfmt = (u8)config->output.format;
    handle->reg_bank1.reg06 = config->input.width - 1;
    uVar1 = config->input.height;
    handle->reg_bank1.reg08 = (u16)uVar8;
    handle->reg_bank1.reg0C = (u16)uVar7;
    handle->reg_bank1.reg09 = (u16)((u32)uVar8 >> 0x10);
    handle->reg_bank1.reg0D = (u16)((u32)uVar7 >> 0x10);
    handle->reg_bank1.reg10 = (u16)uVar6;
    handle->reg_bank1.reg07 = uVar1 - 1;
    *(u8 *)&handle->reg_bank1.reg46 = (*(u8 *)&handle->reg_bank1.reg46 & 0xf0) | ((u8)uVar12 & 0xf);
    *(u8 *)&handle->reg_bank1.reg48 = (*(u8 *)&handle->reg_bank1.reg48 & 0xf0) | ((u8)uVar11 & 0xf);
    handle->reg_bank1.reg11 = (u16)((u32)uVar6 >> 0x10);
    *(u8 *)&handle->reg_bank1.reg4a = (*(u8 *)&handle->reg_bank1.reg4a & 0xf0) | ((u8)uVar10 & 0xf);
    handle->reg_bank1.reg14 = config->input.stride[0] - 1;
    handle->reg_bank1.reg16 = config->input.stride[1] - 1;
    uVar1 = config->input.stride[2];
    handle->reg_bank1.reg0E = (u16)uVar2;
    handle->reg_bank1.reg0F = (u16)((u32)uVar2 >> 0x10);
    handle->reg_bank1.reg0A = (u16)uVar5;
    handle->reg_bank1.reg12 = (u16)uVar3;
    handle->reg_bank1.reg0B = (u16)((u32)uVar5 >> 0x10);
    *(u8 *)&handle->reg_bank1.reg49 = (*(u8 *)&handle->reg_bank1.reg49 & 0xf0) | ((u8)uVar13 & 0xf);
    handle->reg_bank1.reg13 = (u16)((u32)uVar3 >> 0x10);
    handle->reg_bank1.reg18 = uVar1 - 1;
    *(u8 *)&handle->reg_bank1.reg47 = (*(u8 *)&handle->reg_bank1.reg47 & 0xf0) | ((u8)uVar9 & 0xf);
    *(u8 *)&handle->reg_bank1.reg4b = (*(u8 *)&handle->reg_bank1.reg4b & 0xf0) | ((u8)uVar4 & 0xf);
    handle->reg_bank1.reg15 = config->output.stride[0] - 1;
    handle->reg_bank1.reg17 = config->output.stride[1] - 1;
    handle->reg_bank1.reg19 = config->output.stride[2] - 1;
}

void ive_hal_set_bgblur_images(ive_hal_handle *handle, ive_ioc_config *config)
{
    s32 *psVar1;
    u16 uVar2;
    u16 uVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;

    psVar1 = config->coeff_matrix_transform.s32MatrixArray + 2;
    uVar3 = *(u16 *)((int)psVar1 + 2);
    uVar6 = *(u32 *)((int)config->coeff_bgblur.stSrcYMask.address + 4);
    uVar5 = (u32)config->coeff_gmm.stSrc[0].address[0];
    uVar4 = *(u32 *)((int)config->coeff_gmm.stSrc[0].address + 4);
    handle->reg_bank3.reg19 = (__typeof__(((ive_hal_reg_bank3 *)0)->reg19))*(u16 *)psVar1;
    handle->reg_bank3.reg1a = (__typeof__(((ive_hal_reg_bank3 *)0)->reg1a))uVar3;
    *(u8 *)&handle->reg_bank3.reg1b = (*(u8 *)&handle->reg_bank3.reg1b & 0xf0) | ((u8)uVar6 & 0xf);
    uVar2 = config->coeff_filter_csc.csc.coeff[7];
    handle->reg_bank3.reg1d = (__typeof__(((ive_hal_reg_bank3 *)0)->reg1d))(short)uVar5;
    handle->reg_bank3.reg1e = (__typeof__(((ive_hal_reg_bank3 *)0)->reg1e))(short)((u32)uVar5 >> 0x10);
    handle->reg_bank3.reg1c = (short)((int)(uVar2 + 0xf) >> 4) * 0x10 - 1;
    *(u8 *)&handle->reg_bank3.reg1f = (*(u8 *)&handle->reg_bank3.reg1f & 0xf0) | ((u8)uVar4 & 0xf);
    handle->reg_bank3.reg20 = (short)((int)(config->coeff_filter_csc.csc.coeff[7] + 0xf) >> 4) * 0x10 - 1;
    uVar5 = (u32)config->coeff_gmm.stSrc[2].address[0];
    uVar7 = *(u32 *)((int)config->coeff_gmm.stSrc[2].address + 4);
    uVar6 = (u32)config->coeff_gmm.stSrc[2].address[1];
    uVar4 = *(u32 *)((int)config->coeff_gmm.stSrc[2].address + 0xc);
    handle->reg_bank3.reg29 = (__typeof__(((ive_hal_reg_bank3 *)0)->reg29))(short)uVar5;
    handle->reg_bank3.reg2a = (__typeof__(((ive_hal_reg_bank3 *)0)->reg2a))(short)((u32)uVar5 >> 0x10);
    *(u8 *)&handle->reg_bank3.reg2b = (*(u8 *)&handle->reg_bank3.reg2b & 0xf0) | ((u8)uVar7 & 0xf);
    uVar2 = *(u16 *)((int)&config->coeff_filter + 0xa0);
    handle->reg_bank3.reg2d = (__typeof__(((ive_hal_reg_bank3 *)0)->reg2d))(short)uVar6;
    handle->reg_bank3.reg2e = (__typeof__(((ive_hal_reg_bank3 *)0)->reg2e))(short)((u32)uVar6 >> 0x10);
    handle->reg_bank3.reg2c = (short)((int)(uVar2 + 0xf) >> 4) * 0x10 - 1;
    *(u8 *)&handle->reg_bank3.reg2f = (*(u8 *)&handle->reg_bank3.reg2f & 0xf0) | ((u8)uVar4 & 0xf);
    handle->reg_bank3.reg30 = (short)((int)(*(u16 *)((int)&config->coeff_filter + 0xa2) + 0xf) >> 4) * 0x10 - 1;
    uVar5 = (u32)config->coeff_gmm.stSrc[1].address[0];
    uVar7 = *(u32 *)((int)config->coeff_gmm.stSrc[1].address + 4);
    uVar6 = (u32)config->coeff_gmm.stSrc[1].address[1];
    uVar4 = *(u32 *)((int)config->coeff_gmm.stSrc[1].address + 0xc);
    handle->reg_bank3.reg21 = (__typeof__(((ive_hal_reg_bank3 *)0)->reg21))(short)uVar5;
    handle->reg_bank3.reg22 = (__typeof__(((ive_hal_reg_bank3 *)0)->reg22))(short)((u32)uVar5 >> 0x10);
    *(u8 *)&handle->reg_bank3.reg23 = (*(u8 *)&handle->reg_bank3.reg23 & 0xf0) | ((u8)uVar7 & 0xf);
    uVar2 = *(u16 *)((int)&config->coeff_filter + 0x78);
    handle->reg_bank3.reg25 = (__typeof__(((ive_hal_reg_bank3 *)0)->reg25))(short)uVar6;
    handle->reg_bank3.reg26 = (__typeof__(((ive_hal_reg_bank3 *)0)->reg26))(short)((u32)uVar6 >> 0x10);
    handle->reg_bank3.reg24 = (short)((int)(uVar2 + 0xf) >> 4) * 0x10 - 1;
    *(u8 *)&handle->reg_bank3.reg27 = (*(u8 *)&handle->reg_bank3.reg27 & 0xf0) | ((u8)uVar4 & 0xf);
    handle->reg_bank3.reg28 = (short)((int)(*(u16 *)((int)&config->coeff_filter + 0x7a) + 0xf) >> 4) * 0x10 - 1;
    uVar5 = (u32)config->coeff_gmm.stDstFg[0].address[1];
    uVar7 = *(u32 *)((int)config->coeff_gmm.stDstFg[0].address + 0xc);
    uVar6 = (u32)config->coeff_gmm.stDstFg[0].address[2];
    uVar4 = *(u32 *)((int)config->coeff_gmm.stDstFg[0].address + 0x14);
    handle->reg_bank3.reg39 = (__typeof__(((ive_hal_reg_bank3 *)0)->reg39))(short)uVar5;
    handle->reg_bank3.reg3a = (__typeof__(((ive_hal_reg_bank3 *)0)->reg3a))(short)((u32)uVar5 >> 0x10);
    *(u8 *)&handle->reg_bank3.reg3b = (*(u8 *)&handle->reg_bank3.reg3b & 0xf0) | ((u8)uVar7 & 0xf);
    uVar2 = *(u16 *)((int)&config->coeff_filter + 0xf8);
    handle->reg_bank3.reg3d = (__typeof__(((ive_hal_reg_bank3 *)0)->reg3d))(short)uVar6;
    handle->reg_bank3.reg3e = (__typeof__(((ive_hal_reg_bank3 *)0)->reg3e))(short)((u32)uVar6 >> 0x10);
    handle->reg_bank3.reg3c = (short)((int)(uVar2 + 0xf) >> 4) * 0x10 - 1;
    *(u8 *)&handle->reg_bank3.reg3f = (*(u8 *)&handle->reg_bank3.reg3f & 0xf0) | ((u8)uVar4 & 0xf);
    handle->reg_bank3.reg40 = (short)((int)(*(u16 *)((int)&config->coeff_filter + 0xfa) + 0xf) >> 4) * 0x10 - 1;
    uVar5 = (u32)config->output.address[0];
    uVar7 = *(u32 *)((int)config->output.address + 4);
    uVar6 = (u32)config->output.address[1];
    uVar4 = *(u32 *)((int)config->output.address + 0xc);
    handle->reg_bank3.reg59 = (__typeof__(((ive_hal_reg_bank3 *)0)->reg59))(short)uVar5;
    handle->reg_bank3.reg5a = (__typeof__(((ive_hal_reg_bank3 *)0)->reg5a))(short)((u32)uVar5 >> 0x10);
    *(u8 *)&handle->reg_bank3.reg5b = (*(u8 *)&handle->reg_bank3.reg5b & 0xf0) | ((u8)uVar7 & 0xf);
    uVar2 = config->output.stride[0];
    handle->reg_bank3.reg5d = (__typeof__(((ive_hal_reg_bank3 *)0)->reg5d))(short)uVar6;
    handle->reg_bank3.reg5e = (__typeof__(((ive_hal_reg_bank3 *)0)->reg5e))(short)((u32)uVar6 >> 0x10);
    handle->reg_bank3.reg5c = (short)((int)(uVar2 + 0xf) >> 4) * 0x10 - 1;
    *(u8 *)&handle->reg_bank3.reg5f = (*(u8 *)&handle->reg_bank3.reg5f & 0xf0) | ((u8)uVar4 & 0xf);
    handle->reg_bank3.reg60 = (short)((int)(config->output.stride[1] + 0xf) >> 4) * 0x10 - 1;
    if (config->coeff_sobel.mode != IVE_IOC_MODE_SOBEL_VERTICAL)
    {
        handle->reg_bank3.reg63 = *(short *)((int)&config->coeff_filter + 0xaa) - 1;
        handle->reg_bank3.reg64 = *(short *)((int)&config->coeff_filter + 0xac) - 1;
    }
    handle->reg_bank3.reg61 = config->coeff_csc.coeff[6] - 1;
    handle->reg_bank3.reg62 = config->coeff_csc.coeff[7] - 1;
    handle->reg_bank3.reg67 = *(short *)((int)&config->coeff_filter + 0x84) - 1;
    handle->reg_bank3.reg68 = *(short *)((int)&config->coeff_filter + 0x86) - 1;
}

static void _ive_hal_set_coeff_mask(ive_hal_handle *handle, u8 *mask, u8 shift)
{
    u8 bVar1;

    handle->reg_bank1.mask0 = *mask;
    handle->reg_bank1.mask1 = mask[1];
    handle->reg_bank1.mask2 = mask[2];
    handle->reg_bank1.mask3 = mask[3];
    handle->reg_bank1.mask4 = mask[4];
    handle->reg_bank1.mask5 = mask[5];
    handle->reg_bank1.mask6 = mask[6];
    handle->reg_bank1.mask7 = mask[7];
    handle->reg_bank1.mask8 = mask[8];
    handle->reg_bank1.mask9 = mask[9];
    handle->reg_bank1.mask10 = mask[10];
    handle->reg_bank1.mask11 = mask[0xb];
    handle->reg_bank1.mask12 = mask[0xc];
    handle->reg_bank1.mask13 = mask[0xd];
    handle->reg_bank1.mask14 = mask[0xe];
    handle->reg_bank1.mask15 = mask[0xf];
    handle->reg_bank1.mask16 = mask[0x10];
    handle->reg_bank1.mask17 = mask[0x11];
    handle->reg_bank1.mask18 = mask[0x12];
    handle->reg_bank1.mask19 = mask[0x13];
    handle->reg_bank1.mask20 = mask[0x14];
    handle->reg_bank1.mask21 = mask[0x15];
    handle->reg_bank1.mask22 = mask[0x16];
    handle->reg_bank1.mask23 = mask[0x17];
    bVar1 = mask[0x18];
    handle->reg_bank1.shift = shift;
    handle->reg_bank1.mask24 = bVar1;
}

static void _ive_hal_set_coeff_filter(ive_hal_handle *handle, ive_ioc_coeff_filter *coeff)
{
    _ive_hal_set_coeff_mask(handle,coeff->mask,coeff->shift);
}

static void _ive_hal_set_coeff_csc(ive_hal_handle *handle, ive_ioc_coeff_csc *coeff)
{
    handle->reg_bank1.reg30 = (handle->reg_bank1.reg30 & 0xf000) | (coeff->coeff[0] & 0xfff);
    handle->reg_bank1.reg31 = (handle->reg_bank1.reg31 & 0xf000) | (coeff->coeff[1] & 0xfff);
    handle->reg_bank1.reg32 = (handle->reg_bank1.reg32 & 0xf000) | (coeff->coeff[2] & 0xfff);
    handle->reg_bank1.reg33 = (handle->reg_bank1.reg33 & 0xf000) | (coeff->coeff[3] & 0xfff);
    handle->reg_bank1.reg34 = (handle->reg_bank1.reg34 & 0xf000) | (coeff->coeff[4] & 0xfff);
    handle->reg_bank1.reg35 = (handle->reg_bank1.reg35 & 0xf000) | (coeff->coeff[5] & 0xfff);
    handle->reg_bank1.reg36 = (handle->reg_bank1.reg36 & 0xf000) | (coeff->coeff[6] & 0xfff);
    handle->reg_bank1.reg37 = (handle->reg_bank1.reg37 & 0xf000) | (coeff->coeff[7] & 0xfff);
    handle->reg_bank1.reg38 = (handle->reg_bank1.reg38 & 0xf000) | (coeff->coeff[8] & 0xfff);
    handle->reg_bank1.reg39 = (handle->reg_bank1.reg39 & 0xf000) | (coeff->offset[0] & 0xfff);
    handle->reg_bank1.reg3A = (handle->reg_bank1.reg3A & 0xf000) | (coeff->offset[1] & 0xfff);
    handle->reg_bank1.reg3B = (handle->reg_bank1.reg3B & 0xf000) | (coeff->offset[2] & 0xfff);
    handle->reg_bank1.csc_clamp0_low = coeff->clamp[0].clamp_low;
    handle->reg_bank1.csc_clamp0_high = coeff->clamp[0].clamp_high;
    handle->reg_bank1.csc_clamp1_low = coeff->clamp[1].clamp_low;
    handle->reg_bank1.csc_clamp1_high = coeff->clamp[1].clamp_high;
    handle->reg_bank1.csc_clamp2_low = coeff->clamp[2].clamp_low;
    handle->reg_bank1.csc_clamp2_high = coeff->clamp[2].clamp_high;
}

static void _ive_hal_set_coeff_sobel(ive_hal_handle *handle, ive_ioc_coeff_sobel *coeff)
{
    _ive_hal_set_coeff_mask(handle,coeff->mask,0);
    handle->reg_bank1.outfmt = (u8)coeff->mode;
}

static void _ive_hal_set_coeff_mag_and_ang(ive_hal_handle *handle, ive_ioc_coeff_mag_and_ang *coeff)
{
    _ive_hal_set_coeff_mask(handle,coeff->mask,0);
    handle->reg_bank1.outfmt = (u8)coeff->mode;
    handle->reg_bank1.reg28 = (__typeof__(((ive_hal_reg_bank1 *)0)->reg28))coeff->thresh;
}

static void _ive_hal_set_coeff_ord_stat_filter(ive_hal_handle *handle, ive_ioc_coeff_ord_stat_filter *coeff)
{
    handle->reg_bank1.op_mode = (u8)coeff->mode;
}

static void _ive_hal_set_coeff_bernsen(ive_hal_handle *handle, ive_ioc_coeff_bernsen *coeff)
{
    handle->reg_bank1.op_mode = (u8)coeff->mode;
    handle->reg_bank1.reg28 = (__typeof__(((ive_hal_reg_bank1 *)0)->reg28))coeff->thresh;
}

static void _ive_hal_set_coeff_dilate(ive_hal_handle *handle, ive_ioc_coeff_dilate *coeff)
{
    _ive_hal_set_coeff_mask(handle,coeff->mask,0);
}

static void _ive_hal_set_coeff_erode(ive_hal_handle *handle, ive_ioc_coeff_erode *coeff)
{
    _ive_hal_set_coeff_mask(handle,coeff->mask,0);
}

static void _ive_hal_set_coeff_thresh(ive_hal_handle *handle, ive_ioc_coeff_thresh *coeff)
{
    handle->reg_bank1.op_mode = (u8)coeff->mode;
    handle->reg_bank1.mask0 = coeff->min;
    handle->reg_bank1.mask1 = coeff->mid;
    handle->reg_bank1.mask2 = coeff->max;
    handle->reg_bank1.reg28 = (__typeof__(((ive_hal_reg_bank1 *)0)->reg28))coeff->low;
    handle->reg_bank1.reg29 = (__typeof__(((ive_hal_reg_bank1 *)0)->reg29))coeff->high;
}

static void _ive_hal_set_coeff_thresh_s16(ive_hal_handle *handle, ive_ioc_coeff_thresh_s16 *coeff)
{
    handle->reg_bank1.op_mode = (u8)coeff->mode;
    handle->reg_bank1.mask0 = coeff->min;
    handle->reg_bank1.mask1 = coeff->mid;
    handle->reg_bank1.mask2 = coeff->max;
    handle->reg_bank1.reg28 = (__typeof__(((ive_hal_reg_bank1 *)0)->reg28))coeff->low;
    handle->reg_bank1.reg29 = (__typeof__(((ive_hal_reg_bank1 *)0)->reg29))coeff->high;
}

static void _ive_hal_set_coeff_thresh_u16(ive_hal_handle *handle, ive_ioc_coeff_thresh_u16 *coeff)
{
    handle->reg_bank1.op_mode = (u8)coeff->mode;
    handle->reg_bank1.mask0 = coeff->min;
    handle->reg_bank1.mask1 = coeff->mid;
    handle->reg_bank1.mask2 = coeff->max;
    handle->reg_bank1.reg28 = (__typeof__(((ive_hal_reg_bank1 *)0)->reg28))coeff->low;
    handle->reg_bank1.reg29 = (__typeof__(((ive_hal_reg_bank1 *)0)->reg29))coeff->high;
}

static void _ive_hal_set_coeff_add(ive_hal_handle *handle, ive_ioc_coeff_add *coeff)
{
    handle->reg_bank1.op_mode = (u8)coeff->mode;
    handle->reg_bank1.reg2B = (__typeof__(((ive_hal_reg_bank1 *)0)->reg2B))coeff->weight_x;
    handle->reg_bank1.reg2C = (__typeof__(((ive_hal_reg_bank1 *)0)->reg2C))coeff->weight_y;
}

static void _ive_hal_set_coeff_sub(ive_hal_handle *handle, ive_ioc_coeff_sub *coeff)
{
    handle->reg_bank1.op_mode = (u8)coeff->mode;
}

static void _ive_hal_set_coeff_16to8(ive_hal_handle *handle, ive_ioc_coeff_16to8 *coeff)
{
    u32 uVar1;

    handle->reg_bank1.op_mode = (u8)coeff->mode;
    uVar1 = ((u32)((u32)coeff->numerator << 0x10) / (u32)((u32)coeff->denominator));
    handle->reg_bank1.reg2A = (u16)uVar1;
    handle->reg_bank1.mask0 = coeff->bias;
}

static void _ive_hal_set_coeff_map(ive_hal_handle *handle, u64 map_addr)
{
    handle->reg_bank1.reg08 = (u16)map_addr;
    handle->reg_bank1.reg09 = (u16)(map_addr >> 0x10);
    *(u8 *)&handle->reg_bank1.reg46 = (*(u8 *)&handle->reg_bank1.reg46 & 0xf0) | ((u8)(map_addr >> 0x20) & 0xf);
}

static void _ive_hal_set_coeff_integral(ive_hal_handle *handle, ive_ioc_coeff_integral *coeff)
{
    handle->reg_bank1.op_mode = (u8)coeff->mode;
}

static void _ive_hal_set_coeff_sad(ive_hal_handle *handle, ive_ioc_coeff_sad *coeff)
{
    handle->reg_bank1.op_mode = (u8)coeff->block_mode;
    handle->reg_bank1.outfmt = (u8)coeff->out_mode;
    handle->reg_bank1.mask0 = coeff->min;
    handle->reg_bank1.mask1 = coeff->max;
    handle->reg_bank1.reg28 = (__typeof__(((ive_hal_reg_bank1 *)0)->reg28))coeff->thresh;
}

static void _ive_hal_set_coeff_ncc(ive_hal_handle *handle, u64 output_addr)
{
    handle->reg_bank1.reg0A = (u16)output_addr;
    handle->reg_bank1.reg0B = (u16)(output_addr >> 0x10);
    *(u8 *)&handle->reg_bank1.reg47 = (*(u8 *)&handle->reg_bank1.reg47 & 0xf0) | ((u8)(output_addr >> 0x20) & 0xf);
}

static void _ive_hal_set_coeff_lbp(ive_hal_handle *handle, ive_ioc_coeff_lbp *coeff)
{
    handle->reg_bank1.op_mode = (u8)coeff->mode;
    handle->reg_bank1.infmt = (u8)coeff->chlmode;
    handle->reg_bank1.reg28 = (__typeof__(((ive_hal_reg_bank1 *)0)->reg28))coeff->thresh;
}

static void _ive_hal_set_coeff_bat(ive_hal_handle *handle, ive_ioc_coeff_bat *coeff)
{
    handle->reg_bank1.thresh_16bit_1 = coeff->h_times;
    handle->reg_bank1.reg29 = (__typeof__(((ive_hal_reg_bank1 *)0)->reg29))coeff->v_times;
}

static void _ive_hal_set_coeff_adp_thresh(ive_hal_handle *handle, ive_ioc_coeff_adp_thresh *coeff)
{
    handle->reg_bank1.mask0 = coeff->u8HalfMaskx;
    handle->reg_bank1.mask1 = coeff->u8HalfMasky;
    handle->reg_bank1.shift = coeff->s8Offset;
    handle->reg_bank1.reg28 = coeff->u8ValueThr;
    handle->reg_bank1.reg2B = coeff->u8RateThr;
}

static void _ive_hal_set_coeff_matrix_transform(ive_hal_handle *handle, ive_ioc_coeff_matrix_transform *coeff)
{
    u16 aVar1;
    u8 bVar2;
    IVE_IOC_CHANNEL_MODE_MATRIX_TRANSFORM v2;
    handle->reg_bank1.op_mode = (u8)coeff->ctrl_mode;
    v2 = coeff->chl_mode;
    if (v2 == IVE_IOC_MODE_MATRIX_TRANSFORM_C2)
    {
        handle->reg_bank1.reg05 = 0xe0e;
        handle->reg_bank1.reg40 = (u16)coeff->s32MatrixArray[0];
        handle->reg_bank1.reg41 = *(u16 *)((int)coeff->s32MatrixArray + 2);
        handle->reg_bank1.reg42 = (u16)coeff->s32MatrixArray[1];
        handle->reg_bank1.reg43 = *(u16 *)((int)coeff->s32MatrixArray + 6);
        handle->reg_bank1.reg44 = 0x0;
        handle->reg_bank1.reg45 = 0x0;
        handle->reg_bank1.mask0 = (u8)coeff->s32MatrixArray[2];
        handle->reg_bank1.mask1 = (u8)((u32)coeff->s32MatrixArray[2] >> 8);
        handle->reg_bank1.mask2 = (u8)*(u16 *)((int)coeff->s32MatrixArray + 10);
        handle->reg_bank1.mask3 = *(u8 *)((int)coeff->s32MatrixArray + 0xb);
        handle->reg_bank1.mask4 = (u8)coeff->s32MatrixArray[3];
        handle->reg_bank1.mask5 = (u8)((u32)coeff->s32MatrixArray[3] >> 8);
        handle->reg_bank1.mask6 = (u8)*(u16 *)((int)coeff->s32MatrixArray + 0xe);
        bVar2 = *(u8 *)((int)coeff->s32MatrixArray + 0xf);
        handle->reg_bank1.reg1E = 0;
        handle->reg_bank1.mask7 = bVar2;
    }
    else
    {
        if (v2 == IVE_IOC_MODE_MATRIX_TRANSFORM_C3)
        {
            handle->reg_bank1.reg05 = 0xf0f;
            handle->reg_bank1.reg40 = (u16)coeff->s32MatrixArray[0];
            handle->reg_bank1.reg41 = *(u16 *)((int)coeff->s32MatrixArray + 2);
            handle->reg_bank1.reg42 = (u16)coeff->s32MatrixArray[1];
            handle->reg_bank1.reg43 = *(u16 *)((int)coeff->s32MatrixArray + 6);
            handle->reg_bank1.reg44 = (u16)coeff->s32MatrixArray[2];
            handle->reg_bank1.reg45 = *(u16 *)((int)coeff->s32MatrixArray + 10);
            handle->reg_bank1.mask0 = (u8)coeff->s32MatrixArray[3];
            handle->reg_bank1.mask1 = (u8)((u32)coeff->s32MatrixArray[3] >> 8);
            handle->reg_bank1.mask2 = (u8)*(u16 *)((int)coeff->s32MatrixArray + 0xe);
            handle->reg_bank1.mask3 = *(u8 *)((int)coeff->s32MatrixArray + 0xf);
            handle->reg_bank1.mask4 = (u8)coeff->s32MatrixArray[4];
            handle->reg_bank1.mask5 = (u8)((u32)coeff->s32MatrixArray[4] >> 8);
            handle->reg_bank1.mask6 = (u8)*(u16 *)((int)coeff->s32MatrixArray + 0x12);
            handle->reg_bank1.mask7 = *(u8 *)((int)coeff->s32MatrixArray + 0x13);
            handle->reg_bank1.mask8 = (u8)coeff->s32MatrixArray[5];
            handle->reg_bank1.mask9 = (u8)((u32)coeff->s32MatrixArray[5] >> 8);
            handle->reg_bank1.mask10 = (u8)*(u16 *)((int)coeff->s32MatrixArray + 0x16);
            handle->reg_bank1.mask11 = *(u8 *)((int)coeff->s32MatrixArray + 0x17);
            handle->reg_bank1.mask12 = (u8)coeff->s32MatrixArray[6];
            handle->reg_bank1.mask13 = (u8)((u32)coeff->s32MatrixArray[6] >> 8);
            handle->reg_bank1.mask14 = (u8)*(u16 *)((int)coeff->s32MatrixArray + 0x1a);
            handle->reg_bank1.mask15 = *(u8 *)((int)coeff->s32MatrixArray + 0x1b);
            handle->reg_bank1.mask16 = (u8)coeff->s32MatrixArray[7];
            handle->reg_bank1.mask17 = (u8)((u32)coeff->s32MatrixArray[7] >> 8);
            handle->reg_bank1.mask18 = (u8)*(u16 *)((int)coeff->s32MatrixArray + 0x1e);
            handle->reg_bank1.mask19 = *(u8 *)((int)coeff->s32MatrixArray + 0x1f);
            handle->reg_bank1.mask20 = (u8)coeff->s32MatrixArray[8];
            handle->reg_bank1.mask21 = (u8)((u32)coeff->s32MatrixArray[8] >> 8);
            handle->reg_bank1.mask22 = (u8)*(u16 *)((int)coeff->s32MatrixArray + 0x22);
            handle->reg_bank1.mask23 = *(u8 *)((int)coeff->s32MatrixArray + 0x23);
            return;
        }
        if (v2 != IVE_IOC_MODE_MATRIX_TRANSFORM_C1)
        {
            CamOsPrintf("[%s, %s] err mode=%d\n","(3)","_ive_hal_set_coeff_matrix_transform",v2);
            return;
        }
        handle->reg_bank1.reg05 = 0xd0d;
        handle->reg_bank1.reg40 = (u16)coeff->s32MatrixArray[0];
        aVar1 = *(u16 *)((int)coeff->s32MatrixArray + 2);
        handle->reg_bank1.reg42 = 0x0;
        handle->reg_bank1.reg43 = 0x0;
        handle->reg_bank1.reg44 = 0x0;
        handle->reg_bank1.reg45 = 0x0;
        handle->reg_bank1.reg1A = 0;
        handle->reg_bank1.reg41 = aVar1;
        handle->reg_bank1.reg1B = 0x0;
        handle->reg_bank1.reg1C = 0x0;
        handle->reg_bank1.reg1D = 0x0;
        handle->reg_bank1.reg1E = 0x0;
    }
    handle->reg_bank1.reg1F = 0x0;
    handle->reg_bank1.reg20 = 0x0;
    handle->reg_bank1.reg21 = 0x0;
    handle->reg_bank1.reg22 = 0x0;
    handle->reg_bank1.reg23 = 0x0;
    handle->reg_bank1.reg24 = 0x0;
    handle->reg_bank1.reg25 = 0;
}

static void _ive_hal_set_coeff_image_dot(ive_hal_handle *handle, ive_ioc_coeff_image_dot *coeff)
{
    handle->reg_bank1.op_mode = (u8)coeff->mode;
    handle->reg_bank1.infmt = 0xe;
}

static void _ive_hal_set_coeff_alpha_blending(ive_hal_handle *handle)
{
    handle->reg_bank1.infmt = 2;
}

void ive_hal_set_coeff_bgblur(ive_hal_handle *handle, ive_ioc_coeff_bgblur *coeff)
{
    int iVar1;
    int iVar2;

    *(u8 *)&handle->reg_bank0.reg4f = *(u8 *)&handle->reg_bank0.reg4f & 0xfc;
    *(u8 *)&handle->reg_bank3.reg69 = (*(u8 *)&handle->reg_bank3.reg69 & 0xfc) | ((u8)coeff->eBgBlurMode & 3);
    handle->reg_bank3.reg_bgb_mask_th_sml = coeff->u8MaskThr;
    handle->reg_bank3.reg_bgb_sat_level = coeff->u8SaturationLv;
    *(u8 *)&handle->reg_bank3.reg7a = (*(u8 *)&handle->reg_bank3.reg7a & 0xf0) | (coeff->u8MosaicSize & 0xf);
    *(u8 *)&handle->reg_bank3.reg6a = (*(u8 *)&handle->reg_bank3.reg6a & 0xfe) | ((u8)coeff->stSmallImg.format & 1);
    handle->reg_bank3.reg6b = (handle->reg_bank3.reg6b & 0xfe00) | (coeff->u16FgFillSize & 0x1ff);
    if ((coeff->eBgBlurMode == IVE_IOC_MODE_BGBLUR_BLUR) || (coeff->eBgBlurMode == IVE_IOC_MODE_BGBLUR_BLUR_AND_MOSAIC))
    {
        iVar1 = ((int)((u32)coeff->u16DownWidth << 0x12) / (int)((u32)coeff->stSrcYMask.width));
        iVar2 = ((int)((u32)coeff->u16DownHeight << 0x12) / (int)((u32)coeff->stSrcYMask.height));
        iVar1 = (iVar1 + 1) / 2;
        handle->reg_bank3.reg72 = (u16)iVar1;
        *(u8 *)&handle->reg_bank3.reg73 = (*(u8 *)&handle->reg_bank3.reg73 & 0xfc) | ((u8)((u32)iVar1 >> 0x10) & 3);
        iVar1 = (iVar2 + 1) / 2;
        handle->reg_bank3.reg74 = (u16)iVar1;
        *(u8 *)&handle->reg_bank3.reg75 = (*(u8 *)&handle->reg_bank3.reg75 & 0xfc) | ((u8)((u32)iVar1 >> 0x10) & 3);
    }
    iVar1 = ((int)((u32)coeff->stSrcYMask.width << 0x12) / (int)((u32)coeff->stSrcOri.width));
    iVar2 = ((int)((u32)coeff->stSrcYMask.height << 0x12) / (int)((u32)coeff->stSrcOri.height));
    iVar1 = (iVar1 + 1) / 2;
    handle->reg_bank3.reg76 = (u16)iVar1;
    *(u8 *)&handle->reg_bank3.reg77 = (*(u8 *)&handle->reg_bank3.reg77 & 0xfc) | ((u8)((u32)iVar1 >> 0x10) & 3);
    iVar1 = (iVar2 + 1) / 2;
    handle->reg_bank3.reg78 = (u16)iVar1;
    *(u8 *)&handle->reg_bank3.reg79 = (*(u8 *)&handle->reg_bank3.reg79 & 0xfc) | ((u8)((u32)iVar1 >> 0x10) & 3);
    if (coeff->stSmallImg.format == 1)
    {
        handle->reg_bank1.mask0 = coeff->u8LutKey[0];
        handle->reg_bank1.mask1 = coeff->u8LutKey[1];
        handle->reg_bank1.mask2 = coeff->u8LutKey[2];
        handle->reg_bank1.mask3 = coeff->u8LutKey[3];
        handle->reg_bank1.mask4 = coeff->u8LutKey[4];
        handle->reg_bank1.mask5 = coeff->u8LutKey[5];
        handle->reg_bank1.mask6 = coeff->u8LutKey[6];
        handle->reg_bank1.mask7 = coeff->u8LutKey[7];
        handle->reg_bank1.mask8 = coeff->u8LutKey[8];
        handle->reg_bank1.mask9 = coeff->u8LutKey[9];
        handle->reg_bank1.mask10 = coeff->u8LutKey[10];
        handle->reg_bank1.mask11 = coeff->u8LutKey[0xb];
        handle->reg_bank1.mask12 = coeff->u8LutKey[0xc];
        handle->reg_bank1.mask13 = coeff->u8LutKey[0xd];
        handle->reg_bank1.mask14 = coeff->u8LutKey[0xe];
        handle->reg_bank1.mask15 = coeff->u8LutVal[0];
        handle->reg_bank1.mask16 = coeff->u8LutVal[1];
        handle->reg_bank1.mask17 = coeff->u8LutVal[2];
        handle->reg_bank1.mask18 = coeff->u8LutVal[3];
        handle->reg_bank1.mask19 = coeff->u8LutVal[4];
        handle->reg_bank1.mask20 = coeff->u8LutVal[5];
        handle->reg_bank1.mask21 = coeff->u8LutVal[6];
        handle->reg_bank1.mask22 = coeff->u8LutVal[7];
        handle->reg_bank1.mask23 = coeff->u8LutVal[8];
        handle->reg_bank1.mask24 = coeff->u8LutVal[9];
        handle->reg_bank1.mask25 = coeff->u8LutVal[10];
        handle->reg_bank1.mask26 = coeff->u8LutVal[0xb];
        handle->reg_bank1.mask27 = coeff->u8LutVal[0xc];
        handle->reg_bank1.mask28 = coeff->u8LutVal[0xd];
        handle->reg_bank1.mask29 = coeff->u8LutVal[0xe];
        handle->reg_bank1.mask30 = coeff->u8LutVal[0xf];
    }
}

void ive_hal_set_burst(ive_hal_handle *handle)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;

    uVar1 = (g_u32BurstOutstanding & 0xffff) >> 8;
    uVar3 = (g_u32BurstOutstanding & 0xffffff) >> 0x10;
    uVar4 = g_u32BurstOutstanding & 0xff;
    if (uVar4 == 0)
    {
        uVar4 = 2;
    }
    else if (uVar4 < 9)
    {
        uVar4 = (u32)(4 < uVar4);
    }
    else if (uVar4 < 0x11)
    {
        uVar4 = 2;
    }
    else
        uVar4 = 3;
    if (uVar1 == 0)
    {
        uVar1 = 2;
    }
    else if (uVar1 < 9)
    {
        uVar1 = (u32)(4 < uVar1);
    }
    else if (uVar1 < 0x11)
    {
        uVar1 = 2;
    }
    else
        uVar1 = 3;
    if (uVar3 == 0)
    {
        uVar3 = 2;
    }
    else if (uVar3 < 0x41)
    {
        uVar3 = (u32)(0x20 < uVar3);
    }
    else if (uVar3 < 0x81)
    {
        uVar3 = 2;
    }
    else
        uVar3 = 3;
    if (g_u32BurstOutstanding >> 0x18 == 0)
    {
        uVar5 = 2;
    }
    else if (g_u32BurstOutstanding >> 0x18 < 0x41)
    {
        uVar5 = (u32)(0x20 < g_u32BurstOutstanding >> 0x18);
    }
    else if (g_u32BurstOutstanding >> 0x18 < 0x81)
    {
        uVar5 = 2;
    }
    else
        uVar5 = 3;
    *(u16 *)((char *)&uVar2 + 0) = handle->reg_bank0.reg4d;
    *(u16 *)((char *)&uVar2 + 2) = handle->reg_bank0.reg4e;
    uVar1 = uVar4 | uVar1 << 0x10 | (uVar2 & 0xfffcfffc);
    handle->reg_bank0.reg4d = (__typeof__(((ive_hal_reg_bank0 *)0)->reg4d))(short)uVar1;
    handle->reg_bank0.reg4e = (__typeof__(((ive_hal_reg_bank0 *)0)->reg4e))(short)(uVar1 >> 0x10);
    *(u16 *)((char *)&uVar1 + 0) = handle->reg_bank0.reg4f;
    *(u16 *)((char *)&uVar1 + 2) = handle->reg_bank0.reg50;
    uVar1 = uVar3 | uVar5 << 0x10 | (uVar1 & 0xfffcfffc);
    handle->reg_bank0.reg4f = (__typeof__(((ive_hal_reg_bank0 *)0)->reg4f))(short)uVar1;
    handle->reg_bank0.reg50 = (__typeof__(((ive_hal_reg_bank0 *)0)->reg50))(short)(uVar1 >> 0x10);
}

static void _ive_hal_write_params_reg(ive_hal_handle *handle)
{
    *(__typeof__(((ive_hal_reg_bank0 *)0)->reg4d) *)((int)handle->base_addr0 + -0x21fffecc) = handle->reg_bank0.reg4d;
    *(__typeof__(((ive_hal_reg_bank0 *)0)->reg4e) *)((int)handle->base_addr0 + -0x21fffec8) = handle->reg_bank0.reg4e;
    *(__typeof__(((ive_hal_reg_bank0 *)0)->reg4f) *)((int)handle->base_addr0 + -0x21fffec4) = handle->reg_bank0.reg4f;
    *(__typeof__(((ive_hal_reg_bank0 *)0)->reg50) *)((int)handle->base_addr0 + -0x21fffec0) = handle->reg_bank0.reg50;
    *(__typeof__(((ive_hal_reg_bank0 *)0)->reg10) *)((int)handle->base_addr0 + -0x21ffffc0) = handle->reg_bank0.reg10;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg02) *)((int)handle->base_addr3 + -0x21fffff8) = handle->reg_bank3.reg02;
    *(__typeof__(((ive_hal_reg_bank0 *)0)->reg42) *)((int)handle->base_addr0 + -0x21fffef8) = handle->reg_bank0.reg42;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg03) *)((int)handle->base_addr1 + -0x21fffff4) = handle->reg_bank1.reg03;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg04) *)((int)handle->base_addr1 + -0x21fffff0) = handle->reg_bank1.reg04;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg05) *)((int)handle->base_addr1 + -0x21ffffec) = handle->reg_bank1.reg05;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg06) *)((int)handle->base_addr1 + -0x21ffffe8) = handle->reg_bank1.reg06;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg07) *)((int)handle->base_addr1 + -0x21ffffe4) = handle->reg_bank1.reg07;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg08) *)((int)handle->base_addr1 + -0x21ffffe0) = handle->reg_bank1.reg08;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg09) *)((int)handle->base_addr1 + -0x21ffffdc) = handle->reg_bank1.reg09;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg0A) *)((int)handle->base_addr1 + -0x21ffffd8) = handle->reg_bank1.reg0A;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg0B) *)((int)handle->base_addr1 + -0x21ffffd4) = handle->reg_bank1.reg0B;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg0C) *)((int)handle->base_addr1 + -0x21ffffd0) = handle->reg_bank1.reg0C;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg0D) *)((int)handle->base_addr1 + -0x21ffffcc) = handle->reg_bank1.reg0D;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg0E) *)((int)handle->base_addr1 + -0x21ffffc8) = handle->reg_bank1.reg0E;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg0F) *)((int)handle->base_addr1 + -0x21ffffc4) = handle->reg_bank1.reg0F;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg10) *)((int)handle->base_addr1 + -0x21ffffc0) = handle->reg_bank1.reg10;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg11) *)((int)handle->base_addr1 + -0x21ffffbc) = handle->reg_bank1.reg11;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg12) *)((int)handle->base_addr1 + -0x21ffffb8) = handle->reg_bank1.reg12;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg13) *)((int)handle->base_addr1 + -0x21ffffb4) = handle->reg_bank1.reg13;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg14) *)((int)handle->base_addr1 + -0x21ffffb0) = handle->reg_bank1.reg14;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg15) *)((int)handle->base_addr1 + -0x21ffffac) = handle->reg_bank1.reg15;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg16) *)((int)handle->base_addr1 + -0x21ffffa8) = handle->reg_bank1.reg16;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg17) *)((int)handle->base_addr1 + -0x21ffffa4) = handle->reg_bank1.reg17;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg18) *)((int)handle->base_addr1 + -0x21ffffa0) = handle->reg_bank1.reg18;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg19) *)((int)handle->base_addr1 + -0x21ffff9c) = handle->reg_bank1.reg19;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg1A) *)((int)handle->base_addr1 + -0x21ffff98) = handle->reg_bank1.reg1A;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg1B) *)((int)handle->base_addr1 + -0x21ffff94) = handle->reg_bank1.reg1B;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg1C) *)((int)handle->base_addr1 + -0x21ffff90) = handle->reg_bank1.reg1C;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg1D) *)((int)handle->base_addr1 + -0x21ffff8c) = handle->reg_bank1.reg1D;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg1E) *)((int)handle->base_addr1 + -0x21ffff88) = handle->reg_bank1.reg1E;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg1F) *)((int)handle->base_addr1 + -0x21ffff84) = handle->reg_bank1.reg1F;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg20) *)((int)handle->base_addr1 + -0x21ffff80) = handle->reg_bank1.reg20;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg21) *)((int)handle->base_addr1 + -0x21ffff7c) = handle->reg_bank1.reg21;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg22) *)((int)handle->base_addr1 + -0x21ffff78) = handle->reg_bank1.reg22;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg23) *)((int)handle->base_addr1 + -0x21ffff74) = handle->reg_bank1.reg23;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg24) *)((int)handle->base_addr1 + -0x21ffff70) = handle->reg_bank1.reg24;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg25) *)((int)handle->base_addr1 + -0x21ffff6c) = handle->reg_bank1.reg25;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg26) *)((int)handle->base_addr1 + -0x21ffff68) = handle->reg_bank1.reg26;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg28) *)((int)handle->base_addr1 + -0x21ffff60) = handle->reg_bank1.reg28;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg29) *)((int)handle->base_addr1 + -0x21ffff5c) = handle->reg_bank1.reg29;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg2A) *)((int)handle->base_addr1 + -0x21ffff58) = handle->reg_bank1.reg2A;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg2B) *)((int)handle->base_addr1 + -0x21ffff54) = handle->reg_bank1.reg2B;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg2C) *)((int)handle->base_addr1 + -0x21ffff50) = handle->reg_bank1.reg2C;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg30) *)((int)handle->base_addr1 + -0x21ffff40) = handle->reg_bank1.reg30;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg31) *)((int)handle->base_addr1 + -0x21ffff3c) = handle->reg_bank1.reg31;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg32) *)((int)handle->base_addr1 + -0x21ffff38) = handle->reg_bank1.reg32;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg33) *)((int)handle->base_addr1 + -0x21ffff34) = handle->reg_bank1.reg33;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg34) *)((int)handle->base_addr1 + -0x21ffff30) = handle->reg_bank1.reg34;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg35) *)((int)handle->base_addr1 + -0x21ffff2c) = handle->reg_bank1.reg35;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg36) *)((int)handle->base_addr1 + -0x21ffff28) = handle->reg_bank1.reg36;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg37) *)((int)handle->base_addr1 + -0x21ffff24) = handle->reg_bank1.reg37;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg38) *)((int)handle->base_addr1 + -0x21ffff20) = handle->reg_bank1.reg38;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg39) *)((int)handle->base_addr1 + -0x21ffff1c) = handle->reg_bank1.reg39;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg3A) *)((int)handle->base_addr1 + -0x21ffff18) = handle->reg_bank1.reg3A;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg3B) *)((int)handle->base_addr1 + -0x21ffff14) = handle->reg_bank1.reg3B;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg3C) *)((int)handle->base_addr1 + -0x21ffff10) = handle->reg_bank1.reg3C;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg3D) *)((int)handle->base_addr1 + -0x21ffff0c) = handle->reg_bank1.reg3D;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg3E) *)((int)handle->base_addr1 + -0x21ffff08) = handle->reg_bank1.reg3E;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg40) *)((int)handle->base_addr1 + -0x21ffff00) = handle->reg_bank1.reg40;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg41) *)((int)handle->base_addr1 + -0x21fffefc) = handle->reg_bank1.reg41;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg42) *)((int)handle->base_addr1 + -0x21fffef8) = handle->reg_bank1.reg42;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg43) *)((int)handle->base_addr1 + -0x21fffef4) = handle->reg_bank1.reg43;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg44) *)((int)handle->base_addr1 + -0x21fffef0) = handle->reg_bank1.reg44;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg45) *)((int)handle->base_addr1 + -0x21fffeec) = handle->reg_bank1.reg45;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg46) *)((int)handle->base_addr1 + -0x21fffee8) = handle->reg_bank1.reg46;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg47) *)((int)handle->base_addr1 + -0x21fffee4) = handle->reg_bank1.reg47;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg48) *)((int)handle->base_addr1 + -0x21fffee0) = handle->reg_bank1.reg48;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg49) *)((int)handle->base_addr1 + -0x21fffedc) = handle->reg_bank1.reg49;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg4a) *)((int)handle->base_addr1 + -0x21fffed8) = handle->reg_bank1.reg4a;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg4b) *)((int)handle->base_addr1 + -0x21fffed4) = handle->reg_bank1.reg4b;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg4c) *)((int)handle->base_addr1 + -0x21fffed0) = handle->reg_bank1.reg4c;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg4d) *)((int)handle->base_addr1 + -0x21fffecc) = handle->reg_bank1.reg4d;
    *(__typeof__(((ive_hal_reg_bank1 *)0)->reg4e) *)((int)handle->base_addr1 + -0x21fffec8) = handle->reg_bank1.reg4e;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg13) *)((int)handle->base_addr3 + -0x21ffffb4) = handle->reg_bank3.reg13;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg19) *)((int)handle->base_addr3 + -0x21ffff9c) = handle->reg_bank3.reg19;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg1a) *)((int)handle->base_addr3 + -0x21ffff98) = handle->reg_bank3.reg1a;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg1b) *)((int)handle->base_addr3 + -0x21ffff94) = handle->reg_bank3.reg1b;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg1c) *)((int)handle->base_addr3 + -0x21ffff90) = handle->reg_bank3.reg1c;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg1d) *)((int)handle->base_addr3 + -0x21ffff8c) = handle->reg_bank3.reg1d;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg1e) *)((int)handle->base_addr3 + -0x21ffff88) = handle->reg_bank3.reg1e;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg1f) *)((int)handle->base_addr3 + -0x21ffff84) = handle->reg_bank3.reg1f;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg20) *)((int)handle->base_addr3 + -0x21ffff80) = handle->reg_bank3.reg20;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg21) *)((int)handle->base_addr3 + -0x21ffff7c) = handle->reg_bank3.reg21;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg22) *)((int)handle->base_addr3 + -0x21ffff78) = handle->reg_bank3.reg22;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg23) *)((int)handle->base_addr3 + -0x21ffff74) = handle->reg_bank3.reg23;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg24) *)((int)handle->base_addr3 + -0x21ffff70) = handle->reg_bank3.reg24;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg25) *)((int)handle->base_addr3 + -0x21ffff6c) = handle->reg_bank3.reg25;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg26) *)((int)handle->base_addr3 + -0x21ffff68) = handle->reg_bank3.reg26;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg27) *)((int)handle->base_addr3 + -0x21ffff64) = handle->reg_bank3.reg27;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg28) *)((int)handle->base_addr3 + -0x21ffff60) = handle->reg_bank3.reg28;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg29) *)((int)handle->base_addr3 + -0x21ffff5c) = handle->reg_bank3.reg29;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg2a) *)((int)handle->base_addr3 + -0x21ffff58) = handle->reg_bank3.reg2a;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg2b) *)((int)handle->base_addr3 + -0x21ffff54) = handle->reg_bank3.reg2b;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg2c) *)((int)handle->base_addr3 + -0x21ffff50) = handle->reg_bank3.reg2c;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg2d) *)((int)handle->base_addr3 + -0x21ffff4c) = handle->reg_bank3.reg2d;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg2e) *)((int)handle->base_addr3 + -0x21ffff48) = handle->reg_bank3.reg2e;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg2f) *)((int)handle->base_addr3 + -0x21ffff44) = handle->reg_bank3.reg2f;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg30) *)((int)handle->base_addr3 + -0x21ffff40) = handle->reg_bank3.reg30;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg39) *)((int)handle->base_addr3 + -0x21ffff1c) = handle->reg_bank3.reg39;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg3a) *)((int)handle->base_addr3 + -0x21ffff18) = handle->reg_bank3.reg3a;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg3b) *)((int)handle->base_addr3 + -0x21ffff14) = handle->reg_bank3.reg3b;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg3c) *)((int)handle->base_addr3 + -0x21ffff10) = handle->reg_bank3.reg3c;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg3d) *)((int)handle->base_addr3 + -0x21ffff0c) = handle->reg_bank3.reg3d;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg3e) *)((int)handle->base_addr3 + -0x21ffff08) = handle->reg_bank3.reg3e;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg3f) *)((int)handle->base_addr3 + -0x21ffff04) = handle->reg_bank3.reg3f;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg40) *)((int)handle->base_addr3 + -0x21ffff00) = handle->reg_bank3.reg40;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg59) *)((int)handle->base_addr3 + -0x21fffe9c) = handle->reg_bank3.reg59;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg5a) *)((int)handle->base_addr3 + -0x21fffe98) = handle->reg_bank3.reg5a;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg5b) *)((int)handle->base_addr3 + -0x21fffe94) = handle->reg_bank3.reg5b;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg5c) *)((int)handle->base_addr3 + -0x21fffe90) = handle->reg_bank3.reg5c;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg5d) *)((int)handle->base_addr3 + -0x21fffe8c) = handle->reg_bank3.reg5d;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg5e) *)((int)handle->base_addr3 + -0x21fffe88) = handle->reg_bank3.reg5e;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg5f) *)((int)handle->base_addr3 + -0x21fffe84) = handle->reg_bank3.reg5f;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg60) *)((int)handle->base_addr3 + -0x21fffe80) = handle->reg_bank3.reg60;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg61) *)((int)handle->base_addr3 + -0x21fffe7c) = handle->reg_bank3.reg61;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg62) *)((int)handle->base_addr3 + -0x21fffe78) = handle->reg_bank3.reg62;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg63) *)((int)handle->base_addr3 + -0x21fffe74) = handle->reg_bank3.reg63;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg64) *)((int)handle->base_addr3 + -0x21fffe70) = handle->reg_bank3.reg64;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg67) *)((int)handle->base_addr3 + -0x21fffe64) = handle->reg_bank3.reg67;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg68) *)((int)handle->base_addr3 + -0x21fffe60) = handle->reg_bank3.reg68;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg69) *)((int)handle->base_addr3 + -0x21fffe5c) = handle->reg_bank3.reg69;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg6a) *)((int)handle->base_addr3 + -0x21fffe58) = handle->reg_bank3.reg6a;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg6b) *)((int)handle->base_addr3 + -0x21fffe54) = handle->reg_bank3.reg6b;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg6c) *)((int)handle->base_addr3 + -0x21fffe50) = handle->reg_bank3.reg6c;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg6d) *)((int)handle->base_addr3 + -0x21fffe4c) = handle->reg_bank3.reg6d;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg72) *)((int)handle->base_addr3 + -0x21fffe38) = handle->reg_bank3.reg72;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg73) *)((int)handle->base_addr3 + -0x21fffe34) = handle->reg_bank3.reg73;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg74) *)((int)handle->base_addr3 + -0x21fffe30) = handle->reg_bank3.reg74;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg75) *)((int)handle->base_addr3 + -0x21fffe2c) = handle->reg_bank3.reg75;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg76) *)((int)handle->base_addr3 + -0x21fffe28) = handle->reg_bank3.reg76;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg77) *)((int)handle->base_addr3 + -0x21fffe24) = handle->reg_bank3.reg77;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg78) *)((int)handle->base_addr3 + -0x21fffe20) = handle->reg_bank3.reg78;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg79) *)((int)handle->base_addr3 + -0x21fffe1c) = handle->reg_bank3.reg79;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg7a) *)((int)handle->base_addr3 + -0x21fffe18) = handle->reg_bank3.reg7a;
}

void ive_hal_start(ive_hal_handle *handle)
{
    _ive_hal_write_params_reg(handle);
    *(u8 *)&handle->reg_bank0.reg00 = *(u8 *)&handle->reg_bank0.reg00 | 1;
    *(__typeof__(((ive_hal_reg_bank0 *)0)->reg00) *)((int)handle->base_addr0 + -0x22000000) = handle->reg_bank0.reg00;
    *(u8 *)&handle->reg_bank0.reg00 = *(u8 *)&handle->reg_bank0.reg00 & 0xfe;
}

void ive_hal_start_bgblur(ive_hal_handle *handle)
{
    _ive_hal_write_params_reg(handle);
    *(u8 *)&handle->reg_bank3.reg00 = *(u8 *)&handle->reg_bank3.reg00 | 1;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg00) *)((int)handle->base_addr3 + -0x22000000) = handle->reg_bank3.reg00;
    *(u8 *)&handle->reg_bank3.reg00 = *(u8 *)&handle->reg_bank3.reg00 & 0xfe;
}

void ive_hal_sw_reset(ive_hal_handle *handle)
{
    u8 uVar1;

    *(u8 *)&handle->reg_bank0.reg02 = *(u8 *)&handle->reg_bank0.reg02 | 1;
    *(u8 *)&handle->reg_bank3.reg01 = *(u8 *)&handle->reg_bank3.reg01 | 1;
    *(__typeof__(((ive_hal_reg_bank0 *)0)->reg02) *)((int)handle->base_addr0 + -0x21fffff8) = handle->reg_bank0.reg02;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg01) *)((int)handle->base_addr3 + -0x21fffffc) = handle->reg_bank3.reg01;
    uVar1 = sstar_miu_module_reset_byid(0x1c,0);
    if (uVar1 != 0)
        CamOsPrintf("[%s, %s] reset rcmd port failed\n","(3)","ive_hal_sw_reset");
    uVar1 = sstar_miu_module_reset_byid(0x1c,1);
    if (uVar1 != 0)
        CamOsPrintf("[%s, %s] reset wcmd port failed\n","(3)","ive_hal_sw_reset");
    *(u8 *)&handle->reg_bank0.reg02 = *(u8 *)&handle->reg_bank0.reg02 & 0xfe;
    *(u8 *)&handle->reg_bank3.reg01 = *(u8 *)&handle->reg_bank3.reg01 & 0xfe;
    *(__typeof__(((ive_hal_reg_bank0 *)0)->reg02) *)((int)handle->base_addr0 + -0x21fffff8) = handle->reg_bank0.reg02;
    *(__typeof__(((ive_hal_reg_bank3 *)0)->reg01) *)((int)handle->base_addr3 + -0x21fffffc) = handle->reg_bank3.reg01;
    CamOsMemset(&handle->reg_bank0,0,0x50);
    CamOsMemset(&handle->reg_bank1,0,0x8e);
    CamOsMemset(&handle->reg_bank3,0,0xb0);
}

IVE_HAL_RET_E ive_hal_get_check_params(IVE_IOC_OP_TYPE eOpType, IVE_CONFIG_WH_CHECK_E *peCheckFlag, u16 *pu16MaxW, u16 *pu16MaxH, u16 *pu16MinW, u16 *pu16MinH)
{
    IVE_CONFIG_WH_CHECK_E IVar1;

    if (eOpType < IVE_IOC_OP_TYPE_CCL)
    {
        switch (eOpType)
        {
            case IVE_IOC_OP_TYPE_FILTER:
            case IVE_IOC_OP_TYPE_CSC:
            case IVE_IOC_OP_TYPE_FILTER_AND_CSC:
            case IVE_IOC_OP_TYPE_SOBEL:
            case IVE_IOC_OP_TYPE_MAG_AND_ANG:
            case IVE_IOC_OP_TYPE_ORD_STA_FILTER:
            case IVE_IOC_OP_TYPE_BERNSEN:
            case IVE_IOC_OP_TYPE_DILATE:
            case IVE_IOC_OP_TYPE_ERODE:
            case IVE_IOC_OP_TYPE_THRESH:
            case IVE_IOC_OP_TYPE_THRESH_S16:
            case IVE_IOC_OP_TYPE_THRESH_U16:
            case IVE_IOC_OP_TYPE_AND:
            case IVE_IOC_OP_TYPE_OR:
            case IVE_IOC_OP_TYPE_XOR:
            case IVE_IOC_OP_TYPE_ADD:
            case IVE_IOC_OP_TYPE_SUB:
            case IVE_IOC_OP_TYPE_16BIT_TO_8BIT:
            case IVE_IOC_OP_TYPE_INTEGRAL:
            case IVE_IOC_OP_TYPE_LBP:
            case IVE_IOC_OP_TYPE_ADP_THRESH:
            case IVE_IOC_OP_TYPE_MATRIX_TRANSFORM:
            case IVE_IOC_OP_TYPE_IMAGE_DOT:
            case IVE_IOC_OP_TYPE_ALPHA_BLENDING:
                IVar1 = IVE_CONFIG_WH_CHECK_INPUT|IVE_CONFIG_WH_CHECK_MATCH;
                break;
            case IVE_IOC_OP_TYPE_MAP:
            case IVE_IOC_OP_TYPE_HISTOGRAM:
            case IVE_IOC_OP_TYPE_NCC:
            case IVE_IOC_OP_TYPE_BAT:
                goto LAB_60004e58;
            case IVE_IOC_OP_TYPE_SAD:
                IVar1 = IVE_CONFIG_WH_CHECK_INPUT;
                break;
            default:
            LAB_60004e48:
                CamOsPrintf("[%s, %s] err op(%d)\n","(3)","ive_hal_get_check_params",eOpType);
                return 0x1002;
        }
        *peCheckFlag = IVar1;
        *pu16MinW = 0x10;
        *pu16MinH = 4;
    }
    else
    {
        if (eOpType != IVE_IOC_OP_TYPE_BGBLUR)
            goto LAB_60004e48;
        *peCheckFlag = IVE_CONFIG_WH_CHECK_INPUT|IVE_CONFIG_WH_CHECK_MATCH;
        *pu16MinW = 0x280;
        *pu16MinH = 0x168;
        *pu16MaxW = 0xf00;
        *pu16MaxH = 0x870;
    }
LAB_60004e58:
    return IVE_HAL_SUCCESS;
}

void ive_hal_set_op_params(ive_hal_handle *pstHandle, ive_ioc_config *pstConfig)
{
    ive_ioc_coeff_csc *coeff;

    switch (pstConfig->op_type)
    {
        case IVE_IOC_OP_TYPE_FILTER:
            _ive_hal_set_coeff_filter(pstHandle,&pstConfig->coeff_filter);
            return;
        case IVE_IOC_OP_TYPE_CSC:
            coeff = (ive_ioc_coeff_csc *)&pstConfig->coeff_filter;
            break;
        case IVE_IOC_OP_TYPE_FILTER_AND_CSC:
            _ive_hal_set_coeff_filter(pstHandle,&pstConfig->coeff_filter);
            coeff = &pstConfig->coeff_filter_csc.csc;
            break;
        case IVE_IOC_OP_TYPE_SOBEL:
            _ive_hal_set_coeff_sobel(pstHandle,&pstConfig->coeff_sobel);
            return;
        case IVE_IOC_OP_TYPE_MAG_AND_ANG:
            _ive_hal_set_coeff_mag_and_ang(pstHandle,&pstConfig->coeff_mag_and_ang);
            return;
        case IVE_IOC_OP_TYPE_ORD_STA_FILTER:
            _ive_hal_set_coeff_ord_stat_filter(pstHandle,&pstConfig->coeff_ord_stat_filter);
            return;
        case IVE_IOC_OP_TYPE_BERNSEN:
            _ive_hal_set_coeff_bernsen(pstHandle,&pstConfig->coeff_bernsen);
            return;
        case IVE_IOC_OP_TYPE_DILATE:
            _ive_hal_set_coeff_dilate(pstHandle,&pstConfig->coeff_dilate);
            return;
        case IVE_IOC_OP_TYPE_ERODE:
            _ive_hal_set_coeff_erode(pstHandle,&pstConfig->coeff_erode);
            return;
        case IVE_IOC_OP_TYPE_THRESH:
            _ive_hal_set_coeff_thresh(pstHandle,&pstConfig->coeff_thresh);
            return;
        case IVE_IOC_OP_TYPE_THRESH_S16:
            _ive_hal_set_coeff_thresh_s16(pstHandle,&pstConfig->coeff_thresh_s16);
            return;
        case IVE_IOC_OP_TYPE_THRESH_U16:
            _ive_hal_set_coeff_thresh_u16(pstHandle,&pstConfig->coeff_thresh_u16);
            return;
        default:
            return;
        case IVE_IOC_OP_TYPE_ADD:
            _ive_hal_set_coeff_add(pstHandle,&pstConfig->coeff_add);
            return;
        case IVE_IOC_OP_TYPE_SUB:
            _ive_hal_set_coeff_sub(pstHandle,&pstConfig->coeff_sub);
            return;
        case IVE_IOC_OP_TYPE_16BIT_TO_8BIT:
            _ive_hal_set_coeff_16to8(pstHandle,&pstConfig->coeff_16to8);
            return;
        case IVE_IOC_OP_TYPE_MAP:
            _ive_hal_set_coeff_map(pstHandle,pstConfig->coeff_ncc);
            return;
        case IVE_IOC_OP_TYPE_INTEGRAL:
            _ive_hal_set_coeff_integral(pstHandle,&pstConfig->coeff_integral);
            return;
        case IVE_IOC_OP_TYPE_SAD:
            _ive_hal_set_coeff_sad(pstHandle,&pstConfig->coeff_sad);
            return;
        case IVE_IOC_OP_TYPE_NCC:
            _ive_hal_set_coeff_ncc(pstHandle,pstConfig->coeff_ncc);
            return;
        case IVE_IOC_OP_TYPE_LBP:
            _ive_hal_set_coeff_lbp(pstHandle,&pstConfig->coeff_lbp);
            return;
        case IVE_IOC_OP_TYPE_BAT:
            _ive_hal_set_coeff_bat(pstHandle,&pstConfig->coeff_bat);
            return;
        case IVE_IOC_OP_TYPE_ADP_THRESH:
            _ive_hal_set_coeff_adp_thresh(pstHandle,&pstConfig->coeff_adp_thresh);
            return;
        case IVE_IOC_OP_TYPE_MATRIX_TRANSFORM:
            _ive_hal_set_coeff_matrix_transform(pstHandle,&pstConfig->coeff_matrix_transform);
            return;
        case IVE_IOC_OP_TYPE_IMAGE_DOT:
            _ive_hal_set_coeff_image_dot(pstHandle,&pstConfig->coeff_image_dot);
            return;
        case IVE_IOC_OP_TYPE_ALPHA_BLENDING:
            _ive_hal_set_coeff_alpha_blending(pstHandle);
            return;
    }
    _ive_hal_set_coeff_csc(pstHandle,coeff);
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
