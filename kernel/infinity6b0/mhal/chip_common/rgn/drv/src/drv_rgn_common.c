#include "../../../../include/common/mhal_common.h"
#include "../../../../include/common/mhal_cmdq.h"
#include "../../hal/infinity6b0/inc/hal_rgn_common.h"
#include "../inc/drv_rgn_common.h"
#include "../../hal/common/hal_rgn_if.h"
#include "../inc/linux/rgn_debug.h"

unsigned char _DrvRgnTransCmdqId(DrvRgnCmdqIdType_e eCmdqId, HalRgnCmdqIdType_e *pHalCmdqId);
unsigned char DrvRgnUpdateReg(void);
unsigned char DrvRgnInit(void);
unsigned char DrvRgnDeinit(void);
unsigned char DrvRgnSetOsdBindGop(unsigned int eGopNum);
unsigned char DrvRgnGetOsdBindGop(unsigned int *eGopNum);
void DrvRgnUseCmdq(unsigned char bEn);
unsigned char DrvRgnSetCmdq(MHAL_CMDQ_CmdqInterface_t *pstCmdq, DrvRgnCmdqIdType_e eCmdqId);

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif

char *strcpy(char *, const char *);

unsigned char _DrvRgnTransCmdqId(DrvRgnCmdqIdType_e eCmdqId, HalRgnCmdqIdType_e *pHalCmdqId)
{
    u8 uVar2;
    u8 *p1;
    u8 str[8];

    if (eCmdqId == E_DRV_RGN_VPE_CMDQ_ID_0)
    {
        p1 = "VPE";
    }
    else if (eCmdqId == E_DRV_RGN_DIVP_CMDQ_ID_1)
    {
        p1 = "DIVP";
    }
    else
    {
        if (eCmdqId != E_DRV_RGN_LDC_CMDQ_ID_2)
        {
            uVar2 = 0;
            goto LAB_0004e3b0;
        }
        p1 = "LDC";
    }
    strcpy(str,p1);
    uVar2 = HalRgnTransCmdqId((char *)str,pHalCmdqId);
LAB_0004e3b0:
    if (0)
    {
    }
    return uVar2;
}

unsigned char DrvRgnUpdateReg(void)
{
    HalRgnUpdateReg();
    return 1;
}

unsigned char DrvRgnInit(void)
{
    HalRgnInit();
    HalRgnInitCmdq();
    return 1;
}

unsigned char DrvRgnDeinit(void)
{
    HalRgnDeinit();
    HalRgnInitCmdq();
    return 1;
}

unsigned char DrvRgnSetOsdBindGop(unsigned int eGopNum)
{
    HalRgnOsdFlag_e eOsdNum = eGopNum;

    if (HalRgnCheckBindRation(&eOsdNum))
    {
        geGopOsdFlag = eGopNum;
        return 1;
    }
    else
    {
        return 0;
    }
}

unsigned char DrvRgnGetOsdBindGop(unsigned int *eGopNum)
{
    *eGopNum = geGopOsdFlag;
    return 1;
}

void DrvRgnUseCmdq(unsigned char bEn)
{
    HalRgnUseCmdq(bEn);
}

unsigned char DrvRgnSetCmdq(MHAL_CMDQ_CmdqInterface_t *pstCmdq, DrvRgnCmdqIdType_e eCmdqId)
{
    unsigned char bRet = FALSE;
    HalRgnCmdqIdType_e eHalCmdqId;

    if (_DrvRgnTransCmdqId(eCmdqId, &eHalCmdqId) == TRUE)
    {
        HalRgnSetCmdq(pstCmdq, eHalCmdqId);
        bRet = TRUE;
    }

    return bRet;
}
