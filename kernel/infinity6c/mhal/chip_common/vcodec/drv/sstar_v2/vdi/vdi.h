#ifndef _MHAL_CHIP_COMMON_VCODEC_DRV_SSTAR_V2_VDI_VDI_H_
#define _MHAL_CHIP_COMMON_VCODEC_DRV_SSTAR_V2_VDI_VDI_H_

#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/i6c/fwVPU_if.h"
#include "../../../hal/i6c/mhve_ios.h"
#include "cam_os_wrapper.h"
#include <linux/types.h>

struct vpuBuffer_t
{
    uint32 size;
    uint64 u64PhysAddr;
    void *pVirtAddr;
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

typedef struct
{
    int s32Width;
    int s32Height;
} EncResolution;

typedef struct
{
    int s32VlcBlockEn;
    int s32VlcRingEn;
    int s32CinfoBlockEn;
    int s32CinfoRingEn;
    int s32SkipVlcEn;
} EncRingBlockOption;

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
    unsigned char codecInstPool[64][48];
    vpuBuffer_t stVpuCommonBuffer;
    int32 s32VpuInstanceNum;
    int32 s32InstancePoolInited;
};

typedef struct vpu_instance_pool_t vpu_instance_pool_t;

typedef struct
{
    long unsigned int coreIdx;
    int s32VpuFd;
    vpu_instance_pool_t *pInstPool;
    int taskNum;
    vpuBuffer_t stDevBufRegister;
    vpuBuffer_t stVpuMiuProtectedCommonMemory;
    vpuBuffer_t stVpuCommonMemory;
    vpuBuffer_t stVpuSramMemory;
    int s32ProductCode;
    chip_id_t eChipId;
    CamOsSpinlock_t stVpuSpinLock;
    CamOsMutex_t stVpuDispMutex;
    vpuBuffer_t stVpuCodeMemory;
    vpuBuffer_t stVdecTaskMemory;
    vpuBuffer_t stVpuTempMemory;
    vpuBuffer_t stDumpReg;
    vpuBuffer_t stVpuVlcCinfoMemory;
    EncResolution stVencMaxSupportRes;
    EncResolution stVdecMaxSupportRes;
    EncRingBlockOption stVencHwRingBlockOpt;
    vpuBuffer_t stReserveVdb;
    vpuBuffer_t stDevShmVdb;
    vpuBuffer_t stRamlogVdb;
    vpuBuffer_t stCmdBuffer;
    uint8 u8CmdBufferWrPtr;
    uint8 bVencDevReset;
    uint8 bDoResetHandShake;
    EncMMACB stVencMmaCb;
    EncMMACB stVdecMmaCb;
    uint32 u32VencMaxSramSize;
    uint32 u32VdecMaxSramSize;
    uint32 u32VencClock2ndpu;
    uint32 u32VencHwUartEnable;
    u64 u64RegAddrBase;
    uint32 u32CmdqBank;
    void *pstCmdq;
    int32 s32CmdqId;
    uint64 u64FwVer;
    mhve_reg *pstMhveReg;
} codec3_info_t;

vpu_instance_pool_t *DrvVcodecVdiGetInstancePool(long unsigned int u64CoreIdx);

codec3_info_t *DrvVcodecVdiGetDeviceInfo(long unsigned int u64CoreIdx);

int DrvVcodecVdiGetInstanceNum(long unsigned int u64CoreIdx);

int DrvVcodecVdiInit(long unsigned int u64CoreIdx);

int DrvVcodecVdiRelease(long unsigned int u64CoreIdx);

int DrvVcodecVdiMmaAlloc(codec3_info_t *pstCodec3Device, void *pMhalHandle, vpuBuffer_t *pstDevBuf, uchar *pu8MmaHeapName, char *pu8Name, uint8 bNeedVmap, MMACodecType eCodecType);

void DrvVcodecVdiMmaFree(codec3_info_t *pstCodec3Device, void *pMhalHandle, vpuBuffer_t *pstDevBuf, MMACodecType eCodecType, uchar *pu8MmaHeapName);

int DrvVcodecVdiAllocateDmaMemory(void *pMhalHandle, long unsigned int u64CoreIdx, vpuBuffer_t *pstVb, char *pu8Bufname, MMACodecType eCodecType, uint8 bNeedVmap);

void DrvVcodecVdiFreeDmaMemory(void *pMhalHandle, long unsigned int u64CoreIdx, vpuBuffer_t *pstVb, MMACodecType eCodecType);

int32 DrvVcodecVdiGetVlcSize(uint32 u32Width, uint32 u32Height, int s32SkipVlcEnable);

int32 DrvVcodecVdiGetCinfoSize(uint32 u32Width, uint32 u32Height, int s32SkipVlcEnable);

int32 DrvVcodecVdiUpdateMaxResAndSramSize(codec3_info_t *pstCodec3Device);

uint32 DrvVcodecVdiCalculateMaxVencSramSize(uint32 u32Width, int s32SkipVlcEnable);

uint64 DrvVcodecVdiGetBaseAddr(unsigned int u32CoreIdx);

uint32 DrvVcodecVdiGetCommonBufferSize(codec3_info_t *pstCodec3Device);

uint32 DrvVcodecVdiGetDumpRegBuffer(uint32 u32InternalCodec3DevId, int s32ChnId, vpuBuffer_t *pstVbDumpReg);

int DrvVcodecVdiGetSramMemory(long unsigned int u64CoreIdx, vpuBuffer_t *pstVb);

int DrvVcodecVdiWaitVpuBusy(long unsigned int u64CoreIdx, int s32Timeout, unsigned int u32AddrBitBusyFlag);

int DrvVcodecVdiWaitBusBusy(long unsigned int u64CoreIdx, int s32Timeout, unsigned int u32GdiBusyFlag);

void DrvVcodecVdiWriteRegister(long unsigned int u64CoreIdx, unsigned int u32Addr, unsigned int u32Data);

void DrvVcodecVdiWriteCmd(unsigned int u32CoreIdx, unsigned int u32Offset, unsigned int u32Data);

unsigned int DrvVcodecVdiReadRegister(long unsigned int u64CoreIdx, unsigned int u32Addr);

void DrvVcodecVdiFioWriteRegister(long unsigned int u64CoreIdx, unsigned int u32Addr, unsigned int u32Data);

int DrvVcodecVdiLock(long unsigned int u64CoreIdx);

void DrvVcodecVdiUnlock(long unsigned int u64CoreIdx);

int DrvVcodecVdiOpenInstance(long unsigned int u64CoreIdx, long unsigned int u64InstIdx);

int DrvVcodecVdiCloseInstance(long unsigned int u64CoreIdx, long unsigned int u64InstIdx);

int DrvVcodecVdiConvertEndian(long unsigned int u64CoreIdx, unsigned int u32Endian);

#endif
