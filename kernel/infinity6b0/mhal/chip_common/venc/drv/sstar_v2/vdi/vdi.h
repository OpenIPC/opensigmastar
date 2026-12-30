#ifndef _MHAL_CHIP_COMMON_VENC_DRV_SSTAR_V2_VDI_VDI_H_
#define _MHAL_CHIP_COMMON_VENC_DRV_SSTAR_V2_VDI_VDI_H_

#include "../../../hal/i6b0/common/inc/mhve_def.h"
#include "cam_os_wrapper.h"
#include <linux/types.h>

struct vpuBuffer_t
{
    uint32 size;
    long unsigned int phys_addr;
    long unsigned int base;
    long unsigned int virt_addr;
};

typedef struct vpuBuffer_t vpuBuffer_t;

typedef enum
{
    CODEC3_LITTLE_ENDIAN = 0,
    CODEC3_BIG_ENDIAN = 1,
    CODEC3_32BIT_LITTLE_ENDIAN = 2,
    CODEC3_32BIT_BIG_ENDIAN = 3,
    CODEC3_128BIT_LITTLE_ENDIAN = 16,
    CODEC3_128BIT_LE_BYTE_SWAP = 17,
    CODEC3_128BIT_LE_WORD_SWAP = 18,
    CODEC3_128BIT_LE_WORD_BYTE_SWAP = 19,
    CODEC3_128BIT_LE_DWORD_SWAP = 20,
    CODEC3_128BIT_LE_DWORD_BYTE_SWAP = 21,
    CODEC3_128BIT_LE_DWORD_WORD_SWAP = 22,
    CODEC3_128BIT_LE_DWORD_WORD_BYTE_SWAP = 23,
    CODEC3_128BIT_BE_DWORD_WORD_BYTE_SWAP = 24,
    CODEC3_128BIT_BE_DWORD_WORD_SWAP = 25,
    CODEC3_128BIT_BE_DWORD_BYTE_SWAP = 26,
    CODEC3_128BIT_BE_DWORD_SWAP = 27,
    CODEC3_128BIT_BE_WORD_BYTE_SWAP = 28,
    CODEC3_128BIT_BE_WORD_SWAP = 29,
    CODEC3_128BIT_BE_BYTE_SWAP = 30,
    CODEC3_128BIT_BIG_ENDIAN = 31,
    CODEC3_ENDIAN_MAX = 32,
} EndianMode;

struct vpu_pending_intr_t
{
    int32 instance_id[4];
    int32 int_reason[4];
    int32 order_num[4];
    int32 in_use[4];
    int32 num_pending_intr;
    int32 count;
};

typedef struct vpu_pending_intr_t vpu_pending_intr_t;

struct vpu_instance_pool_t
{
    unsigned char codecInstPool[16][48];
    vpuBuffer_t vpu_common_buffer;
    int32 vpu_instance_num;
    int32 instance_pool_inited;
    void *pendingInst;
    int32 pendingInstIdxPlus1;
    vpu_pending_intr_t pending_intr_list;
};

typedef struct vpu_instance_pool_t vpu_instance_pool_t;

typedef struct vpuBuffer_t vpudrv_buffer_t;

struct vpu_buffer_pool_t
{
    vpudrv_buffer_t dev_buf;
    int inuse;
};

typedef struct vpu_buffer_pool_t vpu_buffer_pool_t;

typedef struct
{
    long unsigned int coreIdx;
    int vpu_fd;
    vpu_instance_pool_t *pInstPool;
    int task_num;
    int clock_state;
    vpudrv_buffer_t dev_buf_register;
    vpuBuffer_t vpu_common_memory;
    vpuBuffer_t vpu_sram_memory;
    vpu_buffer_pool_t vpu_buffer_pool[1060];
    int vpu_buffer_pool_count;
    int product_code;
    CamOsSpinlock_t vpu_spin_lock;
    CamOsMutex_t vpu_disp_mutex;
    uchar *pu8MMAHeapName;
    vpuBuffer_t vpu_code_memory;
    vpuBuffer_t vpu_temp_memory;
    bool bMiuProtectHeapValid;
    bool bMiuProtectBufFlag;
} codec3_info_t;

int codec3_init(long unsigned int coreIdx);

int codec3_release(long unsigned int coreIdx);

vpu_instance_pool_t *codec3_get_instance_pool(long unsigned int coreIdx);

void _codec3_allocate_MMA_free(void *pmhalHandle, vpudrv_buffer_t *pDevBuf);

int codec3_get_common_memory(long unsigned int coreIdx, vpuBuffer_t *vb);

int codec3_allocate_dma_memory(void *pmhalHandle, long unsigned int coreIdx, vpuBuffer_t *vb, char *bufname);

int _codec3_allocate_MMA_alloc(void *pmhalHandle, vpudrv_buffer_t *pDevBuf, uchar *pMmaHeapName, char *name, bool bNeedVmap);

int codec3_attach_dma_memory(long unsigned int coreIdx, vpuBuffer_t *vb);

void codec3_free_dma_memory(void *pmhalHandle, long unsigned int coreIdx, vpuBuffer_t *vb);

codec3_info_t *codec3_get_device_info(long unsigned int coreIdx);

int codec3_set_sram_memory(long unsigned int coreIdx, vpuBuffer_t *vb);

int32 codec3_get_vlc_size(uint32 width, uint32 height);

int32 codec3_get_cinfo_size(uint32 width, uint32 height);

int codec3_get_sram_memory(long unsigned int coreIdx, vpuBuffer_t *vb);

int codec3_dettach_dma_memory(long unsigned int coreIdx, vpuBuffer_t *vb);

int codec3_wait_interrupt(long unsigned int core_idx, unsigned int instIdx, int timeout);

int codec3_wait_vpu_busy(long unsigned int coreIdx, int timeout, unsigned int addr_bit_busy_flag);

int codec3_wait_vcpu_bus_busy(long unsigned int coreIdx, int timeout, unsigned int addr_bit_busy_flag);

int codec3_wait_bus_busy(long unsigned int coreIdx, int timeout, unsigned int gdi_busy_flag);

int codec3_hw_reset(long unsigned int coreIdx);

int codec3_set_clock_gate(long unsigned int coreIdx, int enable);

int codec3_get_instance_num(long unsigned int coreIdx);

void codec3_write_register(long unsigned int coreIdx, unsigned int addr, unsigned int data);

unsigned int codec3_read_register(long unsigned int coreIdx, unsigned int addr);

void codec3_fio_write_register(long unsigned int coreIdx, unsigned int addr, unsigned int data);

unsigned int codec3_fio_read_register(long unsigned int coreIdx, unsigned int addr);

int codec3_clear_memory(long unsigned int coreIdx, unsigned int addr, int len, int endian, int bVmapped);

int codec3_write_memory(long unsigned int coreIdx, unsigned int addr, unsigned char *data, int len, int endian);

int codec3_lock(long unsigned int coreIdx);

void codec3_unlock(long unsigned int coreIdx);

int codec3_disp_lock(long unsigned int coreIdx);

void codec3_disp_unlock(long unsigned int coreIdx);

int codec3_open_instance(long unsigned int coreIdx, long unsigned int instIdx);

int codec3_close_instance(long unsigned int coreIdx, long unsigned int instIdx);

int codec3_set_bit_firmware_to_pm(long unsigned int coreIdx, const short unsigned int *code);

int codec3_convert_endian(long unsigned int coreIdx, unsigned int endian);

#endif
