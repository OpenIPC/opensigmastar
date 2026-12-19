#ifndef _CHIP_COMMON_VCODEC_DRV_SSTAR_V2_VDI_VDI_H_
#define _CHIP_COMMON_VCODEC_DRV_SSTAR_V2_VDI_VDI_H_

#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../../../hal/m6/fwVPU_if.h"
#include "cam_os_wrapper.h"

struct vpuBuffer_t
{
    uint32 size;
    long unsigned int phys_addr;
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
    int32 instance_id[3];
    int32 int_reason[3];
    int32 order_num[3];
    int32 in_use[3];
    int32 num_pending_intr;
    int32 count;
};

typedef struct vpu_pending_intr_t vpu_pending_intr_t;

typedef struct
{
    int Width;
    int Height;
} EncResolution;

typedef struct
{
    int vlc_block_en;
    int vlc_ring_en;
    int cinfo_block_en;
    int cinfo_ring_en;
    int skip_vlc_en;
} EncRingBlockOption;

typedef struct
{
    int32 (*Alloc)(void *, uchar *, uchar *, uint32, uint64 *);
    int32 (*Free)(void *, uint64);
    void *(*Map)(uint64, uint32, uchar);
    void (*Unmap)(void *);
    int32 (*Flush)(void *, uint32);
    int32 (*GetMMaHeapName)(uchar *, uint32, uint32, uint32);
    int32 (*SetMiuProtectMMa)(uchar *, uint32 *, uint32, uchar);
} EncMMACB;

typedef enum
{
    MMA_CODEC_TYPE_DECODE = 0,
    MMA_CODEC_TYPE_ENCODE = 1,
    MMA_CODEC_TYPE_COMMON = 2,
    MMA_CODEC_TYPE_MAX = 3,
} MMACodecType;

typedef enum
{
    E_CODEC3_IMI_MODE_STATIC = 0,
    E_CODEC3_IMI_MODE_DYNAMIC = 1,
    E_CODEC3_IMI_MODE_OFF = 2,
    E_CODEC3_IMI_MAX = 3,
} CODEC3_ImiMode_e;

typedef union
{
    uint32 reg;
    struct
    {
        uint32 u32BufSize : 28;
        uint32 u32ImiMode : 4;
    } field;
} SecAxiSizeReg;

struct vpu_instance_pool_t
{
    unsigned char codecInstPool[32][48];
    vpuBuffer_t vpu_common_buffer;
    int32 vpu_instance_num;
    int32 instance_pool_inited;
    void *pendingInst;
    int32 pendingInstIdxPlus1;
    vpu_pending_intr_t pending_intr_list;
};

typedef struct vpu_instance_pool_t vpu_instance_pool_t;

typedef struct
{
    long unsigned int coreIdx;
    int vpu_fd;
    vpu_instance_pool_t *pInstPool;
    int task_num;
    vpuBuffer_t dev_buf_register;
    vpuBuffer_t vpu_miu_protected_common_memory;
    vpuBuffer_t vpu_common_memory;
    vpuBuffer_t vpu_sram_memory;
    int product_code;
    chip_id_t eChipId;
    CamOsSpinlock_t vpu_spin_lock;
    CamOsMutex_t vpu_disp_mutex;
    vpuBuffer_t vpu_code_memory;
    vpuBuffer_t vdec_task_memory;
    vpuBuffer_t vpu_temp_memory;
    vpuBuffer_t vpu_vlc_cinfo_memory;
    EncResolution VencMaxSupportRes;
    EncResolution VdecMaxSupportRes;
    EncRingBlockOption VencHwRingBlockOpt;
    vpuBuffer_t reserve_vdb;
    vpuBuffer_t devshm_vdb;
    vpuBuffer_t ramlog_vdb;
    EncMMACB VencMMACB;
    uint8 bVencDevReset;
    uint8 bDoResetHandShake;
    EncMMACB VdecMMACB;
    uint32 u32VencMaxSramSize;
    uint32 u32VdecMaxSramSize;
} codec3_info_t;

int codec3_init(long unsigned int coreIdx);

int codec3_release(long unsigned int coreIdx);

vpu_instance_pool_t *codec3_get_instance_pool(long unsigned int coreIdx);

void _codec3_allocate_MMA_free(void *pmhalHandle, vpuBuffer_t *pDevBuf, MMACodecType eCodecType, uchar *pMmaHeapName);

int codec3_allocate_dma_memory(void *pmhalHandle, long unsigned int coreIdx, vpuBuffer_t *vb, char *bufname, MMACodecType eCodecType, uint8 bNeedVmap);

int _codec3_allocate_MMA_alloc(void *pmhalHandle, vpuBuffer_t *pDevBuf, uchar *pMmaHeapName, char *name, uint8 bNeedVmap, MMACodecType eCodecType);

void codec3_free_dma_memory(void *pmhalHandle, long unsigned int coreIdx, vpuBuffer_t *vb, MMACodecType eCodecType);

codec3_info_t *codec3_get_device_info(long unsigned int coreIdx);

int codec3_set_sram_memory(long unsigned int coreIdx, vpuBuffer_t *vb);

int32 codec3_get_vlc_size(uint32 width, uint32 height);

int32 codec3_get_cinfo_size(uint32 width, uint32 height);

int32 _UpdateMaxResAndSramSize(codec3_info_t *pcodec3_device, uint8 bVdecModule);

uint32 _CalculateMaxVencSramSize(uint32 width, int skip_vlc_en);

uint32 _CalculateMaxVdecSramSize(uint32 width);

int codec3_get_sram_memory(long unsigned int coreIdx, vpuBuffer_t *vb);

int codec3_wait_interrupt(long unsigned int core_idx, unsigned int instIdx, int timeout);

int codec3_wait_vpu_busy(long unsigned int coreIdx, int timeout, unsigned int addr_bit_busy_flag);

int codec3_wait_vcpu_bus_busy(long unsigned int coreIdx, int timeout, unsigned int addr_bit_busy_flag);

int codec3_wait_bus_busy(long unsigned int coreIdx, int timeout, unsigned int gdi_busy_flag);

int codec3_hw_reset(long unsigned int coreIdx);

int codec3_get_instance_num(long unsigned int coreIdx);

void codec3_write_register(long unsigned int coreIdx, unsigned int addr, unsigned int data);

unsigned int codec3_read_register(long unsigned int coreIdx, unsigned int addr);

void codec3_fio_write_register(long unsigned int coreIdx, unsigned int addr, unsigned int data);

unsigned int codec3_fio_read_register(long unsigned int coreIdx, unsigned int addr);

int codec3_write_memory(long unsigned int coreIdx, vpuBuffer_t vpuBuffer, unsigned char *data, int len, int endian);

int codec3_lock(long unsigned int coreIdx);

void codec3_unlock(long unsigned int coreIdx);

int codec3_disp_lock(long unsigned int coreIdx);

void codec3_disp_unlock(long unsigned int coreIdx);

int codec3_open_instance(long unsigned int coreIdx, long unsigned int instIdx);

int codec3_close_instance(long unsigned int coreIdx, long unsigned int instIdx);

int codec3_convert_endian(long unsigned int coreIdx, unsigned int endian);

#endif
