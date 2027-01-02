#include "mi_cipher.h"
#include "mi_cryptodev.h"

typedef struct
{
    int fd;
    struct session_op sess;
    U32 alignmask;
    CipherConfig_t config;
    enum cryptodev_crypto_op_t cipher;
} CipherHandle;

MI_RET MI_CIPHER_Init(void)
{
    return MI_RET_SUCCESS;
}

MI_RET MI_CIPHER_UnInit(void)
{
    return MI_RET_SUCCESS;
}

MI_RET MI_CIPHER_CreateHandle(CIPHER_HANDLE *handle)
{
    CipherHandle *ciperHandle;

    ciperHandle = malloc(sizeof(CipherHandle));
    if (ciperHandle == NULL)
    {
        LOG_ERROR(DBG_MODULE_SYS, " %s: malloc failed\n", __func__);
        return MI_RET_FAIL;
    }

    ciperHandle->fd = open("/dev/crypto", O_RDWR, 0);
    if (ciperHandle->fd < 0)
    {
        LOG_ERROR(DBG_MODULE_SYS, " %s: open /dev/crypto failed\n", __func__);
        free(ciperHandle);
        return MI_RET_FAIL;
    }

    *handle = ciperHandle;
    return MI_RET_SUCCESS;
}

MI_RET MI_CIPHER_DestroyHandle(CIPHER_HANDLE handle)
{
    CipherHandle *ciperHandle = handle;

    if (handle == NULL)
    {
        LOG_ERROR(DBG_MODULE_SYS, " %s: param is invalid\n", __func__);
        return MI_RET_FAIL;
    }

    if (ciperHandle->fd > 0)
    {
        if (ioctl(ciperHandle->fd, CIOCFSESSION, &ciperHandle->sess.ses))
            LOG_ERROR(DBG_MODULE_SYS, " %s: ioctl CIOCFSESSION failed\n", __func__);
        close(ciperHandle->fd);
        ciperHandle->fd = -1;
    }

    free(ciperHandle);
    return MI_RET_SUCCESS;
}

MI_RET MI_CIPHER_ConfigHandle(CIPHER_HANDLE handle, CipherConfig_t *config)
{
    CipherHandle *ciperHandle = handle;

    if (handle == NULL || config == NULL)
    {
        LOG_ERROR(DBG_MODULE_SYS, " %s: param is invalid\n", __func__);
        return MI_RET_FAIL;
    }

    memcpy(&ciperHandle->config, config, sizeof(CipherConfig_t));
    switch (config->alg)
    {
    case ALG_AES_ECB:
    default:
        ciperHandle->cipher = CRYPTO_AES_ECB;
        break;
    case ALG_AES_CBC:
        ciperHandle->cipher = CRYPTO_AES_CBC;
        break;
    case ALG_AES_CTR:
        ciperHandle->cipher = CRYPTO_AES_CTR;
        break;
    }

    memset(&ciperHandle->sess, 0, sizeof(ciperHandle->sess));
    ciperHandle->alignmask = 15;
    ciperHandle->sess.cipher = ciperHandle->cipher;
    ciperHandle->sess.keylen = 16;
    ciperHandle->sess.key = ciperHandle->config.key;
    if (ioctl(ciperHandle->fd, CIOCGSESSION, &ciperHandle->sess))
    {
        LOG_ERROR(DBG_MODULE_SYS, " %s: ioctl CIOCGSESSION failed\n", __func__);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_CIPHER_Encrypt(CIPHER_HANDLE handle, void *srcAddr, void *dstAddr, U32 len)
{
    CipherHandle *ciperHandle = handle;
    struct crypt_op cryp;
    void *p;

    if (srcAddr == NULL || dstAddr == NULL || len == 0)
    {
        LOG_ERROR(DBG_MODULE_SYS, " %s: param is invalid\n", __func__);
        return MI_RET_FAIL;
    }

    if (ciperHandle->alignmask)
    {
        p = (void *)(((unsigned long)srcAddr + ciperHandle->alignmask) & ~ciperHandle->alignmask);
        if (srcAddr != p)
        {
            LOG_ERROR(DBG_MODULE_SYS, " %s: src text is not aligned\n", __func__);
            return MI_RET_FAIL;
        }
        p = (void *)(((unsigned long)dstAddr + ciperHandle->alignmask) & ~ciperHandle->alignmask);
        if (dstAddr != p)
        {
            LOG_ERROR(DBG_MODULE_SYS, " %s: dst text is not aligned\n", __func__);
            return MI_RET_FAIL;
        }
    }

    memset(&cryp, 0, sizeof(cryp));
    cryp.ses = ciperHandle->sess.ses;
    cryp.len = len;
    cryp.src = srcAddr;
    cryp.dst = dstAddr;
    cryp.iv = ciperHandle->config.iv;
    cryp.op = COP_ENCRYPT;
    if (ioctl(ciperHandle->fd, CIOCCRYPT, &cryp))
    {
        LOG_ERROR(DBG_MODULE_SYS, " %s: ioctl CIOCCRYPT failed\n", __func__);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_CIPHER_Decrypt(CIPHER_HANDLE handle, void *srcAddr, void *dstAddr, U32 len)
{
    CipherHandle *ciperHandle = handle;
    struct crypt_op cryp;
    void *p;

    if (srcAddr == NULL || dstAddr == NULL || len == 0)
    {
        LOG_ERROR(DBG_MODULE_SYS, " %s: param is invalid\n", __func__);
        return MI_RET_FAIL;
    }

    if (ciperHandle->alignmask)
    {
        p = (void *)(((unsigned long)srcAddr + ciperHandle->alignmask) & ~ciperHandle->alignmask);
        if (srcAddr != p)
        {
            LOG_ERROR(DBG_MODULE_SYS, " %s: src text is not aligned\n", __func__);
            return MI_RET_FAIL;
        }
        p = (void *)(((unsigned long)dstAddr + ciperHandle->alignmask) & ~ciperHandle->alignmask);
        if (dstAddr != p)
        {
            LOG_ERROR(DBG_MODULE_SYS, " %s: dst text is not aligned\n", __func__);
            return MI_RET_FAIL;
        }
    }

    memset(&cryp, 0, sizeof(cryp));
    cryp.ses = ciperHandle->sess.ses;
    cryp.len = len;
    cryp.src = srcAddr;
    cryp.dst = dstAddr;
    cryp.iv = ciperHandle->config.iv;
    cryp.op = COP_DECRYPT;
    if (ioctl(ciperHandle->fd, CIOCCRYPT, &cryp))
    {
        LOG_ERROR(DBG_MODULE_SYS, " %s: ioctl CIOCCRYPT failed\n", __func__);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}
