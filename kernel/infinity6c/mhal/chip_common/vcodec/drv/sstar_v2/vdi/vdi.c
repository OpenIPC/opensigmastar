#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/i6c/fwVPU_if.h"
#include "../../../hal/i6c/mhve_ios.h"
#include "vdi.h"
#include "../vpuapi/vpuapi.h"
#include "../../../hal/i6c/venc/inc/hal_venc_ios.h"
#include "../../../hal/i6c/venc/inc/hal_venc_ops.h"
#include "../inc/drv_codec40_common.h"

#define VDI_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VEN_INREG16(x)     (*(volatile unsigned short *)(x))
#define VEN_OUTREG16(x, y) (*(volatile unsigned short *)(x) = (y))

#define MAX_NUM_VPU_CORE 1
#define MAX_NUM_INSTANCE 64

#define WAVE521_CODE             0x5210
#define WAVE521C_CODE            0x521c
#define WAVE521C_DUAL_CODE       0x521d
#define WAVE511_CODE             0x5110
#define PRODUCT_CODE_W_SERIES(x) \
    ((x) == WAVE521_CODE || (x) == WAVE521C_CODE || (x) == WAVE521C_DUAL_CODE || (x) == WAVE511_CODE)

#define W5_VCPU_CUR_PC         0x0004
#define W5_VPU_FIO_CTRL_ADDR   0x0020
#define W5_VPU_FIO_DATA        0x0024
#define W5_VPU_VINT_REASON_CLR 0x0034
#define W5_VPU_VINT_CLEAR      0x003C
#define W5_VPU_VPU_INT_STS     0x0044
#define W5_VPU_VINT_REASON     0x004C
#define W5_PRODUCT_NUMBER      0x1044

#define CODEC3_REG_BASE_VIRT   0xFD34D000
#define CODEC3_ISR_BUS_REQ_REG 0xFD240248
#define CODEC3_SRAM_BASE       0x26800
#define CODEC3_BRIGE_64G_REG   0x18

#define CODEC3_CODE_SIZE      0x80000
#define CODEC3_TEMP_SIZE      0x2000
#define CODEC3_CMD_SIZE       0x1000
#define CODEC3_RESERVE_SIZE   0x1000
#define CODEC3_DEVSHM_SIZE    0x1000
#define CODEC3_RAMLOG_SIZE    0x2000
#define CODEC3_DUMP_REG_SIZE  0x100
#define CODEC3_MIN_BUF_SIZE   0x2000
#define CODEC3_CMD_BUF_SIZE   0x100
#define CODEC3_CMD_REG_OFFSET 0x100

#define CODEC3_ADDR_LIMIT_LOW  0x80000
#define CODEC3_ADDR_LIMIT_HIGH 0xFFFEEFFFULL

#define CODEC3_SYSTEM_ENDIAN CODEC3_128BIT_LITTLE_ENDIAN

#define VPU_ALIGN16(x)   (((x) + 0x0f) & ~0x0f)
#define VPU_ALIGN32(x)   (((x) + 0x1f) & ~0x1f)
#define VPU_ALIGN64(x)   (((x) + 0x3f) & ~0x3f)
#define VPU_ALIGN1024(x) (((x) + 0x3ff) & ~0x3ff)
#define VPU_ALIGN4096(x) (((x) + 0xfff) & ~0xfff)

#define VPU_FD_INVALID(dev) ((dev)->s32VpuFd == -1 || (dev)->s32VpuFd == 0x00)

#define CODEC3_MMA_FLUSH(dev, addr, size)               \
    do                                                  \
    {                                                   \
        if ((dev)->stVencMmaCb.Flush)                   \
            (dev)->stVencMmaCb.Flush((addr), (size));   \
        else if ((dev)->stVdecMmaCb.Flush)              \
            (dev)->stVdecMmaCb.Flush((addr), (size));   \
        else                                            \
            CamOsMemFlush((addr), (size));              \
    } while (0)

#define CODEC3_GET_TIME_MS(t)                                             \
    do                                                                    \
    {                                                                     \
        CamOsTimespec_t stTimer;                                          \
        CamOsGetMonotonicTime(&stTimer);                                  \
        (t) = (uint64)stTimer.nSec * 1000 + stTimer.nNanoSec / 1000000;   \
    } while (0)

static inline int _DrvVcodecVdiMiuChannelBuffer(uchar *pu8MmaHeapName, MMACodecType eCodecType);
static inline int32 _DrvVcodecVdiGetVlcCinfoTotalSize(codec3_info_t *pstCodec3Device);
static inline int _DrvVcodecVdiAllocateCommonMemory(long unsigned int u64CoreIdx);
static inline void _DrvVcodecVdiFreeCommonMemory(codec3_info_t *pstCodec3Device);
static inline void _DrvVcodecVdiByteSwap(unsigned char *pu8Data, int s32Len);
static inline void _DrvVcodecVdiWordSwap(unsigned char *pu8Data, int s32Len);
static inline void _DrvVcodecVdiDwordSwap(unsigned char *pu8Data, int s32Len);
static inline void _DrvVcodecVdiLwordSwap(unsigned char *pu8Data, int s32Len);
static inline int _DrvVcodecVdiSwapEndian(long unsigned int u64CoreIdx, unsigned char *pu8Data, int s32Len, int s32Endian);
static uint32 _DrvVcodecVdiGetDumpRegSizePerChn(codec3_info_t *pstCodec3Device);
unsigned int DrvVcodecVdiFioReadRegister(long unsigned int u64CoreIdx, unsigned int u32Addr);
int DrvVcodecVdiWriteMemory(long unsigned int u64CoreIdx, vpuBuffer_t stVpuBuffer, unsigned char *pu8Data, int s32Len, int s32Endian);
int DrvVcodecVdiReadMemory(long unsigned int u64CoreIdx, vpuBuffer_t vpuBuffer, unsigned char *pu8Data, int s32Len, int u32Endian);
int32 DrvVcodecVdiSetSramMemory(long unsigned int u64CoreIdx, vpuBuffer_t *pstVb);
int DrvVcodecVdiWaitVcpuBusBusy(long unsigned int u64CoreIdx, int s32Timeout, unsigned int u32AddrBitBusyFlag);
int DrvVcodecVdiWaitInterrupt(long unsigned int u64CoreIdx, unsigned int u32InstIdx, int s32Timeout);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_VDI;

static codec3_info_t g_stCodec3Info[MAX_NUM_VPU_CORE];

static vpu_instance_pool_t g_stVpuInstancePool[MAX_NUM_VPU_CORE];

static inline int _DrvVcodecVdiMiuChannelBuffer(uchar *pu8MmaHeapName, MMACodecType eCodecType)
{
    return (pu8MmaHeapName != NULL && eCodecType != MMA_CODEC_TYPE_COMMON);
}

static inline int32 _DrvVcodecVdiGetVlcCinfoTotalSize(codec3_info_t *pstCodec3Device)
{
    int32 s32BufSize = 0;

    if (!pstCodec3Device->stVencHwRingBlockOpt.s32SkipVlcEn)
    {
        if (pstCodec3Device->stVencHwRingBlockOpt.s32VlcRingEn)
            s32BufSize = 0x80000;
        else
            s32BufSize = DrvVcodecVdiGetVlcSize(pstCodec3Device->stVencMaxSupportRes.s32Width,
                                                pstCodec3Device->stVencMaxSupportRes.s32Height,
                                                pstCodec3Device->stVencHwRingBlockOpt.s32SkipVlcEn)
                         * 2;

        if (pstCodec3Device->stVencHwRingBlockOpt.s32CinfoRingEn)
            s32BufSize += 0x10000;
        else
            s32BufSize += DrvVcodecVdiGetCinfoSize(pstCodec3Device->stVencMaxSupportRes.s32Width,
                                                   pstCodec3Device->stVencMaxSupportRes.s32Height,
                                                   pstCodec3Device->stVencHwRingBlockOpt.s32SkipVlcEn)
                          * 2;

        if (s32BufSize < CODEC3_MIN_BUF_SIZE)
            s32BufSize = CODEC3_MIN_BUF_SIZE;
    }

    return s32BufSize;
}

static inline int _DrvVcodecVdiAllocateCommonMemory(long unsigned int u64CoreIdx)
{
    codec3_info_t *pstCodec3Device;
    uint u32Offset;
    unsigned int u32DevBufferSize;
    uint64 u64PhysAddrBase;
    uint64 u64PhysAddrDiff;
    void *pVirtAddrBase;
    char u8BufName[64] = {0};

    if (u64CoreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (VPU_FD_INVALID(pstCodec3Device))
        return -1;

    if (pstCodec3Device->pInstPool->stVpuCommonBuffer.size == 0)
    {
        memset(&pstCodec3Device->stVpuCodeMemory, 0x00, sizeof(vpuBuffer_t));
        memset(&pstCodec3Device->stVpuMiuProtectedCommonMemory, 0x00, sizeof(vpuBuffer_t));
        memset(&pstCodec3Device->stVpuCommonMemory, 0x00, sizeof(vpuBuffer_t));
        memset(&pstCodec3Device->stVpuVlcCinfoMemory, 0x00, sizeof(vpuBuffer_t));
        memset(&pstCodec3Device->stDumpReg, 0x00, sizeof(vpuBuffer_t));

        pstCodec3Device->stVpuVlcCinfoMemory.size = _DrvVcodecVdiGetVlcCinfoTotalSize(pstCodec3Device);

        CamOsSnprintf(u8BufName, sizeof(u8BufName), "%s_%d", "ven_tmp", (int)u64CoreIdx);
        if (pstCodec3Device->stVpuVlcCinfoMemory.size
            && DrvVcodecVdiMmaAlloc(pstCodec3Device, NULL, &pstCodec3Device->stVpuVlcCinfoMemory, NULL, u8BufName, 0,
                                    MMA_CODEC_TYPE_COMMON))
        {
            VDI_ERR("%s:%d fail to allocate vlc buffer\n", __FUNCTION__, 141);
            memset(&pstCodec3Device->stVpuVlcCinfoMemory, 0x00, sizeof(vpuBuffer_t));
            return -1;
        }

        u32DevBufferSize = DrvVcodecVdiGetCommonBufferSize(pstCodec3Device);
        pstCodec3Device->stVpuMiuProtectedCommonMemory.size = u32DevBufferSize;
        memset(u8BufName, 0x00, sizeof(u8BufName));
        CamOsSnprintf(u8BufName, sizeof(u8BufName), "%s_%d", "vcodec_dev", (int)u64CoreIdx);
        if (DrvVcodec40GetMhalVcodecAttr()->bMiuProtectHeapValid
            && !DrvVcodecVdiMmaAlloc(pstCodec3Device, NULL, &pstCodec3Device->stVpuMiuProtectedCommonMemory,
                                     DrvVcodec40GetMhalVcodecAttr()->u8MMAHeapName, u8BufName, 1, MMA_CODEC_TYPE_COMMON))
        {
            pstCodec3Device->pInstPool->stVpuCommonBuffer = pstCodec3Device->stVpuMiuProtectedCommonMemory;
            u64PhysAddrBase = VPU_ALIGN4096(pstCodec3Device->stVpuMiuProtectedCommonMemory.u64PhysAddr);
            u64PhysAddrDiff = u64PhysAddrBase - pstCodec3Device->stVpuMiuProtectedCommonMemory.u64PhysAddr;
            pVirtAddrBase = pstCodec3Device->stVpuMiuProtectedCommonMemory.pVirtAddr + u64PhysAddrDiff;
        }
        else
        {
            memset(&pstCodec3Device->stVpuMiuProtectedCommonMemory, 0x00, sizeof(vpuBuffer_t));

            pstCodec3Device->stVpuCommonMemory.size = u32DevBufferSize;
            if (DrvVcodecVdiMmaAlloc(pstCodec3Device, NULL, &pstCodec3Device->stVpuCommonMemory, NULL, u8BufName, 1,
                                     MMA_CODEC_TYPE_COMMON))
            {
                memset(&pstCodec3Device->stVpuCommonMemory, 0x00, sizeof(vpuBuffer_t));
                return -1;
            }
            pstCodec3Device->pInstPool->stVpuCommonBuffer = pstCodec3Device->stVpuCommonMemory;
            u64PhysAddrBase = VPU_ALIGN4096(pstCodec3Device->stVpuCommonMemory.u64PhysAddr);
            u64PhysAddrDiff = u64PhysAddrBase - pstCodec3Device->stVpuCommonMemory.u64PhysAddr;
            pVirtAddrBase = pstCodec3Device->stVpuCommonMemory.pVirtAddr + u64PhysAddrDiff;
        }

        pstCodec3Device->stVpuCodeMemory.u64PhysAddr = u64PhysAddrBase;
        pstCodec3Device->stVpuCodeMemory.pVirtAddr = pVirtAddrBase;

        u32Offset = pstCodec3Device->stVpuCodeMemory.size;
        pstCodec3Device->stVdecTaskMemory.u64PhysAddr = u64PhysAddrBase + u32Offset;
        pstCodec3Device->stVdecTaskMemory.pVirtAddr = pVirtAddrBase + u32Offset;

        u32Offset += pstCodec3Device->stVdecTaskMemory.size;
        pstCodec3Device->stVpuTempMemory.u64PhysAddr = u64PhysAddrBase + u32Offset;
        pstCodec3Device->stVpuTempMemory.pVirtAddr = pVirtAddrBase + u32Offset;

        u32Offset += pstCodec3Device->stVpuTempMemory.size;
        pstCodec3Device->stDumpReg.u64PhysAddr = u64PhysAddrBase + u32Offset;
        pstCodec3Device->stDumpReg.pVirtAddr = pVirtAddrBase + u32Offset;

        u32Offset += pstCodec3Device->stDumpReg.size;
        pstCodec3Device->stCmdBuffer.u64PhysAddr = u64PhysAddrBase + u32Offset;
        pstCodec3Device->stCmdBuffer.pVirtAddr = pVirtAddrBase + u32Offset;

        u32Offset += pstCodec3Device->stCmdBuffer.size;
        pstCodec3Device->stDevShmVdb.u64PhysAddr = u64PhysAddrBase + u32Offset;
        pstCodec3Device->stDevShmVdb.pVirtAddr = pVirtAddrBase + u32Offset;

        u32Offset += pstCodec3Device->stDevShmVdb.size;
        pstCodec3Device->stRamlogVdb.u64PhysAddr = u64PhysAddrBase + u32Offset;
        pstCodec3Device->stRamlogVdb.pVirtAddr = pVirtAddrBase + u32Offset;

        u32Offset += pstCodec3Device->stRamlogVdb.size;
        pstCodec3Device->stReserveVdb.u64PhysAddr = u64PhysAddrBase + u32Offset;
        pstCodec3Device->stReserveVdb.pVirtAddr = pVirtAddrBase + u32Offset;
    }

    return 0;
}

static inline void _DrvVcodecVdiFreeCommonMemory(codec3_info_t *pstCodec3Device)
{
    if (pstCodec3Device->stVpuCommonMemory.size)
        DrvVcodecVdiMmaFree(pstCodec3Device, NULL, &pstCodec3Device->stVpuCommonMemory, MMA_CODEC_TYPE_COMMON, NULL);

    if (pstCodec3Device->stVpuMiuProtectedCommonMemory.size)
        DrvVcodecVdiMmaFree(pstCodec3Device, NULL, &pstCodec3Device->stVpuMiuProtectedCommonMemory,
                            MMA_CODEC_TYPE_COMMON, NULL);

    if (pstCodec3Device->stVpuVlcCinfoMemory.size)
        DrvVcodecVdiMmaFree(pstCodec3Device, NULL, &pstCodec3Device->stVpuVlcCinfoMemory, MMA_CODEC_TYPE_COMMON, NULL);

    memset(&pstCodec3Device->stVpuCodeMemory, 0x00, sizeof(vpuBuffer_t));
    memset(&pstCodec3Device->stVdecTaskMemory, 0x00, sizeof(vpuBuffer_t));
    memset(&pstCodec3Device->stVpuTempMemory, 0x00, sizeof(vpuBuffer_t));
    memset(&pstCodec3Device->stReserveVdb, 0x00, sizeof(vpuBuffer_t));
    memset(&pstCodec3Device->stDevShmVdb, 0x00, sizeof(vpuBuffer_t));
    memset(&pstCodec3Device->stRamlogVdb, 0x00, sizeof(vpuBuffer_t));
    memset(&pstCodec3Device->stCmdBuffer, 0x00, sizeof(vpuBuffer_t));
    memset(&pstCodec3Device->stDumpReg, 0x00, sizeof(vpuBuffer_t));
}

static inline void _DrvVcodecVdiByteSwap(unsigned char *pu8Data, int s32Len)
{
    uchar temp;
    int32 i;

    for (i = 0; i < s32Len; i += 2)
    {
        temp = pu8Data[i];
        pu8Data[i] = pu8Data[i + 1];
        pu8Data[i + 1] = temp;
    }
}

static inline void _DrvVcodecVdiWordSwap(unsigned char *pu8Data, int s32Len)
{
    ushort temp;
    ushort *ptr = (ushort *)pu8Data;
    int32 i, size = s32Len / 2;

    for (i = 0; i < size; i += 2)
    {
        temp = ptr[i];
        ptr[i] = ptr[i + 1];
        ptr[i + 1] = temp;
    }
}

static inline void _DrvVcodecVdiDwordSwap(unsigned char *pu8Data, int s32Len)
{
    uint32 temp;
    uint32 *ptr = (uint32 *)pu8Data;
    int32 i, size = s32Len / 4;

    for (i = 0; i < size; i += 2)
    {
        temp = ptr[i];
        ptr[i] = ptr[i + 1];
        ptr[i + 1] = temp;
    }
}

static inline void _DrvVcodecVdiLwordSwap(unsigned char *pu8Data, int s32Len)
{
    uint64 temp;
    uint64 *ptr = (uint64 *)pu8Data;
    int32 i, size = s32Len / 8;

    for (i = 0; i < size; i += 2)
    {
        temp = ptr[i];
        ptr[i] = ptr[i + 1];
        ptr[i + 1] = temp;
    }
}

static inline int _DrvVcodecVdiSwapEndian(long unsigned int u64CoreIdx, unsigned char *pu8Data, int s32Len, int s32Endian)
{
    int s32Changes;
    int s32SysEndian;
    uint32 u32ByteChange, u32WordChange, u32DwordChange, u32LwordChange;

    s32SysEndian = CODEC3_SYSTEM_ENDIAN;

    s32Endian = DrvVcodecVdiConvertEndian(u64CoreIdx, s32Endian);
    s32SysEndian = DrvVcodecVdiConvertEndian(u64CoreIdx, s32SysEndian);
    if (s32Endian == s32SysEndian)
        return 0;

    s32Changes = s32Endian ^ s32SysEndian;
    u32ByteChange = s32Changes & 0x01;
    u32WordChange = ((s32Changes & 0x02) == 0x02);
    u32DwordChange = ((s32Changes & 0x04) == 0x04);
    u32LwordChange = ((s32Changes & 0x08) == 0x08);

    if (u32ByteChange)
        _DrvVcodecVdiByteSwap(pu8Data, s32Len);
    if (u32WordChange)
        _DrvVcodecVdiWordSwap(pu8Data, s32Len);
    if (u32DwordChange)
        _DrvVcodecVdiDwordSwap(pu8Data, s32Len);
    if (u32LwordChange)
        _DrvVcodecVdiLwordSwap(pu8Data, s32Len);

    return 1;
}

static uint32 _DrvVcodecVdiGetDumpRegSizePerChn(codec3_info_t *pstCodec3Device)
{
    uint32 u32Size = 0;

    switch (pstCodec3Device->coreIdx)
    {
        case 0:
            u32Size = CODEC3_DUMP_REG_SIZE;
            break;
        default:
            VDI_ERR("%s:%d invalid u32CoreIdx=%u.\n", __FUNCTION__, 426, (unsigned int)pstCodec3Device->coreIdx);
            break;
    }

    return u32Size;
}

int DrvVcodecVdiLock(long unsigned int u64CoreIdx)
{
    codec3_info_t *pstCodec3Device;

    if (u64CoreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (VPU_FD_INVALID(pstCodec3Device))
        return -1;

    CamOsSpinLockIrqSave(&pstCodec3Device->stVpuSpinLock);

    return 0;
}

inline void DrvVcodecVdiUnlock(long unsigned int u64CoreIdx)
{
    codec3_info_t *pstCodec3Device;

    if (u64CoreIdx >= MAX_NUM_VPU_CORE)
        return;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (VPU_FD_INVALID(pstCodec3Device))
        return;

    CamOsSpinUnlockIrqRestore(&pstCodec3Device->stVpuSpinLock);
}

int DrvVcodecVdiInit(long unsigned int u64CoreIdx)
{
    codec3_info_t *pstCodec3Device;
    int i;

    if (u64CoreIdx >= MAX_NUM_VPU_CORE)
        return 0;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (!VPU_FD_INVALID(pstCodec3Device) && !pstCodec3Device->bVencDevReset)
    {
        pstCodec3Device->taskNum++;
        return 0;
    }

    pstCodec3Device->s32VpuFd = 1;

    if (!DrvVcodecVdiGetInstancePool(u64CoreIdx))
    {
        VDI_ERR("[pstCodec3Device] fail to create shared info for saving context \n");
        return -1;
    }

    if (!pstCodec3Device->pstMhveReg)
    {
        VDI_ERR("[pstCodec3Device] pstMhveReg is null.\n");
        return -1;
    }

    if (!pstCodec3Device->pInstPool->s32InstancePoolInited)
    {
        CamOsSpinInit(&pstCodec3Device->stVpuSpinLock);
        CamOsMutexInit(&pstCodec3Device->stVpuDispMutex);

        for (i = 0; i < MAX_NUM_INSTANCE; i++)
        {
            int *ps32Instance = (int *)pstCodec3Device->pInstPool->codecInstPool[i];
            ps32Instance[1] = i;
            ps32Instance[0] = 0;
        }
        pstCodec3Device->pInstPool->s32InstancePoolInited = 1;
    }

    pstCodec3Device->stVpuSramMemory.u64PhysAddr = CODEC3_SRAM_BASE;
    pstCodec3Device->stVpuSramMemory.size = (pstCodec3Device->u32VencMaxSramSize >= pstCodec3Device->u32VdecMaxSramSize)
                                                ? pstCodec3Device->u32VencMaxSramSize
                                                : pstCodec3Device->u32VdecMaxSramSize;

    memset(&pstCodec3Device->stRamlogVdb, 0x00, sizeof(vpuBuffer_t));
    pstCodec3Device->stDevBufRegister.pVirtAddr = (void *)CODEC3_REG_BASE_VIRT;

    if (_DrvVcodecVdiAllocateCommonMemory(u64CoreIdx) < 0)
    {
        VDI_ERR("[pstCodec3Device] fail to get vpu common buffer from driver\n");
        return -1;
    }

    {
        MhalCodecDev *pstMhalCodecDev = DrvVcodec40InternalDevId2MhalDevHandle(u64CoreIdx);
        struct venc_device *pstVencDev = pstMhalCodecDev->pstVencDev;
        void *pVen64GReg = DrvVcodec40CodecDevGetRegVirt(E_VENC_BRIGE_REG_IDX, pstVencDev);

        VEN_OUTREG16(pVen64GReg + CODEC3_BRIGE_64G_REG, pstCodec3Device->u64RegAddrBase >> 20);
    }

    pstCodec3Device->s32ProductCode = WAVE521_CODE;

    if (DrvVcodecVdiReadRegister(u64CoreIdx, W5_VCPU_CUR_PC) == 0)
    {
        for (i = 0x100; i < 0x200; i += 4)
            DrvVcodecVdiWriteRegister(u64CoreIdx, i, 0x00);
    }

    pstCodec3Device->u8CmdBufferWrPtr = 0;
    pstCodec3Device->bVencDevReset = 0;
    pstCodec3Device->bDoResetHandShake = 0;
    pstCodec3Device->taskNum++;

    return 0;
}

int DrvVcodecVdiRelease(long unsigned int u64CoreIdx)
{
    codec3_info_t *pstCodec3Device;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (VPU_FD_INVALID(pstCodec3Device))
        return 0;

    if (DrvVcodecVdiLock(u64CoreIdx) < 0)
    {
        VDI_ERR("[pstCodec3Device] fail to handle lock function\n");
        return -1;
    }

    if (pstCodec3Device->taskNum > 1)
    {
        pstCodec3Device->taskNum--;
        DrvVcodecVdiUnlock(u64CoreIdx);
        return 0;
    }

    if (pstCodec3Device->stVpuSramMemory.size)
        memset(&pstCodec3Device->stVpuSramMemory, 0x00, sizeof(vpuBuffer_t));

    memset(&pstCodec3Device->stDevBufRegister, 0x00, sizeof(vpuBuffer_t));

    DrvVcodecVdiUnlock(u64CoreIdx);

    _DrvVcodecVdiFreeCommonMemory(pstCodec3Device);
    pstCodec3Device->taskNum--;
    if (!pstCodec3Device->bVencDevReset)
    {
        CamOsMutexDestroy(&pstCodec3Device->stVpuDispMutex);
        CamOsSpinDeinit(&pstCodec3Device->stVpuSpinLock);
        pstCodec3Device->s32VpuFd = -1;
        pstCodec3Device->pInstPool = NULL;
    }
    else
    {
        memset(&pstCodec3Device->pInstPool->stVpuCommonBuffer, 0x00, sizeof(vpuBuffer_t));
    }

    pstCodec3Device->u64FwVer = 0;

    return 0;
}

inline codec3_info_t *DrvVcodecVdiGetDeviceInfo(long unsigned int u64CoreIdx)
{
    if (u64CoreIdx >= MAX_NUM_VPU_CORE)
        return NULL;

    return &g_stCodec3Info[u64CoreIdx];
}

int DrvVcodecVdiMmaAlloc(codec3_info_t *pstCodec3Device, void *pMhalHandle, vpuBuffer_t *pstDevBuf,
                         uchar *pu8MmaHeapName, char *pu8Name, uint8 bNeedVmap, MMACodecType eCodecType)
{
    uint64 u64PhyAddr = 0;
    int32 s32Ret;
    EncMMACB *pstMMACB;

    if (eCodecType == MMA_CODEC_TYPE_DECODE)
        pstMMACB = &pstCodec3Device->stVdecMmaCb;
    else if (eCodecType == MMA_CODEC_TYPE_ENCODE)
        pstMMACB = &pstCodec3Device->stVencMmaCb;
    else if (eCodecType == MMA_CODEC_TYPE_COMMON)
        pstMMACB = pstCodec3Device->stVencMmaCb.Alloc ? &pstCodec3Device->stVencMmaCb : &pstCodec3Device->stVdecMmaCb;
    else
    {
        VDI_ERR("invalid mma codec type, no MMACB to use\n");
        return -1;
    }

    if (_DrvVcodecVdiMiuChannelBuffer(pu8MmaHeapName, eCodecType))
    {
        MhalVcodecAttr *pstVcodecAttr = DrvVcodec40GetMhalVcodecAttr();
        CamOsMutexLock(&pstVcodecAttr->vcodecNodeMutex);
        if (pstVcodecAttr->u32VcodecMiuProtectChn
            >= pstVcodecAttr->u32VencMaxMiuProtectChn + pstVcodecAttr->u32VdecMaxMiuProtectChn)
        {
            pstDevBuf->u64PhysAddr = 0;
            CamOsMutexUnlock(&pstVcodecAttr->vcodecNodeMutex);
            return -1;
        }
    }

    s32Ret = pstMMACB->Alloc(pMhalHandle, pu8MmaHeapName, (uchar *)pu8Name, pstDevBuf->size, &u64PhyAddr);

    if (_DrvVcodecVdiMiuChannelBuffer(pu8MmaHeapName, eCodecType))
    {
        MhalVcodecAttr *pstVcodecAttr = DrvVcodec40GetMhalVcodecAttr();
        if (s32Ret == 0)
            pstVcodecAttr->u32VcodecMiuProtectChn++;
        CamOsMutexUnlock(&pstVcodecAttr->vcodecNodeMutex);
    }

    if (s32Ret != 0)
    {
        VDI_ERR("alloc cma fail %s %d Name:%s size:0x%x\n", __FUNCTION__, 758, pu8Name, pstDevBuf->size);
        return -1;
    }

    pstDevBuf->u64PhysAddr = u64PhyAddr;
    if (pstDevBuf->u64PhysAddr < pstCodec3Device->u64RegAddrBase + CODEC3_ADDR_LIMIT_LOW
        || pstDevBuf->u64PhysAddr + pstDevBuf->size - pstCodec3Device->u64RegAddrBase > CODEC3_ADDR_LIMIT_HIGH)
    {
        pstMMACB->Free(pMhalHandle, u64PhyAddr);
        VDI_ERR("addr offset over limit %s %d Name:%s base 0x%px, addr 0x%px\n", __FUNCTION__, 768, pu8Name,
                pstCodec3Device->u64RegAddrBase, pstDevBuf->u64PhysAddr);
        return -1;
    }

    if (bNeedVmap)
    {
        pstDevBuf->pVirtAddr = pstMMACB->Map(u64PhyAddr, pstDevBuf->size, 0);
        if (!pstDevBuf->pVirtAddr)
        {
            pstMMACB->Free(pMhalHandle, u64PhyAddr);
            pstDevBuf->u64PhysAddr = 0;
            VDI_ERR("cma map fail %s %d Name:%s size:0x%x\n", __FUNCTION__, 780, pu8Name, pstDevBuf->size);
            return -1;
        }
        memset(pstDevBuf->pVirtAddr, 0, pstDevBuf->size);
        CODEC3_MMA_FLUSH(pstCodec3Device, pstDevBuf->pVirtAddr, pstDevBuf->size);
    }
    else
    {
        pstDevBuf->pVirtAddr = NULL;
    }

    return s32Ret;
}

void DrvVcodecVdiMmaFree(codec3_info_t *pstCodec3Device, void *pMhalHandle, vpuBuffer_t *pstDevBuf,
                         MMACodecType eCodecType, uchar *pu8MmaHeapName)
{
    EncMMACB *pstMMACB;

    if (eCodecType == MMA_CODEC_TYPE_DECODE)
        pstMMACB = &pstCodec3Device->stVdecMmaCb;
    else if (eCodecType == MMA_CODEC_TYPE_ENCODE)
        pstMMACB = &pstCodec3Device->stVencMmaCb;
    else if (eCodecType == MMA_CODEC_TYPE_COMMON)
        pstMMACB = pstCodec3Device->stVencMmaCb.Alloc ? &pstCodec3Device->stVencMmaCb : &pstCodec3Device->stVdecMmaCb;
    else
    {
        VDI_ERR("invalid mma codec type, no MMACB to use\n");
        return;
    }

    if (pstDevBuf->pVirtAddr)
    {
        pstMMACB->Unmap(pstDevBuf->pVirtAddr);
        pstDevBuf->pVirtAddr = NULL;
    }

    if (pstDevBuf->u64PhysAddr == 0)
        VDI_ERR("pstDevBuf->u64PhysAddr invalid\n");

    if (_DrvVcodecVdiMiuChannelBuffer(pu8MmaHeapName, eCodecType))
    {
        MhalVcodecAttr *pstVcodecAttr = DrvVcodec40GetMhalVcodecAttr();
        CamOsMutexLock(&pstVcodecAttr->vcodecNodeMutex);
    }

    pstMMACB->Free(pMhalHandle, pstDevBuf->u64PhysAddr);

    if (_DrvVcodecVdiMiuChannelBuffer(pu8MmaHeapName, eCodecType))
    {
        MhalVcodecAttr *pstVcodecAttr = DrvVcodec40GetMhalVcodecAttr();
        pstVcodecAttr->u32VcodecMiuProtectChn--;
        CamOsMutexUnlock(&pstVcodecAttr->vcodecNodeMutex);
    }

    memset(pstDevBuf, 0x00, sizeof(vpuBuffer_t));
}

inline vpu_instance_pool_t *DrvVcodecVdiGetInstancePool(long unsigned int u64CoreIdx)
{
    codec3_info_t *pstCodec3Device;

    if (u64CoreIdx >= MAX_NUM_VPU_CORE)
        return NULL;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (VPU_FD_INVALID(pstCodec3Device))
        return NULL;

    if (!pstCodec3Device->pInstPool)
    {
        pstCodec3Device->pInstPool = &g_stVpuInstancePool[u64CoreIdx];
        memset(pstCodec3Device->pInstPool, 0x00, sizeof(vpu_instance_pool_t));
    }

    return pstCodec3Device->pInstPool;
}

int DrvVcodecVdiOpenInstance(long unsigned int u64CoreIdx, long unsigned int u64InstIdx)
{
    codec3_info_t *pstCodec3Device;

    if (u64CoreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (VPU_FD_INVALID(pstCodec3Device))
        return -1;

    pstCodec3Device->pInstPool->s32VpuInstanceNum++;

    return 0;
}

int DrvVcodecVdiCloseInstance(long unsigned int u64CoreIdx, long unsigned int u64InstIdx)
{
    codec3_info_t *pstCodec3Device;

    if (u64CoreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (VPU_FD_INVALID(pstCodec3Device))
        return -1;

    pstCodec3Device->pInstPool->s32VpuInstanceNum--;

    return 0;
}

int DrvVcodecVdiGetInstanceNum(long unsigned int u64CoreIdx)
{
    codec3_info_t *pstCodec3Device;

    if (u64CoreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (VPU_FD_INVALID(pstCodec3Device))
        return -1;

    return pstCodec3Device->pInstPool->s32VpuInstanceNum;
}

inline void DrvVcodecVdiWriteRegister(long unsigned int u64CoreIdx, unsigned int u32Addr, unsigned int u32Data)
{
    codec3_info_t *pstCodec3Device;
    void *pVirtAddr;

    if (u64CoreIdx >= MAX_NUM_VPU_CORE)
        return;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (VPU_FD_INVALID(pstCodec3Device))
        return;

    pVirtAddr = pstCodec3Device->stDevBufRegister.pVirtAddr + u32Addr;
    *(volatile unsigned int *)pVirtAddr = u32Data;
}

void DrvVcodecVdiWriteCmd(unsigned int u32CoreIdx, unsigned int u32Offset, unsigned int u32Data)
{
    codec3_info_t *pstCodec3Device;
    void *pRegAddr;

    if (u32CoreIdx >= MAX_NUM_VPU_CORE)
        return;

    pstCodec3Device = &g_stCodec3Info[u32CoreIdx];

    if (VPU_FD_INVALID(pstCodec3Device))
        return;

    pRegAddr = pstCodec3Device->stCmdBuffer.pVirtAddr + pstCodec3Device->u8CmdBufferWrPtr * CODEC3_CMD_BUF_SIZE
               + (u32Offset - CODEC3_CMD_REG_OFFSET);
    *(volatile unsigned int *)pRegAddr = u32Data;
}

inline unsigned int DrvVcodecVdiReadRegister(long unsigned int u64CoreIdx, unsigned int u32Addr)
{
    codec3_info_t *pstCodec3Device;
    void *pVirtAddr;

    if (u64CoreIdx >= MAX_NUM_VPU_CORE)
        return (unsigned int)-1;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (VPU_FD_INVALID(pstCodec3Device))
        return (unsigned int)-1;

    if (u32Addr == W5_PRODUCT_NUMBER)
        return WAVE521_CODE;

    pVirtAddr = pstCodec3Device->stDevBufRegister.pVirtAddr + u32Addr;
    return *(volatile unsigned int *)pVirtAddr;
}

unsigned int DrvVcodecVdiFioReadRegister(long unsigned int u64CoreIdx, unsigned int u32Addr)
{
    unsigned int u32Ctrl;
    unsigned int u32Count;
    unsigned int u32Data = 0xffffffff;

    u32Ctrl = (u32Addr & 0xffff);
    u32Ctrl |= (0 << 16);
    DrvVcodecVdiWriteRegister(u64CoreIdx, W5_VPU_FIO_CTRL_ADDR, u32Ctrl);
    u32Count = 10000;
    while (u32Count--)
    {
        u32Ctrl = DrvVcodecVdiReadRegister(u64CoreIdx, W5_VPU_FIO_CTRL_ADDR);
        if (u32Ctrl & 0x80000000)
        {
            u32Data = DrvVcodecVdiReadRegister(u64CoreIdx, W5_VPU_FIO_DATA);
            break;
        }
    }

    return u32Data;
}

void DrvVcodecVdiFioWriteRegister(long unsigned int u64CoreIdx, unsigned int u32Addr, unsigned int u32Data)
{
    unsigned int u32Ctrl;
    unsigned int u32Count;

    DrvVcodecVdiWriteRegister(u64CoreIdx, W5_VPU_FIO_DATA, u32Data);
    u32Ctrl = (u32Addr & 0xffff);
    u32Ctrl |= (1 << 16);
    DrvVcodecVdiWriteRegister(u64CoreIdx, W5_VPU_FIO_CTRL_ADDR, u32Ctrl);

    u32Count = 10000;
    while (u32Count--)
    {
        u32Ctrl = DrvVcodecVdiReadRegister(u64CoreIdx, W5_VPU_FIO_CTRL_ADDR);
        if (u32Ctrl & 0x80000000)
            break;
    }
}

int DrvVcodecVdiWriteMemory(long unsigned int u64CoreIdx, vpuBuffer_t stVpuBuffer, unsigned char *pu8Data, int s32Len,
                            int s32Endian)
{
    codec3_info_t *pstCodec3Device;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (VPU_FD_INVALID(pstCodec3Device))
        return -1;

    _DrvVcodecVdiSwapEndian(u64CoreIdx, pu8Data, s32Len, s32Endian);
    memcpy(stVpuBuffer.pVirtAddr, pu8Data, s32Len);
    CODEC3_MMA_FLUSH(pstCodec3Device, stVpuBuffer.pVirtAddr, s32Len);

    return s32Len;
}

int DrvVcodecVdiReadMemory(long unsigned int u64CoreIdx, vpuBuffer_t vpuBuffer, unsigned char *pu8Data, int s32Len,
                           int u32Endian)
{
    codec3_info_t *pstCodec3Device;

    if (u64CoreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (VPU_FD_INVALID(pstCodec3Device))
        return -1;

    memcpy(pu8Data, vpuBuffer.pVirtAddr, s32Len);
    _DrvVcodecVdiSwapEndian(u64CoreIdx, pu8Data, s32Len, u32Endian);

    return s32Len;
}

int DrvVcodecVdiAllocateDmaMemory(void *pMhalHandle, long unsigned int u64CoreIdx, vpuBuffer_t *pstVb, char *pu8Bufname,
                                  MMACodecType eCodecType, uint8 bNeedVmap)
{
    codec3_info_t *pstCodec3Device;

    if (u64CoreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (VPU_FD_INVALID(pstCodec3Device))
        return -1;

    if (DrvVcodecVdiMmaAlloc(pstCodec3Device, pMhalHandle, pstVb, NULL, pu8Bufname, bNeedVmap, eCodecType) != 0)
        return -1;

    return 0;
}

void DrvVcodecVdiFreeDmaMemory(void *pMhalHandle, long unsigned int u64CoreIdx, vpuBuffer_t *pstVb, MMACodecType eCodecType)
{
    codec3_info_t *pstCodec3Device;

    if (u64CoreIdx >= MAX_NUM_VPU_CORE)
        return;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (!pstVb || !pstCodec3Device)
    {
        VDI_ERR("[CORE%lld]%s:%d pstVb:%p pstCodec3Device:%p null pointer!!!\n", u64CoreIdx, __FUNCTION__, 1177, pstVb,
                pstCodec3Device);
        return;
    }

    if (VPU_FD_INVALID(pstCodec3Device))
    {
        VDI_ERR("[CORE%lld]%s:%d s32VpuFd:%d should free dma memory after VdiInit and before VdiRelease!!!\n", u64CoreIdx,
                __FUNCTION__, 1181, pstCodec3Device->s32VpuFd);
        return;
    }

    if (pstVb->size == 0)
    {
        VDI_ERR("[CORE%lld]%s:%d pstVb->size:0x%x should not be 0!!!\n", u64CoreIdx, __FUNCTION__, 1188, pstVb->size);
        return;
    }

    DrvVcodecVdiMmaFree(pstCodec3Device, pMhalHandle, pstVb, eCodecType, NULL);
}

int32 DrvVcodecVdiSetSramMemory(long unsigned int u64CoreIdx, vpuBuffer_t *pstVb)
{
    codec3_info_t *pstCodec3Device;

    if (u64CoreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (!pstVb)
        return -1;

    pstCodec3Device->stVpuSramMemory.u64PhysAddr = pstVb->u64PhysAddr;
    pstCodec3Device->stVpuSramMemory.size = pstVb->size;

    return 0;
}

int DrvVcodecVdiGetSramMemory(long unsigned int u64CoreIdx, vpuBuffer_t *pstVb)
{
    codec3_info_t *pstCodec3Device;

    if (u64CoreIdx >= MAX_NUM_VPU_CORE)
    {
        VDI_ERR("[pstCodec3Device] error core idx\n");
        return -1;
    }

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (!pstVb)
    {
        VDI_ERR("[pstCodec3Device] error pstCodec3Device or vb addr\n");
        return -1;
    }

    if (!pstCodec3Device->stVpuSramMemory.size)
    {
        VDI_ERR("[pstCodec3Device] vpu sram memory not exit.\n");
        return -1;
    }

    pstVb->u64PhysAddr = pstCodec3Device->stVpuSramMemory.u64PhysAddr;
    pstVb->size = pstCodec3Device->stVpuSramMemory.size;

    return 0;
}

int DrvVcodecVdiWaitBusBusy(long unsigned int u64CoreIdx, int s32Timeout, unsigned int u32GdiBusyFlag)
{
    uint64 u64Elapse, u64Cur;
    codec3_info_t *pstCodec3Device;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (VPU_FD_INVALID(pstCodec3Device))
        return -1;

    CODEC3_GET_TIME_MS(u64Elapse);

    while (1)
    {
        if (PRODUCT_CODE_W_SERIES(pstCodec3Device->s32ProductCode))
        {
            if (DrvVcodecVdiFioReadRegister(u64CoreIdx, u32GdiBusyFlag) == 0x3f)
                break;
        }
        else
        {
            if (DrvVcodecVdiFioReadRegister(u64CoreIdx, u32GdiBusyFlag) == 0x738)
                break;
        }

        if (s32Timeout > 0)
        {
            CODEC3_GET_TIME_MS(u64Cur);
            if ((u64Cur - u64Elapse) > s32Timeout)
            {
                VDI_ERR("[pstCodec3Device] DrvVcodecVdiWaitBusBusy timeout\n");
                return -1;
            }
        }
    }

    return 0;
}

int DrvVcodecVdiWaitVpuBusy(long unsigned int u64CoreIdx, int s32Timeout, unsigned int u32AddrBitBusyFlag)
{
    uint64 u64Elapse, u64Cur;
    uint32 u32PC;
    codec3_info_t *pstCodec3Device;
    int s32NormalReg = 1;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (VPU_FD_INVALID(pstCodec3Device))
        return -1;

    CODEC3_GET_TIME_MS(u64Elapse);

    if (u32AddrBitBusyFlag & 0x8000)
        s32NormalReg = 0;

    while (1)
    {
        if (s32NormalReg == 1)
        {
            if (DrvVcodecVdiReadRegister(u64CoreIdx, u32AddrBitBusyFlag) == 0)
                break;
        }
        else
        {
            if (DrvVcodecVdiFioReadRegister(u64CoreIdx, u32AddrBitBusyFlag) == 0)
                break;
        }

        if (s32Timeout > 0)
        {
            CODEC3_GET_TIME_MS(u64Cur);
            if ((u64Cur - u64Elapse) > s32Timeout)
            {
                uint32 idx;

                for (idx = 0; idx < 5; idx++)
                {
                    u32PC = DrvVcodecVdiReadRegister(u64CoreIdx, W5_VCPU_CUR_PC);
                    VDI_ERR("[pstCodec3Device] DrvVcodecVdiWaitVpuBusy timeout, PC=0x%x\n", u32PC);
                    CamOsMsDelay(1);
                }
                return -1;
            }
        }

        VEN_OUTREG16(CODEC3_ISR_BUS_REQ_REG, VEN_INREG16(CODEC3_ISR_BUS_REQ_REG) & ~0x1);
        do
        {
            CamOsUsDelay(10);
            VEN_OUTREG16(CODEC3_ISR_BUS_REQ_REG, VEN_INREG16(CODEC3_ISR_BUS_REQ_REG) | 0x1);
            if (VEN_INREG16(CODEC3_ISR_BUS_REQ_REG) & 0x1)
                break;
            CODEC3_GET_TIME_MS(u64Cur);
            if (s32Timeout > 0 && (u64Cur - u64Elapse) > s32Timeout)
            {
                VDI_ERR("[pstCodec3Device] DrvVcodecVdiWaitVpuBusy bus request timeout\n");
                return -1;
            }
        } while (1);
    }

    return 0;
}

int DrvVcodecVdiWaitVcpuBusBusy(long unsigned int u64CoreIdx, int s32Timeout, unsigned int u32AddrBitBusyFlag)
{
    uint64 u64Elapse, u64Cur;
    codec3_info_t *pstCodec3Device;
    int s32NormalReg = 1;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (VPU_FD_INVALID(pstCodec3Device))
        return -1;

    if (u32AddrBitBusyFlag & 0x8000)
        s32NormalReg = 0;

    CODEC3_GET_TIME_MS(u64Elapse);

    while (1)
    {
        if (s32NormalReg == 1)
        {
            if (DrvVcodecVdiReadRegister(u64CoreIdx, u32AddrBitBusyFlag) == 0x40)
                break;
        }
        else
        {
            if (DrvVcodecVdiFioReadRegister(u64CoreIdx, u32AddrBitBusyFlag) == 0x40)
                break;
        }

        if (s32Timeout > 0)
        {
            CODEC3_GET_TIME_MS(u64Cur);
            if ((u64Cur - u64Elapse) > s32Timeout)
            {
                VDI_ERR("[pstCodec3Device] DrvVcodecVdiWaitVcpuBusBusy timeout\n");
                return -1;
            }
        }
    }

    return 0;
}

int DrvVcodecVdiWaitInterrupt(long unsigned int u64CoreIdx, unsigned int u32InstIdx, int s32Timeout)
{
    codec3_info_t *pstCodec3Device;
    int s32IntrReason = -1;
    uint64 u64ElapseTime, u64CurrentTime;
    int s32IntStsReg;
    int s32IntReasonReg;

    pstCodec3Device = &g_stCodec3Info[u64CoreIdx];

    if (VPU_FD_INVALID(pstCodec3Device))
        return -1;

    s32IntStsReg = W5_VPU_VPU_INT_STS;
    s32IntReasonReg = W5_VPU_VINT_REASON;

    CODEC3_GET_TIME_MS(u64ElapseTime);

    while (1)
    {
        if (DrvVcodecVdiReadRegister(u64CoreIdx, s32IntStsReg))
        {
            s32IntrReason = DrvVcodecVdiReadRegister(u64CoreIdx, s32IntReasonReg);
            if (s32IntrReason)
            {
                DrvVcodecVdiWriteRegister(u64CoreIdx, W5_VPU_VINT_REASON_CLR, s32IntrReason);
                DrvVcodecVdiWriteRegister(u64CoreIdx, W5_VPU_VINT_CLEAR, 1);
                break;
            }
        }

        if (s32Timeout > 0)
        {
            CODEC3_GET_TIME_MS(u64CurrentTime);
            if ((u64CurrentTime - u64ElapseTime) > s32Timeout)
            {
                VDI_ERR("[pstCodec3Device] DrvVcodecVdiWaitInterrupt timeout\n");
                s32IntrReason = -1;
                break;
            }
        }
    }

    return s32IntrReason;
}

inline int DrvVcodecVdiConvertEndian(long unsigned int u64CoreIdx, unsigned int u32Endian)
{
    switch (u32Endian)
    {
        case CODEC3_LITTLE_ENDIAN:
            u32Endian = 0x00;
            break;
        case CODEC3_BIG_ENDIAN:
            u32Endian = 0x0f;
            break;
        case CODEC3_32BIT_LITTLE_ENDIAN:
            u32Endian = 0x04;
            break;
        case CODEC3_32BIT_BIG_ENDIAN:
            u32Endian = 0x03;
            break;
    }

    return (u32Endian & 0x0f);
}

inline int32 DrvVcodecVdiGetVlcSize(uint32 u32Width, uint32 u32Height, int s32SkipVlcEnable)
{
    int32 s32Ret = 0;

    if (!s32SkipVlcEnable)
    {
        if (u32Width * u32Height < 2048 * 1088)
        {
            u32Width = 2048;
            u32Height = 1088;
        }
        s32Ret = VPU_ALIGN4096(((u32Width * u32Height * 3) / 8) * 3 / 2);
    }

    return s32Ret;
}

inline int32 DrvVcodecVdiGetCinfoSize(uint32 u32Width, uint32 u32Height, int s32SkipVlcEnable)
{
    const uint u32MinCinfoWidth = 1280;
    const uint u32MinCinfoHeight = 720;
    int32 s32Ret = 0;

    if (!s32SkipVlcEnable)
    {
        if (u32Width * u32Height < u32MinCinfoWidth * u32MinCinfoHeight)
        {
            u32Width = u32MinCinfoWidth;
            u32Height = u32MinCinfoHeight;
        }
        s32Ret = VPU_ALIGN4096((u32Width / 16 + ((u32Width % 16) ? 1 : 0)) * (u32Height / 16 + ((u32Height % 16) ? 1 : 0)) * 8);
    }

    return s32Ret;
}

int32 DrvVcodecVdiUpdateMaxResAndSramSize(codec3_info_t *pstCodec3Device)
{
    if (!pstCodec3Device->stVencMaxSupportRes.s32Width || !pstCodec3Device->stVencMaxSupportRes.s32Height)
    {
        pstCodec3Device->stVencMaxSupportRes.s32Width = 3840;
        pstCodec3Device->stVencMaxSupportRes.s32Height = 2176;
    }

    if (pstCodec3Device->coreIdx == 0)
    {
        pstCodec3Device->u32VencMaxSramSize = DrvVcodecVdiCalculateMaxVencSramSize(
            pstCodec3Device->stVencMaxSupportRes.s32Width, pstCodec3Device->stVencHwRingBlockOpt.s32SkipVlcEn);
        pstCodec3Device->u32VdecMaxSramSize = 0;
    }

    return 0;
}

uint32 DrvVcodecVdiCalculateMaxVencSramSize(uint32 u32Width, int s32SkipVlcEnable)
{
    uint32 u32MaxVencSramSizeAvc, u32MaxVencSramSizeHevc;

    u32MaxVencSramSizeAvc = VPU_ALIGN1024(((u32Width + 63) / 64) * 384) + VPU_ALIGN1024(VPU_ALIGN16(u32Width) * 7)
                            + (s32SkipVlcEnable ? 0x10000 : 0);
    u32MaxVencSramSizeHevc = VPU_ALIGN1024(((u32Width + 63) / 64) * 288) + VPU_ALIGN1024(VPU_ALIGN32(u32Width) * 8)
                             + (s32SkipVlcEnable ? 0x10000 : 0);

    return (u32MaxVencSramSizeAvc > u32MaxVencSramSizeHevc) ? u32MaxVencSramSizeAvc : u32MaxVencSramSizeHevc;
}

uint64 DrvVcodecVdiGetBaseAddr(unsigned int u32CoreIdx)
{
    codec3_info_t *pCodec3Device = DrvVcodecVdiGetDeviceInfo(u32CoreIdx);

    return pCodec3Device->u64RegAddrBase;
}

uint32 DrvVcodecVdiGetCommonBufferSize(codec3_info_t *pstCodec3Device)
{
    uint32 u32DevBufferSize;

    pstCodec3Device->stVpuCodeMemory.size = CODEC3_CODE_SIZE;
    pstCodec3Device->stVpuTempMemory.size = CODEC3_TEMP_SIZE;
    pstCodec3Device->stVdecTaskMemory.size = 0;
    pstCodec3Device->stDumpReg.size =
        VPU_ALIGN4096(_DrvVcodecVdiGetDumpRegSizePerChn(pstCodec3Device) * MAX_NUM_INSTANCE);
    pstCodec3Device->stCmdBuffer.size = CODEC3_CMD_SIZE;
    pstCodec3Device->stDevShmVdb.size = CODEC3_DEVSHM_SIZE;
    pstCodec3Device->stReserveVdb.size = CODEC3_RESERVE_SIZE;
    pstCodec3Device->stRamlogVdb.size = CODEC3_RAMLOG_SIZE;

    u32DevBufferSize = pstCodec3Device->stVpuCodeMemory.size + pstCodec3Device->stVdecTaskMemory.size
                       + pstCodec3Device->stVpuTempMemory.size + pstCodec3Device->stDumpReg.size
                       + pstCodec3Device->stCmdBuffer.size + pstCodec3Device->stDevShmVdb.size
                       + pstCodec3Device->stRamlogVdb.size + pstCodec3Device->stReserveVdb.size;

    u32DevBufferSize = VPU_ALIGN4096(u32DevBufferSize + 0x1000);
    if (u32DevBufferSize < CODEC3_MIN_BUF_SIZE)
        u32DevBufferSize = CODEC3_MIN_BUF_SIZE;

    return u32DevBufferSize;
}

uint32 DrvVcodecVdiGetDumpRegBuffer(uint32 u32InternalCodec3DevId, int s32ChnId, vpuBuffer_t *pstVbDumpReg)
{
    codec3_info_t *pstCodec3Device = DrvVcodecVdiGetDeviceInfo(u32InternalCodec3DevId);
    uint32 u32DumpRegSize = _DrvVcodecVdiGetDumpRegSizePerChn(pstCodec3Device);
    uint32 u32Offset = u32DumpRegSize * s32ChnId;
    uint32 u32Ret = 0;

    if (!pstVbDumpReg || !pstCodec3Device || !pstCodec3Device->stDumpReg.size || !pstCodec3Device->stDumpReg.u64PhysAddr
        || !pstCodec3Device->stDumpReg.pVirtAddr || u32Offset + u32DumpRegSize > pstCodec3Device->stDumpReg.size)
    {
        VDI_ERR("%s:%d error stDumpReg=0x%lx,0x%lx.0x%x.\n", __FUNCTION__, 1685, pstCodec3Device->stDumpReg.u64PhysAddr,
                pstCodec3Device->stDumpReg.pVirtAddr, pstCodec3Device->stDumpReg.size);
        u32Ret = 1;
    }
    else
    {
        pstVbDumpReg->size = u32DumpRegSize;
        pstVbDumpReg->u64PhysAddr = pstCodec3Device->stDumpReg.u64PhysAddr + u32Offset;
        pstVbDumpReg->pVirtAddr = pstCodec3Device->stDumpReg.pVirtAddr + u32Offset;
    }

    return u32Ret;
}
