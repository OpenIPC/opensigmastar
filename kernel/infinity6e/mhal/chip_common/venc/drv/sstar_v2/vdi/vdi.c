#include <linux/io.h>
#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/i6e/common/inc/mhve_def.h"
#include "vdi.h"
#include "../vpuapi/vpuapi.h"
#include "../../../hal/i6e/fwVPU_if.h"

#define MAX_NUM_VPU_CORE        1
#define MAX_NUM_INSTANCE        16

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
#define CODEC3_REG_BASE_PAGE    0x1F345000
#define CODEC3_REG_BASE_OFFSET  0x200
#define CODEC3_SRAM_BASE        0x1E000
#define CODEC3_SRAM_SIZE        0x10000

#define CODEC3_CODE_SIZE        0x80000
#define CODEC3_TEMP_SIZE        0x10000
#define CODEC3_RESERVE_SIZE     0x4000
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

#define VDI_DBG(fmt, args...) \
    do { if (ven_log_filters[ven_log_tag].log_level >= 4) CamOsPrintf("[ven-d][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); } while (0)

#define CODEC3_MMA_FLUSH(addr, size)                    \
    do                                                  \
    {                                                   \
        if (g_VencMMACB.Flush)                          \
            g_VencMMACB.Flush((void *)(addr), (size));  \
        else                                            \
            CamOsMemFlush((void *)(addr), (size));      \
    } while (0)

#define CODEC3_GET_TIME_MS(t) \
    do { CamOsTimespec_t tv; CamOsGetMonotonicTime(&tv); (t) = (uint64)tv.nSec * 1000 + tv.nNanoSec / 1000000; } while (0)

int codec3_lock(long unsigned int coreIdx);
void codec3_unlock(long unsigned int coreIdx);
int codec3_disp_lock(long unsigned int coreIdx);
void codec3_disp_unlock(long unsigned int coreIdx);
int vmem_lock_init(long unsigned int coreIdx);
int vmem_lock(long unsigned int coreIdx);
void vmem_unlock(long unsigned int coreIdx);
int vmem_lock_deinit(long unsigned int coreIdx);
int codec3_probe(long unsigned int coreIdx);
int codec3_init(long unsigned int coreIdx);
int codec3_set_bit_firmware_to_pm(long unsigned int coreIdx, const short unsigned int *code);
int codec3_release(long unsigned int coreIdx);
int codec3_get_common_memory(long unsigned int coreIdx, vpuBuffer_t *vb);
codec3_info_t *codec3_get_device_info(long unsigned int coreIdx);
int codec3_get_code_memory_miu_protect(long unsigned int coreIdx, vpuBuffer_t *vb);
long unsigned int _codec3_map_phys_addr_to_cpu_base(long unsigned int phys_addr);
int _codec3_allocate_MMA_alloc(void *pmhalHandle, vpudrv_buffer_t *pDevBuf, uchar *pMmaHeapName, char *name, bool bNeedVmap);
void _codec3_allocate_MMA_free(void *pmhalHandle, vpudrv_buffer_t *pDevBuf);
void codec3_free_common_memory(vpuBuffer_t *pDevBuf);
int codec3_allocate_common_memory(long unsigned int core_idx);
vpu_instance_pool_t *codec3_get_instance_pool(long unsigned int coreIdx);
int codec3_open_instance(long unsigned int coreIdx, long unsigned int instIdx);
int codec3_close_instance(long unsigned int coreIdx, long unsigned int instIdx);
int codec3_get_instance_num(long unsigned int coreIdx);
int codec3_hw_reset(long unsigned int coreIdx);
void codec3_write_register(long unsigned int coreIdx, unsigned int addr, unsigned int data);
unsigned int codec3_read_register(long unsigned int coreIdx, unsigned int addr);
unsigned int codec3_fio_read_register(long unsigned int coreIdx, unsigned int addr);
void codec3_fio_write_register(long unsigned int coreIdx, unsigned int addr, unsigned int data);
int codec3_clear_memory(long unsigned int coreIdx, vpudrv_buffer_t vpuBuffer, int len, int endian, int bVmapped);
int codec3_write_memory(long unsigned int coreIdx, vpudrv_buffer_t vpuBuffer, unsigned char *data, int len, int endian);
int codec3_read_memory(long unsigned int coreIdx, vpudrv_buffer_t vpuBuffer, unsigned char *data, int len, int endian);
int codec3_allocate_dma_memory(void *pmhalHandle, long unsigned int coreIdx, vpuBuffer_t *vb, char *bufname, u8 u8NeedVmap);
int codec3_attach_dma_memory(long unsigned int coreIdx, vpuBuffer_t *vb);
int codec3_dettach_dma_memory(long unsigned int coreIdx, vpuBuffer_t *vb);
void codec3_free_dma_memory(void *pmhalHandle, long unsigned int coreIdx, vpuBuffer_t *vb);
int codec3_set_sram_memory(long unsigned int coreIdx, vpuBuffer_t *vb);
int codec3_get_sram_memory(long unsigned int coreIdx, vpuBuffer_t *vb);
int codec3_set_clock_gate(long unsigned int coreIdx, int enable);
int codec3_get_clock_gate(long unsigned int coreIdx);
int codec3_wait_bus_busy(long unsigned int coreIdx, int timeout, unsigned int gdi_busy_flag);
int codec3_wait_vpu_busy(long unsigned int coreIdx, int timeout, unsigned int addr_bit_busy_flag);
int codec3_wait_vcpu_bus_busy(long unsigned int coreIdx, int timeout, unsigned int addr_bit_busy_flag);
int codec3_wait_interrupt(long unsigned int core_idx, unsigned int instIdx, int timeout);
int codec3_get_system_endian(long unsigned int coreIdx);
int codec3_convert_endian(long unsigned int coreIdx, unsigned int endian);
void byte_swap(unsigned char *data, int len);
void word_swap(unsigned char *data, int len);
void dword_swap(unsigned char *data, int len);
void lword_swap(unsigned char *data, int len);
static int swap_endian(long unsigned int coreIdx, unsigned char *data, int len, int endian);
int32 codec3_get_vlc_cinfo_total_size(void);
int32 codec3_get_vlc_size(uint32 width, uint32 height);
int32 codec3_get_cinfo_size(uint32 width, uint32 height);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_VDI;

extern EncMMACB g_VencMMACB;
extern EncResolution g_VencMaxSupportRes;
extern EncRingBlockOption g_VencHwRingBlockOpt;
extern vpuBuffer_t g_ramlog_vdb;
extern vpuBuffer_t g_devshm_vdb;
extern uint8 u8VencDevReset;

extern void create_ramlog(void);

static codec3_info_t s_codec3_info[MAX_NUM_VPU_CORE];

static vpu_instance_pool_t s_vip;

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

void codec3_unlock(long unsigned int coreIdx)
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
    int iVar1;

    if ((coreIdx == 0) && (1 < s_codec3_info[0].vpu_fd + 1U))
    {
        CamOsMutexUnlock(&s_codec3_info[0].vpu_disp_mutex);
        iVar1 = 0;
    }
    else
    {
        iVar1 = -1;
    }
    return iVar1;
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

int vmem_lock_init(long unsigned int coreIdx)
{
    return 0;
}

int vmem_lock(long unsigned int coreIdx)
{
    return 0;
}

void vmem_unlock(long unsigned int coreIdx)
{

}

int vmem_lock_deinit(long unsigned int coreIdx)
{
    return 0;
}

int codec3_probe(long unsigned int coreIdx)
{
    int ret;

    ret = codec3_init(coreIdx);
    codec3_release(coreIdx);

    return ret;
}

int codec3_init(long unsigned int coreIdx)
{
    codec3_info_t *codec3_device;
    int i;

    if (coreIdx < MAX_NUM_VPU_CORE)
    {
        codec3_device = &s_codec3_info[coreIdx];
        if (codec3_device->vpu_fd != -1 && codec3_device->vpu_fd != 0x00 && !u8VencDevReset)
        {
            codec3_device->task_num++;
            return 0;
        }
        codec3_device->vpu_fd = 1;
        if (!codec3_get_instance_pool(coreIdx))
        {
            VDI_ERR("[codec3_device] fail to create shared info for saving context \n");
            codec3_release(coreIdx);
            return -1;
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
        if (codec3_allocate_common_memory(coreIdx) < 0)
        {
            VDI_ERR("[codec3_device] fail to get vpu common buffer from driver\n");
            codec3_release(coreIdx);
            return -1;
        }
        codec3_device->vpu_sram_memory.size = CODEC3_SRAM_SIZE;
        codec3_device->vpu_sram_memory.phys_addr = CODEC3_SRAM_BASE;
        codec3_device->dev_buf_register.phys_addr = CODEC3_REG_BASE_PHYS;
        codec3_device->dev_buf_register.virt_addr = (unsigned long)ioremap(CODEC3_REG_BASE_PAGE, 0x1000);
        if (codec3_device->dev_buf_register.virt_addr)
            codec3_device->dev_buf_register.virt_addr += CODEC3_REG_BASE_OFFSET;
        codec3_device->dev_buf_register.size = 0x1000;
        codec3_set_clock_gate(coreIdx, 1);
        codec3_device->product_code = WAVE521_CODE;
        if (codec3_read_register(coreIdx, W5_VCPU_CUR_PC) == 0)
        {
            for (i = 0x100; i < 0x200; i += 4)
                codec3_write_register(coreIdx, i, 0x00);
        }
        codec3_set_clock_gate(coreIdx, 0);
        codec3_device->coreIdx = coreIdx;
        codec3_device->task_num++;
        VDI_INFO("[codec3_device] success to init driver \n");
        create_ramlog();
        return 0;
    }
    return 0;
}

int codec3_set_bit_firmware_to_pm(long unsigned int coreIdx, const short unsigned int *code)
{
    return 0;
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

    if (codec3_device->dev_buf_register.virt_addr)
        iounmap((void *)(codec3_device->dev_buf_register.virt_addr - CODEC3_REG_BASE_OFFSET));
    memset(&codec3_device->dev_buf_register, 0x00, sizeof(vpudrv_buffer_t));

    if (codec3_device->vpu_sram_memory.size)
        memset(&codec3_device->vpu_sram_memory, 0x00, sizeof(vpuBuffer_t));

    codec3_unlock(coreIdx);

    if (codec3_device->vpu_common_memory.size)
    {
        codec3_free_common_memory(&codec3_device->vpu_common_memory);
        memset(&codec3_device->vpu_common_memory, 0x00, sizeof(vpuBuffer_t));
    }

    codec3_device->task_num--;

    if (!u8VencDevReset)
    {
        codec3_device->vpu_fd = -1;
        CamOsMutexDestroy(&codec3_device->vpu_disp_mutex);
        memset(codec3_device, 0x00, sizeof(codec3_info_t));
    }
    else
    {
        memset(&codec3_device->pInstPool->vpu_common_buffer, 0x00, sizeof(vpuBuffer_t));
    }

    return 0;
}

int codec3_get_common_memory(long unsigned int coreIdx, vpuBuffer_t *vb)
{
    codec3_info_t *vdi = &s_codec3_info[0];

    if (coreIdx != 0 || vdi->vpu_fd == -1 || vdi->vpu_fd == 0)
        return -1;
    *vb = vdi->vpu_common_memory;
    return 0;
}

codec3_info_t *codec3_get_device_info(long unsigned int coreIdx)
{
    if (coreIdx >= MAX_NUM_VPU_CORE)
        return NULL;

    return &s_codec3_info[coreIdx];
}

int codec3_get_code_memory_miu_protect(long unsigned int coreIdx, vpuBuffer_t *vb)
{
    codec3_info_t *vdi = &s_codec3_info[0];

    if (coreIdx != 0 || !vdi->bMiuProtectHeapValid || !vdi->bMiuProtectBufFlag)
        return -1;
    *vb = vdi->vpu_code_memory;
    return 0;
}

long unsigned int _codec3_map_phys_addr_to_cpu_base(long unsigned int phys_addr)
{
    return phys_addr + 0x20000000;
}

int _codec3_allocate_MMA_alloc(void *pmhalHandle, vpudrv_buffer_t *pDevBuf, uchar *pMmaHeapName, char *name, bool bNeedVmap)
{
    uint64 u64Phys;

    if (g_VencMMACB.Alloc(pmhalHandle, pMmaHeapName, name ? (uchar *)name : (uchar *)"venc_dma", pDevBuf->size, &u64Phys))
    {
        pDevBuf->phys_addr = 0xFFFFFFFF;
        VDI_ERR("alloc cma fail %s %d Name:%s size:0x%x\n", __FUNCTION__, 458, name ? name : "venc_dma", pDevBuf->size);
        return -1;
    }
    pDevBuf->phys_addr = (unsigned long)u64Phys;
    if (bNeedVmap)
    {
        pDevBuf->virt_addr = (unsigned long)g_VencMMACB.Map(u64Phys, pDevBuf->size, 0);
        if (!pDevBuf->virt_addr)
        {
            g_VencMMACB.Free(pmhalHandle, u64Phys);
            pDevBuf->phys_addr = 0xFFFFFFFF;
            VDI_ERR("cma map fail %s %d Name:%s size:0x%x\n", __FUNCTION__, 470, name ? name : "venc_dma", pDevBuf->size);
            return -1;
        }
        memset((void *)pDevBuf->virt_addr, 0, pDevBuf->size);
        CODEC3_MMA_FLUSH(pDevBuf->virt_addr, pDevBuf->size);
    }
    else
        pDevBuf->virt_addr = 0;
    VDI_INFO("alloc name:%s :pa:0x%lx va:0x%lx size:0x%x m:%d\n", name, pDevBuf->phys_addr, pDevBuf->virt_addr, pDevBuf->size, bNeedVmap);
    pDevBuf->base = pDevBuf->phys_addr + 0x20000000;
    return 0;
}

void _codec3_allocate_MMA_free(void *pmhalHandle, vpudrv_buffer_t *pDevBuf)
{
    VDI_INFO("free :pa:0x%lx va:0x%lx size:0x%x\n", pDevBuf->phys_addr, pDevBuf->virt_addr, pDevBuf->size);
    if (pDevBuf->virt_addr)
        g_VencMMACB.Unmap((void *)pDevBuf->virt_addr);
    pDevBuf->virt_addr = 0;
    if (pDevBuf->phys_addr == 0xFFFFFFFF)
        VDI_ERR("_codec3_allocate_MMA_free pDevBuf->phys_addr invalid\n");
    g_VencMMACB.Free(pmhalHandle, (uint64)pDevBuf->phys_addr);
    pDevBuf->phys_addr = 0xFFFFFFFF;
}

void codec3_free_common_memory(vpuBuffer_t *pDevBuf)
{
    _codec3_allocate_MMA_free(NULL,pDevBuf);
    if ((s_codec3_info[0].bMiuProtectHeapValid != false) && (s_codec3_info[0].bMiuProtectBufFlag != false))
    {
        _codec3_allocate_MMA_free(NULL,&s_codec3_info[0].vpu_code_memory);
    }
    if (s_codec3_info[0].stVpuVlcCinfoMemory.size != 0)
    {
        _codec3_allocate_MMA_free(NULL,&s_codec3_info[0].stVpuVlcCinfoMemory);
    }
    memset(&s_codec3_info[0].vpu_code_memory,0,0x10);
    memset(&s_codec3_info[0].stVpuVlcCinfoMemory,0,0x10);
}

int codec3_allocate_common_memory(long unsigned int core_idx)
{
    codec3_info_t *codec3_device;
    vpudrv_buffer_t dev_buf;
    int offset;

    if (core_idx >= MAX_NUM_VPU_CORE)
        return -1;
    codec3_device = &s_codec3_info[core_idx];
    if (codec3_device->vpu_fd != -1 && codec3_device->vpu_fd != 0x00)
    {
        if (codec3_device->pInstPool->vpu_common_buffer.size == 0)
        {
            memset(&codec3_device->vpu_code_memory, 0x00, sizeof(vpuBuffer_t));
            memset(&codec3_device->stVpuVlcCinfoMemory, 0x00, sizeof(vpuBuffer_t));
            codec3_device->vpu_code_memory.size = CODEC3_CODE_SIZE;
            if (codec3_device->bMiuProtectHeapValid && _codec3_allocate_MMA_alloc(NULL, &codec3_device->vpu_code_memory, codec3_device->pu8MMAHeapName, "venc_dev_bin", true) == 0)
            {
                codec3_device->bMiuProtectBufFlag = true;
                dev_buf.size = CODEC3_TEMP_SIZE + CODEC3_RESERVE_SIZE;
            }
            else
            {
                VDI_DBG("%s:%d _codec3_allocate_MiuProtectMMA_alloc return erorr.\n", __FUNCTION__, 542);
                memset(&codec3_device->vpu_code_memory, 0x00, sizeof(vpuBuffer_t));
                codec3_device->vpu_code_memory.phys_addr = 0xFFFFFFFF;
                codec3_device->bMiuProtectBufFlag = false;
                dev_buf.size = CODEC3_CODE_SIZE + CODEC3_TEMP_SIZE + CODEC3_RESERVE_SIZE;
            }
            if (_codec3_allocate_MMA_alloc(NULL, &dev_buf, NULL, "venc_dev", true))
                return -1;
            codec3_device->pInstPool->vpu_common_buffer = dev_buf;
            if (codec3_device->bMiuProtectBufFlag)
            {
                codec3_device->vpu_temp_memory.phys_addr = dev_buf.phys_addr;
                codec3_device->vpu_temp_memory.base = dev_buf.base;
                codec3_device->vpu_temp_memory.virt_addr = dev_buf.virt_addr;
                codec3_device->vpu_temp_memory.size = CODEC3_TEMP_SIZE;
            }
            else
            {
                codec3_device->vpu_code_memory.phys_addr = dev_buf.phys_addr;
                codec3_device->vpu_code_memory.base = dev_buf.base;
                codec3_device->vpu_code_memory.virt_addr = dev_buf.virt_addr;
                codec3_device->vpu_code_memory.size = CODEC3_CODE_SIZE;
                codec3_device->vpu_temp_memory.phys_addr = dev_buf.phys_addr + CODEC3_CODE_SIZE;
                codec3_device->vpu_temp_memory.base = dev_buf.base + CODEC3_CODE_SIZE;
                codec3_device->vpu_temp_memory.virt_addr = dev_buf.virt_addr + CODEC3_CODE_SIZE;
                codec3_device->vpu_temp_memory.size = CODEC3_TEMP_SIZE;
            }
            codec3_device->stVpuVlcCinfoMemory.size = codec3_get_vlc_cinfo_total_size();
            if (codec3_device->stVpuVlcCinfoMemory.size && _codec3_allocate_MMA_alloc(NULL, &codec3_device->stVpuVlcCinfoMemory, NULL, "venc_tmp", false))
            {
                VDI_ERR("%s:%d fail to allocate vlc buffer\n", __FUNCTION__, 592);
                memset(&codec3_device->stVpuVlcCinfoMemory, 0x00, sizeof(vpuBuffer_t));
                return -1;
            }
            offset = dev_buf.size - CODEC3_RAMLOG_SIZE;
            g_ramlog_vdb.phys_addr = codec3_device->pInstPool->vpu_common_buffer.phys_addr + offset;
            g_ramlog_vdb.base = codec3_device->pInstPool->vpu_common_buffer.base + offset;
            g_ramlog_vdb.virt_addr = codec3_device->pInstPool->vpu_common_buffer.virt_addr + offset;
            g_ramlog_vdb.size = CODEC3_RAMLOG_SIZE;
            offset -= CODEC3_DEVSHM_SIZE;
            g_devshm_vdb.phys_addr = codec3_device->pInstPool->vpu_common_buffer.phys_addr + offset;
            g_devshm_vdb.base = codec3_device->pInstPool->vpu_common_buffer.base + offset;
            g_devshm_vdb.virt_addr = codec3_device->pInstPool->vpu_common_buffer.virt_addr + offset;
            g_devshm_vdb.size = CODEC3_DEVSHM_SIZE;
            offset = dev_buf.size - CODEC3_RESERVE_SIZE;
            memset((void *)(codec3_device->pInstPool->vpu_common_buffer.virt_addr + offset), 0, CODEC3_RESERVE_SIZE);
            g_VencMMACB.Flush((void *)(codec3_device->pInstPool->vpu_common_buffer.virt_addr + offset), CODEC3_RESERVE_SIZE);
            memcpy(&codec3_device->vpu_common_memory, &codec3_device->pInstPool->vpu_common_buffer, sizeof(vpudrv_buffer_t));
        }
        VDI_INFO("[codec3_device] codec3_get_common_memory physaddr=0x%lx, size=%d, virtaddr=0x%lx\n", codec3_device->vpu_common_memory.phys_addr, codec3_device->vpu_common_memory.size, codec3_device->vpu_common_memory.virt_addr);
        return 0;
    }
    return -1;
}

vpu_instance_pool_t *codec3_get_instance_pool(long unsigned int coreIdx)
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

void codec3_write_register(long unsigned int coreIdx, unsigned int addr, unsigned int data)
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

unsigned int codec3_read_register(long unsigned int coreIdx, unsigned int addr)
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

int codec3_clear_memory(long unsigned int coreIdx, vpudrv_buffer_t vpuBuffer, int len, int endian, int bVmapped)
{
    unsigned long p0;

    p0 = vpuBuffer.virt_addr;
    if ((coreIdx == 0) && (1 < s_codec3_info[0].vpu_fd + 1U))
    {
        if (2 < ven_log_filters[0x10].log_level)
        {
            CamOsPrintf("[ven-i][%s] codec3_clear_memory:pa:0x%lx va:0x%lx size:0x%x m:%d\n", ven_log_filters[0x10].tag_str,vpuBuffer.phys_addr,p0,len,bVmapped);
        }
        if (bVmapped != 0)
        {
            memset((void *)p0,0,len);
            (*g_VencMMACB.Flush)((void *)p0,len);
        }
    }
    else
    {
        len = -1;
    }
    return len;
}

int codec3_write_memory(long unsigned int coreIdx, vpudrv_buffer_t vpuBuffer, unsigned char *data, int len, int endian)
{
    codec3_info_t *codec3_device;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return -1;

    swap_endian(coreIdx, data, len, endian);
    memcpy((void *)vpuBuffer.virt_addr, data, len);
    CODEC3_MMA_FLUSH(vpuBuffer.virt_addr, len);

    return len;
}

int codec3_read_memory(long unsigned int coreIdx, vpudrv_buffer_t vpuBuffer, unsigned char *data, int len, int endian)
{
    if (coreIdx >= MAX_NUM_VPU_CORE)
        return -1;
    if ((&s_codec3_info[coreIdx])->vpu_fd == -1 || (&s_codec3_info[coreIdx])->vpu_fd == 0x00)
        return -1;
    memcpy(data, (void *)vpuBuffer.virt_addr, len);
    swap_endian(coreIdx, data, len, endian);
    return len;
}

int codec3_allocate_dma_memory(void *pmhalHandle, long unsigned int coreIdx, vpuBuffer_t *vb, char *bufname, u8 u8NeedVmap)
{
    int iVar1;
    vpudrv_buffer_t dev_buf;

    memset(&dev_buf,0,0x10);
    if ((coreIdx == 0) && (1 < s_codec3_info[0].vpu_fd + 1U))
    {
        dev_buf.size = vb->size;
        iVar1 = _codec3_allocate_MMA_alloc(pmhalHandle,&dev_buf,NULL,bufname,u8NeedVmap != 0) ;
        if (iVar1 == 0)
        {
            vb->phys_addr = dev_buf.phys_addr;
            vb->base = dev_buf.base;
            vb->virt_addr = dev_buf.virt_addr;
            return 0;
        }
    }
    return -1;
}

int codec3_attach_dma_memory(long unsigned int coreIdx, vpuBuffer_t *vb)
{
    return 0;
}

int codec3_dettach_dma_memory(long unsigned int coreIdx, vpuBuffer_t *vb)
{
    return 0;
}

void codec3_free_dma_memory(void *pmhalHandle, long unsigned int coreIdx, vpuBuffer_t *vb)
{
    vpudrv_buffer_t dev_buf;

    dev_buf.size = vb->size;
    dev_buf.phys_addr = vb->phys_addr;
    dev_buf.base = vb->base;
    dev_buf.virt_addr = vb->virt_addr;
    if ((((coreIdx == 0) && (vb != NULL)) && (1 < s_codec3_info[0].vpu_fd + 1U)) && (dev_buf.size != 0))
    {
        _codec3_allocate_MMA_free(pmhalHandle,&dev_buf);
        memset(vb,0,0x10);
        return;
    }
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

int codec3_set_clock_gate(long unsigned int coreIdx, int enable)
{
    int iVar1;

    if ((coreIdx == 0) && (1 < s_codec3_info[0].vpu_fd + 1U))
    {
        iVar1 = 0;
        if ((((s_codec3_info[0].product_code != 0x5120) && ((s_codec3_info[0].product_code & 0xffffffefU) != 0x5200)) && (s_codec3_info[0].product_code != 0x5250)) && ((s_codec3_info[0].product_code != 0x521c && ((s_codec3_info[0].product_code & 0xffffffbfU) != 0x5110))))
        {
            s_codec3_info[0].clock_state = enable;
        }
    }
    else
    {
        iVar1 = -1;
    }
    return iVar1;
}

int codec3_get_clock_gate(long unsigned int coreIdx)
{
    if ((coreIdx == 0) && (1 < s_codec3_info[0].vpu_fd + 1U))
    {
        return s_codec3_info[0].clock_state;
    }
    return -1;
}

int codec3_wait_bus_busy(long unsigned int coreIdx, int timeout, unsigned int gdi_busy_flag)
{
    codec3_info_t *codec3_device;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return -1;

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
    codec3_info_t *codec3_device;
    int normalReg = 1;

    codec3_device = &s_codec3_info[coreIdx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return -1;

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
    }

    return 0;
}

int codec3_wait_interrupt(long unsigned int core_idx, unsigned int instIdx, int timeout)
{
    codec3_info_t *codec3_device;
    int intr_reason = -1;
    int int_sts_reg;
    int int_reason_reg;

    codec3_device = &s_codec3_info[core_idx];

    if (codec3_device->vpu_fd == -1 || codec3_device->vpu_fd == 0x00)
        return -1;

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
    }

    return intr_reason;
}

int codec3_get_system_endian(long unsigned int coreIdx)
{
    int iVar1;

    if (s_codec3_info[coreIdx].vpu_fd + 1U < 2)
    {
        iVar1 = -1;
    }
    else
    {
        iVar1 = 0x10;
    }
    return iVar1;
}

int codec3_convert_endian(long unsigned int coreIdx, unsigned int endian)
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

static int swap_endian(long unsigned int coreIdx, unsigned char *data, int len, int endian)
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
    int32 iVar1;
    EncRingBlockOption *pEVar2;
    int iVar3;

    pEVar2 = &g_VencHwRingBlockOpt;
    if (g_VencHwRingBlockOpt.vlc_ring_en == 0)
    {
        iVar1 = codec3_get_vlc_size(g_VencMaxSupportRes.Width,g_VencMaxSupportRes.Height);
        iVar3 = iVar1 << 1;
    }
    else
        iVar3 = 0x80000;
    if (pEVar2->cinfo_ring_en != 0)
        return iVar3 + 0x10000;
    iVar1 = codec3_get_cinfo_size(g_VencMaxSupportRes.Width,g_VencMaxSupportRes.Height);
    return iVar3 + iVar1 * 2;
}

int32 codec3_get_vlc_size(uint32 width, uint32 height)
{
    if (height * width < 0x220000)
    {
        width = 0x800;
        height = 0x440;
    }
    return ((width * height * 3 >> 3) * 3 >> 1) + 0xfff & 0xfffff000;
}

int32 codec3_get_cinfo_size(uint32 width, uint32 height)
{
    return ((u32)((width & 0xf) != 0) + (width >> 4)) * ((u32)((height & 0xf) != 0) + (height >> 4)) * 8 + 0xfff & 0xfffff000;
}
