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

#ifndef _VDI_H_
#define _VDI_H_

#include "vpuconfig.h"
#include "vputypes.h"

#define VPU_PRODUCT_NAME_REGISTER                 0x1040
#define VPU_PRODUCT_CODE_REGISTER                 0x1044
#define MAX_VPU_CORE_NUM MAX_NUM_VPU_CORE
#define MAX_VPU_BUFFER_POOL 1000
#define VpuWriteReg( CORE, ADDR, DATA )                 vdi_write_register( CORE, ADDR, DATA )                  // system register write
#define VpuReadReg( CORE, ADDR )                        vdi_read_register( CORE, ADDR )                         // system register read
#define VpuWriteMem( CORE, ADDR, DATA, LEN, ENDIAN )    vdi_write_memory( CORE, ADDR, DATA, LEN, ENDIAN, 0 )    // system memory write
#define VpuReadMem( CORE, ADDR, DATA, LEN, ENDIAN )     vdi_read_memory( CORE, ADDR, DATA, LEN, ENDIAN )        // system memory read
#define VDI_128BIT_ENDIAN_MASK      0xf

struct vpu_buffer_t
{
    Uint32 size;
    unsigned long phys_addr;
    unsigned long base;
    unsigned long virt_addr;
};

typedef struct vpu_buffer_t vpu_buffer_t;

typedef enum
{
    VDI_LITTLE_ENDIAN = 0,
    VDI_BIG_ENDIAN = 1,
    VDI_32BIT_LITTLE_ENDIAN = 2,
    VDI_32BIT_BIG_ENDIAN = 3,
    VDI_128BIT_LITTLE_ENDIAN = 16,
    VDI_128BIT_LE_BYTE_SWAP = 17,
    VDI_128BIT_LE_WORD_SWAP = 18,
    VDI_128BIT_LE_WORD_BYTE_SWAP = 19,
    VDI_128BIT_LE_DWORD_SWAP = 20,
    VDI_128BIT_LE_DWORD_BYTE_SWAP = 21,
    VDI_128BIT_LE_DWORD_WORD_SWAP = 22,
    VDI_128BIT_LE_DWORD_WORD_BYTE_SWAP = 23,
    VDI_128BIT_BE_DWORD_WORD_BYTE_SWAP = 24,
    VDI_128BIT_BE_DWORD_WORD_SWAP = 25,
    VDI_128BIT_BE_DWORD_BYTE_SWAP = 26,
    VDI_128BIT_BE_DWORD_SWAP = 27,
    VDI_128BIT_BE_WORD_BYTE_SWAP = 28,
    VDI_128BIT_BE_WORD_SWAP = 29,
    VDI_128BIT_BE_BYTE_SWAP = 30,
    VDI_128BIT_BIG_ENDIAN = 31,
    VDI_ENDIAN_MAX = 32,
} EndianMode;

struct vpu_pending_intr_t
{
    int instance_id[1];
    int int_reason[1];
    int order_num[1];
    int in_use[1];
    int num_pending_intr;
    int count;
};

typedef struct vpu_pending_intr_t vpu_pending_intr_t;

struct vpu_instance_pool_t
{
    unsigned char codecInstPool[32][48];
    vpu_buffer_t vpu_common_buffer;
    int vpu_instance_num;
    int instance_pool_inited;
    void *pendingInst;
    int pendingInstIdxPlus1;
    vpu_pending_intr_t pending_intr_list;
};

typedef struct vpu_instance_pool_t vpu_instance_pool_t;

int vdi_init(unsigned long coreIdx);

int vdi_release(unsigned long coreIdx);

vpu_instance_pool_t *vdi_get_instance_pool(unsigned long coreIdx);

int vdi_get_common_memory(unsigned long coreIdx, vpu_buffer_t *vb);

int vdi_allocate_dma_memory(unsigned long coreIdx, vpu_buffer_t *vb, char *bufname);

int vdi_attach_dma_memory(unsigned long coreIdx, vpu_buffer_t *vb);

void vdi_free_dma_memory(unsigned long coreIdx, vpu_buffer_t *vb);

void vdi_free_other_memory(unsigned long coreIdx, unsigned long phys_addr);

int vdi_clear_memory(unsigned long coreIdx, unsigned int addr, int len, int endian, int bVmapped);

int vdi_allocate_sram_memory(unsigned long coreIdx, unsigned int bLimitEnable);

int vdi_free_sram_memory(unsigned long coreIdx);

int vdi_get_sram_memory(unsigned long coreIdx, vpu_buffer_t *vb);

int vdi_dettach_dma_memory(unsigned long coreIdx, vpu_buffer_t *vb);

int vdi_wait_interrupt(unsigned long core_idx, unsigned int instIdx, int timeout);

int vdi_wait_vpu_busy(const char *func, int line, unsigned long coreIdx, int timeout, unsigned int addr_bit_busy_flag);

int vdi_wait_vcpu_bus_busy(unsigned long coreIdx, int timeout, unsigned int addr_bit_busy_flag);

int vdi_wait_bus_busy(unsigned long coreIdx, int timeout, unsigned int gdi_busy_flag);

int vdi_hw_reset(unsigned long coreIdx);

int vdi_set_clock_gate(unsigned long coreIdx, int enable);

int vdi_get_instance_num(unsigned long coreIdx);

void vdi_write_register(unsigned long coreIdx, unsigned int addr, unsigned int data);

unsigned int vdi_read_register(unsigned long coreIdx, unsigned int addr);

void vdi_fio_write_register(unsigned long coreIdx, unsigned int addr, unsigned int data);

unsigned int vdi_fio_read_register(unsigned long coreIdx, unsigned int addr);

int vdi_write_memory(unsigned long coreIdx, unsigned int addr, unsigned char *data, int len, int endian, int flush);

int vdi_read_memory(unsigned long coreIdx, unsigned int addr, unsigned char *data, int len, int endian);

int vdi_lock(unsigned long coreIdx);

void vdi_unlock(unsigned long coreIdx);

int vdi_disp_lock(unsigned long coreIdx);

void vdi_disp_unlock(unsigned long coreIdx);

int vdi_open_instance(unsigned long coreIdx, unsigned long instIdx);

int vdi_close_instance(unsigned long coreIdx, unsigned long instIdx);

int vdi_set_bit_firmware_to_pm(unsigned long coreIdx, const unsigned short *code);

int vdi_convert_endian(unsigned long coreIdx, unsigned int endian);

#endif
