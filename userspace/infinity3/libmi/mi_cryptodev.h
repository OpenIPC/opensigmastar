#ifndef _MI_CRYPTODEV_H_
#define _MI_CRYPTODEV_H_

#include <linux/types.h>

enum cryptodev_crypto_op_t
{
    CRYPTO_RIJNDAEL128_CBC = 1,
    CRYPTO_AES_CBC = 1,
    CRYPTO_SHA1 = 2,
    CRYPTO_AES_CTR = 3,
    CRYPTO_AES_ECB = 4,
    CRYPTO_SHA2_256 = 5,
    CRYPTO_ALGORITHM_ALL = 6,
};

struct session_op
{
    __u32 cipher;
    __u32 mac;
    __u32 keylen;
    __u8 *key;
    __u32 mackeylen;
    __u8 *mackey;
    __u32 ses;
};

struct crypt_op
{
    __u32 ses;
    __u16 op;
    __u16 flags;
    __u32 len;
    __u8 *src;
    __u8 *dst;
    __u8 *mac;
    __u8 *iv;
};

#define COP_ENCRYPT 0
#define COP_DECRYPT 1

#define CIOCGSESSION _IO('c', 102)
#define CIOCFSESSION _IO('c', 103)
#define CIOCCRYPT _IO('c', 104)

#endif
