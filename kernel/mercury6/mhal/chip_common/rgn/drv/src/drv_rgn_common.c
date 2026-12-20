#include "../../../../include/common/mhal_common.h"
#include "../../../../include/common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../inc/linux/rgn_debug.h"
#include "../../hal/mercury6/inc/hal_rgn_common.h"
#include "../../hal/common/hal_rgn_if.h"
#include "../inc/drv_rgn_common.h"

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif

unsigned char _DrvRgnTransCmdqId(DrvRgnCmdqIdType_e eCmdqId, HalRgnCmdqIdType_e *pHalCmdqId)
{
    unsigned char bRet = FALSE;
    unsigned char str[8];

    if (eCmdqId == E_DRV_RGN_VPE_CMDQ_ID_0)
    {
        strcpy((char *)str, "VPE");
    }
    else if (eCmdqId == E_DRV_RGN_DIVP_CMDQ_ID_1)
    {
        strcpy((char *)str, "DIVP");
    }
    else if (eCmdqId == E_DRV_RGN_LDC_CMDQ_ID_2)
    {
        strcpy((char *)str, "LDC");
    }
    else if (eCmdqId == E_DRV_RGN_DISP_CMDQ_ID_3)
    {
        strcpy((char *)str, "DISP");
    }
    else
    {
        return FALSE;
    }

    bRet = HalRgnTransCmdqId((const char *)str, pHalCmdqId);

    return bRet;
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
