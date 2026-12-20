#include "../../../common/inc/hal_scl_enum.h"
#include "../inc/hal_scl_st.h"
#include "../../../common/inc/hal_scl_common_all.h"
#include "../inc/hal_utility.h"
#include "../../../../drv/scl/inc/linux/drv_scl_os.h"

short unsigned int HalSclDebugGetCropV(HalVpeDmaPort_e enPortId);
short unsigned int HalSclDebugGetCropH(HalVpeDmaPort_e enPortId);
short unsigned int HalSclDebugGetDmaV(HalVpeDmaPort_e enPortId);
HalSclFuncType_e HalSclDebugFuncParser(unsigned char *ps8FuncType);
unsigned char HalSclDebugFuncExec(HalSclFuncType_e enFuncType, unsigned char bEnable);

short unsigned int HalSclDebugGetCropV(HalVpeDmaPort_e enPortId)
{
    unsigned int u32RegIdx = 0;

    if (enPortId < E_HAL_SCL_OUTPUT_PORT_NUM)
    {
        u32RegIdx = enPortId * 0x100;
    }
    return HalUtilityR2BYTEDirect(0x1214E2 + u32RegIdx);
}

short unsigned int HalSclDebugGetCropH(HalVpeDmaPort_e enPortId)
{
    unsigned int u32RegIdx = 0;

    if (enPortId < E_HAL_SCL_OUTPUT_PORT_NUM)
    {
        u32RegIdx = enPortId * 0x100;
    }
    return HalUtilityR2BYTEDirect(0x1214E0 + u32RegIdx);
}

short unsigned int HalSclDebugGetDmaV(HalVpeDmaPort_e enPortId)
{
    unsigned int u32Reg = 0;

    if (enPortId < E_HAL_SCL_OUTPUT_PORT_NUM)
    {
        u32Reg = 0x1214F0 + enPortId * 0x100;
    }
    return HalUtilityR2BYTEDirect(u32Reg);
}

HalSclFuncType_e HalSclDebugFuncParser(unsigned char *ps8FuncType)
{
    HalSclFuncType_e enFuncType;

    if (!DrvSclOsStrcmp(ps8FuncType, (const unsigned char *)"reset"))
    {
        enFuncType = E_HAL_SCL_FUNC_RESET;
    }
    else if (!DrvSclOsStrcmp(ps8FuncType, (const unsigned char *)"jpe2sc"))
    {
        enFuncType = E_HAL_SCL_FUNC_JPE2SC_RDY;
    }
    else if (!DrvSclOsStrcmp(ps8FuncType, (const unsigned char *)"ddaen"))
    {
        enFuncType = E_HAL_SCL_FUNC_DDA_EN;
    }
    else if (!DrvSclOsStrcmp(ps8FuncType, (const unsigned char *)"ddahthmult"))
    {
        enFuncType = E_HAL_SCL_FUNC_DDA_HTH_MULT;
    }
    else if (!DrvSclOsStrcmp(ps8FuncType, (const unsigned char *)"ddavthmult"))
    {
        enFuncType = E_HAL_SCL_FUNC_DDA_VTH_MULT;
    }
    else if (!DrvSclOsStrcmp(ps8FuncType, (const unsigned char *)"ddahthdiv"))
    {
        enFuncType = E_HAL_SCL_FUNC_DDA_HTH_DIV;
    }
    else if (!DrvSclOsStrcmp(ps8FuncType, (const unsigned char *)"ddavthdiv"))
    {
        enFuncType = E_HAL_SCL_FUNC_DDA_VTH_DIV;
    }
    else if (!DrvSclOsStrcmp(ps8FuncType, (const unsigned char *)"ven2sc"))
    {
        enFuncType = E_HAL_SCL_FUNC_VEN2SC_RDY;
    }
    else if (!DrvSclOsStrcmp(ps8FuncType, (const unsigned char *)"ispack"))
    {
        enFuncType = E_HAL_SCL_FUNC_FORCE_ISP_ACK;
    }
    else if (!DrvSclOsStrcmp(ps8FuncType, (const unsigned char *)"vifack"))
    {
        enFuncType = E_HAL_SCL_FUNC_FORCE_VIF_ACK;
    }
    else if (!DrvSclOsStrcmp(ps8FuncType, (const unsigned char *)"cropframesync"))
    {
        enFuncType = E_HAL_SCL_FUNC_CROP_STATUS_FRAMESYNC;
    }
    else if (!DrvSclOsStrcmp(ps8FuncType, (const unsigned char *)"dmareq"))
    {
        enFuncType = E_HAL_SCL_FUNC_DMA_REQ;
    }
    else if (!DrvSclOsStrcmp(ps8FuncType, (const unsigned char *)"dmath"))
    {
        enFuncType = E_HAL_SCL_FUNC_DMA_TH;
    }
    else if (!DrvSclOsStrcmp(ps8FuncType, (const unsigned char *)"hvspscden"))
    {
        enFuncType = E_HAL_SCL_FUNC_HVSP_SC_DOWN_EN;
    }
    else
    {
        enFuncType = E_HAL_SCL_FUNC_NUM;
    }
    return enFuncType;
}

unsigned char HalSclDebugFuncExec(HalSclFuncType_e enFuncType, unsigned char bEnable)
{
    HalVpeDmaPort_e enPort;

    if (enFuncType == E_HAL_SCL_FUNC_CROP_STATUS_FRAMESYNC)
    {
        for (enPort = E_HAL_SCL_OUTPUT_PORT0; enPort < E_HAL_SCL_OUTPUT_PORT_NUM; enPort++)
        {
            HalUtilityW2BYTEMSKDirect(0x121420 + enPort * 0x100, bEnable ? 0 : 0x30, 0x30);
        }
    }
    else if (enFuncType == E_HAL_SCL_FUNC_FORCE_VIF_ACK)
    {
        HalUtilityW2BYTEMSKDirect(0x12100E, bEnable ? 0x40 : 0, 0x40);
    }
    else if (enFuncType == E_HAL_SCL_FUNC_FORCE_ISP_ACK)
    {
        HalUtilityW2BYTEMSKDirect(0x12100E, bEnable ? 0x80 : 0, 0x80);
    }
    else if (enFuncType == E_HAL_SCL_FUNC_JPE2SC_RDY && !bEnable)
    {
        HalUtilityW2BYTEMSKDirect(0x121120, bEnable ? 0x800 : 0, 0x800);
    }
    else if (enFuncType == E_HAL_SCL_FUNC_VEN2SC_RDY && !bEnable)
    {
        HalUtilityW2BYTEMSKDirect(0x121120, bEnable ? 0x8 : 0, 0x8);
    }
    return 0;
}
