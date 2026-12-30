#ifndef _MI_CIPHER_IMPL_H_
#define _MI_CIPHER_IMPL_H_

#include <linux/mutex.h>
#include "mdrv_cipher.h"
#include "mi_cipher_datatype.h"
#include "mi_common_datatype.h"
#include "mi_sys_internal.h"

struct mutex;

typedef enum
{
    E_MI_CIPHER_DEVICE_UNINIT = 0,
    E_MI_CIPHER_DEVICE_INIT = 1,
    E_MI_CIPHER_DEVICE_START = 2,
    E_MI_CIPHER_DEVICE_STOP = 3,
} MI_CIPHER_Device_Status_e;

typedef enum
{
    E_MI_CIPHER_HashWorkMode_User = 0,
    E_MI_CIPHER_HashWorkMode_Kernel = 1,
} MI_CIPHER_Hash_WorkMode_e;

struct MI_CIPHER_Device_s
{
    MI_U32 u32DeviceId;
    MI_CIPHER_Device_Status_e eStatus;
    MI_SYS_DRV_HANDLE hDevHandle;
    struct mutex mtx;
};

typedef struct MI_CIPHER_Device_s MI_CIPHER_Device_t;

struct MI_CIPHER_ResMgr_s
{
    MI_S32 s32InitCnt;
    MI_CIPHER_Device_t stCipherDev;
};

typedef struct MI_CIPHER_ResMgr_s MI_CIPHER_ResMgr_t;

struct MI_CIPHER_MMZ_BUF_s
{
    MI_U8 bufname[12];
    MI_U32 u32bufsize;
    void *u32viraddr;
    MI_PHY phyaddr;
};

typedef struct MI_CIPHER_MMZ_BUF_s MI_CIPHER_MMZ_BUF_t;

struct MI_CIPHER_AES_Mgr_s
{
    MDRV_AES_HANDLE stAesData;
    MI_U32 hHandle;
    MI_BOOL bIsUsed;
};

typedef struct MI_CIPHER_AES_Mgr_s MI_CIPHER_AES_Mgr_t;

struct MI_CIPHER_HASH_Mgr_s
{
    MI_U32 hHandle;
    MI_BOOL bIsUsed;
    MI_CIPHER_HASH_ALGO_e enShaType;
    MI_U32 u32TotalDataLen;
    MI_U32 u32ShaVal[8];
    MI_U32 u32ShaLen;
    MI_U8 u8LastBlock[64];
    MI_U32 u8LastBlockSize;
    MI_CIPHER_Hash_WorkMode_e eWorkMode;
    MI_CIPHER_MMZ_BUF_t stMMZBuffer;
};

typedef struct MI_CIPHER_HASH_Mgr_s MI_CIPHER_HASH_Mgr_t;

MI_S32 MI_CIPHER_IMPL_Init(void);

MI_S32 MI_CIPHER_IMPL_UnInit(void);

MI_S32 MI_CIPHER_IMPL_CreateHandle(MI_HANDLE *phandle);

MI_S32 MI_CIPHER_IMPL_DestroyHandle(MI_HANDLE handle);

MI_S32 MI_CIPHER_IMPL_ConfigHandle(MI_HANDLE handle, MI_CIPHER_Config_t *pconfig);

MI_S32 MI_CIPHER_IMPL_Encrypt(MI_HANDLE handle, void *srcAddr, void *dstAddr, MI_U32 u32srcByteLen, MI_U32 *pu32dstByteLen);

MI_S32 MI_CIPHER_IMPL_Decrypt(MI_HANDLE handle, void *srcAddr, void *dstAddr, MI_U32 u32srcByteLen, MI_U32 *pu32dstByteLen);

MI_S32 MI_CIPHER_IMPL_HashInit(MI_CIPHER_HASH_ALGO_e eHashAlgoType, MI_HANDLE *pHashHandle);

MI_S32 MI_CIPHER_IMPL_HashUnInit(MI_HANDLE hHashHandle);

MI_S32 MI_CIPHER_IMPL_HashUpdate(MI_HANDLE hHashHandle, MI_U8 *pu8InputData, MI_U32 u32IDataLen);

MI_S32 MI_CIPHER_IMPL_HashFinal(MI_HANDLE hHashHandle, MI_U8 *pu8OutputHash, MI_U32 *pu32OutputHashLen);

MI_S32 MI_CIPHER_IMPL_RsaPublicEncrypt(MI_CIPHER_RSA_PUB_ENC_t *pstRsa, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen);

MI_S32 MI_CIPHER_IMPL_RsaPrivateDecrypt(MI_CIPHER_RSA_PRI_ENC_t *pstRsa, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen);

MI_S32 MI_CIPHER_IMPL_RsaPrivateEncrypt(MI_CIPHER_RSA_PRI_ENC_t *pstRsa, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen);

MI_S32 MI_CIPHER_IMPL_RsaPublicDecrypt(MI_CIPHER_RSA_PUB_ENC_t *pstRsa, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen);

MI_S32 MI_CIPHER_IMPL_RsaSign(MI_CIPHER_RSA_SIGN_t *pstRsaSign, MI_U8 *pu8InHashData, MI_U32 u32HashDataLen, MI_U8 *pu8OutSign, MI_U32 *pu32OutSignLen);

MI_S32 MI_CIPHER_IMPL_RsaVerify(MI_CIPHER_RSA_VERIFY_t *pstRsaVerify, MI_U8 *pu8InHashData, MI_U32 u32HashDataLen, MI_U8 *pu8InSign, MI_U32 u32InSignLen);

#endif
