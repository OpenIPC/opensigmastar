#include <linux/string.h>
#include "../../pub/mi_venc_wrapper.h"
#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../../../hal/iford/venc/inc/hal_venc_rc.h"
#include "../inc/drv_venc_ctx.h"
#include "../inc/drv_venc_dev.h"
#include "../inc/drv_venc_ramlog.h"
#include "cam_os_wrapper.h"

#define VENC_CTX_NUM 64

extern uint32 g_u32MultiEntryLogEnable;
extern uint32 g_u32VenLogLevel;
extern uint32 g_u32RcLogLevel;
extern uint32 g_u32RcLogCtx;

int _DrvVencProcShowDevInfo(PROC_PRINT pFunc, void *handle, void *pUsrData)
{
    u8 bVar1;
    u8 bVar2;
    ST_DrvVencDev *pSVar3;
    u32 uVar4;
    uint32 uVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    u32 uVar9;
    char *pcVar10;
    char *pcVar11;
    char *pcVar12;
    u32 uVar13;
    u32 uVar14;
    int iVar15;
    u32 uVar16;
    u32 uVar17;
    u32 uVar18;
    u16 uVar19;
    void *pvVar20;

    uint8(*pauVar21) [15];
    uint32 *puVar22;
    char *pcVar23;
    u32 a;
    u32 b;
    u64 uVar24;
    char **ppcVar25;
    void **local_94;
    char *local_6c [2];
    u8 u8RcMode [7] [8];
    uVar19 = 0;
    u8RcMode[6][0] = 0;
    u8RcMode[6][1] = 0;
    u8RcMode[6][2] = 0;
    u8RcMode[6][3] = 0;
    u8RcMode[6][4] = 0;
    u8RcMode[6][5] = 0;
    u8RcMode[6][6] = 0;
    u8RcMode[6][7] = 0;
    memcpy(u8RcMode,"CBR",4);
    u8RcMode[0][4] = 0;
    u8RcMode[0][5] = 0;
    u8RcMode[0][6] = 0;
    u8RcMode[0][7] = 0;
    memcpy(u8RcMode + 1,"VBR",4);
    u8RcMode[1][4] = 0;
    u8RcMode[1][5] = 0;
    u8RcMode[1][6] = 0;
    u8RcMode[1][7] = 0;
    u8RcMode[2][5] = 0;
    u8RcMode[2][6] = 0;
    u8RcMode[2][7] = 0;
    u8RcMode[4][5] = 0;
    u8RcMode[4][6] = 0;
    memcpy(u8RcMode + 2,"AVBR",5);
    u8RcMode[4][7] = 0;
    memcpy(u8RcMode + 3,"UBR",4);
    u8RcMode[3][4] = 0;
    u8RcMode[3][5] = 0;
    u8RcMode[3][6] = 0;
    u8RcMode[3][7] = 0;
    u8RcMode[5][6] = 0;
    u8RcMode[5][7] = 0;
    memcpy(u8RcMode + 4,"CVBR",5);
    memcpy(u8RcMode + 5,"FIXQP",6);
    pSVar3 = DrvVenc50GetDev(0);
    if (pSVar3 == NULL)
    {
        VenLogE("error devid%d \n",0);
    }
    else
    {
        pauVar21 = pSVar3->stDrvVencEnv.u8ClkName;
        (*pFunc)(handle,"VENC DevNum:%d mem_cnt:%d\n",pSVar3->u32DevId,g_s32VenMemAllcReleaseCnt);
        (*pFunc)(handle,"%-8s:","CLK(MHz)");
        for (; uVar19 < pSVar3->stDrvVencEnv.u8MaxClockNum; uVar19 = uVar19 + 1)
        {
            (*pFunc)(handle,"%6s ",pauVar21);
            pauVar21 = pauVar21 + 1;
        }
        (*pFunc)(handle,"\n");
        (*pFunc)(handle,"        ");
        puVar22 = pSVar3->stDrvVencEnv.u32CurClockRate;
        for (uVar19 = 0; uVar19 < pSVar3->stDrvVencEnv.u8MaxClockNum; uVar19 = uVar19 + 1)
        {
            (*pFunc)(handle,"%6u ",*puVar22 / 1000000);
            puVar22 = puVar22 + 1;
        }
        (*pFunc)(handle,"\n");
        (*pFunc)(handle,"%-6s:%8s %5s %5s %5s %5s %9s %5s %5s %8s %6s %5s %6s\n","Codec","Dev/Ctx","W", "H","MaxW","MaxH","Ring/Ifc","RefR","Scdn","FrmCnt","RC","FPS","GOP");
        (*pFunc)(handle, "-----------------------------------------------------------------------------------------\n" );
        local_94 = pSVar3->pContext;
        for (uVar19 = 0; uVar19 < pSVar3->u8ContextCnt; uVar19 = uVar19 + 1)
        {
            pvVar20 = *local_94;
            if (pvVar20 != NULL)
            {
                iVar15 = *(int *)((int)pvVar20 + 4);
                if (iVar15 == 1)
                {
                    local_6c[0] = "H264";
                }
                else if (iVar15 == 2)
                {
                    local_6c[0] = "H265";
                }
                else
                    local_6c[0] = "AV1";
                uVar5 = pSVar3->u32DevId;
                pcVar23 = "off";
                uVar6 = (u32)*(u8 *)((int)pvVar20 + 0xe2c);
                uVar7 = (u32)*(u16 *)((int)pvVar20 + 0x50);
                uVar8 = (u32)*(u16 *)((int)pvVar20 + 0x52);
                uVar9 = (u32)pSVar3->u16MaxWidth[iVar15 == 4];
                uVar16 = (u32)pSVar3->u16MaxHeight[iVar15 == 4];
                pcVar10 = "on";
                if (*(s8 *)((int)pvVar20 + 0xe4c) == 0)
                    pcVar10 = "off";
                pcVar11 = "on";
                if (*(int *)((int)pvVar20 + 0x18a0) != 2)
                    pcVar11 = "off";
                pcVar12 = "on";
                if (*(s8 *)((int)pvVar20 + 0xe2e) == 0)
                    pcVar12 = "off";
                if (*(s8 *)((int)pvVar20 + 0x1c07) == 1)
                {
                    if (*(s8 *)((int)pvVar20 + 0x1c08) == 0)
                    {
                        pcVar23 = "only";
                    }
                    else if (*(s8 *)((int)pvVar20 + 0x1c08) == 1)
                        pcVar23 = "on";
                }
                uVar17 = *(u32 *)((int)pvVar20 + 0xb0);
                a = *(u32 *)((int)pvVar20 + 0xb4);
                b = *(u32 *)((int)pvVar20 + 0xb8);
                uVar4 = ((u32)(a * 100) / (u32)(b));
                uVar24 = (((u64)((u32)(uVar4) % (u32)(100)) << 32) | ((u32)(uVar4) / (u32)(100)));
                uVar13 = (u32)(uVar24 >> 0x20);
                uVar4 = ((u32)(a) / (u32)(b));
                ppcVar25 = local_6c + *(int *)((int)pvVar20 + 0xac) * 2;
                uVar18 = *(u32 *)((int)pvVar20 + 0x1c2c);
                (*pFunc)(handle,"%-6s:%3d/%-4d %5d %5d %5d %5d %4s/%-4s %5s %5s %8d %6s %3d.%01d %6d\n", local_6c[0],uVar5,uVar6,uVar7,uVar8,uVar9,uVar16,pcVar10,pcVar11,pcVar12,pcVar23, uVar18,ppcVar25,uVar4,uVar13,uVar17);
                switch (*(u32 *)((int)pvVar20 + 0xac))
                {
                    case 1:
                        uVar6 = *(u32 *)((int)pvVar20 + 0xc0);
                        bVar1 = *(u8 *)((int)pvVar20 + 0xc4);
                        bVar2 = *(u8 *)((int)pvVar20 + 0xc5);
                        uVar24 = (((u64)(u32)((int)(uVar6 / 1000) % (int)(1000)) << 32) | (u32)((int)(uVar6 / 1000) / (int)(1000)));
                        (*pFunc)(handle,"       IQP:%d-%d  PQP:%d-%d  QPdelta:%d  BitRate:%d.%03dM\n",(u32)bVar2, (u32)bVar1,(u32)*(u8 *)((int)pvVar20 + 199), (u32)*(u8 *)((int)pvVar20 + 0xc6),(int)*(char *)((int)pvVar20 + 200), uVar6 / 1000000,(int)(uVar24 >> 0x20),pcVar10,pcVar11,pcVar12,pcVar23,uVar18, ppcVar25,uVar4,uVar13);
                        break;
                    case 2:
                        uVar6 = (u32)*(u8 *)((int)pvVar20 + 0xda);
                        uVar7 = *(u32 *)((int)pvVar20 + 0xc0);
                        bVar1 = *(u8 *)((int)pvVar20 + 0xc4);
                        bVar2 = *(u8 *)((int)pvVar20 + 0xc5);
                        uVar24 = (((u64)(u32)((int)(uVar7 / 1000) % (int)(1000)) << 32) | (u32)((int)(uVar7 / 1000) / (int)(1000)));
                        (*pFunc)(handle, "       IQP:%d-%d  PQP:%d-%d  DeltaQP:%d  MaxBitRate %3d.%03dM changepos=%d\n", (u32)bVar2,(u32)bVar1,(u32)*(u8 *)((int)pvVar20 + 199), (u32)*(u8 *)((int)pvVar20 + 0xc6),(int)*(char *)((int)pvVar20 + 200), uVar7 / 1000000,(int)(uVar24 >> 0x20),uVar6,pcVar11,pcVar12,pcVar23,uVar18, ppcVar25,uVar4,uVar13);
                        break;
                    case 3:
                        uVar6 = (u32)*(u8 *)((int)pvVar20 + 0xdd);
                        uVar9 = *(u32 *)((int)pvVar20 + 0xc0);
                        bVar1 = *(u8 *)((int)pvVar20 + 0xc4);
                        bVar2 = *(u8 *)((int)pvVar20 + 0xc5);
                        uVar7 = (u32)*(u8 *)((int)pvVar20 + 0xdc);
                        uVar8 = (u32)*(u8 *)((int)pvVar20 + 0xdb);
                        uVar24 = (((u64)(u32)((int)(uVar9 / 1000) % (int)(1000)) << 32) | (u32)((int)(uVar9 / 1000) / (int)(1000)));
                        (*pFunc)(handle, "       IQP:%d-%d  PQP:%d-%d  QPdelta:%d  MaxBitRate=%3d.%03dM  MinStillPercent=%d  MaxStillQP=%d  MotionSensitivity=%d\n" ,(u32)bVar2,(u32)bVar1,(u32)*(u8 *)((int)pvVar20 + 199), (u32)*(u8 *)((int)pvVar20 + 0xc6),(int)*(char *)((int)pvVar20 + 200), uVar9 / 1000000,(int)(uVar24 >> 0x20),uVar8,uVar7,uVar6,pcVar23,uVar18,ppcVar25, uVar4,uVar13);
                        break;
                    case 4:
                    case 6:
                        (*pFunc)(handle,"       IQP:%d  PQP:%d\n",(u32)*(u8 *)((int)pvVar20 + 0xbc), (u32)*(u8 *)((int)pvVar20 + 0xbd),uVar6,uVar7,uVar8,uVar9,uVar16,pcVar10, pcVar11,pcVar12,pcVar23,uVar18,ppcVar25,uVar4,uVar13,uVar17);
                        break;
                    case 5:
                        bVar1 = *(u8 *)((int)pvVar20 + 0xc4);
                        uVar6 = *(u32 *)((int)pvVar20 + 0xec);
                        uVar7 = *(u32 *)((int)pvVar20 + 0xf0);
                        bVar2 = *(u8 *)((int)pvVar20 + 0xc5);
                        uVar8 = *(u32 *)((int)pvVar20 + 0xc0);
                        uVar24 = (((u64)(u32)((int)(uVar6 / 1000) % (int)(1000)) << 32) | (u32)((int)(uVar6 / 1000) / (int)(1000)));
                        uVar13 = (u32)(uVar24 >> 0x20);
                        uVar6 = uVar6 / 1000000;
                        uVar24 = (((u64)(u32)((int)(uVar7 / 1000) % (int)(1000)) << 32) | (u32)((int)(uVar7 / 1000) / (int)(1000)));
                        uVar17 = (u32)(uVar24 >> 0x20);
                        uVar7 = uVar7 / 1000000;
                        uVar18 = *(u32 *)((int)pvVar20 + 0xe8);
                        uVar14 = *(u32 *)((int)pvVar20 + 0xe4);
                        uVar24 = (((u64)(u32)((int)(uVar8 / 1000) % (int)(1000)) << 32) | (u32)((int)(uVar8 / 1000) / (int)(1000)));
                        (*pFunc)(handle, "       IQP:%d-%d  PQP:%d-%d  QPdelta:%d  MaxBitRate=%3d.%03dM  Time(ST:%d/LT:%d) LTBitrate(Min:%3d.%03dM/Max:%3d.%03dM)\n" ,(u32)bVar2,(u32)bVar1,(u32)*(u8 *)((int)pvVar20 + 199), (u32)*(u8 *)((int)pvVar20 + 0xc6),(int)*(char *)((int)pvVar20 + 200), uVar8 / 1000000,(int)(uVar24 >> 0x20),uVar14,uVar18,uVar7,uVar17,uVar6,uVar13, uVar4);
                }
            }
            local_94 = local_94 + 1;
        }
    }
    return 0;
}

int _DrvVencProcShowCtxInfo(PROC_PRINT pFunc, void *handle, void *pUsrData, uint32 u32ChannelBitMask)
{
    u8 bVar1;
    ST_DrvVencDev *pSVar2;
    u32 uVar3;
    char *pcVar4;
    char *pcVar5;
    char *pcVar6;
    u32 uVar7;
    u32 uVar8;
    u32 uVar9;
    u32 uVar10;
    u32 uVar11;
    u32 uVar12;
    u32 uVar13;
    int iVar14;
    char *pcVar15;
    char *pcVar16;
    u32 uVar17;
    u32 uVar18;
    u32 uVar19;
    u32 uVar20;
    void *pvVar21;
    int iVar22;
    u32 *puVar23;
    char *pcVar24;
    u32 uVar25;
    void *pvVar26;
    u32 uVar27;
    u8 *pbVar28;
    u32 uVar29;
    u32 uVar30;
    u32 uVar31;
    char *pcVar32;
    char *pcVar33;
    u64 uVar34;
    char *pcVar35;
    char *pcVar36;
    u32 local_c8;
    int local_c0;
    char *local_6c[2];
    u8 u8RcMode[7][8];

    u8RcMode[6][0] = 0;
    u8RcMode[6][1] = 0;
    u8RcMode[6][2] = 0;
    u8RcMode[6][3] = 0;
    u8RcMode[6][4] = 0;
    u8RcMode[6][5] = 0;
    u8RcMode[6][6] = 0;
    u8RcMode[6][7] = 0;
    u8RcMode[2][5] = 0;
    u8RcMode[2][6] = 0;
    memcpy(u8RcMode,"CBR",4);
    u8RcMode[0][4] = 0;
    u8RcMode[0][5] = 0;
    u8RcMode[0][6] = 0;
    u8RcMode[0][7] = 0;
    memcpy(u8RcMode + 1,"VBR",4);
    u8RcMode[1][4] = 0;
    u8RcMode[1][5] = 0;
    u8RcMode[1][6] = 0;
    u8RcMode[1][7] = 0;
    u8RcMode[2][7] = 0;
    u8RcMode[4][5] = 0;
    u8RcMode[4][6] = 0;
    u8RcMode[4][7] = 0;
    memcpy(u8RcMode + 2,"AVBR",5);
    u8RcMode[5][6] = 0;
    u8RcMode[5][7] = 0;
    memcpy(u8RcMode + 3,"UBR",4);
    u8RcMode[3][4] = 0;
    u8RcMode[3][5] = 0;
    u8RcMode[3][6] = 0;
    u8RcMode[3][7] = 0;
    memcpy(u8RcMode + 4,"CVBR",5);
    memcpy(u8RcMode + 5,"FIXQP",6);
    pSVar2 = DrvVenc50GetDev(0);
    local_c8 = 0;
    do
    {
        if (((u32ChannelBitMask == 0) || ((1 << (local_c8 & 0xff) & u32ChannelBitMask) != 0)) && (pvVar21 = pSVar2->pContext[local_c8], pvVar21 != NULL))
        {
            (*pFunc)(handle, "-------------------------------------------------------------------------------------\n" );
            (*pFunc)(handle,"%-12s:%8s %8s %8s %8s %8s %8s %8s %8s\n","Base","Dev_id","Ctx_id","Width", "Height","CROP_X","CROP_Y","GOP","FPS");
            uVar27 = *(u32 *)((int)pvVar21 + 0xb4);
            uVar29 = *(u32 *)((int)pvVar21 + 0xb8);
            bVar1 = *(u8 *)((int)pvVar21 + 0xe2c);
            uVar3 = ((u32)(uVar27 * 100) / (u32)(uVar29));
            uVar34 = (((u64)((u32)(uVar3) % (u32)(100)) << 32) | ((u32)(uVar3) / (u32)(100)));
            uVar17 = (u32)(uVar34 >> 0x20);
            uVar3 = ((u32)(uVar27) / (u32)(uVar29));
            uVar7 = *(u32 *)((int)pvVar21 + 0xb0);
            uVar27 = (u32)*(u16 *)((int)pvVar21 + 0x4e);
            uVar29 = (u32)*(u16 *)((int)pvVar21 + 0x4c);
            (*pFunc)(handle,"             %8u %8u %8d %8d %8d %8d %8d %6u.%01u\n",pSVar2->u32DevId, (u32)bVar1,(u32)*(u16 *)((int)pvVar21 + 0x50), (u32)*(u16 *)((int)pvVar21 + 0x52),uVar29,uVar27,uVar7,uVar3,uVar17);
            pbVar28 = *(u8 **)((int)pvVar21 + 0x2158);
            if (pbVar28 != NULL)
            {
                (*pFunc)(handle,"%-12s:%8s %8s %8s\n","PreChn","Ctxid","Width","Height",uVar29,uVar27,uVar7, uVar3,uVar17);
                (*pFunc)(handle,"             %8d %8d %8d\n",(u32)*pbVar28, (u32)*(u16 *)(pbVar28 + 0x48),(u32)*(u16 *)(pbVar28 + 0x4a));
            }
            pbVar28 = *(u8 **)((int)pvVar21 + 0x215c);
            if (pbVar28 != NULL)
            {
                (*pFunc)(handle,"%-12s:%8s %8s %8s\n","NextChn","Ctxid","Width","Height",uVar29,uVar27,uVar7 ,uVar3,uVar17);
                (*pFunc)(handle,"             %8d %8d %8d\n",(u32)*pbVar28, (u32)*(u16 *)(pbVar28 + 0x48),(u32)*(u16 *)(pbVar28 + 0x4a));
            }
            (*pFunc)(handle,"%-12s:%8s %8s       %17s  %16s  %19s\n","BsInfo","Miu","Size(B)", "RealKbps(2/6sec)","RealFps(2/6sec)","SizeExceed(2/6sec)",uVar7,uVar3,uVar17);
            uVar3 = *(u32 *)((int)pvVar21 + 0x2180);
            uVar27 = *(u32 *)((int)pvVar21 + 0x2248);
            iVar22 = *(int *)((int)pvVar21 + 0x1f00);
            uVar17 = *(u32 *)((int)pvVar21 + 0x22e4);
            if (iVar22 < 0)
                iVar22 = iVar22 + 7;
            uVar7 = *(u32 *)((int)pvVar21 + 0x221c);
            uVar34 = (((u64)((u32)(uVar27) % (u32)(100)) << 32) | ((u32)(uVar27) / (u32)(100)));
            (*pFunc)(handle,"             %8u %8d       %8d/%-8d %6u.%02u/%u.%02u  %10d/%-10d\n",0, iVar22 >> 3,*(u32 *)((int)pvVar21 + 0x2214), *(u32 *)((int)pvVar21 + 0x22dc),uVar3 / 100,uVar3 % 100,uVar27 / 100, (int)(uVar34 >> 0x20),uVar7,uVar17);
            (*pFunc)(handle,"%-12s:%8s %8s %8s %8s %10s %12s %8s %8s %13s %8s %8s\n","EncTime(ms)","Total" ,"Fire","Isr","Done","Isr->Done","Done->Start","I-frame"," P-frame","Hw(ms)I/P", "MaxI(ms)","MaxP(ms)");
            local_6c[0] = "Fire";
            local_c0 = 0;
            puVar23 = (u32 *)((int)pvVar21 + 0x2190);
            while ( 1 )
            {
                uVar3 = puVar23[0x14] / 100;
                uVar8 = puVar23[0x14] % 100;
                uVar27 = puVar23[0x15] / 100;
                uVar9 = puVar23[0x15] % 100;
                uVar29 = puVar23[0x17] / 100;
                uVar10 = puVar23[0x17] % 100;
                uVar31 = puVar23[0x1b] / 100;
                uVar11 = puVar23[0x1b] % 100;
                uVar25 = puVar23[0x1c] / 100;
                uVar12 = puVar23[0x1c] % 100;
                uVar30 = puVar23[0x1f] / 100;
                iVar22 = puVar23[0x1f] + uVar30 * -100;
                uVar13 = puVar23[0x20] / 100;
                iVar14 = puVar23[0x20] + uVar13 * -100;
                pcVar5 = "(2 Sec)";
                if (local_c0 != 0)
                    pcVar5 = "(6 Sec)";
                (*pFunc)(handle, "             %5u.%02u %5u.%02u %5u.%02u %5u.%02u %7u.%02u %9u.%02u %5u.%02u %5u.%02u %3u.%02u/%3u.%02u %5u.%02u %5u.%02u %8s\n" ,*puVar23 / 100,*puVar23 % 100,puVar23[4] / 100,puVar23[4] % 100,puVar23[8] / 100, puVar23[8] % 100,puVar23[0x10] / 100,puVar23[0x10] % 100,puVar23[0xc] / 100, puVar23[0xc] % 100,uVar3,uVar8,uVar27,uVar9,uVar29,uVar10,uVar31,uVar11,uVar25, uVar12,uVar30,iVar22,uVar13,iVar14,pcVar5);
                if (local_c0 != 0)
                    break;
                local_c0 = 1;
                puVar23 = puVar23 + 0x32;
            }
            (*pFunc)(handle,"%-12s:%8s %8s %8s %8s %8s %8s %8s %8s %8s\n","CntInfo","FrmCnt",local_6c[0], "Done","ISR","DoneISR","FireIn","Fireout","DoneIn","Doneout",uVar3,uVar8,uVar27,uVar9 ,uVar29,uVar10,uVar31,uVar11,uVar25,uVar12,uVar30,iVar22,uVar13,iVar14,pcVar5);
            (*pFunc)(handle,"             %8u %8u %8u %8u %8u %8u %8u %8u %8u\n", *(u32 *)((int)pvVar21 + 0x1c2c),*(u32 *)((int)pvVar21 + 0x23b8), *(u32 *)((int)pvVar21 + 0x23bc),pSVar2->u32DevIsrCnt,pSVar2->u32DevDoneIsrCnt, *(u32 *)((int)pvVar21 + 0x23b0),*(u32 *)((int)pvVar21 + 0x23d4), *(u32 *)((int)pvVar21 + 0x23b4),*(u32 *)((int)pvVar21 + 0x23d0));
            pcVar5 = "AveQp";
            (*pFunc)(handle,"%-12s:%8s %8s %8s %14s %13s %13s %8s %8s\n","RC","RcMode","SliceQp","AveQp", "LastGOP(Byte)","iQp[min:max]","pQp[min:max]","QPdelta","BitRate");
            iVar22 = *(int *)((int)pvVar21 + 0xac);
            uVar3 = *(u32 *)((int)pvVar21 + 0xc0);
            bVar1 = *(u8 *)((int)pvVar21 + 0x1c97);
            uVar34 = (((u64)(u32)((int)(uVar3 / 1000) % (int)(1000)) << 32) | (u32)((int)(uVar3 / 1000) / (int)(1000)));
            uVar17 = (u32)(uVar34 >> 0x20);
            uVar3 = uVar3 / 1000000;
            iVar14 = (int)*(char *)((int)pvVar21 + 200);
            uVar27 = (u32)*(u8 *)((int)pvVar21 + 0xc6);
            uVar29 = (u32)*(u8 *)((int)pvVar21 + 199);
            (*pFunc)(handle,"             %8s %8d %8d %14llu     [%3d:%3d]     [%3d:%-3d] %8d  %d.%03dM\n" ,local_6c + iVar22 * 2,(u32)bVar1,*(u32 *)((int)pvVar21 + 0x1f30),pcVar5, *(u32 *)((int)pvVar21 + 0x2350),*(u32 *)((int)pvVar21 + 0x2354), (u32)*(u8 *)((int)pvVar21 + 0xc5),(u32)*(u8 *)((int)pvVar21 + 0xc4),uVar29, uVar27,iVar14,uVar3,uVar17);
            pcVar35 = "BGFpsDst";
            (*pFunc)(handle,"%-12s:%8s %9s %9s %9s %9s %9s %9s\n","Roi/Map","QPmap","AbsQpmap","ForcMode", "LamdKeep","CusKeep","BGFpsSrc","BGFpsDst");
            uVar7 = *(u32 *)((int)pvVar21 + 0xba4);
            pcVar5 = *(char **)((int)pvVar21 + 0xba0);
            pcVar15 = "on";
            if (*(s8 *)((int)pvVar21 + 0x1d90) == 0)
                pcVar15 = "off";
            (*pFunc)(handle,"             %8s %9d %9d %9d %9d %9d %9d\n",pcVar15, (u32)*(u8 *)((int)pvVar21 + 0xbaa),(u32)*(u8 *)((int)pvVar21 + 0xba8), *(u32 *)((int)pvVar21 + 0x1db8),*(u32 *)((int)pvVar21 + 0x1dbc),pcVar5, uVar7,pcVar35,uVar29,uVar27,iVar14,uVar3,uVar17);
            if (*(int *)((int)pvVar21 + 0xadc) != 0)
            {
                uVar8 = 0;
                pcVar5 = "qp";
                (*pFunc)(handle,"             %8s:%4s %4s %4s %4s %4s\n","ROI","x","y","w","h","qp",uVar7, pcVar35,uVar29,uVar27,iVar14,uVar3,uVar17);
                pvVar26 = pvVar21;
                do
                {
                    if ((local_c0 << (uVar8 & 0xff) & *(u32 *)((int)pvVar21 + 0xadc)) != 0)
                    {
                        pcVar5 = (char *)(*(short *)((int)pvVar26 + 0xae2) + -0x20);
                        (*pFunc)(handle,"             %8d:%4d %4d %4d %4d %4d\n",uVar8, (int)*(short *)((int)pvVar26 + 0xae4),(int)*(short *)((int)pvVar26 + 0xae6), (int)*(short *)((int)pvVar26 + 0xae8),(int)*(short *)((int)pvVar26 + 0xaea), pcVar5,uVar7,pcVar35);
                    }
                    uVar8 = uVar8 + 1;
                    pvVar26 = (void *)((int)pvVar26 + 0xc);
                } while (uVar8 != 0x10);
            }
            uVar17 = *(u32 *)((int)pvVar21 + 0x1a98);
            uVar18 = *(u32 *)((int)pvVar21 + 0x1a9c);
            pcVar36 = "OutPutUV";
            uVar7 = *(u32 *)((int)pvVar21 + 0x1a90);
            uVar19 = *(u32 *)((int)pvVar21 + 0x1a94);
            pcVar35 = "OutPutY";
            uVar20 = *(u32 *)((int)pvVar21 + 0x1e34);
            (*pFunc)(handle,"%-12s:%8s:0x%llx %8s:0x%llx %9s:0x%llx %8s:0x%llx %8s:0x%llx\n","InOutput", "BufY",*(u32 *)((int)pvVar21 + 0x1dd0),*(u32 *)((int)pvVar21 + 0x1dd4), "BufC",pcVar5,*(u32 *)((int)pvVar21 + 0x1de8), *(u32 *)((int)pvVar21 + 0x1dec),"OutPutes",uVar27, *(u32 *)((int)pvVar21 + 0x1e30),uVar20,"OutPutY",uVar9,uVar7,uVar19,"OutPutUV" ,uVar11,uVar17,uVar18);
            (*pFunc)(handle,"%-12s:%8s:0x%x %8s:0x%x %8s:0x%x\n","CMDQ","bank",pSVar2->u32CmdqRegBase, "start",*(u32 *)((int)pvVar21 + 0x1c30),"end", *(u32 *)((int)pvVar21 + 0x1c34));
            (*pFunc)(handle,"%-12s:%8s %8s %8s %8s %8s %8s %8s %8s %8s %8s\n","Ring&Ref","InIfc","InRing", "RefRing","Tmvp","Type","GopLay","ltrRef","SearchW","SearchH","EarlyT");
            pcVar5 = "on";
            pcVar15 = "off";
            if (*(int *)((int)pvVar21 + 0x18a0) != 2)
                pcVar5 = "off";
            if ((*(s8 *)((int)pvVar21 + 0xe4c) != 0) && (pcVar15 = "MultiR", *(int *)((int)pvVar21 + 0xe50) != 5))
                pcVar15 = "???";
            pcVar6 = "on";
            if (*(s8 *)((int)pvVar21 + 0xe2e) == 0)
            {
                pcVar16 = "off";
            }
            else
                pcVar16 = "on";
            if (*(s8 *)((int)pvVar21 + 0xe32) == 0)
                pcVar6 = "off";
            if (*(short *)((int)pvVar21 + 0x1c12) == 0)
            {
                pcVar32 = "I";
            }
            else
                pcVar32 = "P";
            if (*(int *)((int)pvVar21 + 0x1744) == 0)
            {
                pcVar4 = "Normal";
            }
            else
            {
                pcVar4 = "Three";
                if (*(int *)((int)pvVar21 + 0x1744) == 1)
                    pcVar4 = "Two";
            }
            uVar3 = (u32)*(u8 *)((int)pvVar21 + 0xe3b);
            uVar27 = (u32)*(u8 *)((int)pvVar21 + 0xe3a);
            pcVar24 = "off";
            if (*(s8 *)((int)pvVar21 + 0xe2d) == 0)
            {
                pcVar33 = "off";
            }
            else
                pcVar33 = "on";
            uVar29 = (u32)*(u8 *)((int)pvVar21 + 0xe39);
            (*pFunc)(handle,"             %8s %6s/%1d %8s %8s %8s %8s %8s %8d %8d %8d\n",pcVar5,pcVar15, *(int *)((int)pvVar21 + 0xe50),pcVar16,pcVar6,pcVar32,pcVar4,pcVar33,uVar29,uVar27, uVar3,uVar20,pcVar35,uVar9,uVar7,uVar19,pcVar36,uVar11,uVar17,uVar18);
            pcVar5 = "Ymax";
            (*pFunc)(handle,"%-12s:%8s %8s %8s %8s %8s %8s %8s\n","IntraRefresh","LineNum","SliceNm", "FrameEn","Mb","YPosEnd","Ymin","Ymax");
            uVar8 = (u32)*(u8 *)((int)pvVar21 + 0x18b1);
            if (*(s8 *)((int)pvVar21 + 0x18ac) == 0)
            {
                pcVar15 = "off";
            }
            else
                pcVar15 = "on";
            (*pFunc)(handle,"             %8d %8d %8s %8d %8d %8d %8d\n", *(u32 *)((int)pvVar21 + 0x18a8),(u32)*(u8 *)((int)pvVar21 + 0x18ad),pcVar15 ,(u32)*(u8 *)((int)pvVar21 + 0x18ae),(u32)*(u8 *)((int)pvVar21 + 0x18af), (u32)*(u8 *)((int)pvVar21 + 0x18b0),uVar8,pcVar5,uVar29,uVar27,uVar3);
            pcVar15 = "ScdnMode";
            (*pFunc)(handle,"%-12s:%8s %8s %8s %8s %9s\n","Sad/Scdn","SadEn","SadW","SadH","Scdn", "ScdnMode");
            if (*(s8 *)((int)pvVar21 + 0x1c07) == 1)
            {
                if (*(s8 *)((int)pvVar21 + 0x1c08) == 0)
                {
                    pcVar24 = "only";
                }
                else if (*(s8 *)((int)pvVar21 + 0x1c08) == 1)
                    pcVar24 = "on";
            }
            (*pFunc)(handle,"             %8d %8d %8d %8s   0x%x\n",(u32)*(u8 *)((int)pvVar21 + 0x1938) ,*(u32 *)((int)pvVar21 + 0x1948),*(u32 *)((int)pvVar21 + 0x1944), pcVar24,g_u32ScdnMode,pcVar15,uVar8,pcVar5,uVar29,uVar27,uVar3);
            (*pFunc)(handle,"%-12s:%8s %8s %8s %8s %8s %8s\n","Cycle/ReEnc","LastI","LastP","MaxI","MaxP", "IThr(b)","PThr(b)");
            (*pFunc)(handle,"             %8u %8u %8u %8u %8u %8u\n", *(u32 *)((int)pvVar21 + 0x2360),*(u32 *)((int)pvVar21 + 0x2368), *(u32 *)((int)pvVar21 + 0x2364),*(u32 *)((int)pvVar21 + 0x236c), *(u32 *)((int)pvVar21 + 0x6c),*(u32 *)((int)pvVar21 + 0x70));
            (*pFunc)(handle,"%-12s:%8s %13s %8s %8s\n","Debreath","Enable","Strength-0/1","IntraR","PreEn" );
            (*pFunc)(handle,"             %8u %6u/%-6u %8u %8u\n",(u32)*(u8 *)((int)pvVar21 + 0xe20), *(u32 *)((int)pvVar21 + 0xe28),(u32)*(u8 *)((int)pvVar21 + 0xe26), (u32)*(u8 *)((int)pvVar21 + 0xe27),(u32)*(u8 *)((int)pvVar21 + 0x2131));
            if (*(int *)((int)pvVar21 + 4) == 1)
            {
                pcVar5 = "Scalinglist";
                (*pFunc)(handle,"%-12s:%8s %8s %8s %8s %8s %11s %12s\n","Misc","Profile","Entropy","DbkDis", "Alpha","Beta","CbQpOffset","Scalinglist");
                if (*(int *)((int)pvVar21 + 0x68) == 0x42)
                {
                    pcVar15 = "Base";
                }
                else
                {
                    pcVar15 = "High";
                    if (*(int *)((int)pvVar21 + 0x68) == 0x4d)
                        pcVar15 = "Main";
                }
                pcVar35 = "CAVLC";
                if (*(s8 *)((int)pvVar21 + 100) != 0)
                    pcVar35 = "CABAC";
                (*pFunc)(handle,"             %8s %8s %8u %8u %8u %11u %12u\n",pcVar15,pcVar35, (u32)*(u8 *)((int)pvVar21 + 0x75),(int)*(char *)((int)pvVar21 + 0x77), (int)*(char *)((int)pvVar21 + 0x78),(int)*(char *)((int)pvVar21 + 0x84), *(u32 *)((int)pvVar21 + 0xc58),pcVar5);
                (*pFunc)(handle,"%-12s:%15s %11s %8s\n","Penalty","Intra-16/8/4","Inter-16/8","Skip");
                (*pFunc)(handle,"            %6d/%d/%-6d %6d/%-6d %6d\n", (int)*(short *)((int)pvVar21 + 0x98),(int)*(short *)((int)pvVar21 + 0x96), (int)*(short *)((int)pvVar21 + 0x94),(int)*(short *)((int)pvVar21 + 0x9e), (int)*(short *)((int)pvVar21 + 0x9c),(int)*(short *)((int)pvVar21 + 0xa4));
            }
            else if (*(int *)((int)pvVar21 + 4) == 2)
            {
                (*pFunc)(handle,"%-12s:%8s %8s %8s %8s %11s %11s %12s %9s\n","Misc","DbkDis","Alpha","Beta", "Sao","CbQpOffset","CrQpOffset","Scalinglist","Transkip");
                (*pFunc)(handle,"            %8d %8d %8d %8d %11d %11d %12d %9d\n", (u32)*(u8 *)((int)pvVar21 + 0x75),(int)*(char *)((int)pvVar21 + 0x77), (int)*(char *)((int)pvVar21 + 0x78),(u32)*(u8 *)((int)pvVar21 + 0xe30), (int)*(char *)((int)pvVar21 + 0x84),(int)*(char *)((int)pvVar21 + 0x85), *(u32 *)((int)pvVar21 + 0xc58),(u32)*(u8 *)((int)pvVar21 + 0xe34));
                (*pFunc)(handle,"%-12s:%-20s %15s %15s\n","Penalty","Intra-32/16/8/4","Inter-32/16/8", "Skip-32/16/8");
                (*pFunc)(handle,"            %6d/%d/%d/%-6d    %6d/%d/%-6d    %6d/%d/%-6d\n", (int)*(short *)((int)pvVar21 + 0x9a),(int)*(short *)((int)pvVar21 + 0x98), (int)*(short *)((int)pvVar21 + 0x96),(int)*(short *)((int)pvVar21 + 0x94), (int)*(short *)((int)pvVar21 + 0xa0),(int)*(short *)((int)pvVar21 + 0x9e), (int)*(short *)((int)pvVar21 + 0x9c),(int)*(short *)((int)pvVar21 + 0xa6), (int)*(short *)((int)pvVar21 + 0xa4),(int)*(short *)((int)pvVar21 + 0xa2));
            }
        }
        local_c8 = local_c8 + 1;
    } while (local_c8 != 0x40);
    return 0;
}

void MI_VENC_Wrapper_Venc50ProcShowExlog(PROC_PRINT pFunc, void *pHandle, void *pPriv)
{
    pFunc(pHandle, "mhal vcodec  dump ramlog usage\n");
    pFunc(pHandle, "echo ramlog [0 or 1] > /proc/mi_modules/mi_venc/debug_hal/ex_log 1:dump ramlog on  0: dump ramlog off\n");
    pFunc(pHandle, "echo ramlog 1 path > /proc/mi_modules/mi_venc/debug_hal/ex_log dump ramlog to specified path\n");
    pFunc(pHandle, "echo rclog [level] [ctxId] > /proc/mi_modules/mi_venc/debug_hal/ex_log enable rc log\n\
                     level bits:\
                    0xff: open all level\
                    ");
}

int MI_VENC_Wrapper_Venc50ProcWriteRamlog(uint8 *u8TempTag, uint32 u328DumpRamCtrl, uint8 *u8Path)
{
    if (u328DumpRamCtrl == 1)
    {
        DrvVencStarRamlogthread(u8Path);
    }
    else if (u328DumpRamCtrl == 0)
        DrvVencRamlogDeInit();
    return 0;
}

MI_S32 MI_VENC_Wrapper_Venc50ProcWriteRclog(uint8 *u8TempTag, uint32 u32Enable, uint32 u32RcLogCtxNum)
{
    g_u32RcLogCtx   = u32RcLogCtxNum;
    g_u32RcLogLevel = u32Enable;
    return 0;
}

void MI_VENC_Wrapper_Venc50ProcShowLogCtl(PROC_PRINT pFunc, void *pHandle, void *pPriv)
{
    pFunc(pHandle, "VenLogLv: %u\n", g_u32VenLogLevel);
}

void MI_VENC_Wrapper_Venc50ProcWriteLogCtl(uint32 u32LogLevel)
{
    g_u32VenLogLevel = u32LogLevel;
}

