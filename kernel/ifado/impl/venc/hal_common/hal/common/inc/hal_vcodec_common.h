#ifndef _IMPL_VENC_HAL_COMMON_HAL_COMMON_INC_HAL_VCODEC_COMMON_H_
#define _IMPL_VENC_HAL_COMMON_HAL_COMMON_INC_HAL_VCODEC_COMMON_H_

#include "mhve_def.h"

enum E_VCODEC_TYPE_e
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

typedef enum E_VCODEC_TYPE_e E_VCODEC_TYPE;

typedef enum
{
    E_VENC_HAL_DEFAULT_PARAM_TYPE_RC = 0,
    E_VENC_HAL_DEFAULT_PARAM_TYPE_DEFLICKER = 1,
    E_VENC_HAL_DEFAULT_PARAM_TYPE_TRANS = 2,
    E_VENC_HAL_DEFAULT_PARAM_TYPE_DBLK = 3,
    E_VENC_HAL_DEFAULT_PARAM_TYPE_MAX,
} E_VENC_HalDefaultParamType_e;

typedef struct
{
    void *pMmaHandle;
    int32 (*Alloc)(void *, uint32, uchar *, uchar *, uint32, uint64 *);
    int32 (*Free)(void *, uint32, uint64);
    void *(*Map)(uint64, uint32, uchar);
    void (*Unmap)(void *);
    int32 (*Flush)(void *, uint32);
    int32 (*GetMMaHeapName)(uchar *, uint32, uint32);
    int32 (*SetMiuProtectMMa)(uchar *, uint32 *, uint32, uchar);
} EncMMACB;

void VenLogOut(char *pu8Fmt, ...);

void VenLogE(char *pu8Fmt, ...);

void VenLogW(char *pu8Fmt, ...);

void VenLogKmsg(char *pu8Fmt, ...);

void HalVcodecDumpRegx16(void *pBaseAddr, const char *pu8Msg);

void HalVcodecDumpRegx32(void *pBaseAddr, const char *pu8Msg);

void HalVcodecDumpBuffer(char *u8FileName, uint32 u32Filelen, uint64 u64PhyAddr, void *pVirAddr, uint32 u32BufSize, EncMMACB *pstVcodecMmaCb);

#endif
