#include "../../../../include/common/mhal_common.h"
#include "../../../../include/common/mhal_cmdq.h"
#include "../inc/linux/rgn_debug.h"
#include "../../hal/infinity6e/inc/hal_rgn_common.h"
#include "../../hal/common/hal_rgn_if.h"
#include "../inc/drv_rgn_common.h"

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

unsigned char _DrvRgnTransCmdqId(DrvRgnCmdqIdType_e eCmdqId, HalRgnCmdqIdType_e *pHalCmdqId)
{
    char *__src;
    u8 str[8];

    if (eCmdqId == E_DRV_RGN_VPE_CMDQ_ID_0)
    {
        __src = "VPE";
    }
    else if (eCmdqId != E_DRV_RGN_DIVP_CMDQ_ID_1)
    {
        if (eCmdqId != E_DRV_RGN_LDC_CMDQ_ID_2)
            return 0;
        __src = "LDC";
    }
    else
        __src = "DIVP";
    *(u32 *)&str = pHalCmdqId;
    strcpy((char *)str,__src);
    return HalRgnTransCmdqId((char *)str,pHalCmdqId);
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
