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

#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/delay.h>
#include <linux/sched.h>
#include <linux/mutex.h>
#include <linux/device.h>
#include <linux/dma-mapping.h>
#include <linux/io.h>
#include <linux/vmalloc.h>
#include <linux/kmod.h>
#include <linux/string.h>
#include "vputypes.h"
#include "vdi.h"
#include "vdi_osal.h"
#include "mi_common_datatype.h"
#include "mi_sys_internal.h"
#include "imi_heap.h"
#include "mi_print.h"

#define VDI_SYSTEM_ENDIAN               VDI_LITTLE_ENDIAN
#define VDI_128BIT_BUS_SYSTEM_ENDIAN    VDI_128BIT_LITTLE_ENDIAN

#define VDI_NUM_LOCK_HANDLES            2
#define VDI_BUFFER_POOL                 2084
#define VDI_INVALID_ADDR                ((unsigned long)-1)
#define VDI_CPU_BUS_BASE                0x20000000

#define VDI_REG_PAGE                    0x1f344000
#define VDI_REG_OFFSET                  0x800
#define VDI_REG_SIZE                    0x1000

#define VDI_SRAM_SIZE                   0x10000
#define VDI_SRAM_LIMIT_SIZE             0x4000

#define VDI_FIO_CTRL                    0x20
#define VDI_FIO_DATA                    0x24
#define VDI_FIO_TIMEOUT                 10000
#define VDI_HUNG_TIMEOUT                500

#define VDI_W5_CUR_PC                   0x04
#define VDI_W5_CUR_LR                   0x08
#define VDI_W5_CMD_REG_BASE             0x100
#define VDI_W5_CMD_REG_END              0x200

#define VDI_FW_REG_BANK                 0x1a24
#define VDI_FW_REG_OFFSET               0x38

#define VDI_RIU_BASE                    0xfd000000

#define VLOG_ERR_RATELIMIT(_line, _fmt, ...)                        \
    do {                                                            \
        static unsigned long caller_jiffies;                        \
        if (printk_timed_ratelimit(&caller_jiffies, 100))           \
            VLOG_ERR(_line, _fmt, ##__VA_ARGS__);                   \
    } while (0)

typedef struct vpu_buffer_t vpudrv_buffer_t;

struct vpu_buffer_pool_t
{
    vpudrv_buffer_t vdb;
    int inuse;
};

typedef struct vpu_buffer_pool_t vpu_buffer_pool_t;

typedef struct
{
    unsigned long coreIdx;
    int vpu_fd;
    vpu_instance_pool_t *pvip;
    int task_num;
    int clock_state;
    vpudrv_buffer_t vdb_register;
    vpu_buffer_t vpu_common_memory;
    vpu_buffer_t vpu_sram_memory;
    vpu_buffer_pool_t vpu_buffer_pool[VDI_BUFFER_POOL];
    int vpu_buffer_pool_count;
    int product_code;
    struct mutex vpu_mutex;
    struct mutex vpu_disp_mutex;
} vdi_info_t;

static vdi_info_t s_vdi_info[MAX_NUM_VPU_CORE];

static vpu_instance_pool_t s_vip[MAX_NUM_VPU_CORE];

int vdi_get_clock_gate(unsigned long coreIdx);
void vdi_free_common_memory(vpu_buffer_t *pvdb);
int vdi_allocate_common_memory(unsigned long core_idx);
static int swap_endian(unsigned long coreIdx, unsigned char *data, int len, int endian);


static void _vdi_allocate_MMA_common_free(vpudrv_buffer_t *vb);

int vdi_lock(unsigned long coreIdx)
{
    vdi_info_t *vdi;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    mutex_lock(&vdi->vpu_mutex);

    return 0;
}

void vdi_unlock(unsigned long coreIdx)
{
    vdi_info_t *vdi;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return;

    vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return;

    mutex_unlock(&vdi->vpu_mutex);
}

int vdi_disp_lock(unsigned long coreIdx)
{
    vdi_info_t *vdi;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    mutex_lock(&vdi->vpu_disp_mutex);

    return 0;
}

void vdi_disp_unlock(unsigned long coreIdx)
{
    vdi_info_t *vdi;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return;

    vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return;

    mutex_unlock(&vdi->vpu_disp_mutex);
}

static DEFINE_MUTEX(s_vmem_mutex);

int vmem_lock_init(unsigned long coreIdx)
{
    return 0;
}

int vmem_lock(unsigned long coreIdx)
{
    mutex_lock(&s_vmem_mutex);
    return 0;
}

void vmem_unlock(unsigned long coreIdx)
{
    mutex_unlock(&s_vmem_mutex);
}

int vmem_lock_deinit(unsigned long coreIdx)
{
    return 0;
}

int vdi_probe(unsigned long coreIdx)
{
    int ret;

    ret = vdi_init(coreIdx);
    vdi_release(coreIdx);
    return ret;
}

int vdi_init(unsigned long coreIdx)
{
    vdi_info_t *vdi;
    int i;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return 0;

    vdi = &s_vdi_info[coreIdx];

    if (vdi->vpu_fd != -1 && vdi->vpu_fd != 0x00)
    {
        vdi->task_num++;
        return 0;
    }

    vdi->vpu_fd = 1;

    osal_memset(&vdi->vpu_buffer_pool, 0x00, sizeof(vpu_buffer_pool_t)*VDI_BUFFER_POOL);

    if (!vdi_get_instance_pool(coreIdx))
    {
        VLOG_ERR(0xef, "[VDI] fail to create shared info for saving context \n");
        goto ERR_VDI_INIT;
    }

    if (vdi->pvip->instance_pool_inited == FALSE)
    {
        int *pCodecInst;

        mutex_init(&vdi->vpu_mutex);
        mutex_init(&vdi->vpu_disp_mutex);
        vmem_lock_init(coreIdx);

        for (i = 0; i < MAX_NUM_INSTANCE; i++) {
            pCodecInst = (int *)vdi->pvip->codecInstPool[i];
            pCodecInst[1] = i;  // indicate instIndex of CodecInst
            pCodecInst[0] = 0;  // indicate inUse of CodecInst
        }

        vdi->pvip->instance_pool_inited = TRUE;
    }

    if (vdi_allocate_common_memory(coreIdx) < 0)
    {
        VLOG_ERR(0x10f, "[VDI] fail to get vpu common buffer from driver\n");
        goto ERR_VDI_INIT;
    }

    if (vdi_allocate_sram_memory(coreIdx, 1) < 0)
    {
        VLOG_ERR(0x12a, "[VDI] Alloc imi heap failed.");
        goto ERR_VDI_INIT;
    }

    vdi->vdb_register.phys_addr = VDI_REG_PAGE + VDI_REG_OFFSET;
    vdi->vdb_register.virt_addr = (unsigned long)ioremap(VDI_REG_PAGE, VDI_REG_SIZE);
    if (vdi->vdb_register.virt_addr)
        vdi->vdb_register.virt_addr += VDI_REG_OFFSET;
    vdi->vdb_register.size = VDI_REG_SIZE;

    vdi_set_clock_gate(coreIdx, 1);

    vdi->product_code = WAVE511_CODE;

    if (vdi_read_register(coreIdx, VDI_W5_CUR_PC) == 0) {
        for (i = VDI_W5_CMD_REG_BASE; i < VDI_W5_CMD_REG_END; i += 4)
            vdi_write_register(coreIdx, i, 0x00);
    }

    vdi_set_clock_gate(coreIdx, 0);

    vdi->coreIdx = coreIdx;
    vdi->task_num++;

    VLOG_INFO(0x14f, "[VDI] success to init driver \n");
    return 0;

ERR_VDI_INIT:
    vdi_release(coreIdx);
    return -1;
}

int vdi_set_bit_firmware_to_pm(unsigned long coreIdx, const unsigned short *code)
{
    return 0;
}

int vdi_release(unsigned long coreIdx)
{
    int i;
    vpudrv_buffer_t vdb;
    vdi_info_t *vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return 0;

    if (vdi_lock(coreIdx) < 0)
    {
        VLOG_ERR(0x17a, "[VDI] fail to handle lock function\n");
        return -1;
    }

    if (vdi->task_num > 1) // means that the opened instance remains
    {
        vdi->task_num--;
        vdi_unlock(coreIdx);
        return 0;
    }

    if (vdi->vdb_register.virt_addr) {
        iounmap((void *)(vdi->vdb_register.virt_addr - VDI_REG_OFFSET));
        vdi->vdb_register.virt_addr = 0;
    }

    osal_memset(&vdi->vdb_register, 0x00, sizeof(vpudrv_buffer_t));

    if (vdi->vpu_sram_memory.size) {
        vdi_free_sram_memory(coreIdx);
        osal_memset(&vdi->vpu_sram_memory, 0x00, sizeof(vpu_buffer_t));
    }

    vdb.size = 0;
    // get common memory information to free virtual address
    vmem_lock(coreIdx);
    for (i=0; i<VDI_BUFFER_POOL; i++)
    {
        if (vdi->vpu_common_memory.phys_addr >= vdi->vpu_buffer_pool[i].vdb.phys_addr &&
            vdi->vpu_common_memory.phys_addr < (vdi->vpu_buffer_pool[i].vdb.phys_addr + vdi->vpu_buffer_pool[i].vdb.size))
        {
            vdi->vpu_buffer_pool[i].inuse = 0;
            vdi->vpu_buffer_pool_count--;
            vdb = vdi->vpu_buffer_pool[i].vdb;
            break;
        }
    }
    vmem_unlock(coreIdx);

    if (vdb.size > 0)
    {
        vdi_free_common_memory(&vdi->vpu_common_memory);
        osal_memset(&vdi->vpu_common_memory, 0x00, sizeof(vpu_buffer_t));
    }

    /* what VPU_DecAbandon() had to leave to the core */
    for (i=0; i<VDI_BUFFER_POOL; i++)
    {
        if (vdi->vpu_buffer_pool[i].inuse)
        {
            vdi->vpu_buffer_pool[i].inuse = 0;
            _vdi_allocate_MMA_common_free(&vdi->vpu_buffer_pool[i].vdb);
        }
    }

    vdi->task_num--;
    vdi->vpu_fd = -1;

    vdi_unlock(coreIdx);
    vmem_lock_deinit(coreIdx);

    osal_memset(vdi, 0x00, sizeof(vdi_info_t));

    return 0;
}

int vdi_get_common_memory(unsigned long coreIdx, vpu_buffer_t *vb)
{
    vdi_info_t *vdi;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    osal_memcpy(vb, &vdi->vpu_common_memory, sizeof(vpu_buffer_t));

    return 0;
}

static unsigned long _vdi_map_phys_addr_to_cpu_base(unsigned long phys_addr)
{
    return phys_addr + VDI_CPU_BUS_BASE;
}

static int _vdi_allocate_MMA_common_alloc(vpudrv_buffer_t *pvdb, char *name, bool bNeedVmap)
{
    MI_PHY phy_addr;
    MI_S32 ret;
    MI_BOOL bEnableMMu = FALSE;

    mi_sys_IsMmuMma(&bEnableMMu);

    if (bEnableMMu && name &&
        (!strncmp("comprs-frm-buf", name, strlen("comprs-frm-buf")) ||
         !strncmp("linear-frm-buf", name, strlen("linear-frm-buf")) ||
         !strncmp("mv-buf", name, strlen("mv-buf")) ||
         !strncmp("fbc-yofs-buf", name, strlen("fbc-yofs-buf")) ||
         !strncmp("fbc-cofs-buf", name, strlen("fbc-cofs-buf")) ||
         !strncmp("fbc-ytbl-buf", name, strlen("fbc-ytbl-buf")) ||
         !strncmp("fbc-ctbl-buf", name, strlen("fbc-ctbl-buf")) ||
         !strncmp("slice-buf", name, strlen("slice-buf")) ||
         !strncmp("work-buf", name, strlen("work-buf")) ||
         !strncmp("vlc-buf", name, strlen("vlc-buf"))))
    {
        ret = mi_sys_MMA_Alloc((MI_U8 *)"MMU_MMA", (MI_U8 *)name, pvdb->size, &phy_addr);
        if (ret == MI_SUCCESS)
            goto alloc_done;
    }
    if (name)
        ret = mi_sys_MMA_Alloc(NULL, (MI_U8 *)name, pvdb->size, &phy_addr);
    else
        ret = mi_sys_MMA_Alloc(NULL, (MI_U8 *)"vpu_dma", pvdb->size, &phy_addr);
    if (ret != MI_SUCCESS) {
        pvdb->phys_addr = VDI_INVALID_ADDR;
        return -1;
    }
alloc_done:
    pvdb->phys_addr = phy_addr;
    if (bNeedVmap) {
        pvdb->virt_addr = (unsigned long)mi_sys_Vmap(phy_addr, pvdb->size, FALSE);
        if (!pvdb->virt_addr) {
            mi_sys_MMA_Free(phy_addr);
            pvdb->phys_addr = VDI_INVALID_ADDR;
            return -1;
        }
    } else {
        pvdb->virt_addr = 0;
    }
    pvdb->base = _vdi_map_phys_addr_to_cpu_base(pvdb->phys_addr);
    return 0;
}

static void _vdi_allocate_MMA_common_free(vpudrv_buffer_t *pvdb)
{
    if (pvdb->virt_addr)
        mi_sys_UnVmap((void *)pvdb->virt_addr);
    pvdb->virt_addr = 0;
    VPU_BUG_ON(0x20e, pvdb->phys_addr == (unsigned long)-1);
    mi_sys_MMA_Free(pvdb->phys_addr);
    pvdb->phys_addr = VDI_INVALID_ADDR;
}

void vdi_free_common_memory(vpu_buffer_t *pvdb)
{
    _vdi_allocate_MMA_common_free(pvdb);
}

int vdi_allocate_common_memory(unsigned long core_idx)
{
    vdi_info_t *vdi = &s_vdi_info[core_idx];
    vpudrv_buffer_t vdb;
    int i;

    if (core_idx >= MAX_NUM_VPU_CORE)
        return -1;

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    if (vdi->pvip->vpu_common_buffer.size == 0)
    {
        vdb.size = SIZE_COMMON*MAX_NUM_VPU_CORE;
        if (_vdi_allocate_MMA_common_alloc(&vdb, "vpu-common", TRUE) != 0)
            return -1;

        vdi->pvip->vpu_common_buffer.size = SIZE_COMMON;
        vdi->pvip->vpu_common_buffer.phys_addr = vdb.phys_addr;
        vdi->pvip->vpu_common_buffer.base = vdb.base;
        vdi->pvip->vpu_common_buffer.virt_addr = vdb.virt_addr;

        osal_memset((void *)vdb.virt_addr, 0x00, vdb.size);
        mi_sys_VFlushInvCache((void *)vdb.virt_addr, vdb.size);
        osal_memcpy(&vdi->vpu_common_memory, &vdi->pvip->vpu_common_buffer, sizeof(vpu_buffer_t));
    }
    else
    {
        VPU_BUG_ON(0x244, 1);
    }

    vmem_lock(core_idx);
    for (i=0; i<VDI_BUFFER_POOL; i++)
    {
        if (vdi->vpu_buffer_pool[i].inuse == 0)
        {
            vdi->vpu_buffer_pool[i].vdb = vdb;
            vdi->vpu_buffer_pool_count++;
            vdi->vpu_buffer_pool[i].inuse = 1;
            break;
        }
    }
    vmem_unlock(core_idx);

    VLOG_INFO(0x263, "[VDI] vdi_get_common_memory physaddr=0x%lx, size=%d, virtaddr=0x%lx\n", vdi->vpu_common_memory.phys_addr, (int)vdi->vpu_common_memory.size, vdi->vpu_common_memory.virt_addr);

    return 0;
}

vpu_instance_pool_t *vdi_get_instance_pool(unsigned long coreIdx)
{
    vdi_info_t *vdi;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return NULL;

    vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return NULL;

    if (!vdi->pvip)
    {
        vdi->pvip = &s_vip[coreIdx];
        osal_memset(vdi->pvip, 0x00, sizeof(vpu_instance_pool_t));
    }

    return vdi->pvip;
}

int vdi_open_instance(unsigned long coreIdx, unsigned long instIdx)
{
    vdi_info_t *vdi;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    vdi->pvip->vpu_instance_num++;

    return 0;
}

int vdi_close_instance(unsigned long coreIdx, unsigned long instIdx)
{
    vdi_info_t *vdi;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    vdi->pvip->vpu_instance_num--;

    return 0;
}

int vdi_get_instance_num(unsigned long coreIdx)
{
    vdi_info_t *vdi;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    return vdi->pvip->vpu_instance_num;
}

int vdi_hw_reset(unsigned long coreIdx)
{
    vdi_info_t *vdi;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    return 0;
}

void vdi_write_register(unsigned long coreIdx, unsigned int addr, unsigned int data)
{
    vdi_info_t *vdi;
    unsigned long *reg_addr;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return;

    vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return;

    reg_addr = (unsigned long *)(addr + (unsigned long)vdi->vdb_register.virt_addr);
    *(volatile unsigned int *)reg_addr = data;
}

unsigned int vdi_read_register(unsigned long coreIdx, unsigned int addr)
{
    vdi_info_t *vdi;
    unsigned long *reg_addr;

    if (coreIdx >= MAX_NUM_VPU_CORE) {
        VLOG_ERR_RATELIMIT(0x2e2, "(coreIdx >= MAX_NUM_VPU_CORE)\n");
        return (unsigned int)-1;
    }

    vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00) {
        VLOG_ERR_RATELIMIT(0x2ed, "(!vdi || vdi->vpu_fd==-1 || vdi->vpu_fd == 0x00)\n");
        return (unsigned int)-1;
    }

    if (!vdi->vdb_register.virt_addr) {
        VLOG_ERR_RATELIMIT(0x2f6, "register.virt_addr is null\n");
        return (unsigned int)-1;
    }

    reg_addr = (unsigned long *)(addr + (unsigned long)vdi->vdb_register.virt_addr);
    return *(volatile unsigned int *)reg_addr;
}

unsigned int vdi_fio_read_register(unsigned long coreIdx, unsigned int addr)
{
    unsigned int ctrl;
    unsigned int count = 0;
    unsigned int data  = 0xffffffff;

    ctrl  = (addr&0xffff);
    ctrl |= (0<<16);    /* read operation */
    vdi_write_register(coreIdx, VDI_FIO_CTRL, ctrl);
    count = VDI_FIO_TIMEOUT;
    while (count--) {
        ctrl = vdi_read_register(coreIdx, VDI_FIO_CTRL);
        if (ctrl & 0x80000000) {
            data = vdi_read_register(coreIdx, VDI_FIO_DATA);
            break;
        }
    }

    return data;
}

void vdi_fio_write_register(unsigned long coreIdx, unsigned int addr, unsigned int data)
{
    unsigned int ctrl;

    vdi_write_register(coreIdx, VDI_FIO_DATA, data);
    ctrl  = (addr&0xffff);
    ctrl |= (1<<16);    /* write operation */
    vdi_write_register(coreIdx, VDI_FIO_CTRL, ctrl);
}

int vdi_clear_memory(unsigned long coreIdx, unsigned int addr, int len, int endian, int bVmapped)
{
    vdi_info_t *vdi;
    vpudrv_buffer_t vdb;
    unsigned long offset;
    void *pVirt;
    int i;

    coreIdx = 0;

    vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    osal_memset(&vdb, 0x00, sizeof(vpudrv_buffer_t));

    for (i=0; i<VDI_BUFFER_POOL; i++)
    {
        if (vdi->vpu_buffer_pool[i].inuse == 1)
        {
            vdb = vdi->vpu_buffer_pool[i].vdb;
            if (addr >= vdb.phys_addr && addr < (vdb.phys_addr + vdb.size))
                break;
        }
    }

    if (!vdb.size) {
        VLOG_ERR(0x343, "address 0x%08x is not mapped address!!!\n", (int)addr);
        return -1;
    }

    offset = addr - (unsigned long)vdb.phys_addr;

    if (bVmapped) {
        osal_memset((void *)((unsigned long)vdb.virt_addr+offset), 0x00, len);
        mi_sys_VFlushInvCache((void *)((unsigned long)vdb.virt_addr+offset), vdb.size);
    } else {
        pVirt = mi_sys_Vmap(vdb.phys_addr, vdb.size, FALSE);
        if (pVirt) {
            osal_memset(pVirt, 0x00, len);
            mi_sys_VFlushInvCache(pVirt, vdb.size);
            mi_sys_UnVmap(pVirt);
        } else {
            VLOG_ERR(0x35e, "vdi_clear_memory clean work task buffer fail\n");
        }
    }

    return len;
}

int vdi_write_memory(unsigned long coreIdx, unsigned int addr, unsigned char *data, int len, int endian, int flush)
{
    vdi_info_t *vdi;
    vpudrv_buffer_t vdb = {0};
    unsigned long offset;
    int i;

    coreIdx = 0;

    vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    for (i=0; i<VDI_BUFFER_POOL; i++)
    {
        if (vdi->vpu_buffer_pool[i].inuse == 1)
        {
            vdb = vdi->vpu_buffer_pool[i].vdb;
            if (addr >= vdb.phys_addr && addr < (vdb.phys_addr + vdb.size)) {
                break;
            }
        }
    }

    if (!vdb.size) {
        VLOG_ERR(0x37f, "address 0x%08x is not mapped address!!!\n", (int)addr);
        return -1;
    }

    offset = addr - (unsigned long)vdb.phys_addr;
    swap_endian(coreIdx, data, len, endian);
    osal_memcpy((void *)((unsigned long)vdb.virt_addr+offset), data, len);

    if (flush)
        mi_sys_VFlushInvCache((void *)((unsigned long)vdb.virt_addr+offset), len);

    return len;
}

int vdi_read_memory(unsigned long coreIdx, unsigned int addr, unsigned char *data, int len, int endian)
{
    vdi_info_t *vdi;
    vpudrv_buffer_t vdb = {0};
    unsigned long offset;
    int i;

    coreIdx = 0;

    vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    for (i=0; i<VDI_BUFFER_POOL; i++)
    {
        if (vdi->vpu_buffer_pool[i].inuse == 1)
        {
            vdb = vdi->vpu_buffer_pool[i].vdb;
            if (addr >= vdb.phys_addr && addr < (vdb.phys_addr + vdb.size))
                break;
        }
    }

    if (!vdb.size)
        return -1;

    offset = addr - (unsigned long)vdb.phys_addr;
    osal_memcpy(data, (const void *)((unsigned long)vdb.virt_addr+offset), len);
    swap_endian(coreIdx, data, len, endian);

    return len;
}

int vdi_allocate_dma_memory(unsigned long coreIdx, vpu_buffer_t *vb, char *bufname)
{
    vdi_info_t *vdi;
    int i;
    vpudrv_buffer_t vdb = {0};

    coreIdx = 0;

    vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    vdb.size = vb->size;
    if (_vdi_allocate_MMA_common_alloc(&vdb, bufname, FALSE) != 0)
        return -1;

    vb->phys_addr = vdb.phys_addr;
    vb->base = vdb.base;

    vmem_lock(coreIdx);
    for (i=0; i<VDI_BUFFER_POOL; i++)
    {
        if (vdi->vpu_buffer_pool[i].inuse == 0)
        {
            vdi->vpu_buffer_pool[i].vdb = vdb;
            vdi->vpu_buffer_pool_count++;
            vdi->vpu_buffer_pool[i].inuse = 1;
            break;
        }
    }
    vmem_unlock(coreIdx);

    return 0;
}

int vdi_attach_dma_memory(unsigned long coreIdx, vpu_buffer_t *vb)
{
    vdi_info_t *vdi;
    int i;
    vpudrv_buffer_t vdb = {0};

    coreIdx = 0;

    vdi = &s_vdi_info[coreIdx];

    if (!vb || !vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    vdb.size = vb->size;
    vdb.phys_addr = vb->phys_addr;
    vdb.base = _vdi_map_phys_addr_to_cpu_base(vb->phys_addr);
    vdb.virt_addr = vb->virt_addr;

    vmem_lock(coreIdx);
    for (i=0; i<VDI_BUFFER_POOL; i++)
    {
        if (vdi->vpu_buffer_pool[i].vdb.phys_addr == vb->phys_addr)
        {
            vdi->vpu_buffer_pool[i].vdb = vdb;
            vdi->vpu_buffer_pool[i].inuse = 1;
            break;
        }
        else
        {
            if (vdi->vpu_buffer_pool[i].inuse == 0)
            {
                vdi->vpu_buffer_pool[i].vdb = vdb;
                vdi->vpu_buffer_pool_count++;
                vdi->vpu_buffer_pool[i].inuse = 1;
                break;
            }
        }
    }
    vmem_unlock(coreIdx);

    return 0;
}

int vdi_dettach_dma_memory(unsigned long coreIdx, vpu_buffer_t *vb)
{
    vdi_info_t *vdi;
    int i;

    coreIdx = 0;

    vdi = &s_vdi_info[coreIdx];

    if (!vb || !vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    if (vb->size == 0)
        return -1;

    vmem_lock(coreIdx);
    for (i=0; i<VDI_BUFFER_POOL; i++)
    {
        if (vdi->vpu_buffer_pool[i].vdb.phys_addr == vb->phys_addr)
        {
            vdi->vpu_buffer_pool[i].inuse = 0;
            vdi->vpu_buffer_pool_count--;
            break;
        }
    }
    vmem_unlock(coreIdx);

    return 0;
}

void vdi_free_dma_memory(unsigned long coreIdx, vpu_buffer_t *vb)
{
    vdi_info_t *vdi;
    int i;
    vpudrv_buffer_t vdb = {0};

    coreIdx = 0;

    vdi = &s_vdi_info[coreIdx];

    if (!vb || !vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return;

    if (vb->size == 0)
        return;

    vmem_lock(coreIdx);
    for (i=0; i<VDI_BUFFER_POOL; i++)
    {
        if (vdi->vpu_buffer_pool[i].vdb.phys_addr == vb->phys_addr)
        {
            vdi->vpu_buffer_pool[i].inuse = 0;
            vdi->vpu_buffer_pool_count--;
            vdb = vdi->vpu_buffer_pool[i].vdb;
            break;
        }
    }
    vmem_unlock(coreIdx);

    if (!vdb.size)
    {
        VLOG_ERR(0x470, "[VDI] invalid buffer to free address = 0x%x\n", (int)vdb.virt_addr);
        return;
    }

    _vdi_allocate_MMA_common_free(&vdb);
    osal_memset(vb, 0, sizeof(vpu_buffer_t));
}

/* free all but the common memory and the buffer at phys_addr */
void vdi_free_other_memory(unsigned long coreIdx, unsigned long phys_addr)
{
    vdi_info_t *vdi = &s_vdi_info[coreIdx];
    vpudrv_buffer_t vdb;
    int i;

    for (i=0; i<VDI_BUFFER_POOL; i++)
    {
        vmem_lock(coreIdx);
        vdb = vdi->vpu_buffer_pool[i].vdb;
        if (!vdi->vpu_buffer_pool[i].inuse || vdb.phys_addr == phys_addr || vdb.phys_addr == vdi->vpu_common_memory.phys_addr)
        {
            vmem_unlock(coreIdx);
            continue;
        }
        vdi->vpu_buffer_pool[i].inuse = 0;
        vdi->vpu_buffer_pool_count--;
        vmem_unlock(coreIdx);
        _vdi_allocate_MMA_common_free(&vdb);
    }
}

int vdi_allocate_sram_memory(unsigned long coreIdx, unsigned int bLimitEnable)
{
    void *pAddr = NULL;
    ImiHeapRet_e ret;
    vdi_info_t *vdi;
    Uint32 sram_size;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    if (vdi->vpu_sram_memory.size == 0)
    {
        sram_size = bLimitEnable ? VDI_SRAM_LIMIT_SIZE : VDI_SRAM_SIZE;
        ret = ImiHeapMalloc(0, sram_size, &pAddr);
        if (ret != IMI_HEAP_OK)
        {
            vdi->vpu_sram_memory.phys_addr = VDI_INVALID_ADDR;
            VLOG_ERR(0x490, "[VDI] malloc imi heap failed, ret: %d, available size: 0x%x.\n", ret, ImiHeapQueryMaxFree(0));
            return -1;
        }
    }
    else
    {
        VPU_BUG_ON(0x496, 1);
    }

    vdi->vpu_sram_memory.phys_addr = (unsigned long)pAddr;
    vdi->vpu_sram_memory.size = sram_size;

    return 0;
}

int vdi_free_sram_memory(unsigned long coreIdx)
{
    void *pAddr;
    ImiHeapRet_e ret;
    vdi_info_t *vdi;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    vdi = &s_vdi_info[coreIdx];

    if (vdi->vpu_sram_memory.size == 0)
    {
        VLOG_WARN(0x4b1, "[VDI] vpu sram memory not exit.\n");
        return -1;
    }

    pAddr = (void *)vdi->vpu_sram_memory.phys_addr;
    ret = ImiHeapFree(0, pAddr);
    if (ret != IMI_HEAP_OK)
    {
        VLOG_ERR(0x4b9, "[VDI] free imi heap failed, ret: %d.\n", ret);
        return -1;
    }

    vdi->vpu_sram_memory.size = 0;
    return 0;
}

int vdi_get_sram_memory(unsigned long coreIdx, vpu_buffer_t *vb)
{
    vdi_info_t *vdi;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    vdi = &s_vdi_info[coreIdx];

    if (!vb || !vdi)
        return -1;

    if (vdi->vpu_sram_memory.size == 0)
    {
        VLOG_ERR(0x4e5, "[VDI] vpu sram memory not exit.\n");
        return -1;
    }

    vb->phys_addr = vdi->vpu_sram_memory.phys_addr;
    vb->size = vdi->vpu_sram_memory.size;

    return 0;
}

int vdi_set_clock_gate(unsigned long coreIdx, int enable)
{
    vdi_info_t *vdi = NULL;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    if (vdi->product_code == WAVE512_CODE || vdi->product_code == WAVE520_CODE || vdi->product_code == WAVE521_CODE ||
        vdi->product_code == WAVE525_CODE || vdi->product_code == WAVE521C_CODE || vdi->product_code == WAVE511_CODE ||
        vdi->product_code == WAVE515_CODE)
        return 0;

    vdi->clock_state = enable;

    return 0;
}

int vdi_get_clock_gate(unsigned long coreIdx)
{
    vdi_info_t *vdi;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    return vdi->clock_state;
}

static int vdi_wait_expired(unsigned long first, int timeout)
{
    if (timeout <= 0)
        return 0;

    /* a working core needs microseconds */
    if (time_after(jiffies, first + 1))
        msleep(1);

    return time_after(jiffies, first + msecs_to_jiffies(timeout));
}

int vdi_wait_bus_busy(unsigned long coreIdx, int timeout, unsigned int gdi_busy_flag)
{
    vdi_info_t *vdi = &s_vdi_info[coreIdx];
    unsigned long first = jiffies;

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    while (1)
    {
        if (vdi->product_code == WAVE520_CODE || vdi->product_code == WAVE521_CODE || vdi->product_code == WAVE525_CODE ||
            vdi->product_code == WAVE521C_CODE || vdi->product_code == WAVE511_CODE) {
            if (vdi_fio_read_register(coreIdx, gdi_busy_flag) == 0x3f)
                break;
        }
        else if (PRODUCT_CODE_W_SERIES(vdi->product_code)) {
            if (vdi_fio_read_register(coreIdx, gdi_busy_flag) == 0x738)
                break;
        }
        else {
            if (vdi_read_register(coreIdx, gdi_busy_flag) == 0x77)
                break;
        }

        if (vdi_wait_expired(first, timeout)) {
            VLOG_ERR(1088, "[VDI] vdi_wait_bus_busy timeout, REG:0x%x\n", gdi_busy_flag);
            return -1;
        }
    }

    return 0;
}

int vdi_read_bank_reg(unsigned short u16Bank, unsigned short u16Offset)
{
    return *(volatile unsigned short *)(VDI_RIU_BASE + u16Bank*0x200 + u16Offset*2);
}

void vdi_dump_fw_reg_bank(void)
{
    char argv1[8] = "/bin/sh";
    char argv2[100] = {0};
    char *argv[4] = {argv1, "-c", argv2, NULL};
    static char *envp[] = {
        "HOME=/", "TERM=linux", "PATH=/sbin:/usr/sbin:/bin:/usr/bin", "LD_LIBRARY_PATH=/lib", NULL
    };

    /* SigmaStar's SDK runs /config/riu_r here, a tool OpenIPC firmware does not have */
    sprintf(argv2, ": riu_r %x %x", VDI_FW_REG_BANK, VDI_FW_REG_OFFSET);
    call_usermodehelper(argv1, argv, envp, UMH_NO_WAIT);
    printk("read reg value:%d\n", vdi_read_bank_reg(VDI_FW_REG_BANK, VDI_FW_REG_OFFSET));
}

int vdi_wait_vpu_busy(const char *func, int line, unsigned long coreIdx, int timeout, unsigned int addr_bit_busy_flag)
{
    /* once the core let a whole wait pass, the next ones are short until it answers again */
    static int hung;
    unsigned long first, cur, last;
    Uint32 pc = 0;
    vdi_info_t *vdi = &s_vdi_info[coreIdx];
    int normalReg = TRUE;

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    first = last = jiffies;
    if (hung && timeout > VDI_HUNG_TIMEOUT)
        timeout = VDI_HUNG_TIMEOUT;

    if (PRODUCT_CODE_W_SERIES(vdi->product_code)) {
        pc = VDI_W5_CUR_PC;
        if (addr_bit_busy_flag & 0x8000)
            normalReg = FALSE;
    }

    while (1)
    {
        if (normalReg == TRUE) {
            if (vdi_read_register(coreIdx, addr_bit_busy_flag) == 0)
                break;
        }
        else {
            if (vdi_fio_read_register(coreIdx, addr_bit_busy_flag) == 0)
                break;
        }

        if (timeout > 0)
        {
            cur = jiffies;
            if (time_after(cur, first + msecs_to_jiffies(timeout)))
            {
                Uint32 idx;

                if (cur < first)
                {
                    first = jiffies;
                    VLOG_ERR(0x572, "time clock reset, to continue wait\n");
                }
                else
                {
                    for (idx = 0; idx < 5; idx++) {
                        VLOG_ERR(0x578, "caller:[%s][%d], [VDI] vdi_wait_vpu_busy timeout, PC=0x%x, LR=0x%x, REG:0x%x, cur:%lu, last:%lu\n",
                            func, line, vdi_read_register(coreIdx, pc), vdi_read_register(0, VDI_W5_CUR_LR),
                            vdi_read_bank_reg(VDI_FW_REG_BANK, VDI_FW_REG_OFFSET), cur, last);
                        msleep(1);
                    }
                    hung = TRUE;
                    return -1;
                }
            }

            if (time_after(cur, last + 100))
            {
                printk("caller:[%s][%d] vdi_wait_vpu_busy...PC=0x%x, LR=0x%x, REG:0x%x, cur:%lu, last:%lu\n",
                    func, line, vdi_read_register(coreIdx, pc), vdi_read_register(0, VDI_W5_CUR_LR),
                    vdi_read_bank_reg(VDI_FW_REG_BANK, VDI_FW_REG_OFFSET), cur, last);
                last = cur;
                msleep(1);
            }
        }
    }

    hung = FALSE;
    return 0;
}

int vdi_wait_vcpu_bus_busy(unsigned long coreIdx, int timeout, unsigned int addr_bit_busy_flag)
{
    unsigned int normalReg = TRUE;
    vdi_info_t *vdi = &s_vdi_info[coreIdx];
    unsigned long first = jiffies;

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    if (PRODUCT_CODE_W_SERIES(vdi->product_code)) {
        if (addr_bit_busy_flag & 0x8000)
            normalReg = FALSE;
    }

    while (1)
    {
        if (normalReg == TRUE) {
            if (vdi_read_register(coreIdx, addr_bit_busy_flag) == 0x40)
                break;
        }
        else {
            if (vdi_fio_read_register(coreIdx, addr_bit_busy_flag) == 0x40)
                break;
        }

        if (vdi_wait_expired(first, timeout)) {
            VLOG_ERR(1237, "[VDI] vdi_wait_vcpu_bus_busy timeout, REG:0x%x\n", addr_bit_busy_flag);
            return -1;
        }
    }

    return 0;
}

int vdi_wait_interrupt(unsigned long core_idx, unsigned int instIdx, int timeout)
{
    vdi_info_t *vdi = &s_vdi_info[core_idx];
    int intr_reason = -1;
    int int_sts_reg;
    int int_reason_reg;
    unsigned long first = jiffies;

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    if (PRODUCT_CODE_W_SERIES(vdi->product_code)) {
        int_sts_reg    = 0x44;
        int_reason_reg = 0x4c;
    }
    else {
        int_sts_reg    = 0x10;
        int_reason_reg = 0x174;
    }

    while (1)
    {
        if (vdi_read_register(core_idx, int_sts_reg))
        {
            if ((intr_reason = vdi_read_register(core_idx, int_reason_reg)) != 0)
            {
                if (PRODUCT_CODE_W_SERIES(vdi->product_code)) {
                    vdi_write_register(core_idx, 0x34, intr_reason);
                    vdi_write_register(core_idx, 0x3c, 0x1);
                }
                else {
                    vdi_write_register(core_idx, 0xc, 0x1);
                }
                break;
            }
        }

        if (vdi_wait_expired(first, timeout))
            return -1;
    }

    return intr_reason;
}

int vdi_get_system_endian(unsigned long coreIdx)
{
    vdi_info_t *vdi = &s_vdi_info[coreIdx];

    if (!vdi || vdi->vpu_fd == -1 || vdi->vpu_fd == 0x00)
        return -1;

    if (PRODUCT_CODE_W_SERIES(vdi->product_code))
        return VDI_128BIT_BUS_SYSTEM_ENDIAN;
    else
        return VDI_SYSTEM_ENDIAN;
}

int vdi_convert_endian(unsigned long coreIdx, unsigned int endian)
{
    switch (endian) {
    case VDI_LITTLE_ENDIAN:       endian = 0x00; break;
    case VDI_BIG_ENDIAN:          endian = 0x0f; break;
    case VDI_32BIT_LITTLE_ENDIAN: endian = 0x04; break;
    case VDI_32BIT_BIG_ENDIAN:    endian = 0x03; break;
    }

    return (endian&0x0f);
}

static Uint32 convert_endian_coda9_to_wave4(Uint32 endian)
{
    Uint32 converted_endian = endian;
    switch (endian) {
    case VDI_LITTLE_ENDIAN:       converted_endian = 0; break;
    case VDI_BIG_ENDIAN:          converted_endian = 7; break;
    case VDI_32BIT_LITTLE_ENDIAN: converted_endian = 4; break;
    case VDI_32BIT_BIG_ENDIAN:    converted_endian = 3; break;
    }
    return converted_endian;
}

void byte_swap(unsigned char *data, int len)
{
    Uint8 temp;
    Int32 i;

    for (i=0; i<len; i+=2) {
        temp      = data[i];
        data[i]   = data[i+1];
        data[i+1] = temp;
    }
}

void word_swap(unsigned char *data, int len)
{
    Uint16 temp;
    Uint16 *ptr = (Uint16 *)data;
    Int32 i, size = len/(int)sizeof(Uint16);

    for (i=0; i<size; i+=2) {
        temp     = ptr[i];
        ptr[i]   = ptr[i+1];
        ptr[i+1] = temp;
    }
}

void dword_swap(unsigned char *data, int len)
{
    Uint32 temp;
    Uint32 *ptr = (Uint32 *)data;
    Int32 i, size = len/(int)sizeof(Uint32);

    for (i=0; i<size; i+=2) {
        temp     = ptr[i];
        ptr[i]   = ptr[i+1];
        ptr[i+1] = temp;
    }
}

void lword_swap(unsigned char *data, int len)
{
    Uint64 temp;
    Uint64 *ptr = (Uint64 *)data;
    Int32 i, size = len/(int)sizeof(Uint64);

    for (i=0; i<size; i+=2) {
        temp     = ptr[i];
        ptr[i]   = ptr[i+1];
        ptr[i+1] = temp;
    }
}

static int swap_endian(unsigned long coreIdx, unsigned char *data, int len, int endian)
{
    vdi_info_t *vdi;
    int changes;
    int sys_endian;
    BOOL byteChange, wordChange, dwordChange, lwordChange;

    vdi = &s_vdi_info[coreIdx];

    if (PRODUCT_CODE_W_SERIES(vdi->product_code)) {
        sys_endian = VDI_128BIT_BUS_SYSTEM_ENDIAN;
    }
    else if (PRODUCT_CODE_NOT_W_SERIES(vdi->product_code)) {
        sys_endian = VDI_SYSTEM_ENDIAN;
    }
    else {
        VLOG_ERR(0x65f, "Unknown product id : %08x\n", vdi->product_code);
        return -1;
    }

    endian     = vdi_convert_endian(coreIdx, endian);
    sys_endian = vdi_convert_endian(coreIdx, sys_endian);
    if (endian == sys_endian)
        return 0;

    if (PRODUCT_CODE_W_SERIES(vdi->product_code)) {
    }
    else if (PRODUCT_CODE_NOT_W_SERIES(vdi->product_code)) {
        endian     = convert_endian_coda9_to_wave4(endian);
        sys_endian = convert_endian_coda9_to_wave4(sys_endian);
    }
    else {
        VLOG_ERR(0x66f, "Unknown product id : %08x\n", vdi->product_code);
        return -1;
    }

    changes     = endian ^ sys_endian;
    byteChange  = changes&0x01;
    wordChange  = ((changes&0x02) == 0x02);
    dwordChange = ((changes&0x04) == 0x04);
    lwordChange = ((changes&0x08) == 0x08);

    if (byteChange)  byte_swap(data, len);
    if (wordChange)  word_swap(data, len);
    if (dwordChange) dword_swap(data, len);
    if (lwordChange) lword_swap(data, len);

    return 1;
}
