#ifndef _HAL_VCODEC_COMMON_H_
#define _HAL_VCODEC_COMMON_H_

typedef struct HAL_VCODEC_COMMON_MMACB_s HAL_VCODEC_COMMON_MMACB_t;

#include "mhve_def.h"

enum HAL_VCODEC_COMMON_VCODEC_TYPE_e
{
    E_VCODEC_TYPE_NONE = 0,
    E_VCODEC_TYPE_ENC_AVC = 1,
    E_VCODEC_TYPE_ENC_HEVC = 2,
    E_VCODEC_TYPE_ENC_AV1 = 4,
    E_VCODEC_TYPE_ENC = 7,
    E_VCODEC_TYPE_DEC_AVC = 16,
    E_VCODEC_TYPE_DEC_HEVC = 32,
    E_VCODEC_TYPE_DEC = 48,
    E_VCODEC_TYPE_ENC_JPEG = 256,
    E_VCODEC_TYPE_MAX = 0x80000000,
};

typedef enum HAL_VCODEC_COMMON_VCODEC_TYPE_e E_VCODEC_TYPE;

typedef enum
{
    E_VENC_HAL_DEFAULT_PARAM_TYPE_RC = 0,
    E_VENC_HAL_DEFAULT_PARAM_TYPE_DEFLICKER = 1,
    E_VENC_HAL_DEFAULT_PARAM_TYPE_TRANS = 2,
    E_VENC_HAL_DEFAULT_PARAM_TYPE_DEBLOCKING = 3,
    E_VENC_HAL_DEFAULT_PARAM_TYPE_MAX = 4,
} E_VENC_HalDefaultParamType_e;

struct HAL_VCODEC_COMMON_MMACB_s
{
    void *pMmaHandle;
    int32 (*Alloc)(void *, uint32, uint8 *, uint8 *, uint32, uint64 *);
    int32 (*Free)(void *, uint32, uint64);
    void *(*Map)(uint64, uint32, uint8);
    void (*Unmap)(void *);
    int32 (*Flush)(void *, uint32);
    int32 (*GetMMaHeapName)(uint8 *, uint32, uint32);
    int32 (*SetMiuProtectMMa)(uint8 *, uint32 *, uint32, uint8);
};

typedef struct HAL_VCODEC_COMMON_MMACB_s HAL_VCODEC_COMMON_MMACB_t;

void HAL_VCODEC_COMMON_VenLogOut(char *pu8Fmt, ...);

void HAL_VCODEC_COMMON_VenLogE(char *pu8Fmt, ...);

void HAL_VCODEC_COMMON_VenLogW(char *pu8Fmt, ...);

void HAL_VCODEC_COMMON_VenLogKmsg(char *pu8Fmt, ...);

void HAL_VCODEC_COMMON_WriteAddrCfg(char *u8FileName, char *pDatFileName, uint64 u64Phyaddr);

void HAL_VCODEC_COMMON_DumpBuffer(char *u8FileName, uint32 u32Filelen, uint64 u64PhyAddr, void *pVirAddr, uint32 u32BufSize, HAL_VCODEC_COMMON_MMACB_t *pstVcodecMmaCb);

void HAL_VCODEC_COMMON_DumpBufferDat(char *u8FileName, uint32 u32Filelen, uint64 u64PhyAddr, void *pVirAddr, uint32 u32BufSize, HAL_VCODEC_COMMON_MMACB_t *pstVcodecMmaCb);

#endif
