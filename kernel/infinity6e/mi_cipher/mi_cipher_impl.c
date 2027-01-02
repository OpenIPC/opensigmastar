#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/semaphore.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_cipher_datatype.h"
#include "mi_syscfg_datatype.h"
#include "mi_syscfg.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_print.h"
#include "mi_sys_debug.h"
#include "mi_cipher_impl.h"

#define MI_CIPHER_MAX_CHN 4
#define MI_CIPHER_HASH_BLOCK_SIZE 64
#define MI_CIPHER_HASH_RESERVED_LEN 0x2000
#define MI_CIPHER_MMZ_RETRY 10

#define RSA_ASN1_SHA1_LEN 15
#define RSA_ASN1_SHA256_LEN 19

extern void *MI_DEVICE_GetSelfDir(void);
extern void *MI_COMMON_RealGetSelfDir(void *pDir);

DEFINE_SEMAPHORE(g_Mi_Impl_CipherMutex);
DEFINE_SEMAPHORE(g_Mi_Impl_RsaMutexImpl);
DEFINE_SEMAPHORE(g_Mi_Impl_HashMutexImpl);

static MI_SYS_DRV_HANDLE gCipherDevHdl;

static MI_CIPHER_ResMgr_t _stCipherMgr;
static MI_CIPHER_HASH_Mgr_t g_stCipherHashDataMgr[MI_CIPHER_MAX_CHN];
static MI_CIPHER_AES_Mgr_t g_stCipherAesDataMgr[MI_CIPHER_MAX_CHN];
static MI_CIPHER_MMZ_BUF_t s_stMMZBuffer;
static const MI_S8 EMPTY_L_SHA1[] = "\xda\x39\xa3\xee\x5e\x6b\x4b\x0d\x32\x55\xbf\xef\x95\x60\x18\x90\xaf\xd8\x07\x09";
static const MI_S8 EMPTY_L_SHA256[] = "\xe3\xb0\xc4\x42\x98\xfc\x1c\x14\x9a\xfb\xf4\xc8\x99\x6f\xb9\x24\x27\xae\x41\xe4\x64\x9b\x93\x4c\xa4\x95\x99\x1b\x78\x52\xb8\x55";
MI_U32 g_u32HashBaseBufferLen = 0x100000;

static MI_U32 _MI_CIPHER_Moduledev_RegisterDev(void)
{
    mi_sys_ModuleDevInfo_t stModInfo;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;

    memset(&stModInfo, 0, sizeof(stModInfo));
    stModInfo.eModuleId = E_MI_MODULE_ID_CIPHER;
    memset(&pstModuleProcfsOps, 0, sizeof(pstModuleProcfsOps));
    gCipherDevHdl = mi_sys_RegisterDev(&stModInfo, NULL, &pstModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (gCipherDevHdl == NULL)
        MI_SYS_DBG_PRINT(MI_DBG_ERR, 201, "\033[1;31m<<<%s[%d] ", "cipher mi_sys_RegisterDev error.\n");
    DBG_INFO(203, "gCipherDevHdl = %p\n", gCipherDevHdl);
    return MI_SUCCESS;
}

static MI_S32 _MI_CIPHER_MMZ_Malloc(MI_CIPHER_MMZ_BUF_t *pstMMzBuf)
{
    MI_S32 s32Ret;

    s32Ret = mi_sys_MMA_Alloc(NULL, "cipher-hash", pstMMzBuf->u32bufsize, &pstMMzBuf->phyaddr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(217, "mi_sys_MMA_Alloc 2\n");
        return s32Ret;
    }
    pstMMzBuf->u32viraddr = mi_sys_Vmap(pstMMzBuf->phyaddr, pstMMzBuf->u32bufsize, FALSE);
    if (pstMMzBuf->u32viraddr == NULL)
    {
        DBG_ERR(225, "null stAlMemInfo.pVirAddr\n");
        return MI_CIPHER_ERR_NOMEM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_Cipher_HashMmzInit(void)
{
    MI_S32 s32Ret;
    MI_U32 i;

    memset(&s_stMMZBuffer, 0, sizeof(s_stMMZBuffer));
    memcpy(s_stMMZBuffer.bufname, "HASH_DATA", strlen("HASH_DATA"));
    for (i = 0; i < MI_CIPHER_MMZ_RETRY; i++)
    {
        s_stMMZBuffer.u32bufsize = g_u32HashBaseBufferLen + MI_CIPHER_HASH_RESERVED_LEN;
        s32Ret = _MI_CIPHER_MMZ_Malloc(&s_stMMZBuffer);
        if (s32Ret == MI_SUCCESS)
            break;
        g_u32HashBaseBufferLen = g_u32HashBaseBufferLen >> 1;
    }
    if (i >= MI_CIPHER_MMZ_RETRY)
    {
        s32Ret = MI_CIPHER_ERR_SYS_NOTREADY;
        DBG_ERR(255, "Error: Get mmz buffer for hash failed, ret = 0x%x, buffer size 0x%x!\n", s32Ret, s_stMMZBuffer.u32bufsize);
    }
    DBG_INFO(258, "Vmem hash date len :%ld\n", (long)s_stMMZBuffer.u32bufsize);
    return s32Ret;
}

static void Cipher_HashMmzUnInit(void)
{
    MI_U32 i;

    /* handles that were left open point into the buffer */
    down(&g_Mi_Impl_HashMutexImpl);
    for (i = 0; i < MI_CIPHER_MAX_CHN; i++)
    {
        kfree((void *)g_stCipherHashDataMgr[i].hHandle);
        memset(&g_stCipherHashDataMgr[i], 0, sizeof(MI_CIPHER_HASH_Mgr_t));
    }
    up(&g_Mi_Impl_HashMutexImpl);
    if (s_stMMZBuffer.u32viraddr != NULL)
    {
        mi_sys_VFlushInvCache(s_stMMZBuffer.u32viraddr, s_stMMZBuffer.u32bufsize);
        mi_sys_UnVmap(s_stMMZBuffer.u32viraddr);
    }
    if (s_stMMZBuffer.phyaddr != 0)
        mi_sys_MMA_Free(s_stMMZBuffer.phyaddr);
    memset(&s_stMMZBuffer, 0, sizeof(s_stMMZBuffer));
}

MI_S32 MI_CIPHER_IMPL_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8CipherChannelID;

    if (down_interruptible(&g_Mi_Impl_CipherMutex))
    {
        DBG_ERR(285, "down_interruptible failed!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    if (_stCipherMgr.s32InitCnt <= 0)
    {
        memset(&_stCipherMgr, 0, sizeof(_stCipherMgr));
        for (u8CipherChannelID = 0; u8CipherChannelID < MI_CIPHER_MAX_CHN; u8CipherChannelID++)
        {
            memset(&g_stCipherHashDataMgr[u8CipherChannelID], 0, sizeof(MI_CIPHER_HASH_Mgr_t));
            memset(&g_stCipherAesDataMgr[u8CipherChannelID], 0, sizeof(MI_CIPHER_AES_Mgr_t));
        }
        s32Ret = _MI_Cipher_HashMmzInit();
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(305, "Hash mmz buffer initial failed!\n");
            up(&g_Mi_Impl_CipherMutex);
            return MI_CIPHER_ERR_NOMEM;
        }
        _MI_CIPHER_Moduledev_RegisterDev();
    }
    _stCipherMgr.s32InitCnt++;
    up(&g_Mi_Impl_CipherMutex);
    return MI_SUCCESS;
}

MI_S32 MI_CIPHER_IMPL_UnInit(void)
{
    if (down_interruptible(&g_Mi_Impl_CipherMutex))
    {
        DBG_ERR(325, "down_interruptible failed!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    if (_stCipherMgr.s32InitCnt <= 0)
    {
        DBG_ERR(328, "Module not inited\n");
        up(&g_Mi_Impl_CipherMutex);
        return MI_CIPHER_ERR_MOD_NOTINIT;
    }
    _stCipherMgr.s32InitCnt--;
    if (_stCipherMgr.s32InitCnt == 0)
    {
        if (gCipherDevHdl != NULL)
        {
            mi_sys_UnRegisterDev(gCipherDevHdl);
            gCipherDevHdl = NULL;
        }
        Cipher_HashMmzUnInit();
    }
    up(&g_Mi_Impl_CipherMutex);
    return MI_SUCCESS;
}

static MI_S32 _MI_CIPHER_IMPL_CreateHandle(MI_HANDLE *phandle)
{
    MI_U32 CipherChnId;
    MI_CIPHER_AES_Mgr_t *pstAesInfo;

    if (_stCipherMgr.s32InitCnt <= 0)
    {
        DBG_ERR(350, "Module not inited\n");
        return MI_CIPHER_ERR_MOD_NOTINIT;
    }
    if (phandle == NULL)
    {
        DBG_ERR(354, "Invalid params!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    for (CipherChnId = 0; CipherChnId < MI_CIPHER_MAX_CHN; CipherChnId++)
    {
        if (g_stCipherAesDataMgr[CipherChnId].bIsUsed == FALSE)
            break;
    }
    if (CipherChnId >= MI_CIPHER_MAX_CHN)
    {
        DBG_ERR(368, "cipher aes module is busy!\n");
        return MI_CIPHER_ERR_BUSY;
    }
    pstAesInfo = &g_stCipherAesDataMgr[CipherChnId];
    memset(pstAesInfo, 0, sizeof(MI_CIPHER_AES_Mgr_t));
    pstAesInfo->bIsUsed = TRUE;
    *phandle = CipherChnId;
    return MI_SUCCESS;
}

MI_S32 MI_CIPHER_IMPL_CreateHandle(MI_HANDLE *phandle)
{
    MI_S32 s32Ret;

    if (down_interruptible(&g_Mi_Impl_CipherMutex))
    {
        DBG_ERR(386, "down_interruptible failed!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    s32Ret = _MI_CIPHER_IMPL_CreateHandle(phandle);
    up(&g_Mi_Impl_CipherMutex);
    return s32Ret;
}

static MI_S32 _MI_CIPHER_IMPL_DestroyHandle(MI_HANDLE handle)
{
    MI_CIPHER_AES_Mgr_t *pstAesInfo;

    if (handle < 0 || handle >= MI_CIPHER_MAX_CHN)
    {
        DBG_ERR(403, "Invalid params!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    cipher_aes_uninit();
    pstAesInfo = &g_stCipherAesDataMgr[handle];
    pstAesInfo->bIsUsed = FALSE;
    pstAesInfo->hHandle = -1;
    memset(&pstAesInfo->stAesData, 0, sizeof(MDRV_AES_HANDLE));
    return MI_SUCCESS;
}

MI_S32 MI_CIPHER_IMPL_DestroyHandle(MI_HANDLE handle)
{
    MI_S32 s32Ret;

    if (down_interruptible(&g_Mi_Impl_CipherMutex))
    {
        DBG_ERR(422, "down_interruptible failed!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    s32Ret = _MI_CIPHER_IMPL_DestroyHandle(handle);
    up(&g_Mi_Impl_CipherMutex);
    return s32Ret;
}

static MI_S32 _MI_CIPHER_IMPL_ConfigHandle(MI_HANDLE handle, MI_CIPHER_Config_t *pconfig)
{
    MI_CIPHER_AES_Mgr_t *pstAesInfo;
    MI_U8 u8KeySize;

    if (_stCipherMgr.s32InitCnt <= 0)
    {
        DBG_ERR(438, "Module not inited\n");
        return MI_CIPHER_ERR_MOD_NOTINIT;
    }
    if ((handle < 0) || (handle >= MI_CIPHER_MAX_CHN) || (pconfig == NULL))
    {
        DBG_ERR(442, "Invalid params!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    pstAesInfo = &g_stCipherAesDataMgr[handle];
    switch (pconfig->eKeySize)
    {
        case E_MI_CIPHER_KEY_SIZE_128:
            u8KeySize = 16;
            break;
        default:
            DBG_ERR(463, "Invalid params!, eKeySize%d\n", pconfig->eKeySize);
            return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    switch (pconfig->eAlg)
    {
        case MI_CIPHER_ALG_AES_ECB:
            pstAesInfo->stAesData.mode = E_AES_ALGO_ECB;
            break;
        case MI_CIPHER_ALG_AES_CBC:
            pstAesInfo->stAesData.mode = E_AES_ALGO_CBC;
            break;
        case MI_CIPHER_ALG_AES_CTR:
            pstAesInfo->stAesData.mode = E_AES_ALGO_CTR;
            break;
        default:
            DBG_ERR(480, "Invalid params!, eAlg%d\n", pconfig->eAlg);
            return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    memcpy(pstAesInfo->stAesData.key, pconfig->key, u8KeySize);
    memcpy(pstAesInfo->stAesData.iv, pconfig->iv, MI_CIPHER_AES_BLOCK_SIZE);
    pstAesInfo->stAesData.keylen = u8KeySize;
    cipher_aes_init();
    return MI_SUCCESS;
}

MI_S32 MI_CIPHER_IMPL_ConfigHandle(MI_HANDLE handle, MI_CIPHER_Config_t *pconfig)
{
    MI_S32 s32Ret;

    if (down_interruptible(&g_Mi_Impl_CipherMutex))
    {
        DBG_ERR(498, "down_interruptible failed!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    s32Ret = _MI_CIPHER_IMPL_ConfigHandle(handle, pconfig);
    up(&g_Mi_Impl_CipherMutex);
    return s32Ret;
}

static MI_S32 _MI_CIPHER_IMPL_Encrypt(MI_HANDLE handle, void *srcAddr, void *dstAddr, MI_U32 u32srcByteLen, MI_U32 *pu32dstByteLen)
{
    MI_CIPHER_AES_Mgr_t *pstAesInfo;

    if (_stCipherMgr.s32InitCnt <= 0)
    {
        DBG_ERR(511, "Module not inited\n");
        return MI_CIPHER_ERR_MOD_NOTINIT;
    }
    if (handle < 0 || handle >= MI_CIPHER_MAX_CHN)
    {
        DBG_ERR(515, "Invalid params!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (srcAddr == NULL)
    {
        DBG_ERR(519, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (dstAddr == NULL)
    {
        DBG_ERR(520, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (u32srcByteLen == 0)
    {
        DBG_ERR(521, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu32dstByteLen == NULL)
    {
        DBG_ERR(522, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    pstAesInfo = &g_stCipherAesDataMgr[handle];
    pstAesInfo->stAesData.in = (u8 *)kmalloc(u32srcByteLen, GFP_KERNEL);
    if (pstAesInfo->stAesData.in == NULL)
    {
        DBG_ERR(525, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    pstAesInfo->stAesData.len = u32srcByteLen;
    pstAesInfo->stAesData.out = (u8 *)kmalloc(u32srcByteLen, GFP_KERNEL);
    if (pstAesInfo->stAesData.out == NULL)
    {
        DBG_ERR(528, "MI_ERR_INVALID_PARAMETER!\n");
        kfree(pstAesInfo->stAesData.in);
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    CamOsCopyFromUpperLayer(pstAesInfo->stAesData.in, srcAddr, u32srcByteLen);
    cipher_aes_encrypt(&pstAesInfo->stAesData);
    CamOsCopyToUpperLayer(dstAddr, pstAesInfo->stAesData.out, u32srcByteLen);
    CamOsCopyToUpperLayer(pu32dstByteLen, &u32srcByteLen, sizeof(MI_U32));
    kfree(pstAesInfo->stAesData.in);
    kfree(pstAesInfo->stAesData.out);
    return MI_SUCCESS;
}

MI_S32 MI_CIPHER_IMPL_Encrypt(MI_HANDLE handle, void *srcAddr, void *dstAddr, MI_U32 u32srcByteLen, MI_U32 *pu32dstByteLen)
{
    MI_S32 s32Ret;

    if (down_interruptible(&g_Mi_Impl_CipherMutex))
    {
        DBG_ERR(550, "down_interruptible failed!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    s32Ret = _MI_CIPHER_IMPL_Encrypt(handle, srcAddr, dstAddr, u32srcByteLen, pu32dstByteLen);
    up(&g_Mi_Impl_CipherMutex);
    return s32Ret;
}

static MI_S32 _MI_CIPHER_IMPL_Decrypt(MI_HANDLE handle, void *srcAddr, void *dstAddr, MI_U32 u32srcByteLen, MI_U32 *pu32dstByteLen)
{
    MI_CIPHER_AES_Mgr_t *pstAesInfo;

    if (_stCipherMgr.s32InitCnt <= 0)
    {
        DBG_ERR(564, "Module not inited\n");
        return MI_CIPHER_ERR_MOD_NOTINIT;
    }
    if (handle < 0 || handle >= MI_CIPHER_MAX_CHN)
    {
        DBG_ERR(568, "Invalid params!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (srcAddr == NULL)
    {
        DBG_ERR(572, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (dstAddr == NULL)
    {
        DBG_ERR(573, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (u32srcByteLen == 0)
    {
        DBG_ERR(574, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu32dstByteLen == NULL)
    {
        DBG_ERR(575, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    pstAesInfo = &g_stCipherAesDataMgr[handle];
    pstAesInfo->stAesData.in = (u8 *)kmalloc(u32srcByteLen, GFP_KERNEL);
    if (pstAesInfo->stAesData.in == NULL)
    {
        DBG_ERR(578, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    pstAesInfo->stAesData.len = u32srcByteLen;
    pstAesInfo->stAesData.out = (u8 *)kmalloc(u32srcByteLen, GFP_KERNEL);
    if (pstAesInfo->stAesData.out == NULL)
    {
        DBG_ERR(581, "MI_ERR_INVALID_PARAMETER!\n");
        kfree(pstAesInfo->stAesData.in);
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    CamOsCopyFromUpperLayer(pstAesInfo->stAesData.in, srcAddr, u32srcByteLen);
    cipher_aes_decrypt(&pstAesInfo->stAesData);
    CamOsCopyToUpperLayer(dstAddr, pstAesInfo->stAesData.out, u32srcByteLen);
    CamOsCopyToUpperLayer(pu32dstByteLen, &u32srcByteLen, sizeof(MI_U32));
    kfree(pstAesInfo->stAesData.in);
    kfree(pstAesInfo->stAesData.out);
    return MI_SUCCESS;
}

MI_S32 MI_CIPHER_IMPL_Decrypt(MI_HANDLE handle, void *srcAddr, void *dstAddr, MI_U32 u32srcByteLen, MI_U32 *pu32dstByteLen)
{
    MI_S32 s32Ret;

    if (down_interruptible(&g_Mi_Impl_CipherMutex))
    {
        DBG_ERR(604, "down_interruptible failed!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    s32Ret = _MI_CIPHER_IMPL_Decrypt(handle, srcAddr, dstAddr, u32srcByteLen, pu32dstByteLen);
    up(&g_Mi_Impl_CipherMutex);
    return s32Ret;
}

static MI_S32 _MI_CIPHER_HashWorkMode(MI_HANDLE HashHandle, MI_CIPHER_Hash_WorkMode_e eHashWorkMode)
{
    if (down_interruptible(&g_Mi_Impl_HashMutexImpl))
    {
        DBG_ERR(617, "down_interruptible failed!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    g_stCipherHashDataMgr[HashHandle].eWorkMode = eHashWorkMode;
    up(&g_Mi_Impl_HashMutexImpl);
    return MI_SUCCESS;
}

static MI_S32 _MI_CIPHER_IMPL_HashInit(MI_CIPHER_HASH_ALGO_e eHashAlgoType, MI_HANDLE *pHashHandle)
{
    MI_U32 CipherHahsChnId;
    MI_CIPHER_HASH_Mgr_t *pstHashInfo;
    MDRV_SHA_HANDLE *pHandlesha = NULL;

    if (_stCipherMgr.s32InitCnt <= 0)
    {
        DBG_ERR(632, "Module not inited\n");
        return MI_CIPHER_ERR_MOD_NOTINIT;
    }
    for (CipherHahsChnId = 0; CipherHahsChnId < MI_CIPHER_MAX_CHN; CipherHahsChnId++)
    {
        if (g_stCipherHashDataMgr[CipherHahsChnId].bIsUsed == FALSE)
            break;
    }
    if (CipherHahsChnId >= MI_CIPHER_MAX_CHN)
    {
        DBG_ERR(650, "cipher Hash module is busy!\n");
        return MI_CIPHER_ERR_BUSY;
    }
    pstHashInfo = &g_stCipherHashDataMgr[CipherHahsChnId];
    memset(pstHashInfo, 0, sizeof(MI_CIPHER_HASH_Mgr_t));
    if (pstHashInfo->hHandle == 0)
    {
        pHandlesha = (MDRV_SHA_HANDLE *)kzalloc(sizeof(MDRV_SHA_HANDLE), GFP_KERNEL);
        if (pHandlesha == NULL)
            return MI_CIPHER_ERR_NOMEM;
        pstHashInfo->hHandle = (MI_U32)pHandlesha;
    }
    pstHashInfo->stMMZBuffer = s_stMMZBuffer;
    pstHashInfo->enShaType = eHashAlgoType;
    switch (eHashAlgoType)
    {
        case MI_CIPHER_HASH_ALG_SHA1:
            pHandlesha->mode = E_SHA_1;
            pstHashInfo->u32ShaLen = 20;
            pstHashInfo->u32ShaVal[0] = 0x01234567;
            pstHashInfo->u32ShaVal[1] = 0x89abcdef;
            pstHashInfo->u32ShaVal[2] = 0xfedcba98;
            pstHashInfo->u32ShaVal[3] = 0x76543210;
            pstHashInfo->u32ShaVal[4] = 0xf0e1d2c3;
            cipher_sha_init(pHandlesha);
            break;
        case MI_CIPHER_HASH_ALG_SHA256:
            pHandlesha->mode = E_SHA_256;
            pstHashInfo->u32ShaLen = 32;
            pstHashInfo->u32ShaVal[0] = 0x67e6096a;
            pstHashInfo->u32ShaVal[1] = 0x85ae67bb;
            pstHashInfo->u32ShaVal[2] = 0x72f36e3c;
            pstHashInfo->u32ShaVal[3] = 0x3af54fa5;
            pstHashInfo->u32ShaVal[4] = 0x7f520e51;
            pstHashInfo->u32ShaVal[5] = 0x8c68059b;
            pstHashInfo->u32ShaVal[6] = 0xabd9831f;
            pstHashInfo->u32ShaVal[7] = 0x19cde05b;
            cipher_sha_init(pHandlesha);
            break;
        default:
            kfree((void *)pstHashInfo->hHandle);
            pstHashInfo->hHandle = 0;
            DBG_ERR(694, "Invalid params!\n");
            return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    pstHashInfo->bIsUsed = TRUE;
    *pHashHandle = CipherHahsChnId;
    return MI_SUCCESS;
}

MI_S32 MI_CIPHER_IMPL_HashInit(MI_CIPHER_HASH_ALGO_e eHashAlgoType, MI_HANDLE *pHashHandle)
{
    MI_S32 s32Ret;

    if (pHashHandle == NULL)
    {
        DBG_ERR(710, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (down_interruptible(&g_Mi_Impl_HashMutexImpl))
    {
        DBG_ERR(713, "down_interruptible failed!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    s32Ret = _MI_CIPHER_IMPL_HashInit(eHashAlgoType, pHashHandle);
    up(&g_Mi_Impl_HashMutexImpl);
    return s32Ret;
}

MI_S32 MI_CIPHER_IMPL_HashUnInit(MI_HANDLE hHashHandle)
{
    MI_CIPHER_HASH_Mgr_t *pstHashInfo;

    if (hHashHandle < 0 || hHashHandle >= MI_CIPHER_MAX_CHN)
    {
        DBG_ERR(729, "Invalid params!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (down_interruptible(&g_Mi_Impl_HashMutexImpl))
    {
        DBG_ERR(735, "down_interruptible failed!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    pstHashInfo = &g_stCipherHashDataMgr[hHashHandle];
    pstHashInfo->bIsUsed = FALSE;
    if (pstHashInfo->hHandle != 0)
    {
        kfree((void *)pstHashInfo->hHandle);
        pstHashInfo->hHandle = 0;
    }
    memset(pstHashInfo, 0, sizeof(MI_CIPHER_HASH_Mgr_t));
    up(&g_Mi_Impl_HashMutexImpl);
    return MI_CIPHER_ERR_BUSY;
}

static MI_S32 _MI_CIPHER_IMPL_HashUpdate(MI_HANDLE hHashHandle, MI_U8 *pu8InputData, MI_U32 u32InDataLen)
{
    MI_CIPHER_HASH_Mgr_t *pstHashInfo;
    MI_U32 u32Tmp;
    MI_U32 u32TotalSize;
    MI_U32 u32CopySize;
    MI_U32 u32BufInUsedLen = 0;
    MI_U32 u32MinCopyLen;
    MDRV_SHA_HANDLE *pHandleSha;
    MI_U32 i;

    pstHashInfo = &g_stCipherHashDataMgr[hHashHandle];
    pHandleSha = (MDRV_SHA_HANDLE *)pstHashInfo->hHandle;
    pstHashInfo->stMMZBuffer.u32bufsize = 0;
    pstHashInfo->u32TotalDataLen += u32InDataLen;
    if (pHandleSha == NULL)
        return MI_CIPHER_ERR_FAILED;
    u32TotalSize = u32InDataLen + pstHashInfo->u8LastBlockSize;
    if ((u32InDataLen < MI_CIPHER_HASH_BLOCK_SIZE) && (u32TotalSize < MI_CIPHER_HASH_BLOCK_SIZE))
    {
        u32MinCopyLen = min(u32InDataLen, MI_CIPHER_HASH_BLOCK_SIZE - pstHashInfo->u8LastBlockSize);
        if (pstHashInfo->eWorkMode == E_MI_CIPHER_HashWorkMode_Kernel)
            memcpy(pstHashInfo->u8LastBlock + pstHashInfo->u8LastBlockSize, pu8InputData, u32MinCopyLen);
        else
            CamOsCopyFromUpperLayer(pstHashInfo->u8LastBlock + pstHashInfo->u8LastBlockSize, pu8InputData, u32MinCopyLen);
        pstHashInfo->u8LastBlockSize += u32MinCopyLen;
        return MI_SUCCESS;
    }
    memcpy(pstHashInfo->stMMZBuffer.u32viraddr, pstHashInfo->u8LastBlock, pstHashInfo->u8LastBlockSize);
    pstHashInfo->stMMZBuffer.u32bufsize = pstHashInfo->u8LastBlockSize;
    memset(pstHashInfo->u8LastBlock, 0, MI_CIPHER_HASH_BLOCK_SIZE);
    pstHashInfo->u8LastBlockSize = (pstHashInfo->stMMZBuffer.u32bufsize + u32InDataLen) % MI_CIPHER_HASH_BLOCK_SIZE;
    if (pstHashInfo->eWorkMode == E_MI_CIPHER_HashWorkMode_Kernel)
        memcpy(pstHashInfo->u8LastBlock, pu8InputData + (u32InDataLen - pstHashInfo->u8LastBlockSize), pstHashInfo->u8LastBlockSize);
    else
        CamOsCopyFromUpperLayer(pstHashInfo->u8LastBlock, pu8InputData + (u32InDataLen - pstHashInfo->u8LastBlockSize), pstHashInfo->u8LastBlockSize);
    u32TotalSize = u32InDataLen - pstHashInfo->u8LastBlockSize;
    u32Tmp = (u32TotalSize + pstHashInfo->stMMZBuffer.u32bufsize + g_u32HashBaseBufferLen - 1) / g_u32HashBaseBufferLen;
    for (i = 0; i < u32Tmp; i++)
    {
        u32CopySize = g_u32HashBaseBufferLen - pstHashInfo->stMMZBuffer.u32bufsize;
        u32MinCopyLen = min(u32TotalSize - u32BufInUsedLen, u32CopySize);
        DBG_INFO(816, "g_u32HashBaseBufferLen: 0x%x, u32TotalSize:0x%x, u32BufInUsedLen: 0x%x, buffersize: 0x%x\n", g_u32HashBaseBufferLen, u32TotalSize, u32BufInUsedLen, pstHashInfo->stMMZBuffer.u32bufsize);
        if (pstHashInfo->eWorkMode == E_MI_CIPHER_HashWorkMode_Kernel)
            memcpy((MI_U8 *)pstHashInfo->stMMZBuffer.u32viraddr + pstHashInfo->stMMZBuffer.u32bufsize, pu8InputData + u32BufInUsedLen, u32MinCopyLen);
        else
            CamOsCopyFromUpperLayer((MI_U8 *)pstHashInfo->stMMZBuffer.u32viraddr + pstHashInfo->stMMZBuffer.u32bufsize, pu8InputData + u32BufInUsedLen, u32MinCopyLen);
        pstHashInfo->stMMZBuffer.u32bufsize += u32MinCopyLen;
        u32BufInUsedLen += u32MinCopyLen;
        pHandleSha->u32DataLen = pstHashInfo->stMMZBuffer.u32bufsize;
        pHandleSha->u32DataPhy = pstHashInfo->stMMZBuffer.phyaddr;
        memcpy(pHandleSha->u32ShaVal, pstHashInfo->u32ShaVal, pstHashInfo->u32ShaLen);
        pstHashInfo->stMMZBuffer.u32bufsize = 0;
        cipher_sha_update(pHandleSha);
        memcpy(pstHashInfo->u32ShaVal, pHandleSha->u32ShaVal, pstHashInfo->u32ShaLen);
    }
    if (u32BufInUsedLen + pstHashInfo->u8LastBlockSize != u32InDataLen)
    {
        DBG_INFO(840, "Error, Invalid data size: 0x%x! \n", u32BufInUsedLen);
        return MI_CIPHER_ERR_FAILED;
    }
    return MI_SUCCESS;
}

MI_S32 MI_CIPHER_IMPL_HashUpdate(MI_HANDLE hHashHandle, MI_U8 *pu8InputData, MI_U32 u32IDataLen)
{
    MI_S32 s32Ret;

    if (pu8InputData == NULL)
    {
        DBG_ERR(851, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if ((hHashHandle < 0) || (hHashHandle >= MI_CIPHER_MAX_CHN) || (u32IDataLen == 0))
    {
        DBG_ERR(854, "Invalid params!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (down_interruptible(&g_Mi_Impl_HashMutexImpl))
    {
        DBG_ERR(860, "down_interruptible failed!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    s32Ret = _MI_CIPHER_IMPL_HashUpdate(hHashHandle, pu8InputData, u32IDataLen);
    up(&g_Mi_Impl_HashMutexImpl);
    return s32Ret;
}

static MI_U32 _CIPHER_HashMsgPadding(MI_U8 *pu8Msg, MI_U32 u32ByteLen, MI_U32 u32TotalLen)
{
    MI_U32 u32Tmp;
    MI_U32 u32PaddingLen;

    if (pu8Msg == NULL)
    {
        DBG_ERR(876, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    u32Tmp = u32TotalLen % MI_CIPHER_HASH_BLOCK_SIZE;
    u32PaddingLen = (u32Tmp < 56) ? (56 - u32Tmp) : (120 - u32Tmp);
    pu8Msg[u32ByteLen] = 0x80;
    u32ByteLen++;
    memset(&pu8Msg[u32ByteLen], 0, u32PaddingLen - 1);
    u32ByteLen += u32PaddingLen - 1;
    pu8Msg[u32ByteLen++] = 0x00;
    pu8Msg[u32ByteLen++] = 0x00;
    pu8Msg[u32ByteLen++] = 0x00;
    pu8Msg[u32ByteLen++] = (MI_U8)(u32TotalLen >> 29);
    pu8Msg[u32ByteLen++] = (MI_U8)(u32TotalLen >> 21);
    pu8Msg[u32ByteLen++] = (MI_U8)(u32TotalLen >> 13);
    pu8Msg[u32ByteLen++] = (MI_U8)(u32TotalLen >> 5);
    pu8Msg[u32ByteLen++] = (MI_U8)(u32TotalLen << 3);
    return u32ByteLen;
}

static MI_S32 _MI_CIPHER_IMPL_HashFinal(MI_HANDLE hHashHandle, MI_U8 *pu8OutputHash, MI_U32 *pu32OutputHashLen)
{
    MI_CIPHER_HASH_Mgr_t *pstHashInfo;
    MI_U32 u32Tmp;
    MDRV_SHA_HANDLE *pHandleSha;

    pstHashInfo = &g_stCipherHashDataMgr[hHashHandle];
    pHandleSha = (MDRV_SHA_HANDLE *)pstHashInfo->hHandle;
    if (pHandleSha == NULL)
        return MI_CIPHER_ERR_FAILED;
    memcpy(pstHashInfo->stMMZBuffer.u32viraddr, pstHashInfo->u8LastBlock, pstHashInfo->u8LastBlockSize);
    pstHashInfo->stMMZBuffer.u32bufsize = pstHashInfo->u8LastBlockSize;
    memset(pstHashInfo->u8LastBlock, 0, MI_CIPHER_HASH_BLOCK_SIZE);
    pstHashInfo->u8LastBlockSize = 0;
    u32Tmp = _CIPHER_HashMsgPadding(pstHashInfo->stMMZBuffer.u32viraddr, pstHashInfo->stMMZBuffer.u32bufsize, pstHashInfo->u32TotalDataLen);
    pHandleSha->u32DataLen = u32Tmp;
    pHandleSha->u32DataPhy = pstHashInfo->stMMZBuffer.phyaddr;
    memcpy(pHandleSha->u32ShaVal, pstHashInfo->u32ShaVal, pstHashInfo->u32ShaLen);
    cipher_sha_update(pHandleSha);
    cipher_sha_final(pHandleSha);
    if (pstHashInfo->eWorkMode == E_MI_CIPHER_HashWorkMode_Kernel)
        memcpy(pu8OutputHash, pHandleSha->u32ShaVal, pstHashInfo->u32ShaLen);
    else
        CamOsCopyToUpperLayer(pu8OutputHash, pHandleSha->u32ShaVal, pstHashInfo->u32ShaLen);
    *pu32OutputHashLen = pstHashInfo->u32ShaLen;
    kfree((void *)pstHashInfo->hHandle);
    pstHashInfo->hHandle = 0;
    pstHashInfo->bIsUsed = FALSE;
    return MI_SUCCESS;
}

MI_S32 MI_CIPHER_IMPL_HashFinal(MI_HANDLE hHashHandle, MI_U8 *pu8OutputHash, MI_U32 *pu32OutputHashLen)
{
    MI_S32 s32Ret;

    if (pu8OutputHash == NULL)
    {
        DBG_ERR(942, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu32OutputHashLen == NULL)
    {
        DBG_ERR(943, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (hHashHandle < 0 || hHashHandle >= MI_CIPHER_MAX_CHN)
    {
        DBG_ERR(946, "Invalid params!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (down_interruptible(&g_Mi_Impl_HashMutexImpl))
    {
        DBG_ERR(951, "down_interruptible failed!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    s32Ret = _MI_CIPHER_IMPL_HashFinal(hHashHandle, pu8OutputHash, pu32OutputHashLen);
    up(&g_Mi_Impl_HashMutexImpl);
    return s32Ret;
}

/* sizes of MDRV_RSA_HANDLE; the driver takes moduli of 64, 128 and 256 bytes */
static MI_S32 CIPHER_RSA_CheckSize(MI_U32 u32ModSize, MI_U32 u32ExpSize, MI_U32 u32InLen)
{
    if (u32ModSize < 64 || u32ModSize > 256 || u32ExpSize > 256 || u32InLen > 256)
    {
        DBG_ERR(976, "Invalid params!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 CIPHER_RSA_GetAttr(MI_U32 u32SchEme, MI_U16 u16NLen, MI_U32 *pu32HLen, MI_U32 *pu32KeyLen, MI_CIPHER_HASH_ALGO_e *pstenHashType)
{
    MI_S32 ret = MI_SUCCESS;

    if (u16NLen > CIPHER_MAX_RSA_KEY_LEN)
    {
        DBG_ERR(976, "Invalid params!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    *pu32KeyLen = u16NLen;
    *pu32HLen = 0;
    *pstenHashType = MI_CIPHER_HASH_TYPE_BUTT;
    switch (u32SchEme)
    {
        case MI_CIPHER_RSA_ENC_SCHEME_NO_PADDING:
        case MI_CIPHER_RSA_ENC_SCHEME_RSAES_PKCS1_V1_5:
            *pu32HLen = 0;
            *pstenHashType = MI_CIPHER_HASH_TYPE_BUTT;
            break;
        case MI_CIPHER_RSA_ENC_SCHEME_RSAES_OAEP_SHA1:
        case MI_CIPHER_RSA_SIGN_SCHEME_RSASSA_PKCS1_V15_SHA1:
        case MI_CIPHER_RSA_SIGN_SCHEME_RSASSA_PKCS1_PSS_SHA1:
            *pu32HLen = 20;
            *pstenHashType = MI_CIPHER_HASH_ALG_SHA1;
            break;
        case MI_CIPHER_RSA_ENC_SCHEME_RSAES_OAEP_SHA256:
        case MI_CIPHER_RSA_SIGN_SCHEME_RSASSA_PKCS1_V15_SHA256:
        case MI_CIPHER_RSA_SIGN_SCHEME_RSASSA_PKCS1_PSS_SHA256:
            *pu32HLen = 32;
            *pstenHashType = MI_CIPHER_HASH_ALG_SHA256;
            break;
        default:
            DBG_ERR(1003, "RSA scheme (0x%x) is invalid.\n", u32SchEme);
            ret = MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    return ret;
}

static MI_S32 CIPHER_RSA_GetRandomNumber(MI_U8 *pu8Rand, MI_U32 u32Len)
{
    MI_U32 i;
    MI_U32 u32Rand;

    memset(pu8Rand, 0, u32Len);
    for (i = 0; i < u32Len; i += 4)
    {
        u32Rand = cipher_random_num();
        pu8Rand[i + 3] = (MI_U8)(u32Rand >> 24);
        pu8Rand[i + 2] = (MI_U8)(u32Rand >> 16);
        pu8Rand[i + 1] = (MI_U8)(u32Rand >> 8);
        pu8Rand[i + 0] = (MI_U8)(u32Rand);
    }
    for (i = 0; i < u32Len; i++)
    {
        if (pu8Rand[i] == 0x00)
        {
            u32Rand = cipher_random_num();
            pu8Rand[i] = (MI_U8)(u32Rand);
            i = 0;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 CIPHER_RSA_PKCS1_MGF1(MI_CIPHER_HASH_ALGO_e enHashType, MI_U8 *pu8Seed, MI_U32 u32Seedlen, MI_U8 *pu8Mask, MI_U32 u32MaskLen)
{
    MI_S32 Ret;
    MI_U32 i, j, u32Outlen = 0;
    MI_U8 u8Cnt[4];
    MI_U8 u8Md[32];
    MI_U32 u32MdLen;
    MI_U32 u32HsahOutLen;
    MI_CIPHER_HASH_ALGO_e eShaType;
    MI_HANDLE HashHandle = -1;

    if (pu8Seed == NULL)
    {
        DBG_ERR(1053, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu8Mask == NULL)
    {
        DBG_ERR(1054, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    switch (enHashType)
    {
        case MI_CIPHER_HASH_ALG_SHA1:
            eShaType = MI_CIPHER_HASH_ALG_SHA1;
            u32MdLen = 20;
            break;
        case MI_CIPHER_HASH_ALG_SHA256:
            eShaType = MI_CIPHER_HASH_ALG_SHA256;
            u32MdLen = 32;
            break;
        default:
            DBG_ERR(1069, "Invalid params!\n");
            return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    for (i = 0; u32Outlen < u32MaskLen; i++)
    {
        u8Cnt[0] = (MI_U8)((i >> 24) & 0xff);
        u8Cnt[1] = (MI_U8)((i >> 16) & 0xff);
        u8Cnt[2] = (MI_U8)((i >> 8)) & 0xff;
        u8Cnt[3] = (MI_U8)(i & 0xff);
        Ret = MI_CIPHER_IMPL_HashInit(eShaType, &HashHandle);
        if (Ret != MI_SUCCESS)
        {
            DBG_ERR(1081, "MI_CIPHER_ERR_FAILED!\n");
            return Ret;
        }
        Ret = _MI_CIPHER_HashWorkMode(HashHandle, E_MI_CIPHER_HashWorkMode_Kernel);
        if (Ret != MI_SUCCESS)
        {
            DBG_ERR(1084, "MI_CIPHER_ERR_FAILED!\n");
            return Ret;
        }
        Ret = MI_CIPHER_IMPL_HashUpdate(HashHandle, pu8Seed, u32Seedlen);
        if (Ret != MI_SUCCESS)
        {
            DBG_ERR(1087, "MI_CIPHER_ERR_FAILED!\n");
            return Ret;
        }
        Ret = MI_CIPHER_IMPL_HashUpdate(HashHandle, u8Cnt, 4);
        if (Ret != MI_SUCCESS)
        {
            DBG_ERR(1090, "MI_CIPHER_ERR_FAILED!\n");
            return Ret;
        }
        Ret = MI_CIPHER_IMPL_HashFinal(HashHandle, u8Md, &u32HsahOutLen);
        if (Ret != MI_SUCCESS)
        {
            DBG_ERR(1093, "MI_CIPHER_ERR_FAILED!\n");
            return Ret;
        }
        for (j = 0; (j < u32MdLen) && (u32Outlen < u32MaskLen); j++)
            pu8Mask[u32Outlen++] ^= u8Md[j];
    }
    return MI_SUCCESS;
}

static MI_U32 _MI_CIPHER_GetBitNum(MI_U8 *pu8BigNum, MI_U32 u32NumLen)
{
    static const MI_S8 u8Bits[16] = {0, 1, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4};
    MI_U32 i;
    MI_U32 u32Num;

    for (i = 0; i < u32NumLen; i++)
    {
        u32Num = u8Bits[(pu8BigNum[i] & 0xF0) >> 4];
        if (u32Num > 0)
            return (u32NumLen - i - 1) * 8 + u32Num + 4;
        u32Num = u8Bits[pu8BigNum[i] & 0xF];
        if (u32Num > 0)
            return (u32NumLen - i - 1) * 8 + u32Num;
    }
    return 0;
}

static MI_S32 CIPHER_RSA_Padding_Encode_PKCS1_OAEP(MI_CIPHER_HASH_ALGO_e enHashType, MI_U32 u32HLen, MI_U32 u32KeyLen, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen)
{
    MI_S32 ret;
    MI_U32 u32DBLen;
    MI_U8 *pu8DB;
    MI_U8 *pu8Seed;
    const MI_S8 *pu8LHASH = EMPTY_L_SHA1;

    if (pu32OutLen == NULL)
    {
        DBG_ERR(1167, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (enHashType == MI_CIPHER_HASH_ALG_SHA256)
        pu8LHASH = EMPTY_L_SHA256;
    if ((u32InLen > u32KeyLen - 2 * u32HLen - 2) || (u32KeyLen < 2 * u32HLen + 1))
    {
        DBG_ERR(1179, "Invalid params!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    *pu32OutLen = 0;
    pu8Output[0] = 0x00;
    u32DBLen = u32KeyLen - u32HLen - 1;
    pu8Seed = &pu8Output[1];
    pu8DB = &pu8Output[u32HLen + 1];
    memcpy(pu8DB, pu8LHASH, u32HLen);
    memset(&pu8DB[u32HLen], 0, u32DBLen - u32InLen - u32HLen - 1);
    pu8DB[u32DBLen - u32InLen - 1] = 0x01;
    memcpy(&pu8DB[u32DBLen - u32InLen], pu8Input, u32InLen);
    ret = CIPHER_RSA_GetRandomNumber(pu8Seed, u32HLen);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1194, "MI_CIPHER_ERR_FAILED!\n");
        return ret;
    }
    ret = CIPHER_RSA_PKCS1_MGF1(enHashType, pu8Seed, u32HLen, pu8DB, u32DBLen);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1197, "MI_CIPHER_ERR_FAILED!\n");
        return ret;
    }
    ret = CIPHER_RSA_PKCS1_MGF1(enHashType, pu8DB, u32DBLen, pu8Seed, u32HLen);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1200, "MI_CIPHER_ERR_FAILED!\n");
        return ret;
    }
    *pu32OutLen = u32KeyLen;
    return MI_SUCCESS;
}

static MI_S32 CIPHER_RSA_Padding_Encode_PKCS1_V15(MI_U32 u32KeyLen, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen)
{
    MI_S32 ret;
    MI_U32 u32Index = 0;

    if (pu32OutLen == NULL)
    {
        DBG_ERR(1219, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (u32InLen > u32KeyLen - 11)
    {
        DBG_ERR(1223, "Invalid params!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    *pu32OutLen = 0;
    pu8Output[u32Index++] = 0x00;
    pu8Output[u32Index++] = 0x02;
    ret = CIPHER_RSA_GetRandomNumber(&pu8Output[u32Index], u32KeyLen - u32InLen - 3);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1231, "MI_CIPHER_ERR_FAILED!\n");
        return ret;
    }
    u32Index += u32KeyLen - u32InLen - 3;
    pu8Output[u32Index++] = 0x00;
    memcpy(&pu8Output[u32Index], pu8Input, u32InLen);
    *pu32OutLen = u32KeyLen;
    return MI_SUCCESS;
}

static MI_S32 CIPHER_RSA_Padding_Encode_EMSA_PKCS1_v15(MI_CIPHER_HASH_ALGO_e enHashType, MI_U32 u32HLen, MI_U32 u32KeyLen, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen)
{
    MI_U32 u32PadLen;
    MI_U8 *p;

    if (pu32OutLen == NULL)
    {
        DBG_ERR(1260, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    *pu32OutLen = u32KeyLen;
    p = pu8Output;
    *p++ = 0x00;
    *p++ = 0x01;
    switch (enHashType)
    {
        case MI_CIPHER_HASH_ALG_SHA1:
            u32PadLen = u32KeyLen - 20 - 18;
            memset(p, 0xFF, u32PadLen);
            p += u32PadLen;
            *p++ = 0x00;
            memcpy(p, "\x30\x21\x30\x09\x06\x05\x2b\x0e\x03\x02\x1a\x05\x00\x04\x14", RSA_ASN1_SHA1_LEN);
            p += RSA_ASN1_SHA1_LEN;
            memcpy(p, pu8Input, u32HLen);
            break;
        case MI_CIPHER_HASH_ALG_SHA256:
            u32PadLen = u32KeyLen - 32 - 22;
            memset(p, 0xFF, u32PadLen);
            p += u32PadLen;
            *p++ = 0x00;
            memcpy(p, "\x30\x31\x30\x0d\x06\x09\x60\x86\x48\x01\x65\x03\x04\x02\x01\x05\x00\x04\x20", RSA_ASN1_SHA256_LEN);
            p += RSA_ASN1_SHA256_LEN;
            memcpy(p, pu8Input, u32HLen);
            break;
        default:
            DBG_ERR(1297, "Invalid params!\n");
            return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 CIPHER_RSA_Padding_Encode_PKCS1_PSS(MI_CIPHER_HASH_ALGO_e enHashType, MI_U32 u32HLen, MI_U32 u32EmBit, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen)
{
    MI_S32 ret;
    MI_U32 u32SLen;
    MI_U8 *pu8M;
    MI_U8 u8Salt[32];
    MI_U8 *pu8MaskedDB;
    MI_U8 *pu8Maskedseed;
    MI_U32 u32Index;
    MI_U32 u32KeyLen;
    MI_U32 u32MSBits;
    MI_HANDLE HashHandle = 0;
    MI_U32 u32HsahOutLen;

    if (pu32OutLen == NULL)
    {
        DBG_ERR(1348, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    u32SLen = u32HLen;
    u32KeyLen = (u32EmBit + 7) / 8;
    u32MSBits = (u32EmBit - 1) & 0x07;
    *pu32OutLen = u32KeyLen;
    if (u32KeyLen < u32HLen + u32SLen + 2)
    {
        DBG_ERR(1358, "Invalid params!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (u32MSBits == 0)
    {
        *pu8Output++ = 0;
        u32KeyLen--;
    }
    if (u32KeyLen < u32HLen + u32SLen + 2)
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    pu8MaskedDB = pu8Output;
    pu8Maskedseed = pu8Output + u32KeyLen - u32HLen - 1;
    ret = CIPHER_RSA_GetRandomNumber(u8Salt, u32SLen);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1373, "MI_CIPHER_ERR_FAILED!\n");
        return ret;
    }
    pu8M = (MI_U8 *)kmalloc(u32HLen + u32SLen + 8, GFP_KERNEL);
    if (pu8M == NULL)
    {
        DBG_ERR(1377, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    u32Index = 0;
    memset(pu8M, 0x00, 8);
    u32Index += 8;
    memcpy(&pu8M[u32Index], pu8Input, u32HLen);
    u32Index += u32HLen;
    memcpy(&pu8M[u32Index], u8Salt, u32SLen);
    u32Index += u32SLen;
    ret = MI_CIPHER_IMPL_HashInit(enHashType, &HashHandle);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1389, " hash calc failed\n");
        kfree(pu8M);
        return ret;
    }
    ret = _MI_CIPHER_HashWorkMode(HashHandle, E_MI_CIPHER_HashWorkMode_Kernel);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1392, "MI_CIPHER_ERR_FAILED!\n");
        return ret;
    }
    ret = MI_CIPHER_IMPL_HashUpdate(HashHandle, pu8M, u32Index);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1395, " hash calc failed\n");
        kfree(pu8M);
        return ret;
    }
    ret = MI_CIPHER_IMPL_HashFinal(HashHandle, pu8Maskedseed, &u32HsahOutLen);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1398, " hash calc failed\n");
        kfree(pu8M);
        return ret;
    }
    kfree(pu8M);
    u32Index = 0;
    memset(&pu8MaskedDB[u32Index], 0x00, u32KeyLen - u32SLen - u32HLen - 2);
    u32Index += u32KeyLen - u32SLen - u32HLen - 2;
    pu8MaskedDB[u32Index++] = 0x01;
    memcpy(&pu8MaskedDB[u32Index], u8Salt, u32SLen);
    ret = CIPHER_RSA_PKCS1_MGF1(enHashType, pu8Maskedseed, u32HLen, pu8MaskedDB, u32KeyLen - u32HLen - 1);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1410, "MI_CIPHER_ERR_FAILED!\n");
        return ret;
    }
    pu8Output[u32KeyLen - 1] = 0xbc;
    if (u32MSBits)
        pu8Output[0] &= 0xFF >> (8 - u32MSBits);
    return MI_SUCCESS;
}

static MI_S32 CIPHER_RSA_Padding_Decode_PKCS1_OAEP(MI_CIPHER_HASH_ALGO_e enHashType, MI_U32 u32HLen, MI_U32 u32KeyLen, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen)
{
    MI_S32 ret;
    MI_U32 i;
    const MI_S8 *pu8LHASH = EMPTY_L_SHA1;
    MI_U8 *pu8Seed;
    MI_U8 *pu8DB;
    MI_U8 *pu8MaskedDB;

    if (pu32OutLen == NULL)
    {
        DBG_ERR(1435, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (enHashType == MI_CIPHER_HASH_ALG_SHA256)
        pu8LHASH = EMPTY_L_SHA256;
    if (u32KeyLen != u32InLen)
    {
        DBG_ERR(1444, "Invalid params!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (u32KeyLen < 2 * u32HLen + 2)
    {
        DBG_ERR(1450, "Invalid params!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu8Input[0] != 0x00)
    {
        DBG_ERR(1456, "EM[0] != 0.\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    *pu32OutLen = 0;
    pu8Seed = &pu8Input[1];
    pu8MaskedDB = &pu8Input[1 + u32HLen];
    ret = CIPHER_RSA_PKCS1_MGF1(enHashType, pu8MaskedDB, u32KeyLen - u32HLen - 1, pu8Seed, u32HLen);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1466, "MI_CIPHER_ERR_FAILED!\n");
        return ret;
    }
    ret = CIPHER_RSA_PKCS1_MGF1(enHashType, pu8Seed, u32HLen, pu8MaskedDB, u32KeyLen - u32HLen - 1);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1469, "MI_CIPHER_ERR_FAILED!\n");
        return ret;
    }
    pu8DB = pu8MaskedDB;
    if (memcmp(pu8DB, pu8LHASH, u32HLen) != 0)
    {
        DBG_ERR(1473, "LHASH error.\n");
        return MI_CIPHER_ERR_FAILED;
    }
    for (i = u32HLen; i < u32KeyLen - u32HLen - 1; i++)
    {
        if (pu8DB[i] == 0x01)
        {
            memcpy(pu8Output, &pu8DB[i + 1], u32KeyLen - u32HLen - 2 - i);
            *pu32OutLen = u32KeyLen - u32HLen - 2 - i;
            break;
        }
    }
    if (i >= u32KeyLen - u32HLen - 1)
    {
        DBG_ERR(1489, "PS error.\n");
        return MI_CIPHER_ERR_FAILED;
    }
    return MI_SUCCESS;
}

static MI_S32 CIPHER_RSA_Padding_Decode_PKCS1_V15(MI_U32 u32KeyLen, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen)
{
    MI_U32 u32Index = 0;

    if (pu32OutLen == NULL)
    {
        DBG_ERR(1503, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if ((u32KeyLen != u32InLen) || (u32KeyLen < 11))
    {
        DBG_ERR(1507, "Invalid params!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu8Input[u32Index] != 0x00)
    {
        DBG_ERR(1514, "PKCS1_V15 EM[0] != 0x00.\n");
        return MI_CIPHER_ERR_FAILED;
    }
    u32Index++;
    if (pu8Input[u32Index] != 0x02)
    {
        DBG_ERR(1521, "PKCS1_V15 EM[1] != 0x02.\n");
        return MI_CIPHER_ERR_FAILED;
    }
    u32Index++;
    for (; u32Index < u32KeyLen; u32Index++)
    {
        if ((u32Index >= 10) && (pu8Input[u32Index] == 0x00))
        {
            memcpy(pu8Output, &pu8Input[u32Index + 1], u32KeyLen - 1 - u32Index);
            *pu32OutLen = u32KeyLen - 1 - u32Index;
            break;
        }
    }
    if (u32Index >= u32KeyLen)
    {
        DBG_ERR(1539, "PKCS1_V15 PS data error.\n");
        return MI_CIPHER_ERR_FAILED;
    }
    return MI_SUCCESS;
}

static MI_S32 CIPHER_RSA_Padding_Decode_EMSA_PKCS1_v15(MI_CIPHER_HASH_ALGO_e enHashType, MI_U32 u32HLen, MI_U32 u32KeyLen, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen)
{
    MI_U32 ret = MI_CIPHER_ERR_FAILED;
    MI_U32 u32Len;
    MI_U8 *p;

    if (u32KeyLen != u32InLen)
    {
        DBG_ERR(1559, "MSA_PKCS1_v15 Error, the u32InLen must be 0x%x\n", u32KeyLen);
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    p = pu8Input;
    if (*p != 0x00)
    {
        DBG_ERR(1570, "MSA_PKCS1_v15 EM[0] must be 0\n");
        return MI_CIPHER_ERR_FAILED;
    }
    p++;
    if (*p != 0x01)
    {
        DBG_ERR(1576, "RSA EM PS data error\n");
        return MI_CIPHER_ERR_FAILED;
    }
    p++;
    while (*p != 0x00)
    {
        if ((p >= pu8Input + u32KeyLen - 1) || (*p != 0xFF))
        {
            DBG_ERR(1584, "EMSA_PKCS1_v15 RSA PS data error\n");
            return MI_CIPHER_ERR_FAILED;
        }
        p++;
    }
    p++;
    u32Len = u32KeyLen - (MI_U32)(p - pu8Input);
    switch (enHashType)
    {
        case MI_CIPHER_HASH_ALG_SHA1:
            if (u32Len != 20 + RSA_ASN1_SHA1_LEN)
            {
                DBG_ERR(1598, "EMSA_PKCS1_v15 RSA T len error: %d\n", u32Len);
                break;
            }
            if (memcmp(p, "\x30\x21\x30\x09\x06\x05\x2b\x0e\x03\x02\x1a\x05\x00\x04\x14", RSA_ASN1_SHA1_LEN) == 0)
            {
                p += RSA_ASN1_SHA1_LEN;
                ret = MI_SUCCESS;
                memcpy(pu8Output, p, u32HLen);
            }
            break;
        case MI_CIPHER_HASH_ALG_SHA256:
            if (u32Len != 32 + RSA_ASN1_SHA256_LEN)
            {
                DBG_ERR(1610, "EMSA_PKCS1_v15 RSA T len error: %d\n", u32Len);
                break;
            }
            if (memcmp(p, "\x30\x31\x30\x0d\x06\x09\x60\x86\x48\x01\x65\x03\x04\x02\x01\x05\x00\x04\x20", RSA_ASN1_SHA256_LEN) == 0)
            {
                p += RSA_ASN1_SHA256_LEN;
                ret = MI_SUCCESS;
                memcpy(pu8Output, p, u32HLen);
            }
            break;
        default:
            DBG_ERR(1620, "EMSA_PKCS1_v15 RSA unsuporrt hash type: 0x%x.\n", enHashType);
            break;
    }
    return ret;
}

static MI_U32 CIPHER_RSA_Padding_Decode_PKCS1_PSS(MI_CIPHER_HASH_ALGO_e enHashType, MI_U32 u32HLen, MI_U32 u32EmBit, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8MHash)
{
    MI_S32 ret;
    MI_U32 u32SLen;
    MI_U8 u8Salt[32] = {0};
    MI_U8 u8H[32] = {0};
    MI_U32 u32KeyLen;
    MI_U32 u32MSBits;
    MI_HANDLE HashHandle = 0;
    MI_U8 *pu8MaskedDB;
    MI_U8 *pu8Maskedseed;
    MI_U32 u32Index;
    MI_U8 *pu8M;
    MI_U32 u32HsahOutLen = 0;

    u32SLen = u32HLen;
    u32KeyLen = (u32EmBit + 7) / 8;
    if (u32KeyLen != u32InLen)
    {
        DBG_ERR(1651, "PKCS1_PSS Error, the u32InLen must be 0x%x\n", u32KeyLen);
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    u32MSBits = (u32EmBit - 1) & 0x07;
    if (pu8Input[0] & (0xFF << u32MSBits))
    {
        DBG_ERR(1657, "PKCS1_PSS inconsistent, EM[0] invalid\n");
        return MI_CIPHER_ERR_FAILED;
    }
    if (u32MSBits == 0)
    {
        pu8Input++;
        u32KeyLen--;
    }
    if (u32KeyLen < u32HLen + u32SLen + 2)
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    pu8MaskedDB = pu8Input;
    pu8Maskedseed = pu8Input + u32KeyLen - u32HLen - 1;
    if (pu8Input[u32KeyLen - 1] != 0xBC)
    {
        DBG_ERR(1672, "PKCS1_PSS inconsistent, EM[u32KeyLen - 1] != 0xBC\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    ret = CIPHER_RSA_PKCS1_MGF1(enHashType, pu8Maskedseed, u32HLen, pu8MaskedDB, u32KeyLen - u32HLen - 1);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1678, "MI_CIPHER_ERR_FAILED!\n");
        return ret;
    }
    if (u32MSBits)
        pu8MaskedDB[0] &= 0xFF >> (8 - u32MSBits);
    for (u32Index = 0; u32Index < u32KeyLen - u32HLen - u32SLen - 2; u32Index++)
    {
        if (pu8MaskedDB[u32Index] != 0x00)
        {
            DBG_ERR(1688, "PKCS1_PSS inconsistent, PS != 0x00 in DB\n");
            return MI_CIPHER_ERR_FAILED;
        }
    }
    if (pu8MaskedDB[u32Index++] != 0x01)
    {
        DBG_ERR(1695, "PKCS1_PSS inconsistent, can't find 0x01 in DB\n");
        return MI_CIPHER_ERR_FAILED;
    }
    memcpy(u8Salt, &pu8MaskedDB[u32Index], u32SLen);
    pu8M = (MI_U8 *)kmalloc(u32HLen + u32SLen + 8, GFP_KERNEL);
    if (pu8M == NULL)
    {
        DBG_ERR(1703, "PKCS1_PSS malloc failed\n");
        return MI_CIPHER_ERR_FAILED;
    }
    u32Index = 0;
    memset(pu8M, 0x00, 8);
    u32Index += 8;
    memcpy(&pu8M[u32Index], pu8MHash, u32HLen);
    u32Index += u32HLen;
    memcpy(&pu8M[u32Index], u8Salt, u32SLen);
    u32Index += u32SLen;
    ret = MI_CIPHER_IMPL_HashInit(enHashType, &HashHandle);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1717, " hash calc failed\n");
        kfree(pu8M);
        return ret;
    }
    ret = _MI_CIPHER_HashWorkMode(HashHandle, E_MI_CIPHER_HashWorkMode_Kernel);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1720, "MI_CIPHER_ERR_FAILED!\n");
        return ret;
    }
    ret = MI_CIPHER_IMPL_HashUpdate(HashHandle, pu8M, u32Index);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1723, " hash calc failed\n");
        kfree(pu8M);
        return ret;
    }
    ret = MI_CIPHER_IMPL_HashFinal(HashHandle, u8H, &u32HsahOutLen);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1726, " hash calc failed\n");
        kfree(pu8M);
        return ret;
    }
    kfree(pu8M);
    ret = memcmp(u8H, pu8Maskedseed, u32HLen);
    if (ret != 0)
    {
        DBG_ERR(1734, "PKCS1_PSS consistent, hash compare failed\n");
        ret = MI_CIPHER_ERR_FAILED;
    }
    return ret;
}

static MI_S32 _MI_CIPHER_IMPL_RsaPublicEncrypt(MI_CIPHER_RSA_PUB_ENC_t *pstRsa, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen)
{
    MI_S32 ret = MI_SUCCESS;
    MDRV_RSA_HANDLE stCipherRsaData;
    MI_U32 u32HLen;
    MI_U32 u32KeyLen;
    MI_CIPHER_HASH_ALGO_e enHashType;
    MI_U8 u8EM[CIPHER_MAX_RSA_KEY_LEN];
    MI_U8 M[CIPHER_MAX_RSA_KEY_LEN];

    memset(M, 0, sizeof(M));
    memset(&stCipherRsaData, 0, sizeof(stCipherRsaData));
    if (CIPHER_RSA_CheckSize(pstRsa->stPubKey.modSize, pstRsa->stPubKey.expSize, u32InLen) != MI_SUCCESS)
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    if (CamOsCopyFromUpperLayer(stCipherRsaData.modulus, pstRsa->stPubKey.pu8ModN, pstRsa->stPubKey.modSize))
    {
        DBG_ERR(1756, "copy data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    if (CamOsCopyFromUpperLayer(stCipherRsaData.exp, pstRsa->stPubKey.pu8ExpE, pstRsa->stPubKey.expSize))
    {
        DBG_ERR(1762, "copy data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    if (CamOsCopyFromUpperLayer(M, pu8Input, u32InLen))
    {
        DBG_ERR(1768, "copy data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    ret = CIPHER_RSA_GetAttr(pstRsa->eRsaAlgoType, pstRsa->stPubKey.modSize, &u32HLen, &u32KeyLen, &enHashType);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1775, "RsaPublicEncrypt attr config error\n");
        return ret;
    }
    if (pstRsa->stPubKey.modSize <= 128)
    {
        u32KeyLen = 128;
    }
    else if (pstRsa->stPubKey.modSize <= 256)
    {
        u32KeyLen = 256;
    }
    else
    {
        DBG_ERR(1789, "MI_ERR_INVALID_PARAMETER u32KeyLen=%d !\n", pstRsa->stPubKey.modSize);
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (u32InLen > u32KeyLen)
    {
        DBG_ERR(1795, "inputlen is too large.\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    memset(u8EM, 0, sizeof(u8EM));
    switch (pstRsa->eRsaAlgoType)
    {
        case MI_CIPHER_RSA_ENC_SCHEME_NO_PADDING:
            *pu32OutLen = u32KeyLen;
            memcpy(u8EM + (u32KeyLen - u32InLen), M, u32InLen);
            ret = MI_SUCCESS;
            break;
        case MI_CIPHER_RSA_ENC_SCHEME_RSAES_OAEP_SHA1:
        case MI_CIPHER_RSA_ENC_SCHEME_RSAES_OAEP_SHA256:
            ret = CIPHER_RSA_Padding_Encode_PKCS1_OAEP(enHashType, u32HLen, u32KeyLen, M, u32InLen, u8EM, pu32OutLen);
            break;
        case MI_CIPHER_RSA_ENC_SCHEME_RSAES_PKCS1_V1_5:
            ret = CIPHER_RSA_Padding_Encode_PKCS1_V15(u32KeyLen, M, u32InLen, u8EM, pu32OutLen);
            break;
        default:
            DBG_ERR(1816, "RSA padding mode error, mode = 0x%x.\n", pstRsa->eRsaAlgoType);
            ret = MI_CIPHER_ERR_ILLEGAL_PARAM;
            break;
    }
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1823, "RSA padding error, ret = 0x%x.\n", ret);
        return ret;
    }
    memcpy(stCipherRsaData.in, u8EM, u32KeyLen);
    stCipherRsaData.exp_len = pstRsa->stPubKey.expSize / 4;
    stCipherRsaData.mod_len = pstRsa->stPubKey.modSize / 4;
    stCipherRsaData.len = u32KeyLen / 4;
    ret = cipher_rsa_crypto(&stCipherRsaData);
    if (ret == -1)
    {
        DBG_ERR(1834, "cipher_rsa_crypto driver fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    if (CamOsCopyToUpperLayer(pu8Output, stCipherRsaData.out, u32KeyLen))
    {
        DBG_ERR(1839, "copy data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    return ret;
}

MI_S32 MI_CIPHER_IMPL_RsaPublicEncrypt(MI_CIPHER_RSA_PUB_ENC_t *pstRsa, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen)
{
    MI_S32 s32Ret;

    if (pstRsa == NULL)
    {
        DBG_ERR(1850, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu8Input == NULL)
    {
        DBG_ERR(1851, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu8Output == NULL)
    {
        DBG_ERR(1852, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu32OutLen == NULL)
    {
        DBG_ERR(1853, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (u32InLen == 0)
    {
        DBG_ERR(1854, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (down_interruptible(&g_Mi_Impl_RsaMutexImpl))
    {
        DBG_ERR(1857, "down_interruptible failed!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    s32Ret = _MI_CIPHER_IMPL_RsaPublicEncrypt(pstRsa, pu8Input, u32InLen, pu8Output, pu32OutLen);
    up(&g_Mi_Impl_RsaMutexImpl);
    return s32Ret;
}

static MI_S32 _MI_CIPHER_IMPL_RsaPublicDecrypt(MI_CIPHER_RSA_PUB_ENC_t *pstRsa, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen)
{
    MI_S32 ret;
    MDRV_RSA_HANDLE stCipherRsaData;
    MI_U32 u32HLen;
    MI_U32 u32KeyLen;
    MI_CIPHER_HASH_ALGO_e enHashType;

    memset(&stCipherRsaData, 0, sizeof(stCipherRsaData));
    if (CIPHER_RSA_CheckSize(pstRsa->stPubKey.modSize, pstRsa->stPubKey.expSize, u32InLen) != MI_SUCCESS)
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    if (CamOsCopyFromUpperLayer(stCipherRsaData.modulus, pstRsa->stPubKey.pu8ModN, pstRsa->stPubKey.modSize))
    {
        DBG_ERR(1877, "copy data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    if (CamOsCopyFromUpperLayer(stCipherRsaData.exp, pstRsa->stPubKey.pu8ExpE, pstRsa->stPubKey.expSize))
    {
        DBG_ERR(1883, "copy data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    if (CamOsCopyFromUpperLayer(stCipherRsaData.in, pu8Input, u32InLen))
    {
        DBG_ERR(1889, "copy data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    ret = CIPHER_RSA_GetAttr(pstRsa->eRsaAlgoType, pstRsa->stPubKey.modSize, &u32HLen, &u32KeyLen, &enHashType);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1896, "RsaPublicEncrypt attr config error\n");
        return ret;
    }
    if (pstRsa->stPubKey.modSize <= 128)
    {
        u32KeyLen = 128;
    }
    else if (pstRsa->stPubKey.modSize <= 256)
    {
        u32KeyLen = 256;
    }
    else
    {
        DBG_ERR(1910, "MI_ERR_INVALID_PARAMETER u32KeyLen=%d !\n", pstRsa->stPubKey.modSize);
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    stCipherRsaData.exp_len = pstRsa->stPubKey.expSize / 4;
    stCipherRsaData.mod_len = pstRsa->stPubKey.modSize / 4;
    stCipherRsaData.len = u32KeyLen / 4;
    ret = cipher_rsa_crypto(&stCipherRsaData);
    if (ret == -1)
    {
        DBG_ERR(1921, "cipher_rsa_crypto driver fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    switch (pstRsa->eRsaAlgoType)
    {
        case MI_CIPHER_RSA_ENC_SCHEME_NO_PADDING:
            *pu32OutLen = u32InLen;
            ret = MI_SUCCESS;
            break;
        default:
            DBG_ERR(1932, "RSA scheme error, scheme = 0x%x.\n", pstRsa->eRsaAlgoType);
            ret = MI_CIPHER_ERR_ILLEGAL_PARAM;
            break;
    }
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1939, "RSA padding error, ret = 0x%x.\n", ret);
        return ret;
    }
    if (CamOsCopyToUpperLayer(pu8Output, stCipherRsaData.out, u32KeyLen))
    {
        DBG_ERR(1945, "copy data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    return ret;
}

MI_S32 MI_CIPHER_IMPL_RsaPublicDecrypt(MI_CIPHER_RSA_PUB_ENC_t *pstRsa, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen)
{
    MI_S32 s32Ret;

    if (pstRsa == NULL)
    {
        DBG_ERR(1955, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu8Input == NULL)
    {
        DBG_ERR(1956, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu8Output == NULL)
    {
        DBG_ERR(1957, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu32OutLen == NULL)
    {
        DBG_ERR(1958, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (u32InLen == 0)
    {
        DBG_ERR(1959, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (down_interruptible(&g_Mi_Impl_RsaMutexImpl))
    {
        DBG_ERR(1962, "down_interruptible failed!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    s32Ret = _MI_CIPHER_IMPL_RsaPublicDecrypt(pstRsa, pu8Input, u32InLen, pu8Output, pu32OutLen);
    up(&g_Mi_Impl_RsaMutexImpl);
    return s32Ret;
}

static MI_S32 _MI_CIPHER_IMPL_RsaPrivateEncrypt(MI_CIPHER_RSA_PRI_ENC_t *pstRsa, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen)
{
    MI_S32 ret = MI_SUCCESS;
    MI_U32 u32KeyLen;
    MDRV_RSA_HANDLE stCipherRsaData;
    MI_U32 u32HLen;
    MI_CIPHER_HASH_ALGO_e enHashType;
    MI_U8 u8EM[CIPHER_MAX_RSA_KEY_LEN];
    MI_U8 u8InputData[CIPHER_MAX_RSA_KEY_LEN];

    memset(&stCipherRsaData, 0, sizeof(stCipherRsaData));
    memset(u8EM, 0, sizeof(u8EM));
    ret = CIPHER_RSA_GetAttr(pstRsa->eRsaAlgoType, pstRsa->stPriKey.modSize, &u32HLen, &u32KeyLen, &enHashType);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1988, "RsaPublicEncrypt attr config error\n");
        return ret;
    }
    if (u32InLen > u32KeyLen)
    {
        DBG_ERR(1994, "inputlen is too large.\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (CIPHER_RSA_CheckSize(pstRsa->stPriKey.modSize, pstRsa->stPriKey.expSize, u32InLen) != MI_SUCCESS)
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    if (CamOsCopyFromUpperLayer(stCipherRsaData.modulus, pstRsa->stPriKey.pu8ModN, pstRsa->stPriKey.modSize))
    {
        DBG_ERR(2000, "copy data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    if (CamOsCopyFromUpperLayer(stCipherRsaData.exp, pstRsa->stPriKey.pu8ExpD, pstRsa->stPriKey.expSize))
    {
        DBG_ERR(2006, "copy data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    if (CamOsCopyFromUpperLayer(u8InputData, pu8Input, u32InLen))
    {
        DBG_ERR(2012, "copy data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    switch (pstRsa->eRsaAlgoType)
    {
        case MI_CIPHER_RSA_ENC_SCHEME_NO_PADDING:
            *pu32OutLen = u32KeyLen;
            memcpy(u8EM + (u32KeyLen - u32InLen), u8InputData, u32InLen);
            ret = MI_SUCCESS;
            break;
        default:
            DBG_ERR(2024, "RSA padding mode error, mode = 0x%x.\n", pstRsa->eRsaAlgoType);
            ret = MI_CIPHER_ERR_ILLEGAL_PARAM;
            break;
    }
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(2030, "RSA padding error, ret = 0x%x.\n", ret);
        return ret;
    }
    memcpy(stCipherRsaData.in, u8EM, u32KeyLen);
    stCipherRsaData.exp_len = pstRsa->stPriKey.expSize / 4;
    stCipherRsaData.mod_len = pstRsa->stPriKey.modSize / 4;
    stCipherRsaData.len = u32KeyLen / 4;
    ret = cipher_rsa_crypto(&stCipherRsaData);
    if (ret == -1)
    {
        DBG_ERR(2043, "cipher_rsa_crypto driver fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    if (CamOsCopyToUpperLayer(pu8Output, stCipherRsaData.out, u32KeyLen))
    {
        DBG_ERR(2049, "copy data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    return ret;
}

MI_S32 MI_CIPHER_IMPL_RsaPrivateEncrypt(MI_CIPHER_RSA_PRI_ENC_t *pstRsa, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen)
{
    MI_S32 s32Ret;

    if (pstRsa == NULL)
    {
        DBG_ERR(2060, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu8Input == NULL)
    {
        DBG_ERR(2061, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu8Output == NULL)
    {
        DBG_ERR(2062, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu32OutLen == NULL)
    {
        DBG_ERR(2063, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (down_interruptible(&g_Mi_Impl_RsaMutexImpl))
    {
        DBG_ERR(2067, "down_interruptible failed!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    s32Ret = _MI_CIPHER_IMPL_RsaPrivateEncrypt(pstRsa, pu8Input, u32InLen, pu8Output, pu32OutLen);
    up(&g_Mi_Impl_RsaMutexImpl);
    return s32Ret;
}

static MI_S32 _MI_CIPHER_IMPL_RsaPrivateDecrypt(MI_CIPHER_RSA_PRI_ENC_t *pstRsa, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen)
{
    MI_S32 ret = MI_SUCCESS;
    MI_U32 u32KeyLen;
    MDRV_RSA_HANDLE stCipherRsaData;
    MI_U32 u32HLen;
    MI_CIPHER_HASH_ALGO_e enHashType;
    MI_U8 u8EM[CIPHER_MAX_RSA_KEY_LEN];
    MI_U8 u8OutData[CIPHER_MAX_RSA_KEY_LEN];

    memset(&stCipherRsaData, 0, sizeof(stCipherRsaData));
    memset(u8EM, 0, sizeof(u8EM));
    ret = CIPHER_RSA_GetAttr(pstRsa->eRsaAlgoType, pstRsa->stPriKey.modSize, &u32HLen, &u32KeyLen, &enHashType);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(2093, "RsaPublicEncrypt attr config error\n");
        return ret;
    }
    if (CIPHER_RSA_CheckSize(pstRsa->stPriKey.modSize, pstRsa->stPriKey.expSize, u32InLen) != MI_SUCCESS)
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    if (CamOsCopyFromUpperLayer(stCipherRsaData.modulus, pstRsa->stPriKey.pu8ModN, pstRsa->stPriKey.modSize))
    {
        DBG_ERR(2099, "copy stPriKey.pu8ModN from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    if (CamOsCopyFromUpperLayer(stCipherRsaData.exp, pstRsa->stPriKey.pu8ExpD, pstRsa->stPriKey.expSize))
    {
        DBG_ERR(2105, "copy stPriKey.pu8ExpD from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    if (CamOsCopyFromUpperLayer(stCipherRsaData.in, pu8Input, u32InLen))
    {
        DBG_ERR(2111, "copy data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    stCipherRsaData.exp_len = pstRsa->stPriKey.expSize / 4;
    stCipherRsaData.mod_len = pstRsa->stPriKey.modSize / 4;
    stCipherRsaData.len = u32InLen / 4;
    ret = cipher_rsa_crypto(&stCipherRsaData);
    if (ret == -1)
    {
        DBG_ERR(2123, "cipher_rsa_crypto driver fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    memcpy(u8EM, stCipherRsaData.out, u32KeyLen);
    switch (pstRsa->eRsaAlgoType)
    {
        case MI_CIPHER_RSA_ENC_SCHEME_NO_PADDING:
            *pu32OutLen = u32KeyLen;
            memcpy(u8OutData, u8EM, u32KeyLen);
            ret = MI_SUCCESS;
            break;
        case MI_CIPHER_RSA_ENC_SCHEME_RSAES_OAEP_SHA1:
        case MI_CIPHER_RSA_ENC_SCHEME_RSAES_OAEP_SHA256:
            ret = CIPHER_RSA_Padding_Decode_PKCS1_OAEP(enHashType, u32HLen, u32KeyLen, u8EM, u32InLen, u8OutData, pu32OutLen);
            break;
        case MI_CIPHER_RSA_ENC_SCHEME_RSAES_PKCS1_V1_5:
            ret = CIPHER_RSA_Padding_Decode_PKCS1_V15(u32KeyLen, u8EM, u32InLen, u8OutData, pu32OutLen);
            break;
        default:
            DBG_ERR(2144, "RSA scheme error, scheme = 0x%x.\n", pstRsa->eRsaAlgoType);
            ret = MI_CIPHER_ERR_ILLEGAL_PARAM;
            break;
    }
    if (CamOsCopyToUpperLayer(pu8Output, u8OutData, u32KeyLen))
    {
        DBG_ERR(2151, "copy data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    return ret;
}

MI_S32 MI_CIPHER_IMPL_RsaPrivateDecrypt(MI_CIPHER_RSA_PRI_ENC_t *pstRsa, MI_U8 *pu8Input, MI_U32 u32InLen, MI_U8 *pu8Output, MI_U32 *pu32OutLen)
{
    MI_S32 s32Ret;

    if (pstRsa == NULL)
    {
        DBG_ERR(2161, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu8Input == NULL)
    {
        DBG_ERR(2162, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu8Output == NULL)
    {
        DBG_ERR(2163, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu32OutLen == NULL)
    {
        DBG_ERR(2164, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (down_interruptible(&g_Mi_Impl_RsaMutexImpl))
    {
        DBG_ERR(2168, "down_interruptible failed!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    s32Ret = _MI_CIPHER_IMPL_RsaPrivateDecrypt(pstRsa, pu8Input, u32InLen, pu8Output, pu32OutLen);
    up(&g_Mi_Impl_RsaMutexImpl);
    return s32Ret;
}

static MI_S32 _MI_CIPHER_IMPL_RsaSign(MI_CIPHER_RSA_SIGN_t *pstRsaSign, MI_U8 *pu8InHashData, MI_U32 u32HashDataLen, MI_U8 *pu8OutSign, MI_U32 *pu32OutSignLen)
{
    MI_U32 u32KeyLen;
    MI_U32 u32HLen;
    MI_U32 u32EmBit;
    MI_U8 u8EM[CIPHER_MAX_RSA_KEY_LEN];
    MI_S32 ret;
    MI_CIPHER_HASH_ALGO_e enHashType;
    MI_U8 *pHash = NULL;
    MDRV_RSA_HANDLE stCipherRsaData;
    MI_U8 N[CIPHER_MAX_RSA_KEY_LEN];

    if (pstRsaSign->stPriKey.pu8ExpD == NULL)
    {
        DBG_ERR(2190, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pstRsaSign->stPriKey.pu8ModN == NULL)
    {
        DBG_ERR(2191, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    memset(N, 0, sizeof(N));
    memset(&stCipherRsaData, 0, sizeof(stCipherRsaData));
    if (CIPHER_RSA_CheckSize(pstRsaSign->stPriKey.modSize, pstRsaSign->stPriKey.expSize, 0) != MI_SUCCESS)
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    if (CamOsCopyFromUpperLayer(N, pstRsaSign->stPriKey.pu8ModN, pstRsaSign->stPriKey.modSize))
    {
        DBG_ERR(2198, "copy data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    if (CamOsCopyFromUpperLayer(stCipherRsaData.exp, pstRsaSign->stPriKey.pu8ExpD, pstRsaSign->stPriKey.expSize))
    {
        DBG_ERR(2204, "copy data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    ret = CIPHER_RSA_GetAttr(pstRsaSign->eRsaAlgoType, pstRsaSign->stPriKey.modSize, &u32HLen, &u32KeyLen, &enHashType);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(2209, "MI_CIPHER_ERR_FAILED!\n");
        return ret;
    }
    pHash = (MI_U8 *)kzalloc(max_t(MI_U32, u32HashDataLen, 32), GFP_KERNEL);
    if (pHash == NULL)
    {
        DBG_ERR(2212, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (CamOsCopyFromUpperLayer(pHash, pu8InHashData, u32HashDataLen))
    {
        DBG_ERR(2215, "copy data from user fail!\n");
        kfree(pHash);
        return MI_CIPHER_ERR_FAILED;
    }
    memset(u8EM, 0, sizeof(u8EM));
    switch (pstRsaSign->eRsaAlgoType)
    {
        case MI_CIPHER_RSA_SIGN_SCHEME_RSASSA_PKCS1_V15_SHA1:
        case MI_CIPHER_RSA_SIGN_SCHEME_RSASSA_PKCS1_V15_SHA256:
            ret = CIPHER_RSA_Padding_Encode_EMSA_PKCS1_v15(enHashType, u32HLen, u32KeyLen, pHash, u32HashDataLen, u8EM, pu32OutSignLen);
            break;
        case MI_CIPHER_RSA_SIGN_SCHEME_RSASSA_PKCS1_PSS_SHA1:
        case MI_CIPHER_RSA_SIGN_SCHEME_RSASSA_PKCS1_PSS_SHA256:
            u32EmBit = _MI_CIPHER_GetBitNum(N, u32KeyLen);
            ret = CIPHER_RSA_Padding_Encode_PKCS1_PSS(enHashType, u32HLen, u32EmBit, pHash, u32HashDataLen, u8EM, pu32OutSignLen);
            break;
        default:
            DBG_ERR(2234, "invalid scheme; 0x%x\n", pstRsaSign->eRsaAlgoType);
            kfree(pHash);
            return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    kfree(pHash);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(2243, "RSA pading error\n");
        return ret;
    }
    if (*pu32OutSignLen != u32KeyLen)
    {
        DBG_ERR(2249, "Error, u32InSigntLen != u32KeyLen.\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pstRsaSign->stPriKey.modSize <= 128)
    {
        u32KeyLen = 128;
    }
    else if (pstRsaSign->stPriKey.modSize <= 256)
    {
        u32KeyLen = 256;
    }
    else
    {
        DBG_ERR(2263, "MI_ERR_INVALID_PARAMETER u32KeyLen=%d !\n", pstRsaSign->stPriKey.modSize);
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    memcpy(stCipherRsaData.modulus, N, pstRsaSign->stPriKey.modSize);
    memcpy(stCipherRsaData.in, u8EM, *pu32OutSignLen);
    stCipherRsaData.exp_len = pstRsaSign->stPriKey.expSize / 4;
    stCipherRsaData.mod_len = pstRsaSign->stPriKey.modSize / 4;
    stCipherRsaData.len = u32KeyLen / 4;
    ret = cipher_rsa_crypto(&stCipherRsaData);
    if (ret == -1)
    {
        DBG_ERR(2276, "cipher_rsa_crypto driver fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    if (CamOsCopyToUpperLayer(pu8OutSign, stCipherRsaData.out, u32KeyLen))
    {
        DBG_ERR(2282, "copy data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    return ret;
}

MI_S32 MI_CIPHER_IMPL_RsaSign(MI_CIPHER_RSA_SIGN_t *pstRsaSign, MI_U8 *pu8InHashData, MI_U32 u32HashDataLen, MI_U8 *pu8OutSign, MI_U32 *pu32OutSignLen)
{
    MI_S32 s32Ret;

    if (pstRsaSign == NULL)
    {
        DBG_ERR(2294, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu8InHashData == NULL)
    {
        DBG_ERR(2295, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu8OutSign == NULL)
    {
        DBG_ERR(2296, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu32OutSignLen == NULL)
    {
        DBG_ERR(2297, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (down_interruptible(&g_Mi_Impl_RsaMutexImpl))
    {
        DBG_ERR(2300, "down_interruptible failed!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    s32Ret = _MI_CIPHER_IMPL_RsaSign(pstRsaSign, pu8InHashData, u32HashDataLen, pu8OutSign, pu32OutSignLen);
    up(&g_Mi_Impl_RsaMutexImpl);
    return s32Ret;
}

static MI_S32 _MI_CIPHER_IMPL_RsaVerify(MI_CIPHER_RSA_VERIFY_t *pstRsaVerify, MI_U8 *pu8InHashData, MI_U32 u32HashDataLen, MI_U8 *pu8InSign, MI_U32 u32InSignLen)
{
    MI_U32 ret;
    MI_U32 u32KeyLen;
    MI_U8 u8EM[CIPHER_MAX_RSA_KEY_LEN];
    MI_CIPHER_HASH_ALGO_e enHashType;
    MDRV_RSA_HANDLE stCipherRsaData;
    MI_U8 u8SignHash[32] = {0};
    MI_U32 u32HLen;
    MI_U32 u32EmBit;
    MI_U8 *pHash = NULL;
    MI_U8 N[CIPHER_MAX_RSA_KEY_LEN];

    if (pstRsaVerify->stPubKey.pu8ExpE == NULL)
    {
        DBG_ERR(2324, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pstRsaVerify->stPubKey.pu8ModN == NULL)
    {
        DBG_ERR(2325, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    ret = CIPHER_RSA_GetAttr(pstRsaVerify->eRsaAlgoType, pstRsaVerify->stPubKey.modSize, &u32HLen, &u32KeyLen, &enHashType);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(2328, "MI_CIPHER_ERR_FAILED!\n");
        return ret;
    }
    if (u32InSignLen != u32KeyLen)
    {
        DBG_ERR(2332, "Error, u32InSigntLen != u32KeyLen.\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    memset(N, 0, sizeof(N));
    memset(&stCipherRsaData, 0, sizeof(stCipherRsaData));
    if (CIPHER_RSA_CheckSize(pstRsaVerify->stPubKey.modSize, pstRsaVerify->stPubKey.expSize, u32InSignLen) != MI_SUCCESS)
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    if (CamOsCopyFromUpperLayer(N, pstRsaVerify->stPubKey.pu8ModN, pstRsaVerify->stPubKey.modSize))
    {
        DBG_ERR(2340, "copy data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    if (CamOsCopyFromUpperLayer(stCipherRsaData.exp, pstRsaVerify->stPubKey.pu8ExpE, pstRsaVerify->stPubKey.expSize))
    {
        DBG_ERR(2346, "copy data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    if (CamOsCopyFromUpperLayer(stCipherRsaData.in, pu8InSign, u32InSignLen))
    {
        DBG_ERR(2352, "copy  pu8InSign data from user fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    if (pstRsaVerify->stPubKey.modSize <= 128)
    {
        u32KeyLen = 128;
    }
    else if (pstRsaVerify->stPubKey.modSize <= 256)
    {
        u32KeyLen = 256;
    }
    else
    {
        DBG_ERR(2366, "MI_ERR_INVALID_PARAMETER u32KeyLen=%d !\n", pstRsaVerify->stPubKey.modSize);
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    memcpy(stCipherRsaData.modulus, N, pstRsaVerify->stPubKey.modSize);
    stCipherRsaData.exp_len = pstRsaVerify->stPubKey.expSize / 4;
    stCipherRsaData.mod_len = pstRsaVerify->stPubKey.modSize / 4;
    stCipherRsaData.len = u32KeyLen / 4;
    ret = cipher_rsa_crypto(&stCipherRsaData);
    if (ret == -1)
    {
        DBG_ERR(2377, "cipher_rsa_crypto driver fail!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    memcpy(u8EM, stCipherRsaData.out, stCipherRsaData.len);
    pHash = (MI_U8 *)kzalloc(max_t(MI_U32, u32HashDataLen, 32), GFP_KERNEL);
    if (pHash == NULL)
    {
        DBG_ERR(2383, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (CamOsCopyFromUpperLayer(pHash, pu8InHashData, u32HashDataLen))
    {
        DBG_ERR(2386, "copy data from user fail!\n");
        kfree(pHash);
        return MI_CIPHER_ERR_FAILED;
    }
    switch (pstRsaVerify->eRsaAlgoType)
    {
        case MI_CIPHER_RSA_SIGN_SCHEME_RSASSA_PKCS1_V15_SHA1:
        case MI_CIPHER_RSA_SIGN_SCHEME_RSASSA_PKCS1_V15_SHA256:
            ret = CIPHER_RSA_Padding_Decode_EMSA_PKCS1_v15(enHashType, u32HLen, u32KeyLen, u8EM, u32InSignLen, u8SignHash, &u32HLen);
            if (ret != MI_SUCCESS)
            {
                DBG_ERR(2397, " hash calc failed\n");
                kfree(pHash);
                return ret;
            }
            if (memcmp(pHash, u8SignHash, u32HLen) != 0)
            {
                DBG_ERR(2400, "RSA verify, hash error\n");
                kfree(pHash);
                pHash = NULL;
                ret = MI_CIPHER_ERR_FAILED;
            }
            break;
        case MI_CIPHER_RSA_SIGN_SCHEME_RSASSA_PKCS1_PSS_SHA1:
        case MI_CIPHER_RSA_SIGN_SCHEME_RSASSA_PKCS1_PSS_SHA256:
            u32EmBit = _MI_CIPHER_GetBitNum(N, u32KeyLen);
            ret = CIPHER_RSA_Padding_Decode_PKCS1_PSS(enHashType, u32HLen, u32EmBit, u8EM, u32InSignLen, pHash);
            break;
        default:
            DBG_ERR(2412, "invalid scheme; 0x%x\n", pstRsaVerify->eRsaAlgoType);
            kfree(pHash);
            return MI_CIPHER_ERR_FAILED;
    }
    kfree(pHash);
    return ret;
}

MI_S32 MI_CIPHER_IMPL_RsaVerify(MI_CIPHER_RSA_VERIFY_t *pstRsaVerify, MI_U8 *pu8InHashData, MI_U32 u32HashDataLen, MI_U8 *pu8InSign, MI_U32 u32InSignLen)
{
    MI_S32 s32Ret;

    if (pstRsaVerify == NULL)
    {
        DBG_ERR(2428, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu8InHashData == NULL)
    {
        DBG_ERR(2429, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (pu8InSign == NULL)
    {
        DBG_ERR(2430, "MI_ERR_INVALID_PARAMETER!\n");
        return MI_CIPHER_ERR_ILLEGAL_PARAM;
    }
    if (down_interruptible(&g_Mi_Impl_RsaMutexImpl))
    {
        DBG_ERR(2433, "down_interruptible failed!\n");
        return MI_CIPHER_ERR_FAILED;
    }
    s32Ret = _MI_CIPHER_IMPL_RsaVerify(pstRsaVerify, pu8InHashData, u32HashDataLen, pu8InSign, u32InSignLen);
    up(&g_Mi_Impl_RsaMutexImpl);
    return s32Ret;
}
