/* Copyright (c) 2018-2019 Sigmastar Technology Corp.
 All rights reserved.

 Unless otherwise stipulated in writing, any and all information contained
herein regardless in any format shall remain the sole proprietary of
Sigmastar Technology Corp. and be kept in strict confidence
(Sigmastar Confidential Information) by the recipient.
Any unauthorized act including without limitation unauthorized disclosure,
copying, use, reproduction, sale, distribution, modification, disassembling,
reverse engineering and compiling of the contents of Sigmastar Confidential
Information is unlawful and strictly prohibited. Sigmastar hereby reserves the
rights to any and all damages, losses, costs and expenses resulting therefrom.
*/

#define _DISP_SYSFS_C_
//-------------------------------------------------------------------------------------------------
//  Include Files
//-------------------------------------------------------------------------------------------------
#include <linux/platform_device.h>
#include <linux/kernel.h>
#include <linux/interrupt.h>
#include <linux/fs.h>
#include <asm/segment.h>
#include <asm/uaccess.h>
#include <linux/buffer_head.h>
#include <linux/path.h>
#include <linux/namei.h>
#include <linux/delay.h>
#include <linux/device.h>

#include "ms_msys.h"
#include "ms_platform.h"

#include "cam_sysfs.h"
#include "drv_disp_os.h"
#include "hal_disp_common.h"
#include "disp_debug.h"
#include "hal_disp_util.h"
#include "hal_disp_reg.h"

#include "mhal_common.h"
#include "mhal_disp_datatype.h"
#include "mhal_disp.h"
#include "hal_disp_scaler_e.h"
#include "hal_disp_pq.h"
#include "hal_disp_color.h"
#include "drv_disp_if.h"
#include "hal_disp_chip.h"
#include "hal_disp_st.h"
#include "hal_disp_if.h"
#include "drv_disp_ctx.h"

//-------------------------------------------------------------------------------------------------
//  Defines & Macro
//-------------------------------------------------------------------------------------------------
#define DISPUT_SPRINTF_STRCAT(str, _fmt, _args...) \
    do {                                   \
        char tmpstr[1024];                 \
        sprintf(tmpstr, _fmt, ## _args);   \
        strcat(str, tmpstr);               \
    }while(0)

#define DISPUT_SPRINTF(str, _fmt, _args...)  scnprintf(str, PAGE_SIZE, _fmt, ## _args)

#define MOP_FLIP_BUFFER_CNT     2


#define DISPUT_DBG(_fmt, _args...)                 \
    do{                                         \
        CamOsPrintf(PRINT_GREEN _fmt PRINT_NONE, ## _args);       \
    }while(0)

//-------------------------------------------------------------------------------------------------
//  structure
//-------------------------------------------------------------------------------------------------

typedef struct
{
    void *pDevCtx;
    void *pVidLayerCtx;
    void *pInputPotCtx;
    s32 s32IsrRet;
}DispSysFsCtxConfig_t;

typedef struct
{
    void *pInputPot1Ctx;
    void *pInputPot2Ctx;
    void *pInputPot3Ctx;
    void *pInputPot4Ctx;
    void *pInputPot5Ctx;
    void *pInputPot6Ctx;
    void *pInputPot7Ctx;
    void *pInputPot8Ctx;
    void *pInputPot9Ctx;
    void *pInputPot10Ctx;
    void *pInputPot11Ctx;
    void *pInputPot12Ctx;
    void *pInputPot13Ctx;
    void *pInputPot14Ctx;
    void *pInputPot15Ctx;
}DispSysFsCtxMopgOtherConfig_t;


typedef struct
{
    MSYS_DMEM_INFO stDmem;
    MS_BOOL bUsed;
}DispSysFsDmemConfig_t;


typedef struct
{
    int IrqNum;
    void *pVirImageBuf;
    u32  u32ImageSize;
    u16  u16ImageWidth;
    u16  u16ImageHeight;

    u32  u32ActiveCnt;
    u32  u32UpdateFrameRate;

    u32  u32StreamCnt;
    u32  u32ActiveStremCnt;

    s32  s32TaskId;
    DrvDispOsTaskConfig_t stTaskCfg;
    bool bTaskRun;
    bool bFlip;
    unsigned long long *pu64PhyAddr;
    unsigned long long *pu64VirAddr;
    u8   u8FlipBufCnt;
    s8   s8Active_R;
    s8   s8Idx_R;
    s8   s8Idx_W;
}DispSysFsFlipConfig_t;


//-------------------------------------------------------------------------------------------------
//  Variable
//-------------------------------------------------------------------------------------------------
MHAL_DISP_AllocPhyMem_t gstMemAlloc = {NULL, NULL};

u32 u32DispDbgmgLevel = 0;
u8  u8PtGenMode = 0;

//-------------------------------------------------------------------------------------------------
//  Local Functions
//-------------------------------------------------------------------------------------------------
void DispDbgmgStore(DrvDispOsStrConfig_t *pstStringCfg)
{
    int ret, u32Level = 0;

    if(pstStringCfg->argc < 1)
    {
        return;
    }

    if(pstStringCfg->argc == 1)
    {
        ret = kstrtol(pstStringCfg->argv[0], 16, (long *)&u32Level);
    }
    else
    {
        DISPUT_DBG("dbgg [level] \n");
        DISPUT_DBG("DRV:       0x00000001 \n");
        DISPUT_DBG("HAL:       0x00000002 \n");
        DISPUT_DBG("IO:        0x00000004 \n");
        DISPUT_DBG("CTX:       0x00000008 \n");
        DISPUT_DBG("COLOR:     0x00000010 \n");
        DISPUT_DBG("IRQ:       0x00000020 \n");
        DISPUT_DBG("IRQ:       0x00000040 \n");
        DISPUT_DBG("Inter IRQ: 0x00000080 \n");
        DISPUT_DBG("CLK:       0x00000100 \n");
        return;
    }

    u32DispDbgmgLevel = u32Level;
    MHAL_DISP_DbgLevel((void *)&u32Level);
    printk("DbgLevel:%08x\n", u32Level);

}

int DispDbgmgShow(char *DstBuf)
{
    int RetSprintf = -1;
    char *SrcBuf;
    u16 i;

    SrcBuf = (char *)DrvDispOsMemAlloc(1024*3);

    if(SrcBuf)
    {
        void *pDevCtx;

        MHAL_DISP_DeviceGetInstance(0, &pDevCtx);
        DISPUT_SPRINTF_STRCAT(SrcBuf, "dbglevle: %08x \n", (unsigned int)u32DispDbgmgLevel);

        if(pDevCtx)
        {
            DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pDevCtx;

            for(i=0; i<HAL_DISP_INPUTPORT_NUM; i++)
            {
                if(pstDispCtx->pstCtxContain->pstInputPortContain[i]->bEnable)
                {
                    DISPUT_SPRINTF_STRCAT(SrcBuf, "InputPort_%d: FrontCnt:%d \n", i, pstDispCtx->pstCtxContain->pstInputPortContain[i]->u16FlipFrontPorchCnt);
                }
            }
        }

        RetSprintf = DISPUT_SPRINTF(DstBuf, "%s", SrcBuf);
        DrvDispOsMemRelease(SrcBuf);
    }
    return RetSprintf;
}


void DispPtGenStore(DrvDispOsStrConfig_t *pstStringCfg)
{
    int ret, Enable = 0, PtGenMode = 0;

    if(pstStringCfg->argc < 1)
    {
        return;
    }

    if(pstStringCfg->argc == 2)
    {
        ret = kstrtol(pstStringCfg->argv[0], 16, (long *)&Enable);
        ret = kstrtol(pstStringCfg->argv[1], 16, (long *)&PtGenMode);
    }
    else
    {
        DISPUT_DBG("[En] [MODE] \n");
        DISPUT_DBG("1  pix Gray Ramp : 0 \n");
        DISPUT_DBG("16 pix Gray Ramp : 1 \n");
        DISPUT_DBG("32 Pix Gray Ramp : 2 \n");
        DISPUT_DBG("64 Pix Gray Ramp : 3 \n");
        DISPUT_DBG("16 Pix Gray Stick: 4 \n");
        DISPUT_DBG("16 Pix ColorBar  : 5 \n");
        DISPUT_DBG("32 Pix ColorBar  : 6 \n");
        DISPUT_DBG("64 Pix ColorBar  : 7 \n");
        return;
    }

    u8PtGenMode = Enable << 7 | PtGenMode;
    HalDispSetMaceSrc(Enable ? 0 : 1 );
    HalDispSetPatGenMd(PtGenMode);
}

int DispPtGenShow(char *DstBuf)
{
    int Enable, Mode;
    int RetSprintf = -1;
    char *SrcBuf;

    SrcBuf = (char *)DrvDispOsMemAlloc(1024*3);

    if(SrcBuf)
    {
        Enable = u8PtGenMode& 0x80 ? 1: 0;
        Mode = u8PtGenMode & 0x0F;
        DISPUT_SPRINTF_STRCAT(SrcBuf, "Ptgen: En:%d, Mode:%d \n", Enable, Mode);
        RetSprintf = DISPUT_SPRINTF(DstBuf, "%s", SrcBuf);
        DrvDispOsMemRelease(SrcBuf);
    }
    return RetSprintf;
}


void DispClkStore(DrvDispOsStrConfig_t *pstStringCfg)
{
    int ret, idx;
    long Enable = 0;
    long ClkRate = 0;
    void *pDevInst = NULL;
    char *ClkName = NULL;
    bool abClkEn[HAL_DISP_CLK_NUM] = HAL_DISP_CLK_ON_SETTING;
    u32  au32ClkRate[HAL_DISP_CLK_NUM] = HAL_DISP_CLK_RATE_SETTING;
    char au8ClkName[HAL_DISP_CLK_NUM][20] = HAL_DISP_CLK_NAME;
    u32 i;
    bool bRet;

    if(pstStringCfg->argc < 1)
    {
        return;
    }

    if(pstStringCfg->argc == HAL_DISP_CLK_NUM + 2)
    {
        ClkName = pstStringCfg->argv[0];
        ret = kstrtol(pstStringCfg->argv[1], 10, &Enable);
        for(i=0; i<HAL_DISP_CLK_NUM; i++)
        {
            ret = kstrtol(pstStringCfg->argv[i+2], 10, (long *)&au32ClkRate[i]);
        }
    }
    else if(pstStringCfg->argc == 3)
    {
        ClkName = pstStringCfg->argv[0];
        ret = kstrtol(pstStringCfg->argv[1], 10, &Enable);
        ret = kstrtol(pstStringCfg->argv[2], 10, &ClkRate);
    }
    else
    {
        DISPUT_DBG("----------------- CLK TREE -----------------\n");
        DISPUT_DBG("clktree [EN] [mop] [hdmi] [dac] [dsip432] [disp216]\n");
        DISPUT_DBG("--------------- DRV UPDATE ----------\n");
        DISPUT_DBG("[Clk Type] [En] [ClkRate] \n");
        DISPUT_DBG("Clk Tyep: mop, hdmi, dac disp432, disp216 \n");
        return;
    }

    if(strcmp(ClkName, "clktree") == 0)
    {
        if(Enable)
        {
            if(DrvDispOsSetClkOn(au32ClkRate, HAL_DISP_CLK_NUM) == 0)
            {
                DISP_ERR("%s %d, Set Clk On Fail\n", __FUNCTION__, __LINE__);
            }
        }
        else
        {
            if(DrvDispOsSetClkOff() == 0)
            {
                DISP_ERR("%s %d, Set Clk Off Fail\n", __FUNCTION__, __LINE__);
            }
        }
    }
    else
    {
        bRet = MHAL_DISP_DeviceGetInstance(0, &pDevInst);

        if(bRet == 0 || pDevInst == NULL)
        {
            MHAL_DISP_DeviceCreateInstance(&gstMemAlloc, 0, &pDevInst);
            if(pDevInst == NULL)
            {
                DISP_ERR("%s %d, No Isntance \n", __FUNCTION__, __LINE__);
                return ;
            }
        }

        if(DrvDispIfGetClk(pDevInst, abClkEn, au32ClkRate, HAL_DISP_CLK_NUM) == 0)
        {
            DISP_ERR("%s %d, Get Clk Fail\n", __FUNCTION__, __LINE__);
            return;

        }

        for(idx =0; idx < HAL_DISP_CLK_NUM; idx++)
        {
            if(strcmp(ClkName, au8ClkName[idx]) == 0)
            {
                abClkEn[idx] = Enable ? 1 : 0;
                au32ClkRate[idx] = ClkRate;
                if(DrvDispIfSetClk(pDevInst, abClkEn, au32ClkRate, HAL_DISP_CLK_NUM) == 0)
                {
                    DISP_ERR("%s %d, Set Clk Fail\n", __FUNCTION__, __LINE__);
                }
                break;
            }
        }

        if(idx == HAL_DISP_CLK_NUM)
        {
            DISP_ERR("%s %d, ClkName (%s) is not correct\n", __FUNCTION__, __LINE__, ClkName);
        }
    }
}

int DispClkShow(char *DstBuf)
{
    bool abEn[HAL_DISP_CLK_NUM];
    u32 au32ClkRate[HAL_DISP_CLK_NUM];
    int RetSprintf = -1;
    char *SrcBuf;
    void *pDevInst = NULL;
    char  aClkName[HAL_DISP_CLK_NUM][20] = HAL_DISP_CLK_NAME;
    u32 i;
    bool bRet;

    SrcBuf = (char *)DrvDispOsMemAlloc(1024*3);

    if(SrcBuf)
    {
        bRet = MHAL_DISP_DeviceGetInstance(0, &pDevInst);

        if(bRet == 0 || pDevInst == NULL)
        {
            if(MHAL_DISP_DeviceCreateInstance(&gstMemAlloc, 0, &pDevInst) == 0)
            {
                DISP_ERR("%s %d, CreateInstance Fail \n", __FUNCTION__, __LINE__);
            }
        }

        if(pDevInst)
        {
            if(DrvDispIfGetClk(pDevInst, abEn, au32ClkRate, HAL_DISP_CLK_NUM) == 0)
            {
                DISP_ERR("%s %d, Get Clk Fail\n", __FUNCTION__, __LINE__);
            }

            for(i=0; i<HAL_DISP_CLK_NUM; i++)
            {
                DISPUT_SPRINTF_STRCAT(SrcBuf, "CLK_%-15s: En:%d, ClkRate:%ld \n", aClkName[i], abEn[i], au32ClkRate[i]);
            }
            RetSprintf = DISPUT_SPRINTF(DstBuf, "%s", SrcBuf);
        }
        else
        {
            DISP_ERR("%s %d, No Isntance \n", __FUNCTION__, __LINE__);
        }

        DrvDispOsMemRelease(SrcBuf);
    }
    return RetSprintf;
}


void DispPqStore(DrvDispOsStrConfig_t *pstStringCfg)
{
    char *pFileName;
    DrvDispOsTextConfig_t stTxtCfg;
    HalDispQueryConfig_t stQueryCfg;
    HalDispPqConfig_t stPqCfg;
    DrvDispCtxConfig_t stDispCtx;
    long PqType;
    int ret;

    if(pstStringCfg->argc < 1)
    {
        return;
    }

    if(pstStringCfg->argc == 2)
    {
        pFileName = pstStringCfg->argv[0];

        ret = kstrtol(pstStringCfg->argv[1], 16, &PqType);
        if(ret)
        {
            PqType = E_HAL_DISP_PQ_FLAG_NONE;
        }
    }
    else
    {
        PqType = E_HAL_DISP_PQ_FLAG_NONE;
    }

    if(PqType & E_HAL_DISP_PQ_FLAG_ID)
    {
        PqType = E_HAL_DISP_PQ_FLAG_NONE;
    }

    if(PqType == E_HAL_DISP_PQ_FLAG_NONE)
    {
        DISPUT_DBG("[fileName] [pqtype]\n");
        DISPUT_DBG("0x0001 : bw\n");
        DISPUT_DBG("0x0002 : lpf\n");
        DISPUT_DBG("0x0004 : hcoring\n");
        DISPUT_DBG("0x0008 : peaking\n");
        DISPUT_DBG("0x0010 : fcc\n");
        DISPUT_DBG("0x0020 : dlc_dcr\n");
        DISPUT_DBG("0x0040 : gamma\n");
        DISPUT_DBG("0x0080 : 3x3 matrix\n");
        DISPUT_DBG("0x0100 : Picture\n");
        DISPUT_DBG("0x0200 : Color Matrix\n");
        return;
    }

    DrvDispOsParsingTxt(pFileName, &stTxtCfg);
    if(stTxtCfg.pstItem == NULL)
    {
        return;
    }

    memset(&stPqCfg, 0, sizeof(HalDispPqConfig_t));
    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stPqCfg.pData = (void *)&stTxtCfg;
    stPqCfg.u32PqFlags = PqType;

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_PQ_SET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HalDispPqConfig_t);
    stQueryCfg.stInCfg.pInCfg = (void *)&stPqCfg;

    HalDispIfInit();

    if(HalDispIfQuery((void *)&stDispCtx, (void *)&stQueryCfg))
    {
        if(stQueryCfg.stOutCfg.pSetFunc)
        {
            stQueryCfg.stOutCfg.pSetFunc((void *)&stDispCtx, stQueryCfg.stInCfg.pInCfg);
        }
    }

    CamOsMemRelease(stTxtCfg.pstItem);
}

int DispPqShow(char *DstBuf)
{
    HalDispQueryConfig_t stQueryCfg;
    HalDispPqConfig_t stPqCfg;
    DrvDispCtxConfig_t stDispCtx;
    int RetSprintf = -1;
    char *SrcBuf;

    SrcBuf = (char *)DrvDispOsMemAlloc(1024*10);

    if(SrcBuf)
    {
        memset(&stPqCfg, 0, sizeof(HalDispPqConfig_t));
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

        stPqCfg.pData = (void *)SrcBuf;
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_PQ_GET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HalDispPqConfig_t);
        stQueryCfg.stInCfg.pInCfg = (void *)&stPqCfg;

        HalDispIfInit();

        if(HalDispIfQuery((void *)&stDispCtx, (void *)&stQueryCfg))
        {
            if(stQueryCfg.stOutCfg.pSetFunc)
            {
                stQueryCfg.stOutCfg.pSetFunc((void *)&stDispCtx, stQueryCfg.stInCfg.pInCfg);
            }
        }

        RetSprintf = DISPUT_SPRINTF(DstBuf, "%s", SrcBuf);
        DrvDispOsMemRelease(SrcBuf);
    }
    return RetSprintf;
}

void DispTurnDrvStore(DrvDispOsStrConfig_t *pstStringCfg)
{
    int ret;
    long val;
    HalDispQueryConfig_t stQueryCfg;
    HalDispDrvTurningConfig_t stDacTrimCfg;
    DrvDispCtxConfig_t stDispCtx;

    memset(&stDacTrimCfg, 0, sizeof(HalDispDrvTurningConfig_t));
    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    if(pstStringCfg->argc == 2 && strcmp(pstStringCfg->argv[0], "vga_drv") == 0)
    {
        ret = kstrtol(pstStringCfg->argv[1], 10, &val);
        stDacTrimCfg.enType = E_HAL_DISP_DRV_TURNING_RGB;
        stDacTrimCfg.u16Trim[0] = val;
        stDacTrimCfg.u16Trim[1] = val;
        stDacTrimCfg.u16Trim[2] = val;
    }
    else
    {
        DISPUT_DBG("vga_drv [value] \n");
        return;
    }

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DRVTURNING_SET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HalDispDrvTurningConfig_t);
    stQueryCfg.stInCfg.pInCfg = (void *)&stDacTrimCfg;

    HalDispIfInit();

    if(HalDispIfQuery((void *)&stDispCtx, (void *)&stQueryCfg))
    {
        if(stQueryCfg.stOutCfg.pSetFunc)
        {
            stQueryCfg.stOutCfg.pSetFunc((void *)&stDispCtx, stQueryCfg.stInCfg.pInCfg);
        }
    }
}

int DispTurnDrvShow(char *DstBuf)
{
    HalDispQueryConfig_t stQueryCfg;
    HalDispDrvTurningConfig_t stDacTrimCfg;
    DrvDispCtxConfig_t stDispCtx;
    int RetSprintf = -1;
    char *SrcBuf;

    SrcBuf = (char *)DrvDispOsMemAlloc(1024*10);

    if(SrcBuf)
    {
        memset(&stDacTrimCfg, 0, sizeof(HalDispDrvTurningConfig_t));
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DRVTURNING_GET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HalDispDrvTurningConfig_t);
        stQueryCfg.stInCfg.pInCfg = (void *)&stDacTrimCfg;

        HalDispIfInit();

        if(HalDispIfQuery((void *)&stDispCtx, (void *)&stQueryCfg))
        {
            if(stQueryCfg.stOutCfg.pSetFunc)
            {
                stQueryCfg.stOutCfg.pSetFunc((void *)&stDispCtx, stQueryCfg.stInCfg.pInCfg);
            }
        }

        DISPUT_SPRINTF_STRCAT(SrcBuf, "Vga Drv: 0x%02x 0x%02x 0x%02x \n", stDacTrimCfg.u16Trim[0], stDacTrimCfg.u16Trim[1], stDacTrimCfg.u16Trim[2]);

        RetSprintf = DISPUT_SPRINTF(DstBuf, "%s", SrcBuf);
        DrvDispOsMemRelease(SrcBuf);
    }
    return RetSprintf;
}

bool _DispConfigQuery(HalDispQueryType_e enType, HalDispInterConfig_t *pstInterCfg)
{
    HalDispQueryConfig_t stQueryCfg;
    DrvDispCtxConfig_t stDispCtx;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = enType;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HalDispInterConfig_t);
    stQueryCfg.stInCfg.pInCfg = (void *)pstInterCfg;

    HalDispIfInit();

    return HalDispIfQuery((void *)&stDispCtx, (void *)&stQueryCfg) &&
           stQueryCfg.stOutCfg.enQueryRet == E_HAL_DISP_QUERY_RET_OK;
}

void DispConfigStore(DrvDispOsStrConfig_t *pstStringCfg)
{
    HalDispInterConfig_t stInterCfg;
    long val;

    memset(&stInterCfg, 0, sizeof(HalDispInterConfig_t));

    if(pstStringCfg->argc == 2 && kstrtol(pstStringCfg->argv[1], 10, &val) == 0)
    {
        if(strcmp(pstStringCfg->argv[0], "bootlogo") == 0)
        {
            stInterCfg.u32Type = E_HAL_DISP_INTERCFG_BOOTLOGO;
            stInterCfg.bBootlogoEn = val ? 1 : 0;
        }
        else if(strcmp(pstStringCfg->argv[0], "colorid") == 0 && val >= 0 && val <= 1)
        {
            stInterCfg.u32Type = E_HAL_DISP_INTERCFG_COLORID;
            stInterCfg.u8ColorId = val;
        }
    }

    if(stInterCfg.u32Type == 0)
    {
        DISPUT_DBG("bootlogo [0, 1]: keep the running output when its timing is the wanted one\n");
        DISPUT_DBG("colorid [0, 1]: colour block\n");
        return;
    }

    _DispConfigQuery(E_HAL_DISP_QUERY_INTERCFG_SET, &stInterCfg);
}

int DispConfigShow(char *DstBuf)
{
    HalDispInterConfig_t stInterCfg;

    if(!_DispConfigQuery(E_HAL_DISP_QUERY_INTERCFG_GET, &stInterCfg))
    {
        return -1;
    }

    return DISPUT_SPRINTF(DstBuf, "Type:%lx, BootLogoEn:%d ColorId:%d\n", stInterCfg.u32Type, stInterCfg.bBootlogoEn, stInterCfg.u8ColorId);
}

void _DispSysFsParsingCommand(char *str, DrvDispOsStrConfig_t *pstStrCfg)
{
    char del[] = " ";
    int len;

    pstStrCfg->argc = DrvDispOsSplit(pstStrCfg->argv, (char *)str, del);
    len = strlen(pstStrCfg->argv[pstStrCfg->argc-1]);
    if(len > 0 && pstStrCfg->argv[pstStrCfg->argc-1][len-1] == '\n')
    {
        pstStrCfg->argv[pstStrCfg->argc-1][len-1] = '\0';
    }
}

//------------------------------------------------------------------------------
ssize_t check_dispdbgmg_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if(NULL!=buf)
    {
        DrvDispOsStrConfig_t stStringCfg;

        _DispSysFsParsingCommand((char *)buf, &stStringCfg);
        DispDbgmgStore(&stStringCfg);
        return n;
    }
    return 0;
}

ssize_t check_dispdbgmg_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return DispDbgmgShow(buf);
}

static DEVICE_ATTR(dbgmg,0644, check_dispdbgmg_show, check_dispdbgmg_store);


ssize_t check_dispptgen_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if(NULL!=buf)
    {
        DrvDispOsStrConfig_t stStringCfg;

        _DispSysFsParsingCommand((char *)buf, &stStringCfg);
        DispPtGenStore(&stStringCfg);
        return n;
    }
    return 0;
}

ssize_t check_dispptgen_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return DispPtGenShow(buf);
}

static DEVICE_ATTR(ptgen,0644, check_dispptgen_show, check_dispptgen_store);


ssize_t check_disppq_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if(NULL!=buf)
    {
        DrvDispOsStrConfig_t stStringCfg;

        _DispSysFsParsingCommand((char *)buf, &stStringCfg);

        DispPqStore(&stStringCfg);

        return n;
    }
    return 0;
}

ssize_t check_disppq_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return DispPqShow(buf);
}

static DEVICE_ATTR(pq,0644, check_disppq_show, check_disppq_store);


ssize_t check_dispclk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if(NULL!=buf)
    {
        DrvDispOsStrConfig_t stStringCfg;

        _DispSysFsParsingCommand((char *)buf, &stStringCfg);
        DispClkStore(&stStringCfg);
        return n;
    }
    return 0;
}

ssize_t check_dispclk_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return DispClkShow(buf);
}

static DEVICE_ATTR(clk,0644, check_dispclk_show, check_dispclk_store);

ssize_t check_dispturndrv_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if(NULL!=buf)
    {
        DrvDispOsStrConfig_t stStringCfg;

        _DispSysFsParsingCommand((char *)buf, &stStringCfg);
        DispTurnDrvStore(&stStringCfg);
        return n;
    }
    return 0;
}

ssize_t check_dispturndrv_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return DispTurnDrvShow(buf);
}

static DEVICE_ATTR(turndrv,0644, check_dispturndrv_show, check_dispturndrv_store);

ssize_t check_dispconfig_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if(NULL!=buf)
    {
        DrvDispOsStrConfig_t stStringCfg;

        _DispSysFsParsingCommand((char *)buf, &stStringCfg);
        DispConfigStore(&stStringCfg);
        return n;
    }
    return 0;
}

ssize_t check_dispconfig_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return DispConfigShow(buf);
}

static DEVICE_ATTR(dispconfig,0644, check_dispconfig_show, check_dispconfig_store);



void DrvDispSysfsInit(struct device *device)
{
    CamDeviceCreateFile(device, &dev_attr_dbgmg);
    CamDeviceCreateFile(device, &dev_attr_ptgen);
    CamDeviceCreateFile(device, &dev_attr_pq);
    CamDeviceCreateFile(device, &dev_attr_clk);
    CamDeviceCreateFile(device, &dev_attr_turndrv);
    CamDeviceCreateFile(device, &dev_attr_dispconfig);
}
