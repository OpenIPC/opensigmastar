#define MI_MODULE_NAME "cipher"

#include "mi_common_datatype.h"
#include "mi_cipher_datatype.h"
#include "mi_cipher.h"
#include "mi_print.h"
#include "mi_syscall.h"
#include "cipher_ioctl.h"

MI_MODULE_DEFINE()

MI_S32 MI_CIPHER_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_VOID(MI_CIPHER_INIT);
    return s32Ret;
}

MI_S32 MI_CIPHER_Uninit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_VOID(MI_CIPHER_UNINIT);
    return s32Ret;
}

MI_S32 MI_CIPHER_CreateHandle(MI_HANDLE *phandle)
{
    MI_S32 s32Ret = -1608900590;
    MI_HANDLE hHandle = -1;

    s32Ret = MI_SYSCALL(MI_CIPHER_CREATE_HANDLE, &hHandle);
    *phandle = hHandle;
    return s32Ret;
}

MI_S32 MI_CIPHER_DestroyHandle(MI_HANDLE handle)
{
    MI_S32 s32Ret = -1608900590;

    s32Ret = MI_SYSCALL(MI_CIPHER_DESTROY_HANDLE, &handle);
    return s32Ret;
}

MI_S32 MI_CIPHER_ConfigHandle(MI_HANDLE handle, MI_CIPHER_Config_t *pconfig)
{
    MI_S32 s32Ret = -1608900590;
    MI_CIPHER_ConfigHandle_t stConfigHandle;

    memset(&stConfigHandle, 0, sizeof(MI_CIPHER_ConfigHandle_t));
    stConfigHandle.handle = handle;
    memcpy(&stConfigHandle.pconfig, pconfig, sizeof(MI_CIPHER_Config_t));
    s32Ret = MI_SYSCALL(MI_CIPHER_CONFIG_HANDLE, &stConfigHandle);
    return s32Ret;
}

MI_S32 MI_CIPHER_Encrypt(MI_HANDLE handle, void *srcAddr, void *dstAddr, MI_U32 u32srcByteLen, MI_U32 *pu32dstByteLen)
{
    MI_S32 s32Ret = -1608900590;
    MI_CIPHER_Encrypt_t stEncryptParam;

    if (srcAddr == NULL || dstAddr == NULL || u32srcByteLen == 0)
    {
        DBG_ERR(84, "input MI_CIPHER_ERR_ILLEGAL_PARAM \n");
        return -1608900605;
    }
    memset(&stEncryptParam, 0, sizeof(MI_CIPHER_Encrypt_t));
    stEncryptParam.handle = handle;
    stEncryptParam.u32srcByteLen = u32srcByteLen;
    stEncryptParam.srcAddr = srcAddr;
    stEncryptParam.dstAddr = dstAddr;
    stEncryptParam.pu32dstByteLen = pu32dstByteLen;
    s32Ret = MI_SYSCALL(MI_CIPHER_ENCRYPT, &stEncryptParam);
    return s32Ret;
}

MI_S32 MI_CIPHER_Decrypt(MI_HANDLE handle, void *srcAddr, void *dstAddr, MI_U32 u32srcByteLen, MI_U32 *pu32dstByteLen)
{
    MI_S32 s32Ret = -1608900590;
    MI_CIPHER_Decrypt_t stDecryptParam;

    if (srcAddr == NULL || dstAddr == NULL || u32srcByteLen == 0)
    {
        DBG_ERR(106, "input MI_CIPHER_ERR_ILLEGAL_PARAM \n");
        return -1608900605;
    }
    stDecryptParam.handle = handle;
    stDecryptParam.u32srcByteLen = u32srcByteLen;
    stDecryptParam.srcAddr = srcAddr;
    stDecryptParam.dstAddr = dstAddr;
    stDecryptParam.pu32dstByteLen = pu32dstByteLen;
    s32Ret = MI_SYSCALL(MI_CIPHER_DECRYPT, &stDecryptParam);
    return s32Ret;
}

MI_S32 MI_CIPHER_HashInit(MI_CIPHER_HASH_ALGO_e eHashAlgoType, MI_HANDLE *pHashHandle)
{
    MI_S32 s32Ret = -1608900590;
    MI_CIPHER_HashInit_t stHashInitParam;

    if (pHashHandle == NULL)
    {
        DBG_ERR(127, "input MI_CIPHER_ERR_ILLEGAL_PARAM \n");
        return -1608900605;
    }
    memset(&stHashInitParam, 0, sizeof(MI_CIPHER_HashInit_t));
    stHashInitParam.eHashAlgoType = eHashAlgoType;
    s32Ret = MI_SYSCALL(MI_CIPHER_HASH_INIT, &stHashInitParam);
    if (s32Ret == MI_SUCCESS)
    {
        *pHashHandle = stHashInitParam.hashHandle;
    }
    return s32Ret;
}

MI_S32 MI_CIPHER_HashUnInit(MI_HANDLE hHashHandle)
{
    MI_S32 s32Ret = -1608900590;
    MI_CIPHER_HashUnInit_t stHashUnInitParam;

    memset(&stHashUnInitParam, 0, 4);
    stHashUnInitParam.hHashHandle = hHashHandle;
    s32Ret = MI_SYSCALL(MI_CIPHER_HASH_UN_INIT, &stHashUnInitParam);
    return s32Ret;
}

MI_S32 MI_CIPHER_HashUpdate(MI_HANDLE hHashHandle, MI_U8 *pu8InputData, MI_U32 u32IDataLen)
{
    MI_S32 s32Ret = -1608900590;
    MI_CIPHER_HashUpdate_t stHashUpdateParam;

    memset(&stHashUpdateParam, 0, sizeof(MI_CIPHER_HashUpdate_t));
    stHashUpdateParam.hHashHandle = hHashHandle;
    stHashUpdateParam.pu8InputData = pu8InputData;
    stHashUpdateParam.u32IDataLen = u32IDataLen;
    s32Ret = MI_SYSCALL(MI_CIPHER_HASH_UPDATE, &stHashUpdateParam);
    return s32Ret;
}

MI_S32 MI_CIPHER_HashFinal(MI_HANDLE hHashHandle, MI_U8 *pu8OutputHash, MI_U32 *pu32OutputHashLen)
{
    MI_S32 s32Ret = -1608900590;
    MI_CIPHER_HashFinal_t stHashFinalParam;

    if (pu8OutputHash == NULL || pu32OutputHashLen == NULL)
    {
        DBG_ERR(176, "input MI_CIPHER_ERR_ILLEGAL_PARAM \n");
        return -1608900605;
    }
    memset(&stHashFinalParam, 0, sizeof(MI_CIPHER_HashFinal_t));
    stHashFinalParam.hHashHandle = hHashHandle;
    stHashFinalParam.pu8OutputHash = pu8OutputHash;
    s32Ret = MI_SYSCALL(MI_CIPHER_HASH_FINAL, &stHashFinalParam);
    if (s32Ret == MI_SUCCESS)
    {
        *pu32OutputHashLen = stHashFinalParam.u32OutputHashLen;
    }
    return s32Ret;
}

MI_S32 MI_CIPHER_RsaPublicEncrypt(MI_CIPHER_RSA_PUB_ENC_t *pstRsaEncrypt, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen)
{
    MI_S32 s32Ret = -1608900590;
    MI_CIPHER_RsaPublicCrypt_t stRsaPublicEncrypt;

    if (pstRsaEncrypt == NULL || pu8Input == NULL || pu8Output == NULL)
    {
        DBG_ERR(199, "input MI_CIPHER_ERR_ILLEGAL_PARAM \n");
        return -1608900605;
    }
    memset(&stRsaPublicEncrypt, 0, sizeof(MI_CIPHER_RsaPublicCrypt_t));
    memcpy(&stRsaPublicEncrypt.pstRsa, pstRsaEncrypt, sizeof(MI_CIPHER_RSA_PUB_ENC_t));
    stRsaPublicEncrypt.pu8Input = pu8Input;
    stRsaPublicEncrypt.u32InLen = u32InLen;
    stRsaPublicEncrypt.pu8Output = pu8Output;
    s32Ret = MI_SYSCALL(MI_CIPHER_RSA_PUBLIC_ENCRYPT, &stRsaPublicEncrypt);
    *pu32OutLen = stRsaPublicEncrypt.pu32OutLen;
    return s32Ret;
}

MI_S32 MI_CIPHER_RsaPublicDecrypt(MI_CIPHER_RSA_PUB_ENC_t *pstRsaDecrypt, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen)
{
    MI_S32 s32Ret = -1608900590;
    MI_CIPHER_RsaPublicCrypt_t stRsaPublicDecrypt;

    if (pstRsaDecrypt == NULL || pu8Input == NULL || pu8Output == NULL)
    {
        DBG_ERR(221, "input MI_CIPHER_ERR_ILLEGAL_PARAM \n");
        return -1608900605;
    }
    memset(&stRsaPublicDecrypt, 0, sizeof(MI_CIPHER_RsaPublicCrypt_t));
    memcpy(&stRsaPublicDecrypt.pstRsa, pstRsaDecrypt, sizeof(MI_CIPHER_RSA_PUB_ENC_t));
    stRsaPublicDecrypt.pu8Input = pu8Input;
    stRsaPublicDecrypt.u32InLen = u32InLen;
    stRsaPublicDecrypt.pu8Output = pu8Output;
    s32Ret = MI_SYSCALL(MI_CIPHER_RSA_PUBLIC_DECRYPT, &stRsaPublicDecrypt);
    *pu32OutLen = stRsaPublicDecrypt.pu32OutLen;
    return s32Ret;
}

MI_S32 MI_CIPHER_RsaPrivateEncrypt(MI_CIPHER_RSA_PRI_ENC_t *pstRsaEncrypt, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen)
{
    MI_S32 s32Ret = -1608900590;
    MI_CIPHER_RsaPrivateCrypt_t stRsaPrivateEncrypt;

    if (pstRsaEncrypt == NULL || pu8Input == NULL || pu8Output == NULL)
    {
        DBG_ERR(244, "input MI_CIPHER_ERR_ILLEGAL_PARAM \n");
        return -1608900605;
    }
    memset(&stRsaPrivateEncrypt, 0, sizeof(MI_CIPHER_RsaPrivateCrypt_t));
    memcpy(&stRsaPrivateEncrypt.pstRsa, pstRsaEncrypt, sizeof(MI_CIPHER_RSA_PRI_ENC_t));
    stRsaPrivateEncrypt.pu8Input = pu8Input;
    stRsaPrivateEncrypt.u32InLen = u32InLen;
    stRsaPrivateEncrypt.pu8Output = pu8Output;
    s32Ret = MI_SYSCALL(MI_CIPHER_RSA_PRIVATE_ENCRYPT, &stRsaPrivateEncrypt);
    *pu32OutLen = stRsaPrivateEncrypt.pu32OutLen;
    return s32Ret;
}

MI_S32 MI_CIPHER_RsaPrivateDecrypt(MI_CIPHER_RSA_PRI_ENC_t *pstRsaDecrypt, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen)
{
    MI_S32 s32Ret = -1608900590;
    MI_CIPHER_RsaPrivateCrypt_t stRsaPrivateDecrypt;

    if (pstRsaDecrypt == NULL || pu8Input == NULL || pu8Output == NULL)
    {
        DBG_ERR(266, "input MI_CIPHER_ERR_ILLEGAL_PARAM \n");
        return -1608900605;
    }
    memset(&stRsaPrivateDecrypt, 0, sizeof(MI_CIPHER_RsaPrivateCrypt_t));
    memcpy(&stRsaPrivateDecrypt.pstRsa, pstRsaDecrypt, sizeof(MI_CIPHER_RSA_PRI_ENC_t));
    stRsaPrivateDecrypt.pu8Input = pu8Input;
    stRsaPrivateDecrypt.u32InLen = u32InLen;
    stRsaPrivateDecrypt.pu8Output = pu8Output;
    s32Ret = MI_SYSCALL(MI_CIPHER_RSA_PRIVATE_DECRYPT, &stRsaPrivateDecrypt);
    *pu32OutLen = stRsaPrivateDecrypt.pu32OutLen;
    return s32Ret;
}

MI_S32 MI_CIPHER_RsaSign(MI_CIPHER_RSA_SIGN_t *pstRsaSign, MI_U8 *pu8InHashData, MI_U32 u32HashDataLen, MI_U8 *pu8OutSign, MI_U32 *pu32OutSignLen)
{
    MI_S32 s32Ret = -1608900590;
    MI_CIPHER_RsaSign_t stRsaSignParam;

    if (pstRsaSign == NULL || pu8InHashData == NULL || pu8OutSign == NULL)
    {
        puts("input MI_CIPHER_ERR_ILLEGAL_PARAM ");
        return -1608900605;
    }
    memset(&stRsaSignParam, 0, sizeof(MI_CIPHER_RsaSign_t));
    memcpy(&stRsaSignParam.pstRsaSign, pstRsaSign, sizeof(MI_CIPHER_RSA_SIGN_t));
    stRsaSignParam.pu8InHashData = pu8InHashData;
    stRsaSignParam.u32HashDataLen = u32HashDataLen;
    stRsaSignParam.pu8OutSign = pu8OutSign;
    stRsaSignParam.pu8OutSign = pu8OutSign;
    s32Ret = MI_SYSCALL(MI_CIPHER_RSA_SIGN, &stRsaSignParam);
    *pu32OutSignLen = stRsaSignParam.pu32OutSignLen;
    return s32Ret;
}

MI_S32 MI_CIPHER_RsaVerify(MI_CIPHER_RSA_VERIFY_t *pstRsaVerify, MI_U8 *pu8InHashData, MI_U32 u32HashDataLen, MI_U8 *pu8InSign, MI_U32 u32InSignLen)
{
    MI_S32 s32Ret = -1608900590;
    MI_CIPHER_RsaVerify_t stRsaVerifyParam;

    if (pstRsaVerify == NULL || pu8InHashData == NULL || pu8InSign == NULL)
    {
        DBG_ERR(310, "input MI_CIPHER_ERR_ILLEGAL_PARAM \n");
        return -1608900605;
    }
    memset(&stRsaVerifyParam, 0, sizeof(MI_CIPHER_RsaVerify_t));
    memcpy(&stRsaVerifyParam.pstRsaVerify, pstRsaVerify, sizeof(MI_CIPHER_RSA_VERIFY_t));
    stRsaVerifyParam.pu8InHashData = pu8InHashData;
    stRsaVerifyParam.u32HashDataLen = u32HashDataLen;
    stRsaVerifyParam.pu8InSign = pu8InSign;
    stRsaVerifyParam.u32InSignLen = u32InSignLen;
    s32Ret = MI_SYSCALL(MI_CIPHER_RSA_VERIFY, &stRsaVerifyParam);
    return s32Ret;
}

MI_S32 MI_CIPHER_InitDev(MI_CIPHER_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = _MI_WRAPPER_DEVICE_Open();
    if (s32Ret < 0)
    {
        return 31;
    }
    s32Ret = MI_SYSCALL_VOID(MI_CIPHER_INIT);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYSCALL_CLOSE();
    }
    return s32Ret;
}

MI_S32 MI_CIPHER_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32CloseRet;

    s32Ret = MI_SYSCALL_VOID(MI_CIPHER_UNINIT);
    s32CloseRet = MI_SYSCALL_CLOSE();
    return s32Ret != MI_SUCCESS ? s32Ret : s32CloseRet;
}
