#include <sys/sysinfo.h>
#include "mi_vat.h"
#include "mdrv_msys_io.h"
#include "mdrv_msys_io_st.h"

#define MSYS_VERSION 0x4d530100

static CustomID_t g_CusID = { { 0xff, 0xff, 0xff, 0xff, 0xff } };
static AT_TimeStamp_t at_tStamp;

/* The coded frame starts at any address. Read through a plain U32 *, GCC merges
 * two loads into an ldrd, which the kernel has to emulate when it is not
 * aligned. */
typedef U32 __attribute__((aligned(1), may_alias)) VAT_Word_t;

void MI_VAT_CheckSum(VAT_CTX *ctx, U8 *pack_addr, int length)
{
    U32 tempCode0 = 0;
    U32 tempCode1 = 0;
    U32 tempCode2 = 0;
    const VAT_Word_t *ptr_32 = (const VAT_Word_t *)pack_addr;
    int i;

    memset(ctx->code, 0, sizeof(ctx->code));
    while (length > 12)
    {
        tempCode0 += *ptr_32++;
        tempCode1 += *ptr_32++;
        tempCode2 += *ptr_32++;
        length -= 12;
    }

    ctx->code[0] = (tempCode0 >> 24) + (tempCode0 >> 16);
    ctx->code[1] = (tempCode0 >> 8) + tempCode0;
    ctx->code[2] = (tempCode1 >> 24) + (tempCode1 >> 16);
    ctx->code[3] = (tempCode1 >> 8) + tempCode1;
    ctx->code[4] = (tempCode2 >> 24) + (tempCode2 >> 16);
    ctx->code[5] = (tempCode2 >> 8) + tempCode2;

    for (i = 0; i < 6; i++)
        ctx->code[i] += ctx->vat_magic_key >> i;
}

void MI_VAT_Init(VAT_CTX *ctx)
{
    ctx->vat_magic_key = 0xe37f06a9;
}

int MI_VAT_RBSPtoEBSP(unsigned char *ebsp, unsigned char *rbsp, int rbsp_size)
{
    int j = 0;
    int count = 0;
    int i;

    for (i = 0; i < rbsp_size; i++)
    {
        if (count == 2 && !(rbsp[i] & 0xfc))
        {
            ebsp[j] = 3;
            j++;
            count = 0;
        }
        ebsp[j] = rbsp[i];
        if (rbsp[i] == 0)
            count++;
        else
            count = 0;
        j++;
    }
    return j;
}

MI_RET MI_VAT_SetCustomID(CustomID_t pCus)
{
    int i;

    for (i = 0; i < 5; i++)
        g_CusID.id[i] = pCus.id[i];
    return MI_RET_SUCCESS;
}

BOOL MI_VAT_CheckCustomID(void)
{
    if (g_CusID.id[0] == 0x7a && g_CusID.id[1] == 0x1f && g_CusID.id[2] == 0x49 && g_CusID.id[3] == 0xb6 && g_CusID.id[4] == 0x3e)
        return FALSE;
    return TRUE;
}

MI_RET MI_VAT_GetAntiTamperBytes(U8 *pack_addr, U32 pack_len, U8 *insertData)
{
    int BankSize;
    int BSO;
    int QBS;
    int CFDS;
    long long CS1, CS2, CS3, CS4;
    MSYS_UDID_INFO udfo;
    struct sysinfo info;
    VAT_CTX ctx;
    BOOL bRandom = FALSE;
    int sysFd;
    int i;

    BankSize = pack_len >> 2;
    BSO = rand() & 0x1f;
    while (BSO > (BankSize >> 2))
        BSO >>= 1;
    insertData[0] = BSO;

    if (pack_len > 0xffffff)
        CFDS = 0xffffff;
    else
        CFDS = (((g_CusID.id[2] << 16) | (g_CusID.id[3] << 8) | g_CusID.id[4]) & 0x45c409) ^ pack_len;
    insertData[1] = CFDS >> 16;
    insertData[2] = CFDS >> 8;
    insertData[3] = CFDS;
    if (CFDS == 0xffffff || CFDS <= 31)
        bRandom = TRUE;

    if (sysinfo(&info))
        printf("Failed to get sysinfo\n");
    if (at_tStamp.high == info.uptime / 900)
        at_tStamp.low++;
    else
    {
        at_tStamp.high = info.uptime / 900;
        at_tStamp.low = 0;
    }
    insertData[4] = at_tStamp.high >> 8;
    insertData[5] = at_tStamp.high;
    insertData[6] = at_tStamp.low >> 8;
    insertData[7] = at_tStamp.low;

    if (bRandom)
    {
        CS1 = rand();
        CS2 = rand();
        CS3 = rand();
        CS4 = rand();
        for (i = 0; i < 6; i++)
        {
            insertData[8 + i] = CS1 >> (8 * (5 - i));
            insertData[14 + i] = CS3 >> (8 * (5 - i));
            insertData[20 + i] = CS4 >> (8 * (5 - i));
            insertData[26 + i] = CS2 >> (8 * (5 - i));
        }
    }
    else
    {
        QBS = BankSize + BSO;
        MI_VAT_Init(&ctx);
        MI_VAT_CheckSum(&ctx, pack_addr, QBS);
        for (i = 0; i < 6; i++)
            insertData[8 + i] = ctx.code[i];
        MI_VAT_CheckSum(&ctx, pack_addr + QBS, (pack_len >> 1) - QBS);
        for (i = 0; i < 6; i++)
            insertData[20 + i] = ctx.code[i];
        MI_VAT_CheckSum(&ctx, pack_addr + (pack_len >> 1), QBS);
        for (i = 0; i < 6; i++)
            insertData[26 + i] = ctx.code[i];
        MI_VAT_CheckSum(&ctx, pack_addr + (pack_len >> 1) + QBS, pack_len - (pack_len >> 1) - QBS);
        for (i = 0; i < 6; i++)
            insertData[14 + i] = ctx.code[i];
    }

    sysFd = open("/dev/msys", O_RDWR);
    udfo.VerChk_Version = MSYS_VERSION;
    udfo.VerChk_Size = sizeof(udfo);
    ioctl(sysFd, IOCTL_MSYS_GET_UDID, &udfo);
    close(sysFd);

    for (i = 0; i < 6; i++)
        insertData[32 + i] = udfo.udid >> (8 * (5 - i));
    for (i = 0; i < 5; i++)
        insertData[38 + i] = g_CusID.id[i];
    insertData[43] = 's';
    return MI_RET_SUCCESS;
}
