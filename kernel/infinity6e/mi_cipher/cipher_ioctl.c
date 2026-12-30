#include <linux/module.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_module.h"
#include "mi_cipher_datatype.h"
#include "cipher_ioctl.h"
#include "mi_print.h"
#include "mi_cipher_impl.h"

static DEFINE_MUTEX(mutex);

static MI_S32 MI_CIPHER_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_CIPHER_IMPL_Init();
    return s32Ret;
}

static MI_S32 MI_CIPHER_IOCTL_UnInit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_CIPHER_IMPL_UnInit();
    return s32Ret;
}

static MI_S32 MI_CIPHER_IOCTL_CreateHandle(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_CIPHER_IMPL_CreateHandle((MI_HANDLE *)ptr);
    return s32Ret;
}

static MI_S32 MI_CIPHER_IOCTL_DestroyHandle(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_HANDLE handle = *(MI_HANDLE *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_CIPHER_IMPL_DestroyHandle(handle);
    return s32Ret;
}

static MI_S32 MI_CIPHER_IOCTL_ConfigHandle(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_CIPHER_ConfigHandle_t *pstConfigHandleArg = (MI_CIPHER_ConfigHandle_t *)ptr;
    MI_HANDLE handle = pstConfigHandleArg->handle;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_CIPHER_IMPL_ConfigHandle(handle, &pstConfigHandleArg->pconfig);
    return s32Ret;
}

static MI_S32 MI_CIPHER_IOCTL_Encrypt(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_CIPHER_Encrypt_t *pstEncryptArg = (MI_CIPHER_Encrypt_t *)ptr;
    MI_HANDLE handle = pstEncryptArg->handle;
    void *srcAddr = pstEncryptArg->srcAddr;
    void *dstAddr = pstEncryptArg->dstAddr;
    MI_U32 u32srcByteLen = pstEncryptArg->u32srcByteLen;
    MI_U32 *pu32dstByteLen = pstEncryptArg->pu32dstByteLen;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_CIPHER_IMPL_Encrypt(handle, srcAddr, dstAddr, u32srcByteLen, pu32dstByteLen);
    return s32Ret;
}

static MI_S32 MI_CIPHER_IOCTL_Decrypt(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_CIPHER_Decrypt_t *pstDecryptArg = (MI_CIPHER_Decrypt_t *)ptr;
    MI_HANDLE handle = pstDecryptArg->handle;
    void *srcAddr = pstDecryptArg->srcAddr;
    void *dstAddr = pstDecryptArg->dstAddr;
    MI_U32 u32srcByteLen = pstDecryptArg->u32srcByteLen;
    MI_U32 *pu32dstByteLen = pstDecryptArg->pu32dstByteLen;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_CIPHER_IMPL_Decrypt(handle, srcAddr, dstAddr, u32srcByteLen, pu32dstByteLen);
    return s32Ret;
}

static MI_S32 MI_CIPHER_IOCTL_HashInit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_CIPHER_HashInit_t *pstHashInitArg = (MI_CIPHER_HashInit_t *)ptr;
    MI_CIPHER_HASH_ALGO_e eHashAlgoType = pstHashInitArg->eHashAlgoType;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_CIPHER_IMPL_HashInit(eHashAlgoType, &pstHashInitArg->hashHandle);
    return s32Ret;
}

static MI_S32 MI_CIPHER_IOCTL_HashUnInit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_CIPHER_HashUnInit_t *pstHashUnInitArg = (MI_CIPHER_HashUnInit_t *)ptr;
    MI_HANDLE hHashHandle = pstHashUnInitArg->hHashHandle;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_CIPHER_IMPL_HashUnInit(hHashHandle);
    return s32Ret;
}

static MI_S32 MI_CIPHER_IOCTL_HashUpdate(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_CIPHER_HashUpdate_t *pstHashUpdateArg = (MI_CIPHER_HashUpdate_t *)ptr;
    MI_HANDLE hHashHandle = pstHashUpdateArg->hHashHandle;
    MI_U8 *pu8InputData = pstHashUpdateArg->pu8InputData;
    MI_U32 u32IDataLen = pstHashUpdateArg->u32IDataLen;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_CIPHER_IMPL_HashUpdate(hHashHandle, pu8InputData, u32IDataLen);
    return s32Ret;
}

static MI_S32 MI_CIPHER_IOCTL_HashFinal(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_CIPHER_HashFinal_t *pstHashFinalArg = (MI_CIPHER_HashFinal_t *)ptr;
    MI_HANDLE hHashHandle = pstHashFinalArg->hHashHandle;
    MI_U8 *pu8OutputHash = pstHashFinalArg->pu8OutputHash;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_CIPHER_IMPL_HashFinal(hHashHandle, pu8OutputHash, &pstHashFinalArg->u32OutputHashLen);
    return s32Ret;
}

static MI_S32 MI_CIPHER_IOCTL_RsaPublicEncrypt(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_CIPHER_RsaPublicCrypt_t *pstRsaPublicEncryptArg = (MI_CIPHER_RsaPublicCrypt_t *)ptr;
    MI_U8 *pu8Input = pstRsaPublicEncryptArg->pu8Input;
    MI_U32 u32InLen = pstRsaPublicEncryptArg->u32InLen;
    MI_U8 *pu8Output = pstRsaPublicEncryptArg->pu8Output;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_CIPHER_IMPL_RsaPublicEncrypt(&pstRsaPublicEncryptArg->pstRsa, pu8Input, u32InLen, pu8Output, &pstRsaPublicEncryptArg->pu32OutLen);
    return s32Ret;
}

static MI_S32 MI_CIPHER_IOCTL_RsaPublicDecrypt(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_CIPHER_RsaPublicCrypt_t *pstRsaPublicDecryptArg = (MI_CIPHER_RsaPublicCrypt_t *)ptr;
    MI_U8 *pu8Input = pstRsaPublicDecryptArg->pu8Input;
    MI_U32 u32InLen = pstRsaPublicDecryptArg->u32InLen;
    MI_U8 *pu8Output = pstRsaPublicDecryptArg->pu8Output;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_CIPHER_IMPL_RsaPublicDecrypt(&pstRsaPublicDecryptArg->pstRsa, pu8Input, u32InLen, pu8Output, &pstRsaPublicDecryptArg->pu32OutLen);
    return s32Ret;
}

static MI_S32 MI_CIPHER_IOCTL_RsaPrivateEncrypt(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_CIPHER_RsaPrivateCrypt_t *pstRsaPrivateEncryptArg = (MI_CIPHER_RsaPrivateCrypt_t *)ptr;
    MI_U8 *pu8Input = pstRsaPrivateEncryptArg->pu8Input;
    MI_U32 u32InLen = pstRsaPrivateEncryptArg->u32InLen;
    MI_U8 *pu8Output = pstRsaPrivateEncryptArg->pu8Output;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_CIPHER_IMPL_RsaPrivateEncrypt(&pstRsaPrivateEncryptArg->pstRsa, pu8Input, u32InLen, pu8Output, &pstRsaPrivateEncryptArg->pu32OutLen);
    return s32Ret;
}

static MI_S32 MI_CIPHER_IOCTL_RsaPrivateDecrypt(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_CIPHER_RsaPrivateCrypt_t *pstRsaPrivateDecryptArg = (MI_CIPHER_RsaPrivateCrypt_t *)ptr;
    MI_U8 *pu8Input = pstRsaPrivateDecryptArg->pu8Input;
    MI_U32 u32InLen = pstRsaPrivateDecryptArg->u32InLen;
    MI_U8 *pu8Output = pstRsaPrivateDecryptArg->pu8Output;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_CIPHER_IMPL_RsaPrivateDecrypt(&pstRsaPrivateDecryptArg->pstRsa, pu8Input, u32InLen, pu8Output, &pstRsaPrivateDecryptArg->pu32OutLen);
    return s32Ret;
}

static MI_S32 MI_CIPHER_IOCTL_RsaSign(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_CIPHER_RsaSign_t *pstRsaSignArg = (MI_CIPHER_RsaSign_t *)ptr;
    MI_U8 *pu8InHashData = pstRsaSignArg->pu8InHashData;
    MI_U32 u32HashDataLen = pstRsaSignArg->u32HashDataLen;
    MI_U8 *pu8OutSign = pstRsaSignArg->pu8OutSign;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_CIPHER_IMPL_RsaSign(&pstRsaSignArg->pstRsaSign, pu8InHashData, u32HashDataLen, pu8OutSign, &pstRsaSignArg->pu32OutSignLen);
    return s32Ret;
}

static MI_S32 MI_CIPHER_IOCTL_RsaVerify(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_CIPHER_RsaVerify_t *pstRsaVerifyArg = (MI_CIPHER_RsaVerify_t *)ptr;
    MI_U8 *pu8InHashData = pstRsaVerifyArg->pu8InHashData;
    MI_U32 u32HashDataLen = pstRsaVerifyArg->u32HashDataLen;
    MI_U8 *pu8InSign = pstRsaVerifyArg->pu8InSign;
    MI_U32 u32InSignLen = pstRsaVerifyArg->u32InSignLen;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_CIPHER_IMPL_RsaVerify(&pstRsaVerifyArg->pstRsaVerify, pu8InHashData, u32HashDataLen, pu8InSign, u32InSignLen);
    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t ioctl_table[] = {
    MI_CIPHER_IOCTL_Init,
    MI_CIPHER_IOCTL_UnInit,
    MI_CIPHER_IOCTL_CreateHandle,
    MI_CIPHER_IOCTL_DestroyHandle,
    MI_CIPHER_IOCTL_ConfigHandle,
    MI_CIPHER_IOCTL_Encrypt,
    MI_CIPHER_IOCTL_Decrypt,
    MI_CIPHER_IOCTL_HashInit,
    MI_CIPHER_IOCTL_HashUnInit,
    MI_CIPHER_IOCTL_HashUpdate,
    MI_CIPHER_IOCTL_HashFinal,
    MI_CIPHER_IOCTL_RsaPublicEncrypt,
    MI_CIPHER_IOCTL_RsaPublicDecrypt,
    MI_CIPHER_IOCTL_RsaPrivateEncrypt,
    MI_CIPHER_IOCTL_RsaPrivateDecrypt,
    MI_CIPHER_IOCTL_RsaSign,
    MI_CIPHER_IOCTL_RsaVerify,
};

static void mi_cipher_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
}

static void mi_cipher_process_init(MI_COMMON_Client_t *client)
{
    MI_COMMON_Print("client [%d] connected\n", client->pid);
}

static void mi_cipher_process_exit(MI_COMMON_Client_t *client)
{
    MI_COMMON_Print("client [%d] disconnected\n", client->pid);
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("sigmastar");

MI_MODULE_DECLARE(cipher, "20210913182223", ioctl_table, ARRAY_SIZE(ioctl_table), mi_cipher_insmod, mi_cipher_process_init, mi_cipher_process_exit, NULL, NULL);
