#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/jiffies.h>
#include <linux/interrupt.h>
#include <linux/seq_file.h>
#include "mi_common_datatype.h"
#include "video_anti_tamper.h"
#include "mi_sys_datatype.h"
#include "mi_sys_debug.h"

#define VAT_BANK_NUM 4
#define VAT_TIMESTAMP_PERIOD 900

inline void MI_VENC_VAT_CheckSum(MI_VENC_VAT_CTX_t *ctx, MI_PHY data, int len);
MI_S32 MI_VENC_VAT_RBSPtoEBSP(unsigned char *ebsp, unsigned char *rbsp, int rbsp_size);
MI_S32 MI_VENC_VAT_SetCustomID(MI_VENC_VAT_CustomID_t pCus);
MI_U32 MI_VENC_VAT_GetCFDOffset(MI_U8 *data, MI_U32 len);
MI_S32 MI_VENC_VAT_GetAntiTamperBytes(MI_PHY data, MI_U32 len, MI_U8 *insert_data);

static MI_VENC_VAT_TimeStamp_t at_tStamp;

static MI_VENC_VAT_CustomID_t g_CusID = {{255, 255, 255, 255, 255}};

inline void MI_VENC_VAT_CheckSum(MI_VENC_VAT_CTX_t *ctx, MI_PHY data, int len)
{
}

MI_S32 MI_VENC_VAT_RBSPtoEBSP(unsigned char *ebsp, unsigned char *rbsp, int rbsp_size)
{
    int j = 0;
    int count = 0;
    int i;

    for (i = 0; i < rbsp_size; i++)
    {
        if (count == 2 && (rbsp[i] & 0xFC) == 0)
        {
            ebsp[j++] = 0x03;
            count = 0;
        }
        ebsp[j] = rbsp[i];
        if (rbsp[i] == 0x00)
            count++;
        else
            count = 0;
        j++;
    }
    return j;
}

MI_S32 MI_VENC_VAT_SetCustomID(MI_VENC_VAT_CustomID_t pCus)
{
    int i;

    for (i = 0; i < sizeof(g_CusID.id); i++)
        g_CusID.id[i] = pCus.id[i];
    return 0;
}

MI_U32 MI_VENC_VAT_GetCFDOffset(MI_U8 *data, MI_U32 len)
{
    MI_U32 MVar1;
    MI_U32 MVar2;
    u32 uVar3;
    u32 uVar4;
    u8 *pbVar5;
    u32 uVar6;

    if (len < 4)
    {
        MVar1 = 0;
    }
    else
    {
        MVar1 = 0;
        if (data != NULL)
        {
            if (len < 300)
            {
                MVar2 = len - 4;
            }
            else
            {
                MVar2 = 300;
            }
            MVar1 = 0;
            uVar4 = (u32)data[2] | (u32)data[1] << 8 | (u32)*data << 0x10;
            pbVar5 = data + 3;
            while( true )
            {
                if (MVar1 == MVar2)
                {
                    return 0xa0022005;
                }
                uVar4 = (u32)*pbVar5 + uVar4 * 0x100;
                if ((uVar4 == 1) && (((uVar3 = (u32)pbVar5[1], uVar6 = (uVar3 & 0x7f) >> 1, (uVar3 & 0x1b) == 1 || (uVar6 - 1 < 2)) || (uVar6 == 0x13)))) break;
                MVar1 = MVar1 + 1;
                pbVar5 = pbVar5 + 1;
            }
        }
    }
    return MVar1;
}

MI_S32 MI_VENC_VAT_GetAntiTamperBytes(MI_PHY data, MI_U32 len, MI_U8 *insert_data)
{
    int i, BSO, QBS, CFDS;
    MI_U8 tmp;
    MI_U8 version = 0;
    int BankSize;

    if (!data || !insert_data || !len)
        return 0;

    insert_data[0] = version;

    if (len < 0x1000000)
        QBS = (((g_CusID.id[2] << 16) | (g_CusID.id[3] << 8) | g_CusID.id[4]) & 0x45C409) ^ len;
    else
        QBS = 0xFFFFFF;
    insert_data[1] = QBS >> 16;
    insert_data[2] = QBS >> 8;
    insert_data[3] = QBS;

    {
        CamOsTimespec_t ts;

        CamOsGetMonotonicTime(&ts);
        if (at_tStamp.high == ts.nSec / VAT_TIMESTAMP_PERIOD)
        {
            at_tStamp.low++;
        }
        else
        {
            at_tStamp.high = ts.nSec / VAT_TIMESTAMP_PERIOD;
            at_tStamp.low = 0;
        }
        insert_data[4] = at_tStamp.high >> 8;
        insert_data[5] = at_tStamp.high;
        insert_data[6] = at_tStamp.low >> 8;
        insert_data[7] = at_tStamp.low;
    }

    if (QBS < 32 || QBS == 0xFFFFFF)
    {
        for (i = 0; i < VAT_BANK_NUM * sizeof(MI_VENC_VAT_CTX_t); i += sizeof(int))
        {
            int rand_num = 0;

            memcpy(&insert_data[8 + i], &rand_num, sizeof(rand_num));
        }
    }
    else
    {
        MI_VENC_VAT_CTX_t ctx;

        BankSize = len / VAT_BANK_NUM;
        memset(&ctx, 0, sizeof(ctx));
        for (i = 0; i < VAT_BANK_NUM; i++)
        {
            BSO = i * BankSize;
            CFDS = (i == VAT_BANK_NUM - 1) ? (int)len - BSO : BankSize;
            MI_VENC_VAT_CheckSum(&ctx, data + BSO, CFDS);
            memcpy(&insert_data[8 + i * sizeof(ctx)], ctx.code, sizeof(ctx.code));
        }
    }

    {
        MI_U64 uuid = 0;

        for (i = 0; i < 6; i++)
        {
            tmp = (uuid >> (i * 8)) & 0xFF;
            insert_data[32 + i] = tmp;
        }
    }
    for (i = 0; i < sizeof(g_CusID.id); i++)
        insert_data[38 + i] = g_CusID.id[i];
    insert_data[43] = 's';

    return 0;
}
