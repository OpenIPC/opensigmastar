#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../../../hal/m6/fwVPU_if.h"
#include "vdi.h"
#include "../inc/drv_codec40_common.h"

#define MAX_NUM_VPU_CORE        1
#define MAX_NUM_INSTANCE        32

#define WAVE521_CODE            0x5210
#define WAVE521C_CODE           0x521c
#define WAVE521C_DUAL_CODE      0x521d
#define WAVE511_CODE            0x5110
#define PRODUCT_CODE_W_SERIES(x) ((x) == WAVE521_CODE || (x) == WAVE521C_CODE || (x) == WAVE521C_DUAL_CODE || (x) == WAVE511_CODE)

#define W5_VCPU_CUR_PC          0x0004
#define W5_VPU_FIO_CTRL_ADDR    0x0020
#define W5_VPU_FIO_DATA         0x0024
#define W5_VPU_VINT_REASON_CLR  0x0034
#define W5_VPU_VINT_CLEAR       0x003C
#define W5_VPU_VPU_INT_STS      0x0044
#define W5_VPU_VINT_REASON      0x004C
#define W5_PRODUCT_NUMBER       0x1044

#define CODEC3_REG_BASE_PHYS    0x1F345200
#define CODEC3_REG_BASE_VIRT    0xFD345200
#define CODEC3_SRAM_BASE        0x26800
#define CODEC3_SRAM_SIZE        0x1D000

#define CODEC3_CODE_SIZE        0x80000
#define CODEC3_VDEC_TASK_SIZE   0x48000
#define CODEC3_TEMP_SIZE        0x1D000
#define CODEC3_RESERVE_SIZE     0x2000
#define CODEC3_DEVSHM_SIZE      0x1000
#define CODEC3_RAMLOG_SIZE      0x2000

#define CODEC3_SYSTEM_ENDIAN    CODEC3_128BIT_LITTLE_ENDIAN

#define VPU_ALIGN16(x)          (((x) + 0x0f) & ~0x0f)
#define VPU_ALIGN32(x)          (((x) + 0x1f) & ~0x1f)
#define VPU_ALIGN64(x)          (((x) + 0x3f) & ~0x3f)
#define VPU_ALIGN128(x)         (((x) + 0x7f) & ~0x7f)
#define VPU_ALIGN4096(x)        (((x) + 0xfff) & ~0xfff)

#define VDI_ERR(fmt, args...) \
    do { if (ven_log_filters[ven_log_tag].log_level >= 0) CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); } while (0)
#define VDI_WRN(fmt, args...) \
    do { if (ven_log_filters[ven_log_tag].log_level >= 1) CamOsPrintf("[ven-w][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); } while (0)
#define VDI_INFO(fmt, args...) \
    do { if (ven_log_filters[ven_log_tag].log_level >= 3) CamOsPrintf("[ven-i][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); } while (0)

#define CODEC3_MMA_FLUSH(dev, addr, size) \
    do { if ((dev)->VencMMACB.Flush) (dev)->VencMMACB.Flush((void *)(addr), (size)); else if ((dev)->VdecMMACB.Flush) (dev)->VdecMMACB.Flush((void *)(addr), (size)); else CamOsMemFlush((void *)(addr), (size)); } while (0)

#define CODEC3_GET_TIME_MS(t) \
    do { CamOsTimespec_t tv; CamOsGetMonotonicTime(&tv); (t) = (uint64)tv.nSec * 1000 + tv.nNanoSec / 1000000; } while (0)

int _codec3_memset(codec3_info_t *codec3_device, void *virt_addr, unsigned int size);
inline int codec3_miu_channel_buffer(uchar *pMmaHeapName, MMACodecType eCodecType);
int codec3_lock(long unsigned int coreIdx);
inline void codec3_unlock(long unsigned int coreIdx);
int codec3_disp_lock(long unsigned int coreIdx);
void codec3_disp_unlock(long unsigned int coreIdx);
int codec3_probe(long unsigned int coreIdx);
inline int codec3_init(long unsigned int coreIdx);
int codec3_release(long unsigned int coreIdx);
inline codec3_info_t *codec3_get_device_info(long unsigned int coreIdx);
int _codec3_allocate_MMA_alloc(void *pmhalHandle, vpuBuffer_t *pDevBuf, uchar *pMmaHeapName, char *name, uint8 bNeedVmap, MMACodecType eCodecType);
void _codec3_allocate_MMA_free(void *pmhalHandle, vpuBuffer_t *pDevBuf, MMACodecType eCodecType, uchar *pMmaHeapName);
void codec3_free_common_memory(codec3_info_t *codec3_device);
int codec3_allocate_common_memory(long unsigned int core_idx);
inline vpu_instance_pool_t *codec3_get_instance_pool(long unsigned int coreIdx);
int codec3_open_instance(long unsigned int coreIdx, long unsigned int instIdx);
int codec3_close_instance(long unsigned int coreIdx, long unsigned int instIdx);
int codec3_get_instance_num(long unsigned int coreIdx);
int codec3_hw_reset(long unsigned int coreIdx);
inline void codec3_write_register(long unsigned int coreIdx, unsigned int addr, unsigned int data);
inline unsigned int codec3_read_register(long unsigned int coreIdx, unsigned int addr);
unsigned int codec3_fio_read_register(long unsigned int coreIdx, unsigned int addr);
void codec3_fio_write_register(long unsigned int coreIdx, unsigned int addr, unsigned int data);
int codec3_write_memory(long unsigned int coreIdx, vpuBuffer_t vpuBuffer, unsigned char *data, int len, int endian);
int codec3_read_memory(long unsigned int coreIdx, vpuBuffer_t vpuBuffer, unsigned char *data, int len, int endian);
int codec3_allocate_dma_memory(void *pmhalHandle, long unsigned int coreIdx, vpuBuffer_t *vb, char *bufname, MMACodecType eCodecType, uint8 bNeedVmap);
void codec3_free_dma_memory(void *pmhalHandle, long unsigned int coreIdx, vpuBuffer_t *vb, MMACodecType eCodecType);
int codec3_set_sram_memory(long unsigned int coreIdx, vpuBuffer_t *vb);
int codec3_get_sram_memory(long unsigned int coreIdx, vpuBuffer_t *vb);
int codec3_wait_bus_busy(long unsigned int coreIdx, int timeout, unsigned int gdi_busy_flag);
int codec3_wait_vpu_busy(long unsigned int coreIdx, int timeout, unsigned int addr_bit_busy_flag);
int codec3_wait_vcpu_bus_busy(long unsigned int coreIdx, int timeout, unsigned int addr_bit_busy_flag);
int codec3_wait_interrupt(long unsigned int core_idx, unsigned int instIdx, int timeout);
int codec3_get_system_endian(long unsigned int coreIdx);
inline int codec3_convert_endian(long unsigned int coreIdx, unsigned int endian);
void byte_swap(unsigned char *data, int len);
void word_swap(unsigned char *data, int len);
void dword_swap(unsigned char *data, int len);
void lword_swap(unsigned char *data, int len);
static inline int swap_endian(long unsigned int coreIdx, unsigned char *data, int len, int endian);
int32 codec3_get_vlc_cinfo_total_size(void);
inline int32 codec3_get_vlc_size(uint32 width, uint32 height);
inline int32 codec3_get_cinfo_size(uint32 width, uint32 height);
int32 _UpdateMaxResAndSramSize(codec3_info_t *pcodec3_device, uint8 bVdecModule);
inline uint32 _CalculateMaxVencSramSize(uint32 width, int skip_vlc_en);
inline uint32 _CalculateMaxVdecSramSize(uint32 width);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_VDI;

static codec3_info_t s_codec3_info[MAX_NUM_VPU_CORE];

static vpu_instance_pool_t s_vip;

int _codec3_memset(codec3_info_t *codec3_device, void *virt_addr, unsigned int size)
{
    memset(virt_addr, 0, size);
    if (codec3_device->VencMMACB.Flush)
        codec3_device->VencMMACB.Flush(virt_addr, size);
    else if (codec3_device->VdecMMACB.Flush)
        codec3_device->VdecMMACB.Flush(virt_addr, size);

    return 0;
}

inline int codec3_miu_channel_buffer(uchar *pMmaHeapName, MMACodecType eCodecType)
{
    if (pMmaHeapName != NULL && eCodecType != MMA_CODEC_TYPE_COMMON)
        return 1;

    return 0;
}

int codec3_lock(long unsigned int coreIdx)
{
    codec3_info_t *codec3_device;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return -1;

    CamOsSpinLockIrqSave(&codec3_device->vpu_spin_lock);

    return 0;
}

inline void codec3_unlock(long unsigned int coreIdx)
{
    codec3_info_t *codec3_device;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return;

    CamOsSpinUnlockIrqRestore(&codec3_device->vpu_spin_lock);
}

int codec3_disp_lock(long unsigned int coreIdx)
{
    codec3_info_t *codec3_device;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return -1;

    CamOsMutexLock(&codec3_device->vpu_disp_mutex);

    return 0;
}

void codec3_disp_unlock(long unsigned int coreIdx)
{
    codec3_info_t *codec3_device;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return;

    CamOsMutexUnlock(&codec3_device->vpu_disp_mutex);
}

int codec3_probe(long unsigned int coreIdx)
{
    int ret;

    ret = codec3_init(coreIdx);
    codec3_release(coreIdx);

    return ret;
}

inline int codec3_init(long unsigned int coreIdx)
{
    codec3_info_t *codec3_device;
    int i;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return 0;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd != -1 && codec3_device->vpu_fd != 0x00 && !codec3_device->bVencDevReset)
    {
        codec3_device->task_num++;
        return 0;
    }

    codec3_device->vpu_fd = 1;

    if (!codec3_get_instance_pool(coreIdx))
    {
        VDI_ERR("[codec3_device] fail to create shared info for saving context \n");
        goto ERR_VDI_INIT;
    }

    if (!codec3_device->pInstPool->instance_pool_inited)
    {
        int *pInstance;

        CamOsSpinInit(&codec3_device->vpu_spin_lock);
        CamOsMutexInit(&codec3_device->vpu_disp_mutex);

        for (i = 0; i < MAX_NUM_INSTANCE; i++)
        {
            pInstance = (int *)codec3_device->pInstPool->codecInstPool[i];
            pInstance[1] = i;
            pInstance[0] = 0;
        }
        codec3_device->pInstPool->instance_pool_inited = 1;
    }

    codec3_device->vpu_sram_memory.size = CODEC3_SRAM_SIZE;
    codec3_device->vpu_sram_memory.phys_addr = CODEC3_SRAM_BASE;

    codec3_device->dev_buf_register.phys_addr = CODEC3_REG_BASE_PHYS;
    memset(&codec3_device->ramlog_vdb, 0x00, sizeof(vpuBuffer_t));
    codec3_device->dev_buf_register.virt_addr = CODEC3_REG_BASE_VIRT;
    if (codec3_allocate_common_memory(coreIdx) < 0)
    {
        VDI_ERR("[codec3_device] fail to get vpu common buffer from driver\n");
        goto ERR_VDI_INIT;
    }

    codec3_device->product_code = WAVE521_CODE;

    if (codec3_read_register(coreIdx, W5_VCPU_CUR_PC) == 0)
    {
        for (i = 0x100; i < 0x200; i += 4)
            codec3_write_register(coreIdx, i, 0x00);
    }

    codec3_device->bVencDevReset = 0;
    codec3_device->bDoResetHandShake = 1;
    codec3_device->coreIdx = coreIdx;
    codec3_device->task_num++;

    VDI_INFO("[codec3_device] success to init driver \n");

    return 0;

ERR_VDI_INIT:
    codec3_release(coreIdx);
    return -1;
}

int codec3_release(long unsigned int coreIdx)
{
    codec3_info_t *codec3_device;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return 0;

    if (codec3_lock(coreIdx) < 0)
    {
        VDI_ERR("[codec3_device] fail to handle lock function\n");
        return -1;
    }

    if (codec3_device->task_num > 1)
    {
        codec3_device->task_num--;
        codec3_unlock(coreIdx);
        return 0;
    }

    memset(&codec3_device->dev_buf_register, 0x00, sizeof(vpuBuffer_t));

    if (codec3_device->vpu_sram_memory.size)
    {
        memset(&codec3_device->vpu_sram_memory, 0x00, sizeof(vpuBuffer_t));
    }

    codec3_unlock(coreIdx);

    codec3_free_common_memory(codec3_device);
    codec3_device->task_num--;
    if (!codec3_device->bVencDevReset)
    {
        EncMMACB VencMMACBTemp = codec3_device->VencMMACB;
        EncMMACB VdecMMACBTemp = codec3_device->VdecMMACB;

        codec3_device->vpu_fd = -1;
        CamOsMutexDestroy(&codec3_device->vpu_disp_mutex);

        memset(codec3_device, 0x00, sizeof(codec3_info_t));
        codec3_device->VencMMACB = VencMMACBTemp;
        codec3_device->VdecMMACB = VdecMMACBTemp;
    }
    else
    {
        memset(&codec3_device->pInstPool->vpu_common_buffer, 0x00, sizeof(vpuBuffer_t));
    }

    return 0;
}

inline codec3_info_t *codec3_get_device_info(long unsigned int coreIdx)
{
    if (coreIdx >= MAX_NUM_VPU_CORE)
        return NULL;

    return &s_codec3_info[coreIdx];
}

int _codec3_allocate_MMA_alloc(void *pmhalHandle, vpuBuffer_t *pDevBuf, uchar *pMmaHeapName, char *name, uint8 bNeedVmap, MMACodecType eCodecType)
{
    uint64 phy_addr;
    int32 ret;
    EncMMACB *pMMACB;
    codec3_info_t *pcodec3_device = codec3_get_device_info(0);

    if (eCodecType == MMA_CODEC_TYPE_DECODE)
        pMMACB = &pcodec3_device->VdecMMACB;
    else if (eCodecType == MMA_CODEC_TYPE_ENCODE)
        pMMACB = &pcodec3_device->VencMMACB;
    else if (eCodecType == MMA_CODEC_TYPE_COMMON)
        pMMACB = pcodec3_device->VencMMACB.Alloc ? &pcodec3_device->VencMMACB : &pcodec3_device->VdecMMACB;
    else
    {
        VDI_ERR("invalid mma codec type, no MMACB to use\n");
        return -1;
    }

    if (pDevBuf->size & 0xFFF)
    {
        VDI_WRN("%s Cma Allocate Size(0x%x) is not 4k Align \n", name, pDevBuf->size);
    }

    if (codec3_miu_channel_buffer(pMmaHeapName, eCodecType))
    {
        MhalVcodecAttr *pVcodecAttr = GetMhalVcodecAttr();
        CamOsMutexLock(&pVcodecAttr->VcodecNodeMutex);
        if (pVcodecAttr->u32VcodecMiuProtectChn >= pVcodecAttr->u32VencMaxMiuProtectChn + pVcodecAttr->u32VdecMaxMiuProtectChn)
        {
            pDevBuf->phys_addr = 0xFFFFFFFF;
            CamOsMutexUnlock(&pVcodecAttr->VcodecNodeMutex);
            return -1;
        }
    }

    ret = pMMACB->Alloc(pmhalHandle, pMmaHeapName, (uchar *)name, pDevBuf->size, &phy_addr);

    if (codec3_miu_channel_buffer(pMmaHeapName, eCodecType))
    {
        MhalVcodecAttr *pVcodecAttr = GetMhalVcodecAttr();
        if (ret == 0)
        {
            pVcodecAttr->u32VcodecMiuProtectChn++;
        }
        CamOsMutexUnlock(&pVcodecAttr->VcodecNodeMutex);
    }

    if (ret != 0)
    {
        pDevBuf->phys_addr = 0xFFFFFFFF;
        VDI_ERR("alloc cma fail %s %d Name:%s size:0x%x\n", __FUNCTION__, 368, name, pDevBuf->size);
        return -1;
    }

    pDevBuf->phys_addr = (long unsigned int)phy_addr;
    if (bNeedVmap)
    {
        pDevBuf->virt_addr = (long unsigned int)pMMACB->Map(phy_addr, pDevBuf->size, 0);
        if (!pDevBuf->virt_addr)
        {
            pMMACB->Free(pmhalHandle, phy_addr);
            pDevBuf->phys_addr = 0xFFFFFFFF;
            VDI_ERR("cma map fail %s %d Name:%s size:0x%x\n", __FUNCTION__, 380, name, pDevBuf->size);
            return -1;
        }
        memset((void *)pDevBuf->virt_addr, 0, pDevBuf->size);
        CODEC3_MMA_FLUSH(pcodec3_device, pDevBuf->virt_addr, pDevBuf->size);
    }
    else
    {
        pDevBuf->virt_addr = 0;
    }

    return ret;
}

void _codec3_allocate_MMA_free(void *pmhalHandle, vpuBuffer_t *pDevBuf, MMACodecType eCodecType, uchar *pMmaHeapName)
{
    EncMMACB *pMMACB;
    codec3_info_t *pcodec3_device = codec3_get_device_info(0);

    if (eCodecType == MMA_CODEC_TYPE_DECODE)
        pMMACB = &pcodec3_device->VdecMMACB;
    else if (eCodecType == MMA_CODEC_TYPE_ENCODE)
        pMMACB = &pcodec3_device->VencMMACB;
    else if (eCodecType == MMA_CODEC_TYPE_COMMON)
        pMMACB = pcodec3_device->VencMMACB.Alloc ? &pcodec3_device->VencMMACB : &pcodec3_device->VdecMMACB;
    else
    {
        VDI_ERR("invalid mma codec type, no MMACB to use\n");
        return;
    }

    if (pDevBuf->virt_addr)
    {
        pMMACB->Unmap((void *)pDevBuf->virt_addr);
    }

    if (pDevBuf->phys_addr == 0 || pDevBuf->phys_addr == 0xFFFFFFFF)
    {
        VDI_ERR("pDevBuf->phys_addr invalid\n");
    }

    if (codec3_miu_channel_buffer(pMmaHeapName, eCodecType))
    {
        MhalVcodecAttr *pVcodecAttr = GetMhalVcodecAttr();
        CamOsMutexLock(&pVcodecAttr->VcodecNodeMutex);
    }

    pMMACB->Free(pmhalHandle, pDevBuf->phys_addr);

    if (codec3_miu_channel_buffer(pMmaHeapName, eCodecType))
    {
        MhalVcodecAttr *pVcodecAttr = GetMhalVcodecAttr();
        pVcodecAttr->u32VcodecMiuProtectChn--;
        CamOsMutexUnlock(&pVcodecAttr->VcodecNodeMutex);
    }

    memset(pDevBuf, 0x00, sizeof(vpuBuffer_t));
}

void codec3_free_common_memory(codec3_info_t *codec3_device)
{
    if (codec3_device->vpu_common_memory.size)
    {
        _codec3_allocate_MMA_free(NULL, &codec3_device->vpu_common_memory, MMA_CODEC_TYPE_COMMON, NULL);
    }

    if (codec3_device->vpu_miu_protected_common_memory.size)
    {
        _codec3_allocate_MMA_free(NULL, &codec3_device->vpu_miu_protected_common_memory, MMA_CODEC_TYPE_COMMON, NULL);
    }

    if (codec3_device->vpu_vlc_cinfo_memory.size)
    {
        _codec3_allocate_MMA_free(NULL, &codec3_device->vpu_vlc_cinfo_memory, MMA_CODEC_TYPE_COMMON, NULL);
    }

    memset(&codec3_device->vpu_code_memory, 0x00, sizeof(vpuBuffer_t));
    memset(&codec3_device->vdec_task_memory, 0x00, sizeof(vpuBuffer_t));
    memset(&codec3_device->vpu_temp_memory, 0x00, sizeof(vpuBuffer_t));
    memset(&codec3_device->vpu_vlc_cinfo_memory, 0x00, sizeof(vpuBuffer_t));
    memset(&codec3_device->reserve_vdb, 0x00, sizeof(vpuBuffer_t));
    memset(&codec3_device->devshm_vdb, 0x00, sizeof(vpuBuffer_t));
    memset(&codec3_device->ramlog_vdb, 0x00, sizeof(vpuBuffer_t));
}

int codec3_allocate_common_memory(long unsigned int core_idx)
{
    codec3_info_t *codec3_device;
    uint offset;
    unsigned int u32MiscBufferSize, u32DevBufferSize;
    long unsigned int phys_addr_base, virt_addr_base;

    if (core_idx >= MAX_NUM_VPU_CORE)
        return -1;

    codec3_device = &s_codec3_info[core_idx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return -1;

    if (codec3_device->pInstPool->vpu_common_buffer.size == 0)
    {
        memset(&codec3_device->vpu_code_memory, 0x00, sizeof(vpuBuffer_t));
        memset(&codec3_device->vpu_miu_protected_common_memory, 0x00, sizeof(vpuBuffer_t));
        memset(&codec3_device->vpu_common_memory, 0x00, sizeof(vpuBuffer_t));
        memset(&codec3_device->vpu_vlc_cinfo_memory, 0x00, sizeof(vpuBuffer_t));

        codec3_device->vpu_code_memory.size = CODEC3_CODE_SIZE;
        codec3_device->vdec_task_memory.size = CODEC3_VDEC_TASK_SIZE;
        codec3_device->vpu_vlc_cinfo_memory.size = codec3_get_vlc_cinfo_total_size();
        codec3_device->vpu_temp_memory.size = CODEC3_TEMP_SIZE;
        codec3_device->reserve_vdb.size = CODEC3_RESERVE_SIZE;
        codec3_device->devshm_vdb.size = CODEC3_DEVSHM_SIZE;
        codec3_device->ramlog_vdb.size = CODEC3_RAMLOG_SIZE;

        u32MiscBufferSize = codec3_device->reserve_vdb.size + codec3_device->devshm_vdb.size + codec3_device->ramlog_vdb.size;
        u32DevBufferSize = codec3_device->vpu_code_memory.size + codec3_device->vdec_task_memory.size + codec3_device->vpu_temp_memory.size + u32MiscBufferSize;

        if (codec3_device->vpu_vlc_cinfo_memory.size
            && _codec3_allocate_MMA_alloc(NULL, &codec3_device->vpu_vlc_cinfo_memory, NULL, "ven_tmp", 0, MMA_CODEC_TYPE_COMMON))
        {
            VDI_ERR("%s:%d fail to allocate vlc buffer\n", __FUNCTION__, 511);
            memset(&codec3_device->vpu_vlc_cinfo_memory, 0x00, sizeof(vpuBuffer_t));
            return -1;
        }

        codec3_device->vpu_miu_protected_common_memory.size = u32DevBufferSize;
        if (GetMhalVcodecAttr()->bMiuProtectHeapValid
            && !_codec3_allocate_MMA_alloc(NULL, &codec3_device->vpu_miu_protected_common_memory, GetMhalVcodecAttr()->u8MMAHeapName, "vcodec_dev", 1, MMA_CODEC_TYPE_COMMON))
        {
            codec3_device->pInstPool->vpu_common_buffer = codec3_device->vpu_miu_protected_common_memory;
            phys_addr_base = codec3_device->vpu_miu_protected_common_memory.phys_addr;
            virt_addr_base = codec3_device->vpu_miu_protected_common_memory.virt_addr;
        }
        else
        {
            VDI_INFO("%s:%d _codec3_allocate_MiuProtectMMA_alloc return erorr.\n", __FUNCTION__, 523);
            memset(&codec3_device->vpu_miu_protected_common_memory, 0x00, sizeof(vpuBuffer_t));

            codec3_device->vpu_common_memory.size = u32DevBufferSize;
            if (_codec3_allocate_MMA_alloc(NULL, &codec3_device->vpu_common_memory, NULL, "vcodec_dev", 1, MMA_CODEC_TYPE_COMMON))
            {
                memset(&codec3_device->vpu_common_memory, 0x00, sizeof(vpuBuffer_t));
                return -1;
            }
            codec3_device->pInstPool->vpu_common_buffer = codec3_device->vpu_common_memory;
            phys_addr_base = codec3_device->vpu_common_memory.phys_addr;
            virt_addr_base = codec3_device->vpu_common_memory.virt_addr;
        }

        codec3_device->vpu_code_memory.phys_addr = phys_addr_base;
        codec3_device->vpu_code_memory.virt_addr = virt_addr_base;

        offset = codec3_device->vpu_code_memory.size;
        codec3_device->vdec_task_memory.phys_addr = phys_addr_base + offset;
        codec3_device->vdec_task_memory.virt_addr = virt_addr_base + offset;

        offset += codec3_device->vdec_task_memory.size;
        codec3_device->vpu_temp_memory.phys_addr = phys_addr_base + offset;
        codec3_device->vpu_temp_memory.virt_addr = virt_addr_base + offset;

        offset += codec3_device->vpu_temp_memory.size;
        codec3_device->reserve_vdb.phys_addr = phys_addr_base + offset;
        codec3_device->reserve_vdb.virt_addr = virt_addr_base + offset;

        offset += codec3_device->reserve_vdb.size;
        codec3_device->devshm_vdb.phys_addr = phys_addr_base + offset;
        codec3_device->devshm_vdb.virt_addr = virt_addr_base + offset;

        offset += codec3_device->devshm_vdb.size;
        codec3_device->ramlog_vdb.phys_addr = phys_addr_base + offset;
        codec3_device->ramlog_vdb.virt_addr = virt_addr_base + offset;
    }

    VDI_INFO("[codec3_device] codec3_get_common_memory physaddr=0x%lx, size=%d, virtaddr=0x%lx\n",
             codec3_device->vpu_common_memory.phys_addr, codec3_device->vpu_common_memory.size, codec3_device->vpu_common_memory.virt_addr);

    return 0;
}

inline vpu_instance_pool_t *codec3_get_instance_pool(long unsigned int coreIdx)
{
    codec3_info_t *codec3_device;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return NULL;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return NULL;

    if (!codec3_device->pInstPool)
    {
        codec3_device->pInstPool = &s_vip;
        memset(codec3_device->pInstPool, 0x00, sizeof(vpu_instance_pool_t));
    }

    return codec3_device->pInstPool;
}

int codec3_open_instance(long unsigned int coreIdx, long unsigned int instIdx)
{
    codec3_info_t *codec3_device;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return -1;

    codec3_device->pInstPool->vpu_instance_num++;

    return 0;
}

int codec3_close_instance(long unsigned int coreIdx, long unsigned int instIdx)
{
    codec3_info_t *codec3_device;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return -1;

    codec3_device->pInstPool->vpu_instance_num--;

    return 0;
}

int codec3_get_instance_num(long unsigned int coreIdx)
{
    codec3_info_t *codec3_device;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return -1;

    return codec3_device->pInstPool->vpu_instance_num;
}

int codec3_hw_reset(long unsigned int coreIdx)
{
    codec3_info_t *codec3_device;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return -1;

    return 0;
}

inline void codec3_write_register(long unsigned int coreIdx, unsigned int addr, unsigned int data)
{
    codec3_info_t *codec3_device;
    long unsigned int *reg_addr;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return;

    reg_addr = (long unsigned int *)(addr + (long unsigned int)codec3_device->dev_buf_register.virt_addr);
    *(volatile long unsigned int *)reg_addr = data;
}

inline unsigned int codec3_read_register(long unsigned int coreIdx, unsigned int addr)
{
    codec3_info_t *codec3_device;
    long unsigned int *reg_addr;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return (unsigned int)-1;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return (unsigned int)-1;

    if (addr == W5_PRODUCT_NUMBER)
        return WAVE521_CODE;

    reg_addr = (long unsigned int *)(addr + (long unsigned int)codec3_device->dev_buf_register.virt_addr);
    return *(volatile long unsigned int *)reg_addr;
}

unsigned int codec3_fio_read_register(long unsigned int coreIdx, unsigned int addr)
{
    unsigned int ctrl;
    unsigned int count;
    unsigned int data = 0xffffffff;

    ctrl = (addr & 0xffff);
    ctrl |= (0 << 16);
    codec3_write_register(coreIdx, W5_VPU_FIO_CTRL_ADDR, ctrl);
    count = 10000;
    while (count--)
    {
        ctrl = codec3_read_register(coreIdx, W5_VPU_FIO_CTRL_ADDR);
        if (ctrl & 0x80000000)
        {
            data = codec3_read_register(coreIdx, W5_VPU_FIO_DATA);
            break;
        }
    }

    return data;
}

void codec3_fio_write_register(long unsigned int coreIdx, unsigned int addr, unsigned int data)
{
    unsigned int ctrl;
    unsigned int count;

    codec3_write_register(coreIdx, W5_VPU_FIO_DATA, data);
    ctrl = (addr & 0xffff);
    ctrl |= (1 << 16);
    codec3_write_register(coreIdx, W5_VPU_FIO_CTRL_ADDR, ctrl);

    count = 10000;
    while (count--)
    {
        ctrl = codec3_read_register(coreIdx, W5_VPU_FIO_CTRL_ADDR);
        if (ctrl & 0x80000000)
            break;
    }
}

int codec3_write_memory(long unsigned int coreIdx, vpuBuffer_t vpuBuffer, unsigned char *data, int len, int endian)
{
    codec3_info_t *codec3_device;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return -1;

    swap_endian(coreIdx, data, len, endian);
    memcpy((void *)vpuBuffer.virt_addr, data, len);
    CODEC3_MMA_FLUSH(codec3_device, vpuBuffer.virt_addr, len);

    return len;
}

int codec3_read_memory(long unsigned int coreIdx, vpuBuffer_t vpuBuffer, unsigned char *data, int len, int endian)
{
    codec3_info_t *codec3_device;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return -1;

    memcpy(data, (void *)vpuBuffer.virt_addr, len);
    swap_endian(coreIdx, data, len, endian);

    return len;
}

int codec3_allocate_dma_memory(void *pmhalHandle, long unsigned int coreIdx, vpuBuffer_t *vb, char *bufname, MMACodecType eCodecType, uint8 bNeedVmap)
{
    codec3_info_t *codec3_device;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return -1;

    if (_codec3_allocate_MMA_alloc(pmhalHandle, vb, NULL, bufname, bNeedVmap, eCodecType) != 0)
        return -1;

    return 0;
}

void codec3_free_dma_memory(void *pmhalHandle, long unsigned int coreIdx, vpuBuffer_t *vb, MMACodecType eCodecType)
{
    codec3_info_t *codec3_device;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return;

    codec3_device = &s_codec3_info[coreIdx];

    if (!vb || codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return;

    if (vb->size == 0)
        return;

    _codec3_allocate_MMA_free(pmhalHandle, vb, eCodecType, NULL);
}

int codec3_set_sram_memory(long unsigned int coreIdx, vpuBuffer_t *vb)
{
    codec3_info_t *codec3_device;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    codec3_device = &s_codec3_info[coreIdx];

    if (!vb)
        return -1;

    codec3_device->vpu_sram_memory.phys_addr = vb->phys_addr;
    codec3_device->vpu_sram_memory.size = vb->size;
    return 0;
}

int codec3_get_sram_memory(long unsigned int coreIdx, vpuBuffer_t *vb)
{
    codec3_info_t *codec3_device;

    if (coreIdx >= MAX_NUM_VPU_CORE)
    {
        VDI_ERR("[codec3_device] error core idx\n");
        return -1;
    }

    codec3_device = &s_codec3_info[coreIdx];

    if (!vb)
    {
        VDI_ERR("[codec3_device] error codec3_device or vb addr\n");
        return -1;
    }

    if (!codec3_device->vpu_sram_memory.size)
    {
        VDI_ERR("[codec3_device] vpu sram memory not exit.\n");
        return -1;
    }

    vb->phys_addr = codec3_device->vpu_sram_memory.phys_addr;
    vb->size = codec3_device->vpu_sram_memory.size;

    return 0;
}

int codec3_wait_bus_busy(long unsigned int coreIdx, int timeout, unsigned int gdi_busy_flag)
{
    uint64 elapse, cur;
    codec3_info_t *codec3_device;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return -1;

    CODEC3_GET_TIME_MS(elapse);

    while (1)
    {
        if (PRODUCT_CODE_W_SERIES(codec3_device->product_code))
        {
            if (codec3_fio_read_register(coreIdx, gdi_busy_flag) == 0x3f)
                break;
        }
        else
        {
            if (codec3_fio_read_register(coreIdx, gdi_busy_flag) == 0x738)
                break;
        }

        if (timeout > 0)
        {
            CODEC3_GET_TIME_MS(cur);
            if ((cur - elapse) > timeout)
                return -1;
        }
    }

    return 0;
}

int codec3_wait_vpu_busy(long unsigned int coreIdx, int timeout, unsigned int addr_bit_busy_flag)
{
    uint64 elapse, cur;
    codec3_info_t *codec3_device;
    int normalReg = 1;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return -1;

    CODEC3_GET_TIME_MS(elapse);

    if (addr_bit_busy_flag & 0x8000)
    {
        normalReg = 0;
    }

    while (1)
    {
        if (normalReg == 1)
        {
            if (codec3_read_register(coreIdx, addr_bit_busy_flag) == 0)
                break;
        }
        else
        {
            if (codec3_fio_read_register(coreIdx, addr_bit_busy_flag) == 0)
                break;
        }

        if (timeout > 0)
        {
            CODEC3_GET_TIME_MS(cur);
            if ((cur - elapse) > timeout)
            {
                uint32 idx;

                for (idx = 0; idx < 5; idx++)
                {
                    VDI_ERR("[codec3_device] codec3_wait_vpu_busy timeout, PC=0x%x\n", codec3_read_register(coreIdx, W5_VCPU_CUR_PC));
                    CamOsMsDelay(1);
                }
                return -1;
            }
        }
    }

    return 0;
}

int codec3_wait_vcpu_bus_busy(long unsigned int coreIdx, int timeout, unsigned int addr_bit_busy_flag)
{
    uint64 elapse, cur;
    codec3_info_t *codec3_device;
    int normalReg = 1;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return -1;

    CODEC3_GET_TIME_MS(elapse);

    if (addr_bit_busy_flag & 0x8000)
    {
        normalReg = 0;
    }

    while (1)
    {
        if (normalReg == 1)
        {
            if (codec3_read_register(coreIdx, addr_bit_busy_flag) == 0x40)
                break;
        }
        else
        {
            if (codec3_fio_read_register(coreIdx, addr_bit_busy_flag) == 0x40)
                break;
        }

        if (timeout > 0)
        {
            CODEC3_GET_TIME_MS(cur);
            if ((cur - elapse) > timeout)
                return -1;
        }
    }

    return 0;
}

int codec3_wait_interrupt(long unsigned int core_idx, unsigned int instIdx, int timeout)
{
    uint64 elapse, cur;
    codec3_info_t *codec3_device;
    int intr_reason = -1;
    int int_sts_reg;
    int int_reason_reg;

    codec3_device = &s_codec3_info[core_idx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return -1;

    CODEC3_GET_TIME_MS(elapse);

    int_sts_reg = W5_VPU_VPU_INT_STS;
    int_reason_reg = W5_VPU_VINT_REASON;

    while (1)
    {
        if (codec3_read_register(core_idx, int_sts_reg))
        {
            if ((intr_reason = codec3_read_register(core_idx, int_reason_reg)))
            {
                codec3_write_register(core_idx, W5_VPU_VINT_REASON_CLR, intr_reason);
                codec3_write_register(core_idx, W5_VPU_VINT_CLEAR, 1);
                break;
            }
        }

        if (timeout > 0)
        {
            CODEC3_GET_TIME_MS(cur);
            if ((cur - elapse) > timeout)
            {
                intr_reason = -1;
                break;
            }
        }
    }

    return intr_reason;
}

int codec3_get_system_endian(long unsigned int coreIdx)
{
    codec3_info_t *codec3_device;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return -1;

    return CODEC3_SYSTEM_ENDIAN;
}

inline int codec3_convert_endian(long unsigned int coreIdx, unsigned int endian)
{
    switch (endian)
    {
        case CODEC3_LITTLE_ENDIAN:       endian = 0x00; break;
        case CODEC3_BIG_ENDIAN:          endian = 0x0f; break;
        case CODEC3_32BIT_LITTLE_ENDIAN: endian = 0x04; break;
        case CODEC3_32BIT_BIG_ENDIAN:    endian = 0x03; break;
    }

    return (endian & 0x0f);
}

void byte_swap(unsigned char *data, int len)
{
    unsigned char temp;
    int32 i;

    for (i = 0; i < len; i += 2)
    {
        temp = data[i];
        data[i] = data[i + 1];
        data[i + 1] = temp;
    }
}

void word_swap(unsigned char *data, int len)
{
    unsigned short temp;
    unsigned short *ptr = (unsigned short *)data;
    int32 i, size = len / 2;

    for (i = 0; i < size; i += 2)
    {
        temp = ptr[i];
        ptr[i] = ptr[i + 1];
        ptr[i + 1] = temp;
    }
}

void dword_swap(unsigned char *data, int len)
{
    uint32 temp;
    uint32 *ptr = (uint32 *)data;
    int32 i, size = len / 4;

    for (i = 0; i < size; i += 2)
    {
        temp = ptr[i];
        ptr[i] = ptr[i + 1];
        ptr[i + 1] = temp;
    }
}

void lword_swap(unsigned char *data, int len)
{
    uint64 temp;
    uint64 *ptr = (uint64 *)data;
    int32 i, size = len / 8;

    for (i = 0; i < size; i += 2)
    {
        temp = ptr[i];
        ptr[i] = ptr[i + 1];
        ptr[i + 1] = temp;
    }
}

static inline int swap_endian(long unsigned int coreIdx, unsigned char *data, int len, int endian)
{
    codec3_info_t *codec3_device;
    int changes;
    int sys_endian;
    uint32 byteChange, wordChange, dwordChange, lwordChange;

    codec3_device = &s_codec3_info[coreIdx];

    sys_endian = CODEC3_SYSTEM_ENDIAN;

    endian = codec3_convert_endian(coreIdx, endian);
    sys_endian = codec3_convert_endian(coreIdx, sys_endian);
    if (endian == sys_endian)
        return 0;

    changes = endian ^ sys_endian;
    byteChange = changes & 0x01;
    wordChange = ((changes & 0x02) == 0x02);
    dwordChange = ((changes & 0x04) == 0x04);
    lwordChange = ((changes & 0x08) == 0x08);

    if (byteChange)
        byte_swap(data, len);
    if (wordChange)
        word_swap(data, len);
    if (dwordChange)
        dword_swap(data, len);
    if (lwordChange)
        lword_swap(data, len);

    return 1;
}

int32 codec3_get_vlc_cinfo_total_size(void)
{
    uint buf_size = 0;
    codec3_info_t *pcodec3_device = codec3_get_device_info(0);

    if (!pcodec3_device->VencHwRingBlockOpt.skip_vlc_en)
    {
        if (pcodec3_device->VencHwRingBlockOpt.vlc_ring_en)
            buf_size = 0x80000;
        else
            buf_size = codec3_get_vlc_size(pcodec3_device->VencMaxSupportRes.Width, pcodec3_device->VencMaxSupportRes.Height) * 2;

        if (pcodec3_device->VencHwRingBlockOpt.cinfo_ring_en)
            buf_size += 0x10000;
        else
            buf_size += codec3_get_cinfo_size(pcodec3_device->VencMaxSupportRes.Width, pcodec3_device->VencMaxSupportRes.Height) * 2;
    }

    return buf_size;
}

inline int32 codec3_get_vlc_size(uint32 width, uint32 height)
{
    codec3_info_t *pcodec3_device = codec3_get_device_info(0);

    if (!pcodec3_device->VencHwRingBlockOpt.skip_vlc_en)
    {
        if (width * height < 2048 * 1088)
        {
            width = 2048;
            height = 1088;
        }
        return VPU_ALIGN4096(((width * height * 3) / 8) * 3 / 2);
    }

    return 0;
}

inline int32 codec3_get_cinfo_size(uint32 width, uint32 height)
{
    codec3_info_t *pcodec3_device = codec3_get_device_info(0);
    const uint u32MinCinfoWidth = 1280;
    const uint u32MinCinfoHeight = 720;

    if (!pcodec3_device->VencHwRingBlockOpt.skip_vlc_en)
    {
        if (width * height < u32MinCinfoWidth * u32MinCinfoHeight)
        {
            width = u32MinCinfoWidth;
            height = u32MinCinfoHeight;
        }
        return VPU_ALIGN4096((width / 16 + ((width % 16) ? 1 : 0)) * (height / 16 + ((height % 16) ? 1 : 0)) * 8);
    }

    return 0;
}

int32 _UpdateMaxResAndSramSize(codec3_info_t *pcodec3_device, uint8 bVdecModule)
{
    if (!pcodec3_device->VencMaxSupportRes.Width || !pcodec3_device->VencMaxSupportRes.Height)
    {
        pcodec3_device->VencMaxSupportRes.Width = 4096;
        pcodec3_device->VencMaxSupportRes.Height = 2176;
    }
    if (!pcodec3_device->VdecMaxSupportRes.Width || !pcodec3_device->VdecMaxSupportRes.Height)
    {
        pcodec3_device->VdecMaxSupportRes.Width = 4096;
        pcodec3_device->VdecMaxSupportRes.Height = 4096;
    }

    pcodec3_device->u32VencMaxSramSize =
        _CalculateMaxVencSramSize((pcodec3_device->VencMaxSupportRes.Width > 4096) ? pcodec3_device->VencMaxSupportRes.Width : 4096, 1);
    pcodec3_device->u32VdecMaxSramSize = 0x13000;

    return 0;
}

inline uint32 _CalculateMaxVencSramSize(uint32 width, int skip_vlc_en)
{
    uint32 u32MaxVencSramSizeAvc, u32MaxVencSramSizeHevc;

    u32MaxVencSramSizeAvc = ((width + 63) / 64) * 384 + VPU_ALIGN16(width) * 7 + (skip_vlc_en ? 0x10000 : 0);
    u32MaxVencSramSizeHevc = (((width + 63) / 64) * 36 + VPU_ALIGN32(width)) * 8 + (skip_vlc_en ? 0x10000 : 0);

    return (u32MaxVencSramSizeAvc > u32MaxVencSramSizeHevc) ? u32MaxVencSramSizeAvc : u32MaxVencSramSizeHevc;
}

inline uint32 _CalculateMaxVdecSramSize(uint32 width)
{
    uint32 u32MaxSramSize;

    u32MaxSramSize = VPU_ALIGN16(width) + (VPU_ALIGN64(width) + VPU_ALIGN32(width) * 2 + VPU_ALIGN128(width * 10) / 8) * 2;

    return u32MaxSramSize * 2;
}
