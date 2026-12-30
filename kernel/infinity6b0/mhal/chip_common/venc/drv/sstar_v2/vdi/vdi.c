#include <linux/io.h>
#include "cam_os_wrapper.h"
#include "../../../hal/i6b0/common/inc/mhve_def.h"
#include "vdi.h"
#include "../vpuapi/vpuapi.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/i6b0/fwVPU_if.h"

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
#define CODEC3_SRAM_BASE        0x15000
#define CODEC3_SRAM_SIZE        0xB000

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
inline long unsigned int _codec3_map_phys_addr_to_cpu_base(long unsigned int phys_addr);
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
int codec3_clear_memory(long unsigned int coreIdx, unsigned int addr, int len, int endian, int bVmapped);
int codec3_write_memory(long unsigned int coreIdx, unsigned int addr, unsigned char *data, int len, int endian);
int codec3_read_memory(long unsigned int coreIdx, unsigned int addr, unsigned char *data, int len, int endian);
int codec3_allocate_dma_memory(void *pmhalHandle, long unsigned int coreIdx, vpuBuffer_t *vb, char *bufname);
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

static codec3_info_t s_codec3_info[1];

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
    int iVar1;

    iVar1 = codec3_init(coreIdx);
    codec3_release(coreIdx);
    return iVar1;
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
    memset(codec3_device->vpu_buffer_pool, 0x00, sizeof(codec3_device->vpu_buffer_pool));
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
    int iVar1;
    unsigned long uVar2;
    u32 uVar3;
    codec3_info_t *p0;
    codec3_info_t *pcVar4;
    u32 uVar5;
    uint32 uVar6;

    p0 = s_codec3_info + coreIdx;
    if ((p0 != NULL) && (1 < s_codec3_info[coreIdx].vpu_fd + 1U))
    {
        iVar1 = codec3_lock(coreIdx);
        if (iVar1 < 0)
        {
            if (-1 < ven_log_filters[0x10].log_level)
            {
                CamOsPrintf("[ven-e][%s] [codec3_device] fail to handle lock function\n", ven_log_filters[0x10].tag_str);
            }
            return -1;
        }
        if (s_codec3_info[coreIdx].task_num < 2)
        {
            uVar2 = s_codec3_info[coreIdx].dev_buf_register.virt_addr;
            if (uVar2 != 0)
            {
                iounmap((void *)(uVar2 - 0x200));
            }
            __memzero(&s_codec3_info[coreIdx].dev_buf_register,0x10);
            if (s_codec3_info[coreIdx].vpu_sram_memory.size != 0)
            {
                __memzero(&s_codec3_info[coreIdx].vpu_sram_memory,0x10);
            }
            iVar1 = 0;
            pcVar4 = s_codec3_info + coreIdx;
            uVar3 = s_codec3_info[coreIdx].vpu_common_memory.phys_addr;
            do
            {
                uVar5 = pcVar4->vpu_buffer_pool[0].dev_buf.phys_addr;
                if ((uVar5 <= uVar3) && (uVar3 < pcVar4->vpu_buffer_pool[0].dev_buf.size + uVar5))
                {
                    s_codec3_info[coreIdx].vpu_buffer_pool[iVar1].inuse = 0;
                    s_codec3_info[coreIdx].vpu_buffer_pool_count = s_codec3_info[coreIdx].vpu_buffer_pool_count + -1;
                    uVar6 = s_codec3_info[coreIdx].vpu_buffer_pool[iVar1].dev_buf.size;
                    goto LAB_000638b8;
                }
                iVar1 = iVar1 + 1;
                pcVar4 = (codec3_info_t *)&pcVar4->dev_buf_register;
            } while (iVar1 != 0x424);
            uVar6 = 0;
LAB_000638b8:
            codec3_unlock(coreIdx);
            if (uVar6 != 0)
            {
                codec3_free_common_memory(&s_codec3_info[coreIdx].vpu_common_memory);
                __memzero(&s_codec3_info[coreIdx].vpu_common_memory,0x10);
            }
            s_codec3_info[coreIdx].task_num = s_codec3_info[coreIdx].task_num + -1;
            if (u8VencDevReset == 0)
            {
                s_codec3_info[coreIdx].vpu_fd = -1;
                CamOsMutexDestroy(&s_codec3_info[coreIdx].vpu_disp_mutex);
                uVar3 = 0x5388;
            }
            else
            {
                uVar3 = 0x10;
                p0 = (codec3_info_t *)&(s_codec3_info[coreIdx].pInstPool)->vpu_common_buffer;
            }
            __memzero(p0,uVar3);
        }
        else
        {
            s_codec3_info[coreIdx].task_num = s_codec3_info[coreIdx].task_num + -1;
            codec3_unlock(coreIdx);
        }
    }
    return 0;
}

int codec3_get_common_memory(long unsigned int coreIdx, vpuBuffer_t *vb)
{
    uint32 *puVar1;
    unsigned long uVar2;
    vpuBuffer_t *pvVar3;

    if ((coreIdx == 0) && (1 < s_codec3_info[0].vpu_fd + 1U))
    {
        pvVar3 = &s_codec3_info[0].vpu_common_memory;
        do
        {
            puVar1 = &pvVar3->size;
            uVar2 = pvVar3->phys_addr;
            pvVar3 = (vpuBuffer_t *)&pvVar3->base;
            vb->size = *puVar1;
            vb->phys_addr = uVar2;
            vb = (vpuBuffer_t *)&vb->base;
        } while (pvVar3 != &s_codec3_info[0].vpu_sram_memory);
        return 0;
    }
    return -1;
}

codec3_info_t *codec3_get_device_info(long unsigned int coreIdx)
{
    if (coreIdx >= MAX_NUM_VPU_CORE)
        return NULL;

    return &s_codec3_info[coreIdx];
}

int codec3_get_code_memory_miu_protect(long unsigned int coreIdx, vpuBuffer_t *vb)
{
    uint32 *puVar1;
    unsigned long uVar2;
    vpuBuffer_t *pvVar3;

    if (((coreIdx == 0) && (s_codec3_info[0].bMiuProtectHeapValid)) && (s_codec3_info[0].bMiuProtectBufFlag))
    {
        pvVar3 = &s_codec3_info[0].vpu_code_memory;
        do
        {
            puVar1 = &pvVar3->size;
            uVar2 = pvVar3->phys_addr;
            pvVar3 = (vpuBuffer_t *)&pvVar3->base;
            vb->size = *puVar1;
            vb->phys_addr = uVar2;
            vb = (vpuBuffer_t *)&vb->base;
        } while (pvVar3 != &s_codec3_info[0].vpu_temp_memory);
        return 0;
    }
    return -1;
}

inline long unsigned int _codec3_map_phys_addr_to_cpu_base(long unsigned int phys_addr)
{
    return phys_addr + 0x20000000;
}

int _codec3_allocate_MMA_alloc(void *pmhalHandle, vpudrv_buffer_t *pDevBuf, uchar *pMmaHeapName, char *name, bool bNeedVmap)
{
    int32 iVar1;
    int iVar2;
    char *a0;
    void *pvVar3;
    u8 *puVar4;
    uint32 a5;
    uint64 u64PhyAddr;

    puVar4 = (u8 *)name;
    if (name == NULL)
    {
        puVar4 = (u8 *)"venc_dma";
    }
    iVar1 = (*g_VencMMACB.Alloc)(pmhalHandle,pMmaHeapName,puVar4,pDevBuf->size,&u64PhyAddr);
    if (iVar1 == 0)
    {
        pDevBuf->phys_addr = u64PhyAddr;
        if (bNeedVmap)
        {
            pvVar3 = (*g_VencMMACB.Map)(u64PhyAddr,pDevBuf->size,0);
            pDevBuf->virt_addr = (unsigned long)pvVar3;
            if (pvVar3 == NULL)
            {
                (*g_VencMMACB.Free)(pmhalHandle,u64PhyAddr);
                pDevBuf->phys_addr = 0xffffffff;
                if (-1 < ven_log_filters[0x10].log_level)
                {
                    a0 = "[ven-e][%s] cma map fail %s %d Name:%s size:0x%x\n";
                    if (name == NULL)
                    {
                        name = "venc_dma";
                    }
                    a5 = pDevBuf->size;
                    iVar2 = 0x1e6;
                    goto override_prt_6373e_cac5c9e4;
                }
                goto LAB_000636d0;
            }
        }
        else
        {
            pDevBuf->virt_addr = 0;
        }
        iVar2 = 0;
        pDevBuf->base = pDevBuf->phys_addr + 0x20000000;
    }
    else
    {
        pDevBuf->phys_addr = 0xffffffff;
        if (-1 < ven_log_filters[0x10].log_level)
        {
            a0 = "[ven-e][%s] alloc cma fail %s %d Name:%s size:0x%x\n";
            if (name == NULL)
            {
                name = "venc_dma";
            }
            a5 = pDevBuf->size;
            iVar2 = 0x1da;
            override_prt_6373e_cac5c9e4: CamOsPrintf(a0,ven_log_filters[0x10].tag_str,__FUNCTION__,iVar2,name,a5);
        }
LAB_000636d0:
        iVar2 = -1;
    }
    return iVar2;
}

void _codec3_allocate_MMA_free(void *pmhalHandle, vpudrv_buffer_t *pDevBuf)
{
    if ((void *)pDevBuf->virt_addr != NULL)
    {
        (*g_VencMMACB.Unmap)((void *)pDevBuf->virt_addr);
    }
    pDevBuf->virt_addr = 0;
    if ((pDevBuf->phys_addr == 0xffffffff) && (-1 < ven_log_filters[0x10].log_level))
    {
        CamOsPrintf("[ven-e][%s] _codec3_allocate_MMA_free pDevBuf->phys_addr invalid\n", ven_log_filters[0x10].tag_str);
    }
    (*g_VencMMACB.Free)(pmhalHandle,(u64)pDevBuf->phys_addr);
    pDevBuf->phys_addr = 0xffffffff;
}

void codec3_free_common_memory(vpuBuffer_t *pDevBuf)
{
    _codec3_allocate_MMA_free(NULL,pDevBuf);
    if ((s_codec3_info[0].bMiuProtectHeapValid != false) && (s_codec3_info[0].bMiuProtectBufFlag != false))
    {
        _codec3_allocate_MMA_free(NULL,&s_codec3_info[0].vpu_code_memory);
        return;
    }
}

int codec3_allocate_common_memory(long unsigned int core_idx)
{
    vpu_instance_pool_t *pvVar1;
    uint32 uVar2;
    int iVar3;
    int32 iVar4;
    unsigned long uVar5;
    unsigned long uVar6;
    int32 *piVar7;
    vpuBuffer_t *pvVar8;
    unsigned long *puVar9;
    unsigned long uVar10;
    vpuBuffer_t *pvVar11;
    vpudrv_buffer_t dev_buf;

    if ((core_idx == 0) && (1 < s_codec3_info[0].vpu_fd + 1U))
    {
        if (((s_codec3_info[0].pInstPool)->vpu_common_buffer).size == 0)
        {
            __memzero(&s_codec3_info[0].vpu_code_memory,0x10);
            s_codec3_info[0].vpu_code_memory.size = 0x80000;
            if ((s_codec3_info[0].bMiuProtectHeapValid == false) || (iVar3 = _codec3_allocate_MMA_alloc (NULL,&s_codec3_info[0].vpu_code_memory, s_codec3_info[0].pu8MMAHeapName,"venc_dev_bin",true), iVar3 != 0))
            {
                if (2 < ven_log_filters[0x10].log_level)
                {
                    CamOsPrintf("[ven-i][%s] %s:%d _codec3_allocate_MiuProtectMMA_alloc return erorr.\n", ven_log_filters[0x10].tag_str,__FUNCTION__,0x221);
                }
                s_codec3_info[0].vpu_code_memory.base = 0;
                s_codec3_info[0].vpu_code_memory.phys_addr = 0xffffffff;
                s_codec3_info[0].vpu_code_memory.size = 0;
                s_codec3_info[0].vpu_code_memory.virt_addr = 0;
                s_codec3_info[0].bMiuProtectBufFlag = false;
            }
            else
            {
                s_codec3_info[0].bMiuProtectBufFlag = true;
            }
            if (s_codec3_info[0].bMiuProtectBufFlag == false)
            {
                iVar4 = codec3_get_vlc_cinfo_total_size();
                dev_buf.size = iVar4 + 0x94000;
            }
            else
            {
                iVar4 = codec3_get_vlc_cinfo_total_size();
                dev_buf.size = iVar4 + 0x14000;
            }
            iVar3 = _codec3_allocate_MMA_alloc(NULL,&dev_buf,NULL,"venc_dev",true);
            uVar5 = dev_buf.virt_addr;
            uVar2 = dev_buf.size;
            pvVar1 = s_codec3_info[0].pInstPool;
            if (iVar3 != 0) goto LAB_0006430a;
            ((s_codec3_info[0].pInstPool)->vpu_common_buffer).size = dev_buf.size;
            (pvVar1->vpu_common_buffer).phys_addr = dev_buf.phys_addr;
            (pvVar1->vpu_common_buffer).base = dev_buf.base;
            (pvVar1->vpu_common_buffer).virt_addr = dev_buf.virt_addr;
            if (s_codec3_info[0].bMiuProtectBufFlag == false)
            {
                s_codec3_info[0].vpu_code_memory.base = dev_buf.base;
                s_codec3_info[0].vpu_code_memory.phys_addr = dev_buf.phys_addr;
                s_codec3_info[0].vpu_code_memory.size = 0x80000;
                s_codec3_info[0].vpu_code_memory.virt_addr = dev_buf.virt_addr;
                s_codec3_info[0].vpu_temp_memory.base = dev_buf.base + 0x80000;
                s_codec3_info[0].vpu_temp_memory.phys_addr = dev_buf.phys_addr + 0x80000;
                iVar3 = codec3_get_vlc_cinfo_total_size();
                s_codec3_info[0].vpu_temp_memory.virt_addr = uVar5 + 0x80000;
            }
            else
            {
                s_codec3_info[0].vpu_temp_memory.base = dev_buf.base;
                s_codec3_info[0].vpu_temp_memory.phys_addr = dev_buf.phys_addr;
                iVar3 = codec3_get_vlc_cinfo_total_size();
                s_codec3_info[0].vpu_temp_memory.virt_addr = uVar5;
            }
            s_codec3_info[0].vpu_temp_memory.size = iVar3 + 0x10000;
            iVar3 = uVar2 - 0x2000;
            uVar10 = (pvVar1->vpu_common_buffer).phys_addr;
            g_ramlog_vdb.size = 0x2000;
            g_ramlog_vdb.phys_addr = iVar3 + uVar10;
            uVar6 = (pvVar1->vpu_common_buffer).base;
            g_ramlog_vdb.base = iVar3 + uVar6;
            uVar5 = (pvVar1->vpu_common_buffer).virt_addr;
            g_ramlog_vdb.virt_addr = iVar3 + uVar5;
            iVar3 = uVar2 - 0x3000;
            g_devshm_vdb.base = uVar6 + iVar3;
            g_devshm_vdb.phys_addr = uVar10 + iVar3;
            g_devshm_vdb.virt_addr = iVar3 + uVar5;
            g_devshm_vdb.size = 0x1000;
            __memzero((void *)(uVar5 + (uVar2 - 0x4000)),0x4000);
            pvVar11 = &s_codec3_info[0].vpu_common_memory;
            (*g_VencMMACB.Flush) ((void *)(((s_codec3_info[0].pInstPool)->vpu_common_buffer).virt_addr + (uVar2 - 0x4000)),0x4000);
            piVar7 = &(s_codec3_info[0].pInstPool)->vpu_instance_num;
            pvVar8 = &(s_codec3_info[0].pInstPool)->vpu_common_buffer;
            do
            {
                puVar9 = &pvVar8->base;
                uVar5 = pvVar8->phys_addr;
                pvVar11->size = pvVar8->size;
                pvVar11->phys_addr = uVar5;
                pvVar11 = (vpuBuffer_t *)&pvVar11->base;
                pvVar8 = (vpuBuffer_t *)puVar9;
            } while (puVar9 != (unsigned long *)piVar7);
        }
        iVar3 = 0;
        do
        {
            if (s_codec3_info[0].vpu_buffer_pool[iVar3].inuse == 0)
            {
                s_codec3_info[0].vpu_buffer_pool[iVar3].dev_buf.size = dev_buf.size;
                s_codec3_info[0].vpu_buffer_pool[iVar3].dev_buf.phys_addr = dev_buf.phys_addr;
                s_codec3_info[0].vpu_buffer_pool[iVar3].dev_buf.base = dev_buf.base;
                s_codec3_info[0].vpu_buffer_pool[iVar3].dev_buf.virt_addr = dev_buf.virt_addr;
                s_codec3_info[0].vpu_buffer_pool_count = s_codec3_info[0].vpu_buffer_pool_count + 1;
                s_codec3_info[0].vpu_buffer_pool[iVar3].inuse = 1;
                break;
            }
            iVar3 = iVar3 + 1;
        } while (iVar3 != 0x424);
        if (2 < ven_log_filters[0x10].log_level)
        {
            CamOsPrintf("[ven-i][%s] [codec3_device] codec3_get_common_memory physaddr=0x%lx, size=%d, virtaddr=0x%lx\n" ,ven_log_filters[0x10].tag_str,s_codec3_info[0].vpu_common_memory.phys_addr, s_codec3_info[0].vpu_common_memory.size, s_codec3_info[0].vpu_common_memory.virt_addr);
        }
        iVar3 = 0;
    }
    else
    {
LAB_0006430a:
        iVar3 = -1;
    }
    return iVar3;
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

int codec3_clear_memory(long unsigned int coreIdx, unsigned int addr, int len, int endian, int bVmapped)
{
    int iVar1;
    vpudrv_buffer_t dev_buf;

    if ((coreIdx == 0) && (1 < s_codec3_info[0].vpu_fd + 1U))
    {
        __memzero(&dev_buf,0x10);
        iVar1 = 0;
        do
        {
            if (*(int *)((int)&s_codec3_info[0].vpu_buffer_pool[0].inuse + iVar1) == 1)
            {
                dev_buf.size = *(uint32 *)((int)&s_codec3_info[0].vpu_buffer_pool[0].dev_buf.size + iVar1);
                dev_buf.phys_addr = *(u32 *)((int)&s_codec3_info[0].vpu_buffer_pool[0].dev_buf.phys_addr + iVar1);
                dev_buf.base = *(unsigned long *)((int)&s_codec3_info[0].vpu_buffer_pool[0].dev_buf.base + iVar1);
                dev_buf.virt_addr = *(unsigned long *)((int)&s_codec3_info[0].vpu_buffer_pool[0].dev_buf.virt_addr + iVar1);
                if ((dev_buf.phys_addr <= addr) && (addr < dev_buf.size + dev_buf.phys_addr)) break;
            }
            iVar1 = iVar1 + 0x14;
        } while (iVar1 != 0x52d0);
        if (dev_buf.size != 0)
        {
            if (bVmapped == 0)
            {
                return len;
            }
            iVar1 = addr - dev_buf.phys_addr;
            if (len != 0)
            {
                __memzero((void *)(dev_buf.virt_addr + iVar1),len);
            }
            (*g_VencMMACB.Flush)((void *)(dev_buf.virt_addr + iVar1),len);
            return len;
        }
        if (-1 < ven_log_filters[0x10].log_level)
        {
            CamOsPrintf("[ven-e][%s] address 0x%08x is not mapped address!!!\n", ven_log_filters[0x10].tag_str,addr);
        }
    }
    return -1;
}

int codec3_write_memory(long unsigned int coreIdx, unsigned int addr, unsigned char *data, int len, int endian)
{
    uint32 uVar1;
    unsigned long uVar2;
    codec3_info_t *pcVar3;
    vpu_buffer_pool_t *pool;
    int i;
    u32 uVar4;

    pcVar3 = s_codec3_info + coreIdx;
    if ((pcVar3 != NULL) && (1 < s_codec3_info[coreIdx].vpu_fd + 1U))
    {
        uVar2 = 0;
        uVar4 = 0;
        uVar1 = 0;
        for (i = 0; i < 1060; i++)
        {
            pool = &pcVar3->vpu_buffer_pool[i];
            if (pool->inuse == 1)
            {
                uVar4 = pool->dev_buf.phys_addr;
                uVar1 = pool->dev_buf.size;
                uVar2 = pool->dev_buf.virt_addr;
                if ((uVar4 <= addr) && (addr < uVar4 + uVar1)) break;
            }
        }
        if (uVar1 != 0)
        {
            swap_endian(coreIdx,data,len,endian);
            memcpy((void *)((addr + uVar2) - uVar4),data,len);
            return len;
        }
        if (-1 < ven_log_filters[0x10].log_level)
        {
            CamOsPrintf("[ven-e][%s] address 0x%08x is not mapped address!!!\n", ven_log_filters[0x10].tag_str,addr);
        }
    }
    return -1;
}

int codec3_read_memory(long unsigned int coreIdx, unsigned int addr, unsigned char *data, int len, int endian)
{
    u8 *data_00;
    uint32 uVar1;
    unsigned long uVar2;
    codec3_info_t *pcVar3;
    vpu_buffer_pool_t *pool;
    int i;
    u32 uVar4;

    if ((coreIdx == 0) && (pcVar3 = s_codec3_info, 1 < s_codec3_info[0].vpu_fd + 1U))
    {
        uVar1 = 0;
        uVar2 = 0;
        uVar4 = 0;
        for (i = 0; i < 1060; i++)
        {
            pool = &pcVar3->vpu_buffer_pool[i];
            if (pool->inuse == 1)
            {
                uVar4 = pool->dev_buf.phys_addr;
                uVar1 = pool->dev_buf.size;
                uVar2 = pool->dev_buf.virt_addr;
                if ((uVar4 <= addr) && (addr < uVar4 + uVar1)) break;
            }
        }
        if (uVar1 != 0)
        {
            data_00 = memcpy(data,(void *)((uVar2 + addr) - uVar4),len);
            swap_endian(0,data_00,len,endian);
            return len;
        }
    }
    return -1;
}

int codec3_allocate_dma_memory(void *pmhalHandle, long unsigned int coreIdx, vpuBuffer_t *vb, char *bufname)
{
    int iVar1;
    vpudrv_buffer_t dev_buf;

    memset(&dev_buf,0,0x10);
    if ((coreIdx == 0) && (1 < s_codec3_info[0].vpu_fd + 1U))
    {
        dev_buf.size = vb->size;
        iVar1 = _codec3_allocate_MMA_alloc(pmhalHandle,&dev_buf,NULL,bufname,true);
        if (iVar1 == 0)
        {
            vb->phys_addr = dev_buf.phys_addr;
            vb->base = dev_buf.base;
            vb->virt_addr = dev_buf.virt_addr;
            iVar1 = 0;
            do
            {
                if (s_codec3_info[0].vpu_buffer_pool[iVar1].inuse == 0)
                {
                    s_codec3_info[0].vpu_buffer_pool[iVar1].dev_buf.size = dev_buf.size;
                    s_codec3_info[0].vpu_buffer_pool[iVar1].dev_buf.phys_addr = dev_buf.phys_addr;
                    s_codec3_info[0].vpu_buffer_pool[iVar1].dev_buf.base = dev_buf.base;
                    s_codec3_info[0].vpu_buffer_pool[iVar1].dev_buf.virt_addr = dev_buf.virt_addr;
                    s_codec3_info[0].vpu_buffer_pool_count = s_codec3_info[0].vpu_buffer_pool_count + 1;
                    s_codec3_info[0].vpu_buffer_pool[iVar1].inuse = 1;
                    return 0;
                }
                iVar1 = iVar1 + 1;
            } while (iVar1 != 0x424);
            return 0;
        }
    }
    return -1;
}

int codec3_attach_dma_memory(long unsigned int coreIdx, vpuBuffer_t *vb)
{
    int iVar1;
    codec3_info_t *pcVar2;
    unsigned long uVar3;
    unsigned long uVar4;

    if (((coreIdx == 0) && (vb != NULL)) && (1 < s_codec3_info[0].vpu_fd + 1U))
    {
        uVar3 = vb->phys_addr;
        pcVar2 = s_codec3_info;
        uVar4 = vb->virt_addr;
        iVar1 = 0x424;
        while( true )
        {
            if (pcVar2->vpu_buffer_pool[0].dev_buf.phys_addr == uVar3)
            {
                iVar1 = (0x424 - iVar1) * 0x14;
                *(uint32 *)((int)s_codec3_info + iVar1 + 0x44) = vb->size;
                *(unsigned long *)((int)s_codec3_info + iVar1 + 0x48) = uVar3;
                *(unsigned long *)((int)s_codec3_info + iVar1 + 0x4c) = uVar3 + 0x20000000;
                *(unsigned long *)((int)s_codec3_info + iVar1 + 0x50) = uVar4;
                *(u32 *)((int)s_codec3_info + iVar1 + 0x54) = 1;
                return 0;
            }
            if (pcVar2->vpu_buffer_pool[0].inuse == 0) break;
            iVar1 = iVar1 + -1;
            pcVar2 = (codec3_info_t *)&pcVar2->dev_buf_register;
            if (iVar1 == 0)
            {
                return 0;
            }
        }
        iVar1 = (0x424 - iVar1) * 0x14;
        *(uint32 *)((int)s_codec3_info + iVar1 + 0x44) = vb->size;
        *(unsigned long *)((int)s_codec3_info + iVar1 + 0x48) = uVar3;
        *(unsigned long *)((int)s_codec3_info + iVar1 + 0x4c) = uVar3 + 0x20000000;
        *(unsigned long *)((int)s_codec3_info + iVar1 + 0x50) = uVar4;
        s_codec3_info[0].vpu_buffer_pool_count = s_codec3_info[0].vpu_buffer_pool_count + 1;
        *(u32 *)((int)s_codec3_info + iVar1 + 0x54) = 1;
        return 0;
    }
    return -1;
}

int codec3_dettach_dma_memory(long unsigned int coreIdx, vpuBuffer_t *vb)
{
    int iVar1;

    if ((((coreIdx == 0) && (vb != NULL)) && (1 < s_codec3_info[0].vpu_fd + 1U)) && (vb->size != 0))
    {
        iVar1 = 0;
        do
        {
            if (s_codec3_info[0].vpu_buffer_pool[iVar1].dev_buf.phys_addr == vb->phys_addr)
            {
                s_codec3_info[0].vpu_buffer_pool[iVar1].inuse = 0;
                s_codec3_info[0].vpu_buffer_pool_count = s_codec3_info[0].vpu_buffer_pool_count + -1;
                return 0;
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 0x424);
        return 0;
    }
    return -1;
}

void codec3_free_dma_memory(void *pmhalHandle, long unsigned int coreIdx, vpuBuffer_t *vb)
{
    int iVar1;
    vpudrv_buffer_t dev_buf;

    dev_buf.size = (uint32)pmhalHandle;
    dev_buf.phys_addr = coreIdx;
    dev_buf.base = (unsigned long)vb;
    memset(&dev_buf,0,0x10);
    if ((((coreIdx == 0) && (vb != NULL)) && (1 < s_codec3_info[0].vpu_fd + 1U)) && (vb->size != 0))
    {
        iVar1 = 0;
        do
        {
            if (s_codec3_info[0].vpu_buffer_pool[iVar1].dev_buf.phys_addr == vb->phys_addr)
            {
                s_codec3_info[0].vpu_buffer_pool[iVar1].inuse = 0;
                s_codec3_info[0].vpu_buffer_pool_count = s_codec3_info[0].vpu_buffer_pool_count + -1;
                dev_buf.size = s_codec3_info[0].vpu_buffer_pool[iVar1].dev_buf.size;
                dev_buf.phys_addr = s_codec3_info[0].vpu_buffer_pool[iVar1].dev_buf.phys_addr;
                dev_buf.base = s_codec3_info[0].vpu_buffer_pool[iVar1].dev_buf.base;
                dev_buf.virt_addr = s_codec3_info[0].vpu_buffer_pool[iVar1].dev_buf.virt_addr;
                break;
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 0x424);
        if (dev_buf.size == 0)
        {
            if (-1 < ven_log_filters[0x10].log_level)
            {
                CamOsPrintf("[ven-e][%s] [codec3_device] invalid buffer to free address = 0x%x\n", ven_log_filters[0x10].tag_str,dev_buf.virt_addr);
            }
        }
        else
        {
            _codec3_allocate_MMA_free(pmhalHandle,&dev_buf);
            __memzero(vb,0x10);
        }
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
    u64 uVar1;
    u64 uVar2;
    s64 lVar3;
    char *pcVar4;
    u32 uVar5;
    int iVar6;
    bool bVar7;
    CamOsTimespec_t tv;

    if ((coreIdx * 0x5388 != -(int)&s_codec3_info[0].vpu_sram_memory.virt_addr) && (1 < s_codec3_info[coreIdx].vpu_fd + 1U))
    {
        CamOsGetMonotonicTime(&tv);
        uVar1 = (u64)tv.nNanoSec;
        uVar2 = (u64)tv.nSec;
        do
        {
            do
            {
                if ((addr_bit_busy_flag & 0x8000) == 0)
                {
                    uVar5 = codec3_read_register(coreIdx,addr_bit_busy_flag);
                }
                else
                {
                    uVar5 = codec3_fio_read_register(coreIdx,addr_bit_busy_flag);
                }
                if (uVar5 == 0)
                {
                    return 0;
                }
            } while (timeout < 1);
            CamOsGetMonotonicTime(&tv);
            lVar3 = ((u64)tv.nSec * 1000 + (u64)tv.nNanoSec / 1000000) - (uVar2 * 1000 + uVar1 / 1000000);
            uVar5 = (u32)((u64)lVar3 >> 0x20);
            bVar7 = uVar5 <= (u32)(timeout >> 0x1f);
            if (timeout >> 0x1f == uVar5)
            {
                bVar7 = (u32)lVar3 <= (u32)timeout;
            }
        } while (bVar7);
        iVar6 = 5;
        do
        {
            pcVar4 = ven_log_filters[0x10].tag_str;
            if (-1 < ven_log_filters[0x10].log_level)
            {
                uVar5 = codec3_read_register(coreIdx,4);
                CamOsPrintf("[ven-e][%s] [codec3_device] codec3_wait_vpu_busy timeout, PC=0x%x\n",pcVar4, uVar5);
            }
            CamOsMsDelay(1);
            iVar6 = iVar6 + -1;
        } while (iVar6 != 0);
    }
    return -1;
}

int codec3_wait_vcpu_bus_busy(long unsigned int coreIdx, int timeout, unsigned int addr_bit_busy_flag)
{
    u32 uVar1;

    if ((coreIdx * 0x5388 != -(int)&s_codec3_info[0].vpu_sram_memory.virt_addr) && (1 < s_codec3_info[coreIdx].vpu_fd + 1U))
    {
        do
        {
            if ((addr_bit_busy_flag & 0x8000) == 0)
            {
                do
                {
                    uVar1 = codec3_read_register(coreIdx,addr_bit_busy_flag);
                } while (uVar1 != 0x40);
                return 0;
            }
            uVar1 = codec3_fio_read_register(coreIdx,addr_bit_busy_flag);
        } while (uVar1 != 0x40);
        return 0;
    }
    return -1;
}

int codec3_wait_interrupt(long unsigned int core_idx, unsigned int instIdx, int timeout)
{
    u32 uVar1;

    if ((core_idx * 0x5388 != -(int)&s_codec3_info[0].vpu_sram_memory.virt_addr) && (1 < s_codec3_info[core_idx].vpu_fd + 1U))
    {
        do
        {
            do
            {
                uVar1 = codec3_read_register(core_idx,0x44);
            } while (uVar1 == 0);
            uVar1 = codec3_read_register(core_idx,0x4c);
        } while (uVar1 == 0);
        codec3_write_register(core_idx,0x34,uVar1);
        codec3_write_register(core_idx,0x3c,1);
        return uVar1;
    }
    return -1;
}

int codec3_get_system_endian(long unsigned int coreIdx)
{
    int iVar1;

    if (coreIdx * 0x5388 == -(int)&s_codec3_info[0].vpu_sram_memory.virt_addr)
    {
        return -1;
    }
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
    return ((u32)((height & 0xf) != 0) + (height >> 4)) * ((u32)((width & 0xf) != 0) + (width >> 4)) * 8 + 0xfff & 0xfffff000;
}
