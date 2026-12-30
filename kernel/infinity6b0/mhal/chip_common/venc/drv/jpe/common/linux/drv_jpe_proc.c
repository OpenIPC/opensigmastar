#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "../../../../hal/i6b0/common/inc/mhve_def.h"
#include "../../../../hal/i6b0/jpe/sstar_v2/inc/hal_jpe_defs.h"
#include "../../../../hal/i6b0/jpe/sstar_v2/inc/hal_jpe_ios.h"
#include "../../../../hal/i6b0/jpe/sstar_v2/inc/jpe_rc_util.h"
#include "../../../../hal/i6b0/jpe/sstar_v2/inc/jpe_enc_rc.h"
#include "../../../../hal/i6b0/jpe/sstar_v2/inc/hal_jpe_ops.h"
#include "../../sstar_v2/inc/drv_jpe_ctx.h"
#include "../../sstar_v2/inc/drv_jpe_dev.h"
#include "../../../common/inc/drv_venc_sys.h"
#include "../../../common/inc/drv_codec_module.h"

#define VEN_ERR(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define MEM_CALLOC(n, s)              \
    ({                                \
        ven_mem_allc_release_cnt++;   \
        CamOsMemCalloc(n, s);         \
    })

#define MEM_FREE(p)                   \
    do                                \
    {                                 \
        CamOsMemRelease(p);           \
        ven_mem_allc_release_cnt--;   \
    } while (0)

#define JPE_QUEUE_LIST_ENTRY(ptr, type, member) container_of(ptr, type, member)

#define JPE_QUEUE_LIST_FOR_EACH_ENTRY(pos, head, member)                       \
    for (pos = JPE_QUEUE_LIST_ENTRY((head)->pNext, typeof(*pos), member);      \
         &pos->member != (head);                                               \
         pos = JPE_QUEUE_LIST_ENTRY(pos->member.pNext, typeof(*pos), member))

struct JpeDevList_t
{
    struct CamOsListHead_t tList;
    JpeDev_t *pJpeDev;
};

typedef struct JpeDevList_t JpeDevList_t;

static int JpeProcShowDevInfo(struct seq_file *m, void *v);
static int JpeProcOpenDevInfo(struct inode *inode, struct file *file);
static int JpeProcShowCtxInfo(struct seq_file *m, void *v);
static int JpeProcOpenCtxInfo(struct inode *inode, struct file *file);
static ssize_t JpeProcWriteCtxInfo(struct file *file, const char *buffer, size_t count, loff_t *pos);
static int JpeProcShowHisEncParam(struct seq_file *m, void *v);
static ssize_t JpeProcWriteHisEncParamInfo(struct file *file, const char *buffer, size_t count, loff_t *pos);
static int JpeProcOpenHisEncParam(struct inode *inode, struct file *file);
void JpeProcInit(JpeDev_t *pJpeDev);
void JpeProcDeInit(JpeDev_t *pJpeDev);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_DEFAULT;

static CamOsMutex_t _gtJpeProcMutex;

static JpeDevList_t _gtJpeDevList;

static unsigned int _gJpeDevCnt;

struct proc_dir_entry *_gpRootJpeDir;

static int nShowCtxInfoDevId = -1;

static int nShowCtxInfoCtxId = -1;

static int nShowHisEncParamDevId = -1;

static int nShowHisEncParamCtxId = -1;

static int JpeProcShowDevInfo(struct seq_file *m, void *v)
{
    u32 uVar1;
    int iVar2;
    int iVar3;
    void *pvVar4;
    JpeDevList_t *pJVar5;
    int iVar6;
    JpeDevList_t *pJVar7;
    int a2;
    JpeCtx_t *pJVar8;

    a2 = 0;
    CamOsMutexLock(&_gtJpeProcMutex);
    pJVar5 = (JpeDevList_t *)_gtJpeDevList.tList.pNext;
    pJVar7 = (JpeDevList_t *)(_gtJpeDevList.tList.pNext)->pNext;
    while (pJVar5 != &_gtJpeDevList)
    {
        if (pJVar5->pJpeDev != NULL)
        {
            iVar6 = 0;
            seq_printf(m,"JPE Dev%d (bank 0x%04X) mem_cnt:%d\n",a2, ((u32)pJVar5->pJpeDev->pJpeIosCB[1].release & 0xffffff) >> 9, ven_mem_allc_release_cnt);
            seq_printf(m,"  Ctx     W     H     FrmCnt   RC    FPS   RC-Params\n");
            seq_printf(m, " -------------------------------------------------------------------------------\n" );
            do
            {
                pJVar8 = pJVar5->pJpeDev->pJpeCtx[iVar6];
                if (pJVar8 != NULL)
                {
                    pvVar4 = pJVar8->pJpeOpsCB;
                    if (*(int *)((int)pvVar4 + 0x170) == 0)
                    {
                        iVar2 = *(int *)((int)pvVar4 + 0x15c);
                        iVar3 = *(int *)((int)pvVar4 + 0x2b8);
                        uVar1 = ((u32)(*(u32 *)((int)pvVar4 + 0x284)) / (u32)(*(u32 *)((int)pvVar4 + 0x288)));
                        seq_printf(m,"   %2d  %4d  %4d %10d  CQP     %2d   QFactor(0:User QTable): %d\n" ,pJVar8->iIndex,*(int *)((int)pvVar4 + 0x158),iVar2,iVar3,uVar1, *(int *)((int)pvVar4 + 700));
                    }
                    else if (*(int *)((int)pvVar4 + 0x170) == 1)
                    {
                        iVar2 = *(int *)((int)pvVar4 + 0x15c);
                        iVar3 = *(int *)((int)pvVar4 + 0x2b8);
                        uVar1 = ((u32)(*(u32 *)((int)pvVar4 + 0x284)) / (u32)(*(u32 *)((int)pvVar4 + 0x288)));
                        seq_printf(m, "   %2d  %4d  %4d %10d  CBR     %2d   BitRate: %d   QFactor: %d/%d\n", pJVar8->iIndex,*(int *)((int)pvVar4 + 0x158),iVar2,iVar3,uVar1, *(int *)((int)pvVar4 + 0x280),*(int *)((int)pvVar4 + 0x278), *(int *)((int)pvVar4 + 0x27c));
                    }
                }
                iVar6 = iVar6 + 1;
            } while (iVar6 != 0x10);
        }
        a2 = a2 + 1;
        pJVar5 = pJVar7;
        pJVar7 = (JpeDevList_t *)(pJVar7->tList).pNext;
    }
    CamOsMutexUnlock(&_gtJpeProcMutex);
    return 0;
}

static int JpeProcOpenDevInfo(struct inode *inode, struct file *file) { return single_open(file, JpeProcShowDevInfo, NULL); }

static const struct file_operations JpeProcOpsDevInfo = {NULL, seq_lseek, seq_read, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, JpeProcOpenDevInfo, NULL, single_release};

static int JpeProcShowCtxInfo(struct seq_file *m, void *v)
{
    void *pcVar1;
    u32 uVar2;
    JpeDev_t *pJVar3;
    int (*p_Var4)();
    int (*p_Var5)();
    JpeCtx_t *pJVar6;
    JpeDevList_t *pJVar7;
    void *pvVar8;
    JpeIosCB_t *pJVar9;
    u32 uVar10;
    int a3;
    int a3_00;
    u32 uVar11;
    u32 uVar12;
    JpeCtx_t **ppJVar13;
    u32 uVar14;
    u32 uVar15;
    int local_50;
    JpeDevList_t *local_48;
    int local_44;
    int local_40;
    int local_3c;

    CamOsMutexLock(&_gtJpeProcMutex);
    if ((nShowCtxInfoDevId < 0) || (nShowCtxInfoCtxId < 0))
    {
        seq_printf(m, "Please Specify Dev and Ctx by Following Command:\n  echo [DevId] [CtxId] > /proc/jpe/ctx_info\n" );
    }
    else
    {
        a3 = 0;
        a3_00 = 0;
        local_3c = 0;
        local_40 = 0;
        local_44 = 0;
        local_50 = 0;
        pJVar7 = (JpeDevList_t *)_gtJpeDevList.tList.pNext;
        local_48 = (JpeDevList_t *)(_gtJpeDevList.tList.pNext)->pNext;
        while (pJVar7 != &_gtJpeDevList)
        {
            pJVar3 = pJVar7->pJpeDev;
            if (pJVar3 != NULL)
            {
                ppJVar13 = (JpeCtx_t **)&pJVar3->pJpeIosCB;
                a3_00 = 0;
LAB_00055c74:
                ppJVar13 = ppJVar13 + 1;
                pJVar6 = *ppJVar13;
                if (((pJVar6 == NULL) || (nShowCtxInfoDevId != local_50)) || (nShowCtxInfoCtxId != a3_00)) goto LAB_00055f72;
                pJVar9 = pJVar3->pJpeIosCB;
                pvVar8 = pJVar6->pJpeOpsCB;
                p_Var4 = pJVar9[5].setBank;
                while ((void **)p_Var4 != &pJVar9[5].setBank)
                {
                    local_44 = local_44 + 1;
                    pcVar1 = p_Var4 + 0xc;
                    p_Var4 = *(void **)p_Var4;
                    if ((1 << (pJVar6->iIndex & 0xffU) & *(u32 *)pcVar1) != 0)
                    {
                        local_3c = local_3c + 1;
                    }
                }
                p_Var5 = pJVar9[5].isrFunc;
                while ((void **)p_Var5 != &pJVar9[5].isrFunc)
                {
                    local_40 = local_40 + 1;
                    pcVar1 = p_Var5 + 0xc;
                    p_Var5 = *(void **)p_Var5;
                    if ((1 << (pJVar6->iIndex & 0xffU) & *(u32 *)pcVar1) != 0)
                    {
                        a3 = a3 + 1;
                    }
                }
                seq_printf(m,"JPE Dev%d-Ctx%d Info\n",local_50,a3_00);
                seq_printf(m,"    InputMod     :  0x%x\n",*(u32 *)((int)pvVar8 + 0xac));
                seq_printf(m,"    Resolution   :  %d x %d\n",*(int *)((int)pvVar8 + 0x158), *(int *)((int)pvVar8 + 0x15c));
                uVar2 = ((u32)(*(u32 *)((int)pvVar8 + 0x284)) / (u32)(*(u32 *)((int)pvVar8 + 0x288)));
                seq_printf(m,"    FPS          :  %2d\n",uVar2);
                seq_printf(m,"    Frame Count  :  %d\n",*(int *)((int)pvVar8 + 0x2b8));
                seq_printf(m,"    Dev/Ctx/Ios  :  NULL ~ NULL ~ %d\n",(int)pJVar9[4].isrFunc);
                seq_printf(m,"    Dev EncCnt/DoneCnt  :  %d ~ %d\n",local_44,local_40);
                seq_printf(m,"    Ctx EncCnt/DoneCnt  :  %d ~ %d\n",local_3c,a3);
                seq_printf(m,"    QFactor(0:User QTable)  :  %d    range(cbr only)[%d/%d]\n", *(int *)((int)pvVar8 + 700),*(int *)((int)pvVar8 + 0x278), *(int *)((int)pvVar8 + 0x27c));
                seq_printf(m,"    OutbufSize(Bit)   :  %d\n",*(int *)((int)pvVar8 + 0x3c8));
                pJVar3 = pJVar7->pJpeDev;
                seq_printf(m, "    EncCnt       :  Fire[%d/%d]  Done[%d/%d]  Cancel[%d/%d]  Isr[%d]  IsrDone[%d]  IsrRingFull[%d]  IsrBufFull[%d]\n" ,(pJVar6->tInfoCnt).uFireIn,(pJVar6->tInfoCnt).uFireOut, (pJVar6->tInfoCnt).uDoneIn,(pJVar6->tInfoCnt).uDoneOut, (pJVar6->tInfoCnt).uCancelIn,(pJVar6->tInfoCnt).uCancelOut, (pJVar3->tIsrCnt).uIsrCnt,(pJVar3->tIsrCnt).uIsrDoneCnt, (pJVar3->tIsrCnt).uIsrRingFullCnt,(pJVar3->tIsrCnt).uIsrBufFullCnt);
                seq_printf(m,"    Real kbps   : %6d %6d %6d %6d %6d (1/3/5/10/60 Sec)\n", pJVar6->tRCStates[0].kbps,pJVar6->tRCStates[1].kbps,pJVar6->tRCStates[2].kbps, pJVar6->tRCStates[3].kbps,pJVar6->tRCStates[4].kbps);
                uVar10 = pJVar6->tRCStates[1].fps_x100;
                uVar11 = pJVar6->tRCStates[2].fps_x100;
                uVar14 = pJVar6->tRCStates[3].fps_x100;
                uVar2 = pJVar6->tRCStates[4].fps_x100;
                seq_printf(m, "    Real FPS    :  %2d.%02d  %2d.%02d  %2d.%02d  %2d.%02d  %2d.%02d (1/3/5/10/60 Sec)\n" ,pJVar7->pJpeDev->pJpeCtx[a3_00]->tRCStates[0].fps_x100 / 100, pJVar6->tRCStates[0].fps_x100 % 100,uVar10 / 100,uVar10 % 100,uVar11 / 100, uVar11 % 100,uVar14 / 100,uVar14 % 100,uVar2 / 100,uVar2 % 100);
                seq_printf(m, "    Enc Time(ms):  Total   Fire    Isr   Isr->Done    Done  Done->Start\n");
                uVar15 = pJVar6->tRCStates[0].av_time_ms;
                uVar12 = pJVar6->tRCStates[0].av_fire_time_ms;
                uVar14 = pJVar6->tRCStates[0].av_done_start_time_ms;
                uVar2 = pJVar6->tRCStates[0].av_isr_time_ms;
                uVar10 = pJVar6->tRCStates[0].av_isr_done_time_ms;
                uVar11 = pJVar6->tRCStates[0].av_done_time_ms;
                seq_printf(m, "                  %3d.%02d  %2d.%02d  %3d.%02d  %2d.%02d       %2d.%02d  %2d.%02d      (1 Sec)\n" ,uVar15 / 100,uVar15 % 100,uVar12 / 100,uVar12 % 100,uVar2 / 100,uVar2 % 100, uVar10 / 100,uVar10 % 100,uVar11 / 100,uVar11 % 100,uVar14 / 100,uVar14 % 100);
                uVar15 = pJVar6->tRCStates[1].av_time_ms;
                uVar12 = pJVar6->tRCStates[1].av_fire_time_ms;
                uVar2 = pJVar6->tRCStates[1].av_isr_time_ms;
                uVar10 = pJVar6->tRCStates[1].av_isr_done_time_ms;
                uVar11 = pJVar6->tRCStates[1].av_done_time_ms;
                uVar14 = pJVar6->tRCStates[1].av_done_start_time_ms;
                seq_printf(m, "                  %3d.%02d  %2d.%02d  %3d.%02d  %2d.%02d       %2d.%02d  %2d.%02d      (3 Sec)\n" ,uVar15 / 100,uVar15 % 100,uVar12 / 100,uVar12 % 100,uVar2 / 100,uVar2 % 100, uVar10 / 100,uVar10 % 100,uVar11 / 100,uVar11 % 100,uVar14 / 100,uVar14 % 100);
            }
LAB_00055f7e:
            if ((nShowCtxInfoDevId == local_50) && (nShowCtxInfoCtxId == a3_00)) break;
            local_50 = local_50 + 1;
            pJVar7 = local_48;
            local_48 = (JpeDevList_t *)(local_48->tList).pNext;
        }
        if ((nShowCtxInfoDevId != local_50) || (nShowCtxInfoCtxId != a3_00))
        {
            seq_printf(m,"JPE Dev%d-Ctx%d is Invalid Instance\n",nShowCtxInfoDevId, nShowCtxInfoCtxId);
        }
    }
    CamOsMutexUnlock(&_gtJpeProcMutex);
    return 0;
LAB_00055f72:
    a3_00 = a3_00 + 1;
    if (a3_00 == 0x10) goto LAB_00055f7e;
    goto LAB_00055c74;
}

static int JpeProcOpenCtxInfo(struct inode *inode, struct file *file) { return single_open(file, JpeProcShowCtxInfo, NULL); }

static ssize_t JpeProcWriteCtxInfo(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    u32 uVar2;
    int iVar3;
    size_t p2;
    unsigned long val[2];
    char buf[12];

    p2 = count;
    if (10 < count)
    {
        p2 = 0xb;
    }
    strncpy(buf,"0x00000000\n",0xc);
    uVar2 = CamOsCopyFromUpperLayer(buf,buffer,p2);
    if (uVar2 == 0)
    {
        buf[p2] = 0;
        iVar3 = sscanf(buf,"%li %li",val,val + 1);
        if (iVar3 == 2)
        {
            CamOsMutexLock(&_gtJpeProcMutex);
            nShowCtxInfoDevId = val[0];
            nShowCtxInfoCtxId = val[1];
            CamOsMutexUnlock(&_gtJpeProcMutex);
        }
        count = strnlen(buf,p2);
    }
    if (0)
    {
    }
    return count;
}

static int JpeProcShowHisEncParam(struct seq_file *m, void *v)
{
    return 0;
}

static ssize_t JpeProcWriteHisEncParamInfo(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    u32 uVar2;
    int iVar3;
    size_t p2;
    unsigned long val[2];
    char buf[12];

    p2 = count;
    if (10 < count)
    {
        p2 = 0xb;
    }
    strncpy(buf,"0x00000000\n",0xc);
    uVar2 = CamOsCopyFromUpperLayer(buf,buffer,p2);
    if (uVar2 == 0)
    {
        buf[p2] = 0;
        iVar3 = sscanf(buf,"%li %li",val,val + 1);
        if (iVar3 == 2)
        {
            CamOsMutexLock(&_gtJpeProcMutex);
            nShowHisEncParamDevId = val[0];
            nShowHisEncParamCtxId = val[1];
            CamOsMutexUnlock(&_gtJpeProcMutex);
        }
        count = strnlen(buf,p2);
    }
    if (0)
    {
    }
    return count;
}

static int JpeProcOpenHisEncParam(struct inode *inode, struct file *file)
{
    int iVar1;

    iVar1 = single_open(file,JpeProcShowHisEncParam,0);
    return iVar1;
}

static const struct file_operations JpeProcOpsCtxInfo = {
    NULL, seq_lseek, seq_read, JpeProcWriteCtxInfo, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    JpeProcOpenCtxInfo, NULL, single_release,
};

static const struct file_operations JpeProcOpsHisEncParam = {
    NULL, seq_lseek, seq_read, JpeProcWriteHisEncParamInfo, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    JpeProcOpenHisEncParam, NULL, single_release,
};

void JpeProcInit(JpeDev_t *pJpeDev)
{
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *pCVar2;
    JpeDev_t *pJVar3;
    JpeDev_t *pJVar4;

    pJVar3 = pJpeDev;
    CamOsMutexLock(&_gtJpeProcMutex);
    pJVar4 = (JpeDev_t *)_gJpeDevCnt;
    if (_gJpeDevCnt == 0)
    {
        _gpRootJpeDir = (struct proc_dir_entry *)proc_mkdir("jpe",0);
        if (_gpRootJpeDir == NULL)
        {
            if (-1 < ven_log_filters[3].log_level)
            {
                CamOsPrintf("[ven-e][%s] can not create proc\n",ven_log_filters[3].tag_str);
            }
            goto LAB_0005f912;
        }
        proc_create_data("dev_info",0x124,_gpRootJpeDir,&JpeProcOpsDevInfo,0);
        proc_create_data("ctx_info",0x124,_gpRootJpeDir,&JpeProcOpsCtxInfo,0);
        proc_create_data("histenc_param",0x124,_gpRootJpeDir,&JpeProcOpsHisEncParam,0);
        _gtJpeDevList.tList.pNext = &_gtJpeDevList.tList;
        _gtJpeDevList.tList.pPrev = &_gtJpeDevList.tList;
        pJVar3 = pJVar4;
    }
    ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + 1;
    pCVar2 = (struct CamOsListHead_t *) CamOsMemCalloc(1,0xc);
    pCVar1 = _gtJpeDevList.tList.pPrev;
    _gtJpeDevList.tList.pPrev = pCVar2;
    pCVar2[1].pNext = (struct CamOsListHead_t *)pJpeDev;
    pCVar2->pNext = &_gtJpeDevList.tList;
    pCVar2->pPrev = pCVar1;
    pCVar1->pNext = pCVar2;
    _gJpeDevCnt = _gJpeDevCnt + 1;
LAB_0005f912:
    CamOsMutexUnlock(&_gtJpeProcMutex);
}

void JpeProcDeInit(JpeDev_t *pJpeDev)
{
    struct CamOsListHead_t *ptPos, *ptQ;
    JpeDevList_t *ptTmp;

    CamOsMutexLock(&_gtJpeProcMutex);

    if (_gJpeDevCnt)
    {
        if (_gJpeDevCnt == 1)
        {
            remove_proc_entry("dev_info", _gpRootJpeDir);
            remove_proc_entry("ctx_info", _gpRootJpeDir);
            remove_proc_entry("histenc_param", _gpRootJpeDir);
            remove_proc_entry("jpe", NULL);
            _gpRootJpeDir = NULL;
        }

        CAM_OS_LIST_FOR_EACH_SAFE(ptPos, ptQ, &_gtJpeDevList.tList)
        {
            ptTmp = CAM_OS_LIST_ENTRY(ptPos, JpeDevList_t, tList);
            if (ptTmp->pJpeDev == pJpeDev)
            {
                CAM_OS_LIST_DEL(ptPos);
                MEM_FREE(ptTmp);
            }
        }

        _gJpeDevCnt--;
    }

    CamOsMutexUnlock(&_gtJpeProcMutex);
}
