//SPDX-License-Identifier:  LGPL-2.1 OR BSD-3-Clause
/*
 * Copyright (c) 2019, Chips&Media
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 * list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR
 * ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#include <linux/semaphore.h>
#include "vputypes.h"
#include "vdi/vdi.h"
#include "vdi/vdi_osal.h"
#include "vpuapi.h"
#include "vpuapifunc.h"
#include "wave/wave5_regdefine.h"
#include "product.h"
#include "coda9/coda9_regdefine.h"
#include "debug.h"

#define VCORE_DBG_ADDR(__vCore)     (0x8000+(0x1000*(__vCore)) + 0x300)
#define VCORE_DBG_DATA(__vCore)     (0x8000+(0x1000*(__vCore)) + 0x304)
#define VCORE_DBG_READY(__vCore)    (0x8000+(0x1000*(__vCore)) + 0x308)

#define VDI_LOG_GDI_PINFO_ADDR      0x1068
#define VDI_LOG_GDI_PINFO_REQ       0x1060
#define VDI_LOG_GDI_PINFO_ACK       0x1064
#define VDI_LOG_GDI_PINFO_DATA      0x106c
#define VDI_LOG_GDI_INFO_CONTROL    0x1400

#define VDI_LOG_MBC_BUSY            0x0440
#define VDI_LOG_MC_BASE             0x0C00
#define VDI_LOG_MC_BUSY             0x0C04
#define VDI_LOG_GDI_BUS_STATUS      0x10F4
#define VDI_LOG_ROT_SRC_IDX         (0x400 + 0x10C)
#define VDI_LOG_ROT_DST_IDX         (0x400 + 0x110)

enum {
    VDI_PRODUCT_ID_980,
    VDI_PRODUCT_ID_960
};

void InitializeDebugEnv(Uint32 option)
{
}

void ReleaseDebugEnv(void)
{
}

void PrintVpuProductInfo(
    Uint32          coreIdx,
    ProductInfo*    productInfo
    )
{
    VPU_GetProductInfo(coreIdx, productInfo);

    VLOG_INFO(0x51, "VPU coreNum : [%d]\n", coreIdx);
    VLOG_INFO(0x52, "Firmware : CustomerCode: %04x | version : rev.%d\n", productInfo->customerId, productInfo->fwVersion);
    VLOG_INFO(0x53, "Hardware : %04x\n", productInfo->productId);
    VLOG_INFO(0x54, "API      : %d.%d.%d\n\n", API_VERSION_MAJOR, API_VERSION_MINOR, API_VERSION_PATCH);
    if (PRODUCT_ID_W_SERIES(productInfo->productId))
    {
        VLOG_INFO(0x57, "productId       : %08x\n", productInfo->productId);
        VLOG_INFO(0x58, "fwVersion       : %08x(r%d)\n", productInfo->fwVersion, productInfo->fwVersion);
        VLOG_INFO(0x5b, "productName     : %c%c%c%c%04x\n", productInfo->productName>>24, productInfo->productName>>16, productInfo->productName>>8, productInfo->productName, productInfo->productVersion);
        VLOG_INFO(0xa6, "==========================\n");
        VLOG_INFO(0xa7, "stdDef0          : %08x\n", productInfo->stdDef0);
        VLOG_INFO(0xa8, "stdDef1          : %08x\n", productInfo->stdDef1);
        VLOG_INFO(0xa9, "confFeature      : %08x\n", productInfo->confFeature);
        VLOG_INFO(0xaa, "configDate       : %08x\n", productInfo->configDate);
        VLOG_INFO(0xab, "configRevision   : %08x\n", productInfo->configRevision);
        VLOG_INFO(0xac, "configType       : %08x\n", productInfo->configType);
        VLOG_INFO(0xad, "==========================\n");
    }
}

Uint32 ReadRegVCE(
    Uint32 coreIdx,
    Uint32 vce_core_idx,
    Uint32 vce_addr
    )
{
    int     vcpu_reg_addr;
    int     udata;
    int     vce_core_base = 0x8000 + 0x1000*vce_core_idx;

    SetClockGate(coreIdx, 1);
    vdi_fio_write_register(coreIdx, VCORE_DBG_READY(vce_core_idx), 0);

    vcpu_reg_addr = vce_addr >> 2;

    vdi_fio_write_register(coreIdx, VCORE_DBG_ADDR(vce_core_idx), vcpu_reg_addr + vce_core_base);

    if (vdi_fio_read_register(0, VCORE_DBG_READY(vce_core_idx)) == 1)
        udata= vdi_fio_read_register(0, VCORE_DBG_DATA(vce_core_idx));
    else {
        VLOG_ERR(0xc9, "failed to read VCE register: %d, 0x%04x\n", vce_core_idx, vce_addr);
        udata = -2;//-1 can be a valid value
    }

    SetClockGate(coreIdx, 0);
    return udata;
}

void WriteRegVCE(
    Uint32   coreIdx,
    Uint32   vce_core_idx,
    Uint32   vce_addr,
    Uint32   udata
    )
{
    int vcpu_reg_addr;

    SetClockGate(coreIdx, 1);

    vdi_fio_write_register(coreIdx, VCORE_DBG_READY(vce_core_idx), 0);

    vcpu_reg_addr = vce_addr >> 2;

    vdi_fio_write_register(coreIdx, VCORE_DBG_DATA(vce_core_idx), udata);
    vdi_fio_write_register(coreIdx, VCORE_DBG_ADDR(vce_core_idx), (vcpu_reg_addr) & 0x00007FFF);

    while (vdi_fio_read_register(0, VCORE_DBG_READY(vce_core_idx)) == 0xffffffff) {
        VLOG_ERR(0xe4, "failed to write VCE register: 0x%04x\n", vce_addr);
    }
    SetClockGate(coreIdx, 0);
}

void PrintWave5xxDecSppStatus(
    Uint32 coreIdx
    )
{
    Uint32  regVal;
    //DECODER SDMA INFO
    regVal = vdi_fio_read_register(coreIdx, W5_REG_BASE + 0x5000);
    VLOG_ERR(0x100, "C_SDMA_LOAD_CMD    = 0x%x\n", regVal);
    regVal = vdi_fio_read_register(coreIdx, W5_REG_BASE + 0x5004);
    VLOG_ERR(0x102, "C_SDMA_AUTO_MODE  = 0x%x\n", regVal);
    regVal = vdi_fio_read_register(coreIdx, W5_REG_BASE + 0x5008);
    VLOG_ERR(0x104, "C_SDMA_START_ADDR  = 0x%x\n", regVal);
    regVal = vdi_fio_read_register(coreIdx, W5_REG_BASE + 0x500C);
    VLOG_ERR(0x106, "C_SDMA_END_ADDR   = 0x%x\n", regVal);
    regVal = vdi_fio_read_register(coreIdx, W5_REG_BASE + 0x5010);
    VLOG_ERR(0x108, "C_SDMA_ENDIAN     = 0x%x\n", regVal);
    regVal = vdi_fio_read_register(coreIdx, W5_REG_BASE + 0x5014);
    VLOG_ERR(0x10a, "C_SDMA_IRQ_CLEAR  = 0x%x\n", regVal);
    regVal = vdi_fio_read_register(coreIdx, W5_REG_BASE + 0x5018);
    VLOG_ERR(0x10c, "C_SDMA_BUSY       = 0x%x\n", regVal);
    regVal = vdi_fio_read_register(coreIdx, W5_REG_BASE + 0x501C);
    VLOG_ERR(0x10e, "C_SDMA_LAST_ADDR  = 0x%x\n", regVal);
    regVal = vdi_fio_read_register(coreIdx, W5_REG_BASE + 0x5020);
    VLOG_ERR(0x110, "C_SDMA_SC_BASE_ADDR = 0x%x\n", regVal);
    regVal = vdi_fio_read_register(coreIdx, W5_REG_BASE + 0x5400);
    VLOG_ERR(0x112, "C_SHU_INIT = 0x%x\n", regVal);
    regVal = vdi_fio_read_register(coreIdx, W5_REG_BASE + 0x5404);
    VLOG_ERR(0x114, "C_SHU_SEEK_NXT_NAL = 0x%x\n", regVal);
    regVal = vdi_fio_read_register(coreIdx, W5_REG_BASE + 0x540C);
    VLOG_ERR(0x116, "C_SHU_SATUS = 0x%x\n", regVal);
}

void PrintVpuStatus(
    Uint32 coreIdx,
    Uint32 productId
    )
{
}

void PrintDecVpuStatus(
    DecHandle   handle
    )
{
    Uint32      coreIdx = handle->coreIdx;

    SetClockGate(coreIdx, 1);
    vdi_print_vpu_status(coreIdx);
    SetClockGate(coreIdx, 0);
}

void HandleDecoderError(
    DecHandle       handle,
    Uint32          frameIdx,
    DecOutputInfo*  outputInfo
    )
{
}

void PrintMemoryAccessViolationReason(
    Uint32          coreIdx,
    void            *outp
    )
{
}

Int32 HandleDecInitSequenceError(DecHandle handle, Uint32 productId, DecOpenParam* openParam, DecInitialInfo* seqInfo, RetCode apiErrorCode)
{
    if (apiErrorCode == RETCODE_MEMORY_ACCESS_VIOLATION) {
        PrintMemoryAccessViolationReason(handle->coreIdx, NULL);
        return -1;
    }

    if (PRODUCT_ID_W_SERIES(productId)) {
        if (seqInfo->seqInitErrReason == WAVE5_ETCERR_INIT_SEQ_SPS_NOT_FOUND) {
            return -2;
        } else {
            if (seqInfo->seqInitErrReason == WAVE5_SPECERR_OVER_PICTURE_WIDTH_SIZE) {
                VLOG_ERR(0x1fa, "Not supported picture width: MAX_SIZE(8192): %d\n", seqInfo->picWidth);
            }
            if (seqInfo->seqInitErrReason == WAVE5_SPECERR_OVER_PICTURE_HEIGHT_SIZE) {
                VLOG_ERR(0x1fd, "Not supported picture height: MAX_SIZE(8192): %d\n", seqInfo->picHeight);
            }
            if (seqInfo->seqInitErrReason == WAVE5_SPECERR_OVER_CHROMA_FORMAT) {
                VLOG_ERR(0x200, "Not supported chroma idc: %d\n", seqInfo->chromaFormatIDC);
            }
            if (seqInfo->seqInitErrReason == WAVE5_SPECERR_OVER_BIT_DEPTH) {
                VLOG_ERR(0x203, "Not supported Luma or Chroma bitdepth: L(%d), C(%d)\n", seqInfo->lumaBitdepth, seqInfo->chromaBitdepth);
            }
            if (seqInfo->warnInfo == WAVE5_SPECWARN_OVER_PROFILE) {
                VLOG_INFO(0x206, "SPEC over profile: %d\n", seqInfo->profile);
            }
            if (seqInfo->warnInfo == WAVE5_ETCWARN_INIT_SEQ_VCL_NOT_FOUND) {
                VLOG_INFO(0x209, "VCL Not found : RD_PTR(0x%08x), WR_PTR(0x%08x)\n", seqInfo->rdPtr, seqInfo->wrPtr);
            }
        }
    }
    else {
        if (openParam->bitstreamMode == BS_MODE_PIC_END && (seqInfo->seqInitErrReason&0x80000000)) {
            VLOG_ERR(0x210, "SEQUENCE HEADER NOT FOUND\n");
        }
    }

    return -1;
}

static int read_pinfo_buffer(int coreIdx, int addr)
{
    int ack;
    int rdata;
    //------------------------------------------
    // read pinfo - indirect read
    // 1. set read addr     (GDI_PINFO_ADDR)
    // 2. send req          (GDI_PINFO_REQ)
    // 3. wait until ack==1 (GDI_PINFO_ACK)
    // 4. read data         (GDI_PINFO_DATA)
    //------------------------------------------
    vdi_write_register(coreIdx, VDI_LOG_GDI_PINFO_ADDR, addr);
    vdi_write_register(coreIdx, VDI_LOG_GDI_PINFO_REQ, 1);

    ack = 0;
    while (ack == 0)
    {
        ack = vdi_read_register(coreIdx, VDI_LOG_GDI_PINFO_ACK);
    }

    rdata = vdi_read_register(coreIdx, VDI_LOG_GDI_PINFO_DATA);

    return rdata;
}

static void printf_gdi_info(int coreIdx, int num, int reset)
{
    int i;
    int bus_info_addr;
    int tmp;
    int val;
    int productId = 0;

    val = vdi_read_register(coreIdx, VPU_PRODUCT_CODE_REGISTER);
    if ((val&0xff00) == 0x3200) val = 0x3200;

    if (PRODUCT_CODE_W_SERIES(val)) {
        return;
    }
    else if (PRODUCT_CODE_NOT_W_SERIES(val)) {
        if (val == CODA960_CODE || val == BODA950_CODE)
            productId = VDI_PRODUCT_ID_960;
        else if (val == CODA980_CODE)
            productId = VDI_PRODUCT_ID_980;
        else
            return;
    }
    else {
        VLOG_ERR(0x255, "Unknown product id : %08x\n", val);
        return;
    }

    if (productId == VDI_PRODUCT_ID_980)
        VLOG_INFO(0x25b, "\n**GDI information for GDI_20\n");
    else
        VLOG_INFO(0x25f, "\n**GDI information for GDI_10\n");

    for (i=0; i < num; i++)
    {
        if (productId == VDI_PRODUCT_ID_980)
            bus_info_addr = VDI_LOG_GDI_INFO_CONTROL + i*(0x20);
        else
            bus_info_addr = VDI_LOG_GDI_INFO_CONTROL + i*0x14;
        if (reset)
        {
            vdi_write_register(coreIdx, bus_info_addr, 0x00);
            bus_info_addr += 4;
            vdi_write_register(coreIdx, bus_info_addr, 0x00);
            bus_info_addr += 4;
            vdi_write_register(coreIdx, bus_info_addr, 0x00);
            bus_info_addr += 4;
            vdi_write_register(coreIdx, bus_info_addr, 0x00);
            bus_info_addr += 4;
            vdi_write_register(coreIdx, bus_info_addr, 0x00);

            if (productId == VDI_PRODUCT_ID_980)
            {
                bus_info_addr += 4;
                vdi_write_register(coreIdx, bus_info_addr, 0x00);

                bus_info_addr += 4;
                vdi_write_register(coreIdx, bus_info_addr, 0x00);

                bus_info_addr += 4;
                vdi_write_register(coreIdx, bus_info_addr, 0x00);
            }

        }
        else
        {
            VLOG_INFO(0x285, "index = %02d", i);

            tmp = read_pinfo_buffer(coreIdx, bus_info_addr);    //TiledEn<<20 ,GdiFormat<<17,IntlvCbCr,<<16 GdiYuvBufStride
            VLOG_INFO(0x288, " control = 0x%08x", tmp);

            bus_info_addr += 4;
            tmp = read_pinfo_buffer(coreIdx, bus_info_addr);
            VLOG_INFO(0x28c, " pic_size = 0x%08x", tmp);

            bus_info_addr += 4;
            tmp = read_pinfo_buffer(coreIdx, bus_info_addr);
            VLOG_INFO(0x290, " y-top = 0x%08x", tmp);

            bus_info_addr += 4;
            tmp = read_pinfo_buffer(coreIdx, bus_info_addr);
            VLOG_INFO(0x294, " cb-top = 0x%08x", tmp);

            bus_info_addr += 4;
            tmp = read_pinfo_buffer(coreIdx, bus_info_addr);
            VLOG_INFO(0x298, " cr-top = 0x%08x", tmp);
            if (productId == VDI_PRODUCT_ID_980)
            {
                bus_info_addr += 4;
                tmp = read_pinfo_buffer(coreIdx, bus_info_addr);
                VLOG_INFO(0x29d, " y-bot = 0x%08x", tmp);

                bus_info_addr += 4;
                tmp = read_pinfo_buffer(coreIdx, bus_info_addr);
                VLOG_INFO(0x2a1, " cb-bot = 0x%08x", tmp);

                bus_info_addr += 4;
                tmp = read_pinfo_buffer(coreIdx, bus_info_addr);
                VLOG_INFO(0x2a5, " cr-bot = 0x%08x", tmp);
            }
            VLOG_INFO(0x2a7, "\n");
        }
    }
}

void vdi_make_log(unsigned long coreIdx, const char *str, int step)
{
    Uint32 val;

    val = VpuReadReg(coreIdx, W5_CMD_INSTANCE_INFO);
    val &= 0xffff;
    if (step == 1)
        VLOG_INFO(0x2b4, "\n**%s start(%d)\n", str, val);
    else if (step == 2)
        VLOG_INFO(0x2b8, "\n**%s timeout(%d)\n", str, val);
    else
        VLOG_INFO(0x2bc, "\n**%s end(%d)\n", str, val);
}

void vdi_log(unsigned long coreIdx, int cmd, int step)
{
    int i;
    int productId;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return ;

    productId = VPU_GetProductId(coreIdx);

    if (PRODUCT_ID_W_SERIES(productId))
    {
        switch(cmd)
        {
        case W5_INIT_VPU:
            vdi_make_log(coreIdx, "INIT_VPU", step);
            break;
        case W5_ENC_SET_PARAM:
            vdi_make_log(coreIdx, "ENC_SET_PARAM", step);
            break;
        case W5_INIT_SEQ:
            vdi_make_log(coreIdx, "DEC INIT_SEQ", step);
            break;
        case W5_DESTROY_INSTANCE:
            vdi_make_log(coreIdx, "DESTROY_INSTANCE", step);
            break;
        case W5_DEC_PIC://ENC_PIC for ENC
            vdi_make_log(coreIdx, "DEC_PIC(ENC_PIC)", step);
            break;
        case W5_SET_FB:
            vdi_make_log(coreIdx, "SET_FRAMEBUF", step);
            break;
        case W5_FLUSH_INSTANCE:
            vdi_make_log(coreIdx, "FLUSH INSTANCE", step);
            break;
        case W5_QUERY:
            vdi_make_log(coreIdx, "QUERY", step);
            break;
        case W5_SLEEP_VPU:
            vdi_make_log(coreIdx, "SLEEP_VPU", step);
            break;
        case W5_WAKEUP_VPU:
            vdi_make_log(coreIdx, "WAKEUP_VPU", step);
            break;
        case W5_UPDATE_BS:
            vdi_make_log(coreIdx, "UPDATE_BS", step);
            break;
        case W5_CREATE_INSTANCE:
            vdi_make_log(coreIdx, "CREATE_INSTANCE", step);
            break;
        default:
            vdi_make_log(coreIdx, "ANY_CMD", step);
            break;
        }
    }
    else
    {
        switch(cmd)
        {
        case ENC_SEQ_INIT://DEC_SEQ_INNT
            vdi_make_log(coreIdx, "SEQ_INIT", step);
            break;
        case ENC_SEQ_END://DEC_SEQ_END
            vdi_make_log(coreIdx, "SEQ_END", step);
            break;
        case PIC_RUN:
            vdi_make_log(coreIdx, "PIC_RUN", step);
            break;
        case SET_FRAME_BUF:
            vdi_make_log(coreIdx, "SET_FRAME_BUF", step);
            break;
        case ENCODE_HEADER:
            vdi_make_log(coreIdx, "ENCODE_HEADER", step);
            break;
        case RC_CHANGE_PARAMETER:
            vdi_make_log(coreIdx, "RC_CHANGE_PARAMETER", step);
            break;
        case DEC_BUF_FLUSH:
            vdi_make_log(coreIdx, "DEC_BUF_FLUSH", step);
            break;
        case FIRMWARE_GET:
            vdi_make_log(coreIdx, "FIRMWARE_GET", step);
            break;
        case ENC_PARA_SET:
            vdi_make_log(coreIdx, "ENC_PARA_SET", step);
            break;
        case DEC_PARA_SET:
            vdi_make_log(coreIdx, "DEC_PARA_SET", step);
            break;
        default:
            vdi_make_log(coreIdx, "ANY_CMD", step);
            break;
        }
    }

    for (i=0x0; i<0x200; i=i+16) { // host IF register 0x100 ~ 0x200
        VLOG_INFO(0x326, "0x%04xh: 0x%08x 0x%08x 0x%08x 0x%08x\n", i,
            vdi_read_register(coreIdx, i), vdi_read_register(coreIdx, i+4),
            vdi_read_register(coreIdx, i+8), vdi_read_register(coreIdx, i+0xc));
    }

    if (PRODUCT_ID_W_SERIES(productId))
    {
        if (cmd == W5_INIT_VPU || cmd == W5_RESET_VPU || cmd == W5_CREATE_INSTANCE)
        {
            vdi_print_vpu_status(coreIdx);
        }
    }
    else
    {
        if (cmd == PIC_RUN && step== 0)
        {
            printf_gdi_info(coreIdx, 32, 0);


            VLOG_INFO(0x33d, "MBC_BUSY = %x\n", vdi_read_register(coreIdx, VDI_LOG_MBC_BUSY));
            VLOG_INFO(0x33e, "MC_BUSY = %x\n", vdi_read_register(coreIdx, VDI_LOG_MC_BUSY));
            VLOG_INFO(0x33f, "MC_MB_XY_DONE=(y:%d, x:%d)\n", (vdi_read_register(coreIdx, VDI_LOG_MC_BASE) >> 20) & 0x3F, (vdi_read_register(coreIdx, VDI_LOG_MC_BASE) >> 26) & 0x3F);
            VLOG_INFO(0x340, "GDI_BUS_STATUS = %x\n", vdi_read_register(coreIdx, VDI_LOG_GDI_BUS_STATUS));

            VLOG_INFO(0x342, "ROT_SRC_IDX = %x\n", vdi_read_register(coreIdx, VDI_LOG_ROT_SRC_IDX));
            VLOG_INFO(0x343, "ROT_DST_IDX = %x\n", vdi_read_register(coreIdx, VDI_LOG_ROT_DST_IDX));

            VLOG_INFO(0x345, "P_MC_PIC_INDEX_0 = %x\n", vdi_read_register(coreIdx, MC_BASE+0x200));
            VLOG_INFO(0x346, "P_MC_PIC_INDEX_1 = %x\n", vdi_read_register(coreIdx, MC_BASE+0x20c));
            VLOG_INFO(0x347, "P_MC_PIC_INDEX_2 = %x\n", vdi_read_register(coreIdx, MC_BASE+0x218));
            VLOG_INFO(0x348, "P_MC_PIC_INDEX_3 = %x\n", vdi_read_register(coreIdx, MC_BASE+0x230));
            VLOG_INFO(0x349, "P_MC_PIC_INDEX_3 = %x\n", vdi_read_register(coreIdx, MC_BASE+0x23C));
            VLOG_INFO(0x34a, "P_MC_PIC_INDEX_4 = %x\n", vdi_read_register(coreIdx, MC_BASE+0x248));
            VLOG_INFO(0x34b, "P_MC_PIC_INDEX_5 = %x\n", vdi_read_register(coreIdx, MC_BASE+0x254));
            VLOG_INFO(0x34c, "P_MC_PIC_INDEX_6 = %x\n", vdi_read_register(coreIdx, MC_BASE+0x260));
            VLOG_INFO(0x34d, "P_MC_PIC_INDEX_7 = %x\n", vdi_read_register(coreIdx, MC_BASE+0x26C));
            VLOG_INFO(0x34e, "P_MC_PIC_INDEX_8 = %x\n", vdi_read_register(coreIdx, MC_BASE+0x278));
            VLOG_INFO(0x34f, "P_MC_PIC_INDEX_9 = %x\n", vdi_read_register(coreIdx, MC_BASE+0x284));
            VLOG_INFO(0x350, "P_MC_PIC_INDEX_a = %x\n", vdi_read_register(coreIdx, MC_BASE+0x290));
            VLOG_INFO(0x351, "P_MC_PIC_INDEX_b = %x\n", vdi_read_register(coreIdx, MC_BASE+0x29C));
            VLOG_INFO(0x352, "P_MC_PIC_INDEX_c = %x\n", vdi_read_register(coreIdx, MC_BASE+0x2A8));
            VLOG_INFO(0x353, "P_MC_PIC_INDEX_d = %x\n", vdi_read_register(coreIdx, MC_BASE+0x2B4));

            VLOG_INFO(0x355, "P_MC_PICIDX_0 = %x\n", vdi_read_register(coreIdx, MC_BASE+0x028));
            VLOG_INFO(0x356, "P_MC_PICIDX_1 = %x\n", vdi_read_register(coreIdx, MC_BASE+0x02C));
        }
    }
}

static void wave5xx_vcore_status(
    Uint32 coreIdx
    )
{
    Uint32 i;

    VLOG_INFO(0x365, "[+] BPU REG Dump\n");
    for (i = 0x8000; i < 0x80FC; i += 16) {
        VLOG_INFO(0x36b, "0x%04xh: 0x%08x 0x%08x 0x%08x 0x%08x\n", (W5_REG_BASE + i),
            vdi_fio_read_register(coreIdx, (W5_REG_BASE + i)),
            vdi_fio_read_register(coreIdx, (W5_REG_BASE + i + 4 )),
            vdi_fio_read_register(coreIdx, (W5_REG_BASE + i + 8 )),
            vdi_fio_read_register(coreIdx, (W5_REG_BASE + i + 12)));
    }
    VLOG_INFO(0x36d, "[-] BPU REG Dump\n");

    // --------- VCE register Dump
    VLOG_INFO(0x370, "[+] VCE REG Dump\n");
    for (i=0x000; i<0x1fc; i+=16) {
        VLOG_INFO(0x376, "0x%04xh: 0x%08x 0x%08x 0x%08x 0x%08x\n", i,
            ReadRegVCE(coreIdx, 0, (i+0x00)),
            ReadRegVCE(coreIdx, 0, (i+0x04)),
            ReadRegVCE(coreIdx, 0, (i+0x08)),
            ReadRegVCE(coreIdx, 0, (i+0x0c)));
    }
    VLOG_INFO(0x378, "[-] VCE REG Dump\n");

    VLOG_INFO(0x37a, "ADR_INPLACE_BUF_ENABLE =  %08x\n", vdi_read_register(coreIdx, 0xff68));
    VLOG_INFO(0x37b, "ADR_INPLACE_YBUF_ENDA  =  %08x\n", vdi_read_register(coreIdx, 0xff6c));
    VLOG_INFO(0x37c, "ADR_INPLACE_YBUF_SIZE  =  %08x\n", vdi_read_register(coreIdx, 0xff70));
    VLOG_INFO(0x37d, "ADR_INPLACE_CBUF_ENDA  =  %08x\n", vdi_read_register(coreIdx, 0xff74));
    VLOG_INFO(0x37e, "ADR_INPLACE_CBUF_SIZE  =  %08x\n", vdi_read_register(coreIdx, 0xff78));
    VLOG_INFO(0x37f, "ADR_INPLACE_YBUF_LENDA =  %08x\n", vdi_read_register(coreIdx, 0xff7c));
    VLOG_INFO(0x380, "ADR_INPLACE_YBUF_LSIZE =  %08x\n", vdi_read_register(coreIdx, 0xff80));
    VLOG_INFO(0x381, "ADR_INPLACE_CBUF_LENDA =  %08x\n", vdi_read_register(coreIdx, 0xff84));
    VLOG_INFO(0x382, "ADR_INPLACE_CBUF_LSIZE =  %08x\n", vdi_read_register(coreIdx, 0xff88));
    VLOG_INFO(0x383, "ADR_INPLACE_BUF_INDEX  =  %08x\n", vdi_read_register(coreIdx, 0xff8c));
    VLOG_INFO(0x384, "ADR_INPLACE_DBG_ERRFLAG=  %08x\n", vdi_read_register(coreIdx, 0xff90));
    VLOG_INFO(0x385, "ADR_INPLACE_DBG_EXT0   =  %08x\n", vdi_read_register(coreIdx, 0xff94));
    VLOG_INFO(0x386, "ADR_INPLACE_DBG_FBC0   =  %08x\n", vdi_read_register(coreIdx, 0xff98));
    VLOG_INFO(0x387, "ADR_INPLACE_DBG_EXT1   =  %08x\n", vdi_read_register(coreIdx, 0xff9c));
    VLOG_INFO(0x388, "ADR_INPLACE_DBG_FBC1   =  %08x\n", vdi_read_register(coreIdx, 0xffa0));
    VLOG_INFO(0x389, "ADR_INPLACE_DBG_EXT2   =  %08x\n", vdi_read_register(coreIdx, 0xffa4));
    VLOG_INFO(0x38a, "ADR_INPLACE_DBG_FBC2   =  %08x\n", vdi_read_register(coreIdx, 0xffa8));
    VLOG_INFO(0x38b, "ADR_INPLACE_DBG_EXT3   =  %08x\n", vdi_read_register(coreIdx, 0xffac));
    VLOG_INFO(0x38c, "ADR_INPLACE_DBG_FBC3   =  %08x\n", vdi_read_register(coreIdx, 0xffb0));
}

void vdi_print_vpu_status(unsigned long coreIdx)
{
    vdi_read_register(coreIdx, VPU_PRODUCT_CODE_REGISTER);

    {
        Uint32 vcpu_reg[31]={0,};
        Uint32 i;

        VLOG_INFO(0x39b, "-------------------------------------------------------------------------------\n");
        VLOG_INFO(0x39c, "------                            VCPU STATUS                             -----\n");
        VLOG_INFO(0x39d, "-------------------------------------------------------------------------------\n");

        // --------- VCPU register Dump
        VLOG_INFO(0x3a0, "[+] VCPU REG Dump\n");
        for (i = 0; i < 25; i++) {
            VpuWriteReg(coreIdx, W5_VPU_PDBG_IDX_REG, (1<<9)| (i & 0xff));
            vcpu_reg[i] = VpuReadReg(coreIdx, W5_VPU_PDBG_RDATA_REG);
            if (i < 16) {
                VLOG_INFO(0x3a6, "0x%08x\t", vcpu_reg[i]);
                if ((i % 4) == 3)
                    VLOG_INFO(0x3a7, "\n");
            }
            else {
                switch (i) {
                    case 16: VLOG_INFO(0x3ab, "CR0: 0x%08x\t", vcpu_reg[i]); break;
                    case 17: VLOG_INFO(0x3ac, "CR1: 0x%08x\n", vcpu_reg[i]); break;
                    case 18: VLOG_INFO(0x3ad, "ML:  0x%08x\t", vcpu_reg[i]); break;
                    case 19: VLOG_INFO(0x3ae, "MH:  0x%08x\n", vcpu_reg[i]); break;
                    case 21: VLOG_INFO(0x3af, "LR:  0x%08x\n", vcpu_reg[i]); break;
                    case 22: VLOG_INFO(0x3b0, "PC:  0x%08x\n", vcpu_reg[i]); break;
                    case 23: VLOG_INFO(0x3b1, "SR:  0x%08x\n", vcpu_reg[i]); break;
                    case 24: VLOG_INFO(0x3b2, "SSP: 0x%08x\n", vcpu_reg[i]); break;
                    default: break;
                }
            }
        }
        VLOG_INFO(0x3b7, "[-] VCPU REG Dump\n");

        VLOG_INFO(0x3ba, "[+] VCPU ENT DEC REG Dump\n");
        for (i = 0x6000; i < 0x6800; i += 16) {
            VLOG_INFO(0x3c0, "0x%04xh: 0x%08x 0x%08x 0x%08x 0x%08x\n", (W5_REG_BASE + i),
                vdi_fio_read_register(coreIdx, (W5_REG_BASE + i)),
                vdi_fio_read_register(coreIdx, (W5_REG_BASE + i + 4 )),
                vdi_fio_read_register(coreIdx, (W5_REG_BASE + i + 8 )),
                vdi_fio_read_register(coreIdx, (W5_REG_BASE + i + 12)));
        }
        VLOG_INFO(0x3c2, "[-] VCPU ENT DEC REG Dump\n");
        wave5xx_vcore_status(coreIdx);
        VLOG_INFO(0x3c4, "-------------------------------------------------------------------------------\n");
    }
}
