#ifndef _CIPHER_IOCTL_H_
#define _CIPHER_IOCTL_H_

#include "mi_cipher_datatype.h"
#include "mi_common_datatype.h"

struct MI_CIPHER_ConfigHandle_s
{
    MI_HANDLE handle;
    MI_CIPHER_Config_t pconfig;
};

typedef struct MI_CIPHER_ConfigHandle_s MI_CIPHER_ConfigHandle_t;

struct MI_CIPHER_Encrypt_s
{
    MI_HANDLE handle;
    void *srcAddr;
    void *dstAddr;
    MI_U32 u32srcByteLen;
    MI_U32 *pu32dstByteLen;
};

typedef struct MI_CIPHER_Encrypt_s MI_CIPHER_Encrypt_t;

struct MI_CIPHER_Decrypt_s
{
    MI_HANDLE handle;
    void *srcAddr;
    void *dstAddr;
    MI_U32 u32srcByteLen;
    MI_U32 *pu32dstByteLen;
};

typedef struct MI_CIPHER_Decrypt_s MI_CIPHER_Decrypt_t;

struct MI_CIPHER_HashInit_s
{
    MI_CIPHER_HASH_ALGO_e eHashAlgoType;
    MI_HANDLE hashHandle;
};

typedef struct MI_CIPHER_HashInit_s MI_CIPHER_HashInit_t;

struct MI_CIPHER_HashUnInit_s
{
    MI_HANDLE hHashHandle;
};

typedef struct MI_CIPHER_HashUnInit_s MI_CIPHER_HashUnInit_t;

struct MI_CIPHER_HashUpdate_s
{
    MI_HANDLE hHashHandle;
    MI_U8 *pu8InputData;
    MI_U32 u32IDataLen;
};

typedef struct MI_CIPHER_HashUpdate_s MI_CIPHER_HashUpdate_t;

struct MI_CIPHER_HashFinal_s
{
    MI_HANDLE hHashHandle;
    MI_U8 *pu8OutputHash;
    MI_U32 u32OutputHashLen;
};

typedef struct MI_CIPHER_HashFinal_s MI_CIPHER_HashFinal_t;

struct MI_CIPHER_RsaPublicCrypt_s
{
    MI_CIPHER_RSA_PUB_ENC_t pstRsa;
    MI_U8 *pu8Input;
    MI_U32 u32InLen;
    MI_U8 *pu8Output;
    MI_U32 pu32OutLen;
};

typedef struct MI_CIPHER_RsaPublicCrypt_s MI_CIPHER_RsaPublicCrypt_t;

struct MI_CIPHER_RsaPrivateCrypt_s
{
    MI_CIPHER_RSA_PRI_ENC_t pstRsa;
    MI_U8 *pu8Input;
    MI_U32 u32InLen;
    MI_U8 *pu8Output;
    MI_U32 pu32OutLen;
};

typedef struct MI_CIPHER_RsaPrivateCrypt_s MI_CIPHER_RsaPrivateCrypt_t;

struct MI_CIPHER_RsaSign_s
{
    MI_CIPHER_RSA_SIGN_t pstRsaSign;
    MI_U8 *pu8InHashData;
    MI_U32 u32HashDataLen;
    MI_U8 *pu8OutSign;
    MI_U32 pu32OutSignLen;
};

typedef struct MI_CIPHER_RsaSign_s MI_CIPHER_RsaSign_t;

struct MI_CIPHER_RsaVerify_s
{
    MI_CIPHER_RSA_VERIFY_t pstRsaVerify;
    MI_U8 *pu8InHashData;
    MI_U32 u32HashDataLen;
    MI_U8 *pu8InSign;
    MI_U32 u32InSignLen;
};

typedef struct MI_CIPHER_RsaVerify_s MI_CIPHER_RsaVerify_t;

#endif
