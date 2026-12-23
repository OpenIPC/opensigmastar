#include "../../../hal/m6/fwVPU_if.h"
#include "../../../hal/m6/mhve_ios.h"
#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "../vpuapi/vpuapi.h"
#include "../inc/drv_codec40_common.h"
#include "../../common/inc/drv_venc_module.h"
#include "../../common/inc/drv_vcodec_common.h"
#include <linux/fs.h>
#include <linux/err.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/moduleparam.h>

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define VEN_ERR(fmt, args...)                                                                 \
    do                                                                                        \
    {                                                                                         \
        if (ven_log_filters[ven_log_tag].log_level >= 0)                                      \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args);    \
    } while (0)

#define VEN_WRN(fmt, args...)                                                                 \
    do                                                                                        \
    {                                                                                         \
        if (ven_log_filters[ven_log_tag].log_level > 0)                                       \
            CamOsPrintf("[ven-w][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args);    \
    } while (0)

#define VEN_KMSG(fmt, args...)                                                                \
    do                                                                                        \
    {                                                                                         \
        if (ven_log_filters[ven_log_tag].log_level > 1)                                       \
            CamOsPrintf("[ven-w][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args);    \
        else if (ven_log_filters[ven_log_tag].log_level == 1)                                 \
            CamOsPrintf("\0017[ven-k][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_MSG(fmt, args...) CamOsPrintf("[ven-m][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args)

#define VEN_ASSERT_MSG(cond, msg, line)                                         \
    do                                                                          \
    {                                                                           \
        if (!(cond))                                                            \
            VEN_ERR("[%s %d] assert !!:%s\n", __FUNCTION__, line, msg);         \
    } while (0)

#define CODEC_IO_ADDRESS(x) ((x) + 0xDE000000)

#define BRIGE_ENC_GP_CTRL_BASE 0xFD2C5200
#define BRIGE_REG_BASE         0xFD2C5200
#define HW_UART_0_REG_BASE     0xFD203C00

#define CODEC_REG16(base, off) (*(volatile u16 *)((base) + (off)))

#define FW_VPU_VERSION_DRV 0x3031353031313132ULL
#define FW_VPU_SHM_VER_DRV 0x3330

#define CODEC_FW_MAX_SIZE (512 * 1024)

void create_ramlog(void);

extern CamOsMutex_t gtVencProcMutex;

inline MhalVcodecAttr *GetMhalVcodecAttr(void);
void codec_attr_parameters_init(void);
void codec_attr_parameters_deinit(void);
uint32 _CalculateMaxMiuProtectHeapSize(unsigned int u32MaxVencChn, unsigned int u32MaxVdecChn);
int codec_miu_protect_enable(EncMMACB *pfnMmaCb);
int codec_miu_protect_disable(EncMMACB *pfnMmaCb);
int codec_dev_preset(void);
int codec_load_firmware(void);
uint32 CodecDevGetRegVirt(E_DTS_REG_BANK_IDX eIdx);

CamOsMutex_t g_codec_dev_mutex;

static const ven_tag_e ven_log_tag = VCODEC_LOG_TAG_DEFAULT;

static MhalVcodecAttr g_MhalVcodecAttr;

char g_codec_fw_path[128];

static char fw_path[128];
module_param_string(fw_load_path, fw_path, sizeof(fw_path), 0644);

inline MhalVcodecAttr *GetMhalVcodecAttr(void)
{
    return &g_MhalVcodecAttr;
}

void codec_attr_parameters_init(void)
{
    MhalVcodecAttr *pVcodecAttr = GetMhalVcodecAttr();

    memset(pVcodecAttr, 0, sizeof(MhalVcodecAttr));
    if ((g_u16VenMiuPChn || g_u16VdeMiuPChn) && g_u16VenMiuPChn <= 32 && g_u16VdeMiuPChn <= 32)
    {
        pVcodecAttr->u32VencMaxMiuProtectChn = g_u16VenMiuPChn;
        pVcodecAttr->u32VdecMaxMiuProtectChn = g_u16VdeMiuPChn;
    }
    else
    {
        VEN_ERR("Invalid miu pro channl num:Ven:%d Vde:%d\n", g_u16VenMiuPChn, g_u16VdeMiuPChn);
    }

    pVcodecAttr->u32VcodecMiuProtectChn = 0;
    CamOsMutexInit(&pVcodecAttr->VcodecNodeMutex);

    CamOsMutexInit(&g_codec_dev_mutex);
    CamOsMutexInit(&gtVencProcMutex);
}

void codec_attr_parameters_deinit(void)
{
    MhalVcodecAttr *pVcodecAttr = GetMhalVcodecAttr();

    pVcodecAttr->u32VcodecMiuProtectChn = 0;
    CamOsMutexDestroy(&pVcodecAttr->VcodecNodeMutex);

    CamOsMutexDestroy(&g_codec_dev_mutex);
    CamOsMutexDestroy(&gtVencProcMutex);
}

uint32 _CalculateMaxMiuProtectHeapSize(unsigned int u32MaxVencChn, unsigned int u32MaxVdecChn)
{
    uint32 u32MaxMiuProtectHeapSize;

    VEN_MSG("vcodec miu protect channel:venc:%d vdec:%d\n", u32MaxVencChn, u32MaxVdecChn);

    u32MaxMiuProtectHeapSize = (u32MaxVencChn + u32MaxVdecChn) * 0x31000 + 0xEA000;

    return u32MaxMiuProtectHeapSize;
}

int codec_miu_protect_enable(EncMMACB *pfnMmaCb)
{
    MhalVcodecAttr *pVcodecAttr = GetMhalVcodecAttr();

    if (!pfnMmaCb)
    {
        VEN_ERR("%s:%d no MMACB to use\n", __FUNCTION__, 111);
        return -1;
    }

    if (pfnMmaCb->GetMMaHeapName && pfnMmaCb->SetMiuProtectMMa && !pVcodecAttr->bMiuProtectHeapValid)
    {
        int32  s32Ret;
        const int32 MIU_BLOCK_IS_ALREADY_IDLE = -2;
        uint32 u32ProtectIdNum = 4;
        uint32 arrayProtectId[] = {0x20, 0x21, 0x70, 0x73};

        pVcodecAttr->u32MaxMiuProtectHeapSize =
            _CalculateMaxMiuProtectHeapSize(pVcodecAttr->u32VencMaxMiuProtectChn, pVcodecAttr->u32VdecMaxMiuProtectChn);

        memset(pVcodecAttr->u8MMAHeapName, 0, sizeof(pVcodecAttr->u8MMAHeapName));
        s32Ret = pfnMmaCb->GetMMaHeapName(pVcodecAttr->u8MMAHeapName, sizeof(pVcodecAttr->u8MMAHeapName), 0,
                                          pVcodecAttr->u32MaxMiuProtectHeapSize);
        pVcodecAttr->bMiuProtectHeapValid = FALSE;
        if (s32Ret == 0 && pVcodecAttr->u8MMAHeapName[0] != '\0')
            pVcodecAttr->bMiuProtectHeapValid = TRUE;

        VEN_KMSG("%s:%d s32Ret=0x%x, bMiuProtectHeapValid=%d u8MMAHeapName=%s, heapsize=%d.\n", __FUNCTION__, 131,
                 s32Ret, pVcodecAttr->bMiuProtectHeapValid, pVcodecAttr->u8MMAHeapName,
                 pVcodecAttr->u32MaxMiuProtectHeapSize);

        if (pVcodecAttr->bMiuProtectHeapValid)
        {
            s32Ret = pfnMmaCb->SetMiuProtectMMa(pVcodecAttr->u8MMAHeapName, arrayProtectId, u32ProtectIdNum, TRUE);
            if (s32Ret == MIU_BLOCK_IS_ALREADY_IDLE)
            {
                VEN_WRN("%s:%d SetMiuProtectMMa is already enabled, s32Ret=0x%x.\n", __FUNCTION__, 136, s32Ret);
            }
            else if (s32Ret != 0)
            {
                VEN_WRN("%s:%d SetMiuProtectMMa invalid s32Ret=0x%x.\n", __FUNCTION__, 139, s32Ret);
            }
            VEN_KMSG("%s:%d SetMiuProtectMMa s32Ret=0x%x.\n", __FUNCTION__, 141, s32Ret);
        }
    }
    else
    {
        pVcodecAttr->bMiuProtectHeapValid = FALSE;
    }

    return 0;
}

int codec_miu_protect_disable(EncMMACB *pfnMmaCb)
{
    MhalVcodecAttr *pVcodecAttr = GetMhalVcodecAttr();

    if (!pfnMmaCb)
    {
        VEN_ERR("%s:%d no MMACB to use\n", __FUNCTION__, 155);
        return -1;
    }

    if (pVcodecAttr->bMiuProtectHeapValid)
    {
        int32  s32Ret;
        const int32 MIU_BLOCK_IS_ALREADY_IDLE = -2;
        uint32 u32ProtectIdNum = 4;
        uint32 arrayProtectId[] = {0x20, 0x21, 0x70, 0x73};
        uint32 u32MiuProtectHeapDestoryValue = 0xFFFFFFFF;

        if (!pfnMmaCb->SetMiuProtectMMa || !pfnMmaCb->GetMMaHeapName)
        {
            VEN_ERR("%s:%d pfnMmaCb->SetMiuProtectMMa/GetMMaHeapName is null.\n", __FUNCTION__, 166);
            return -1;
        }

        s32Ret = pfnMmaCb->SetMiuProtectMMa(pVcodecAttr->u8MMAHeapName, arrayProtectId, u32ProtectIdNum, FALSE);
        if (s32Ret == MIU_BLOCK_IS_ALREADY_IDLE)
        {
            VEN_WRN("%s:%d SetMiuProtectMMa is already disabled, s32Ret=0x%x.\n", __FUNCTION__, 173, s32Ret);
        }
        else if (s32Ret != 0)
        {
            VEN_WRN("%s:%d SetMiuProtectMMa invalid s32Ret=0x%x.\n", __FUNCTION__, 176, s32Ret);
        }
        VEN_KMSG("%s:%d disable SetMiuProtectMMa s32Ret=0x%x.\n", __FUNCTION__, 178, s32Ret);

        if (pVcodecAttr->u32MaxMiuProtectHeapSize)
        {
            s32Ret = pfnMmaCb->GetMMaHeapName(pVcodecAttr->u8MMAHeapName, sizeof(pVcodecAttr->u8MMAHeapName), 0,
                                              u32MiuProtectHeapDestoryValue);
            if (s32Ret)
                VEN_ERR("%s:%d destory mma_codec_heap, s32Ret=0x%x.\n", __FUNCTION__, 185, s32Ret);

            VEN_KMSG("%s:%d destory GetMMaHeapName=%s s32Ret=0x%x.\n", __FUNCTION__, 187,
                     pVcodecAttr->u8MMAHeapName, s32Ret);
        }

        pVcodecAttr->bMiuProtectHeapValid = FALSE;
        pVcodecAttr->u32MaxMiuProtectHeapSize = 0;
        memset(pVcodecAttr->u8MMAHeapName, 0, sizeof(pVcodecAttr->u8MMAHeapName));
    }

    return 0;
}

int codec_dev_preset(void)
{
    uint32 tmp;
    codec3_info_t *pcodec3_device;

    tmp = CodecDevGetRegVirt(E_VENC_GP_REG_IDX);
    VEN_ASSERT_MSG(tmp == BRIGE_ENC_GP_CTRL_BASE, "neq BRIGE_ENC_GP_CTRL_BASE", 204);
    CODEC_REG16(tmp, 0x88) = 0xFE;

    tmp = CodecDevGetRegVirt(E_VENC_BRIGE_REG_IDX);
    VEN_ASSERT_MSG(tmp == BRIGE_REG_BASE, "neq BRIGE_REG_BASE", 208);
    CODEC_REG16(tmp, 0x00) = 0x6;
    CODEC_REG16(tmp, 0x04) = 0x4040;

    if (g_hw_uart_enable)
    {
        tmp = CodecDevGetRegVirt(E_HW_UART0_REG_IDX);
        VEN_ASSERT_MSG(tmp == HW_UART_0_REG_BASE, "neq HW_UART_0_REG_BASE", 242);
        CODEC_REG16(tmp, 0x150) = (CODEC_REG16(tmp, 0x150) & 0xFFF0) | 0x6;
    }

    tmp = CodecDevGetRegVirt(E_VENC_GP_REG_IDX);
    VEN_ASSERT_MSG(tmp == BRIGE_ENC_GP_CTRL_BASE, "neq BRIGE_ENC_GP_CTRL_BASE", 250);
    CODEC_REG16(tmp, 0x98) = CODEC_REG16(tmp, 0x98) | 0x1;
    CODEC_REG16(tmp, 0x84) = CODEC_REG16(tmp, 0x84) | 0xFE;
    CODEC_REG16(tmp, 0x84) = CODEC_REG16(tmp, 0x84) & ~0xFE;

    pcodec3_device = codec3_get_device_info(0);
    pcodec3_device->VencHwRingBlockOpt.vlc_block_en = 0;
    pcodec3_device->VencHwRingBlockOpt.vlc_ring_en = 0;
    pcodec3_device->VencHwRingBlockOpt.cinfo_block_en = 0;
    pcodec3_device->VencHwRingBlockOpt.cinfo_ring_en = 0;
    pcodec3_device->VencHwRingBlockOpt.skip_vlc_en = 1;
    pcodec3_device->eChipId = CHIP_ID_M6;

    if (_UpdateMaxResAndSramSize(pcodec3_device, TRUE))
    {
        VEN_ERR("%s:%d _UpdateMaxResAndSramSize error.\n", __FUNCTION__, 307);
        return -1;
    }

    return 0;
}

int codec_load_firmware(void)
{
    int s32Ret = 0;
    RetType retCode;
    unsigned int fileSize;
    uint64 fwVpuVerBin = 0;
    uint64 fwVpuVerDrv = FW_VPU_VERSION_DRV;
    uint16 fwVpuShmBin = 0;
    uint16 fwVpuShmDrv = FW_VPU_SHM_VER_DRV;
    char fwVerBin[24] = {0};
    int nread;
    struct file *filp;
    static mm_segment_t fs;

    if (g_codec_fw_path[0] != '\0')
    {
        filp = filp_open(g_codec_fw_path, O_RDONLY, 0644);
        if (!IS_ERR(filp))
        {
            VEN_KMSG("fw path %s\n", g_codec_fw_path);
            goto LOAD_FW;
        }
    }

    if (fw_path[0] != '\0')
    {
        filp = filp_open(fw_path, O_RDONLY, 0644);
        if (!IS_ERR(filp))
        {
            VEN_KMSG("fw_path %s\n", fw_path);
            goto LOAD_FW;
        }
    }

    filp = filp_open("/config/venc_fw/chagall.bin", O_RDONLY, 0644);
    if (!IS_ERR(filp))
    {
        VEN_KMSG("fw_path %s\n", "/config/venc_fw/chagall.bin");
        goto LOAD_FW;
    }

    filp = filp_open("/data/ut/chagall.bin", O_RDONLY, 0644);
    if (IS_ERR(filp))
    {
        VEN_ERR("Open File Faild, PTR_ERR_filp=%ld path %s\n", PTR_ERR(filp), "/data/ut/chagall.bin");
        return -1;
    }
    VEN_KMSG("fw_path %s", "/data/ut/chagall.bin");

LOAD_FW:
    fs = get_fs();
    set_fs(KERNEL_DS);

    fileSize = filp->f_op->llseek(filp, 0, SEEK_END);
    if (fileSize <= 0 || fileSize > CODEC_FW_MAX_SIZE)
    {
        VEN_ERR("file size err.\n");
        s32Ret = -1;
    }
    else
    {
        filp->f_op->llseek(filp, 0x1008, SEEK_SET);
        nread = vfs_read(filp, fwVerBin, sizeof(fwVerBin), &filp->f_pos);
        if (nread != sizeof(fwVerBin))
        {
            VEN_ERR("read fw bin version failed.\n");
        }
        fwVpuVerBin = *(uint64 *)&fwVerBin[0];
        fwVpuShmBin = *(uint16 *)&fwVerBin[18];

        if (fwVpuShmBin == fwVpuShmDrv)
        {
            filp->f_op->llseek(filp, 0, SEEK_SET);
            retCode = VPU_InitWithBitcode(0, (const ushort *)filp, (fileSize + 1) >> 1);
            if (retCode != RETCODE_SUCCESS && retCode != RETCODE_CALLED_BEFORE)
            {
                VEN_ERR("Failed to vpu init with bitcode, ret: 0x%08x.\n", retCode);
                s32Ret = -1;
            }
            else
            {
                create_ramlog();
            }
        }
    }

    set_fs(fs);
    filp_close(filp, NULL);

    if (fwVpuVerBin != fwVpuVerDrv)
    {
        uint64 u64VerTemp = fwVpuVerDrv & 0x0F0F0F0F0F0F0F0FULL;

        fwVpuVerDrv = 0;
        while (u64VerTemp)
        {
            fwVpuVerDrv = (fwVpuVerDrv << 4) | (u64VerTemp & 0xF);
            u64VerTemp >>= 8;
        }

        u64VerTemp = fwVpuVerBin & 0x0F0F0F0F0F0F0F0FULL;
        fwVpuVerBin = 0;
        while (u64VerTemp)
        {
            fwVpuVerBin = (fwVpuVerBin << 4) | (u64VerTemp & 0xF);
            u64VerTemp >>= 8;
        }

        VEN_KMSG("fw build %llx, driver built for %llx; the interface must match\n",
                fwVpuVerBin, fwVpuVerDrv);
    }

    if (fwVpuShmBin != fwVpuShmDrv)
    {
        uint16 u16VerTemp = fwVpuShmDrv & 0x0F0F;

        fwVpuShmDrv = 0;
        while (u16VerTemp)
        {
            fwVpuShmDrv = (fwVpuShmDrv << 4) | (u16VerTemp & 0xF);
            u16VerTemp >>= 8;
        }

        u16VerTemp = fwVpuShmBin & 0x0F0F;
        fwVpuShmBin = 0;
        while (u16VerTemp)
        {
            fwVpuShmBin = (fwVpuShmBin << 4) | (u16VerTemp & 0xF);
            u16VerTemp >>= 8;
        }

        VEN_ERR("fw interface 0x%x, driver 0x%x\n", fwVpuShmBin, fwVpuShmDrv);
        return -1;
    }

    return s32Ret;
}

uint32 CodecDevGetRegVirt(E_DTS_REG_BANK_IDX eIdx)
{
    struct venc_device *venc_dev = NULL;
    struct MhalCodecDev_t *mhal_venc_dev = MHAL_VENC_Get_GDev();
    struct MhalCodecDev_t *mhal_vdec_dev = MHAL_VDEC_Get_GDev();

    if (mhal_venc_dev && mhal_venc_dev->venc_dev)
    {
        venc_dev = mhal_venc_dev->venc_dev;
    }
    else if (mhal_vdec_dev && mhal_vdec_dev->venc_dev)
    {
        venc_dev = mhal_vdec_dev->venc_dev;
    }
    else
    {
        return -1;
    }

    return CODEC_IO_ADDRESS((uint32)venc_dev->reg_banks.base[eIdx]);
}
