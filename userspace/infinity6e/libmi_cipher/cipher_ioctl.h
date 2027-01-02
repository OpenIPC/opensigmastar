#ifndef _CIPHER_IOCTL_H_
#define _CIPHER_IOCTL_H_

#include <sys/ioctl.h>

typedef struct MI_CIPHER_ConfigHandle_s
{
    MI_HANDLE handle;
    MI_CIPHER_Config_t pconfig;
} MI_CIPHER_ConfigHandle_t;

typedef struct MI_CIPHER_Encrypt_s
{
    MI_HANDLE handle;
    void *srcAddr;
    void *dstAddr;
    MI_U32 u32srcByteLen;
    MI_U32 *pu32dstByteLen;
} MI_CIPHER_Encrypt_t;

typedef struct MI_CIPHER_Decrypt_s
{
    MI_HANDLE handle;
    void *srcAddr;
    void *dstAddr;
    MI_U32 u32srcByteLen;
    MI_U32 *pu32dstByteLen;
} MI_CIPHER_Decrypt_t;

typedef struct MI_CIPHER_HashInit_s
{
    MI_CIPHER_HASH_ALGO_e eHashAlgoType;
    MI_HANDLE hashHandle;
} MI_CIPHER_HashInit_t;

typedef struct MI_CIPHER_HashUnInit_s
{
    MI_HANDLE hHashHandle;
} MI_CIPHER_HashUnInit_t;

typedef struct MI_CIPHER_HashUpdate_s
{
    MI_HANDLE hHashHandle;
    MI_U8 *pu8InputData;
    MI_U32 u32IDataLen;
} MI_CIPHER_HashUpdate_t;

typedef struct MI_CIPHER_HashFinal_s
{
    MI_HANDLE hHashHandle;
    MI_U8 *pu8OutputHash;
    MI_U32 u32OutputHashLen;
} MI_CIPHER_HashFinal_t;

typedef struct MI_CIPHER_RsaPublicCrypt_s
{
    MI_CIPHER_RSA_PUB_ENC_t pstRsa;
    MI_U8 *pu8Input;
    MI_U32 u32InLen;
    MI_U8 *pu8Output;
    MI_U32 pu32OutLen;
} MI_CIPHER_RsaPublicCrypt_t;

typedef struct MI_CIPHER_RsaPrivateCrypt_s
{
    MI_CIPHER_RSA_PRI_ENC_t pstRsa;
    MI_U8 *pu8Input;
    MI_U32 u32InLen;
    MI_U8 *pu8Output;
    MI_U32 pu32OutLen;
} MI_CIPHER_RsaPrivateCrypt_t;

typedef struct MI_CIPHER_RsaSign_s
{
    MI_CIPHER_RSA_SIGN_t pstRsaSign;
    MI_U8 *pu8InHashData;
    MI_U32 u32HashDataLen;
    MI_U8 *pu8OutSign;
    MI_U32 pu32OutSignLen;
} MI_CIPHER_RsaSign_t;

typedef struct MI_CIPHER_RsaVerify_s
{
    MI_CIPHER_RSA_VERIFY_t pstRsaVerify;
    MI_U8 *pu8InHashData;
    MI_U32 u32HashDataLen;
    MI_U8 *pu8InSign;
    MI_U32 u32InSignLen;
} MI_CIPHER_RsaVerify_t;

#define MI_CIPHER_INIT                _IO('i', 0)
#define MI_CIPHER_UNINIT              _IO('i', 1)
#define MI_CIPHER_CREATE_HANDLE       _IOWR('i', 2, MI_HANDLE)
#define MI_CIPHER_DESTROY_HANDLE      _IOW('i', 3, MI_HANDLE)
#define MI_CIPHER_CONFIG_HANDLE       _IOW('i', 4, MI_CIPHER_ConfigHandle_t)
#define MI_CIPHER_ENCRYPT             _IOWR('i', 5, MI_CIPHER_Encrypt_t)
#define MI_CIPHER_DECRYPT             _IOWR('i', 6, MI_CIPHER_Decrypt_t)
#define MI_CIPHER_HASH_INIT           _IOWR('i', 7, MI_CIPHER_HashInit_t)
#define MI_CIPHER_HASH_UN_INIT        _IOW('i', 8, MI_CIPHER_HashUnInit_t)
#define MI_CIPHER_HASH_UPDATE         _IOWR('i', 9, MI_CIPHER_HashUpdate_t)
#define MI_CIPHER_HASH_FINAL          _IOWR('i', 10, MI_CIPHER_HashFinal_t)
#define MI_CIPHER_RSA_PUBLIC_ENCRYPT  _IOWR('i', 11, MI_CIPHER_RsaPublicCrypt_t)
#define MI_CIPHER_RSA_PUBLIC_DECRYPT  _IOWR('i', 12, MI_CIPHER_RsaPublicCrypt_t)
#define MI_CIPHER_RSA_PRIVATE_ENCRYPT _IOWR('i', 13, MI_CIPHER_RsaPrivateCrypt_t)
#define MI_CIPHER_RSA_PRIVATE_DECRYPT _IOWR('i', 14, MI_CIPHER_RsaPrivateCrypt_t)
#define MI_CIPHER_RSA_SIGN            _IOWR('i', 15, MI_CIPHER_RsaSign_t)
#define MI_CIPHER_RSA_VERIFY          _IOWR('i', 16, MI_CIPHER_RsaVerify_t)

#endif
