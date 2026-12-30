#include "libcamera_fpga.h"
#include "../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../isp/common/drv_ms_isp_general.h"
#include "../../../mload/hal/infinity6b0/inc/hal_mload.h"
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../common/mhal_earlyinit_para.h"
#include "../../pub/libcamera.h"
#include "cam_os_wrapper.h"
#include "../../../common/mhal_common.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr0.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr2.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr3.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr4.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr5.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_af.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_af1.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_alsc.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_bnr.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_bpfc.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_ci.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_ct_spk.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_decomp.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_dpc.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gain0.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gain1.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gnr0.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gnr1.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_hdr.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_log.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_lsc.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_pxl0.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_pxl1.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_rgbir.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_shp.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_sta.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_wdr0.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_wdr1.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yee0.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yee1.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yee2.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yuv.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp0.h"
#include "../../../common/hal_isp_cmdq_if.h"
#include "../../../isp/hal/infinity6b0/pub/hal_isp.h"
#include "../../../isp/hal/infinity6b0/pub/hal_isp_shadow.h"
#include "../../../mload/drv/pub/mdrv_mload.h"
#include "../../../isp/drv/pub/drv_isp.h"
#include "../../../ispalgo/drv/pub/drv_ms_rwcfg.h"
#include "../../../ispalgo/hal/infinity6b0/inc/camalgo/iq_apiset.h"
#include "../../../ispalgo/drv/pub/isp_3a_if.h"
#include "../../../sensorif/drv/pub/drv_sensor_if.h"
#include "../../inc/isp_utility.h"
#include "../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../inc/libcamera_private.h"

TV_TOOL_SCRIPT_ARRAY_LIBCAMERA VIF_PATTERN_GEN_INIT[12] = {
    {0x1038D8, 1044},
    {0x120430},
    {0x113350},
    {0xFFFFFFFF, 10},
    {0x13040C, 0x5E00},
    {0x13040E, 0x1300},
    {0x130448, 0xFFFF},
    {0x130460, 2},
    {0x130462, 3},
    {0x130466, 4095},
    {0x130440, 3},
    {0x130400, 0x9F05},
};

TV_TOOL_SCRIPT_ARRAY_LIBCAMERA VIF_PATTERN_GEN_DEINIT[8] = {{0xFFFFFFFF, 10}, {0x13040C, 0x1F00}, {0x13040E}, {0x130460}, {0x130462}, {0x130466}, {0x130440}, {0x130400, 0x8001}};

u32 IspGetRiuAddrBase(void);

void CameraSetSCL2TTL(int ispmid_scl_ttl_1920x1080_800x480_en);
inline int CameraGetSCL2TTL(void);
void CameraConfig_ISP_to_SC_interface(void);
int CameraSCL2TTL_Init(CameraOpenAttr_t *pAttr);
void CameraConfig_VIF_Pattern_Gen_Interface(unsigned char bVifPatModeEn, unsigned int u32Width, unsigned int u32Height);

TV_TOOL_SCRIPT_ARRAY_LIBCAMERA isp_to_sc_interface[23] = {
    {0x133920, 1},
    {0x133924, 1},
    {0x133926, 17},
    {0x13392A, 450},
    {0x13392C, 0x1E87},
    {0x13392E, 0x1FB7},
    {0x133930, 263},
    {0x133932, 516},
    {0x133934, 100},
    {0x133936, 0x1F68},
    {0x133938, 0x1ED6},
    {0x13393A, 450},
    {0x133ED0, 6},
    {0x132500, 1},
    {0x130228, 513},
    {0x130210, 256},
    {0x130212, 1792},
    {0x130210, 287},
    {0x130212, 1807},
    {0x13022E, 1},
    {0x13022C, 2},
    {0x130208, 127},
    {0x130200, 1},
};

int g_nIspMid_Scl2Ttl_1920x1080_800x480_En;
int gispmid_output_dma_en;

void CameraSetSCL2TTL(int ispmid_scl_ttl_1920x1080_800x480_en)
{
    g_nIspMid_Scl2Ttl_1920x1080_800x480_En = ispmid_scl_ttl_1920x1080_800x480_en;
}

inline int CameraGetSCL2TTL(void)
{
    return g_nIspMid_Scl2Ttl_1920x1080_800x480_En;
}

void CameraConfig_ISP_to_SC_interface(void)
{
    u32 ulmiubase;
    u32 ulcuraddr;
    u32 ulLoop;

    ulmiubase = IspGetRiuAddrBase();
    for (ulLoop = 0; ulLoop < sizeof(isp_to_sc_interface) / sizeof(TV_TOOL_SCRIPT_ARRAY_LIBCAMERA); ulLoop++)
    {
        if (isp_to_sc_interface[ulLoop].uladdress == 0xFFFFFFFF)
        {
            CamOsMsSleep(isp_to_sc_interface[ulLoop].ulvalue);
            continue;
        }
        ulcuraddr = ulmiubase + ((isp_to_sc_interface[ulLoop].uladdress & 0xFFFFFF) << 1);
        *(volatile u16 *)ulcuraddr = (u16)isp_to_sc_interface[ulLoop].ulvalue;
    }
}

int CameraSCL2TTL_Init(CameraOpenAttr_t *pAttr)
{
    if (pAttr == NULL)
        return 1;

    if (CameraGetSCL2TTL() == 0x77)
        CameraConfig_VIF_Pattern_Gen_Interface(1, pAttr->nCropWidth, pAttr->nCropHeight);

    return 0;
}

void CameraConfig_VIF_Pattern_Gen_Interface(unsigned char bVifPatModeEn, unsigned int u32Width, unsigned int u32Height)
{
    u32 ulmiubase;
    u32 ulLoop;
    TV_TOOL_SCRIPT_ARRAY_LIBCAMERA *pRegTbl;
    u32 u32TblSize;

    ulmiubase = IspGetRiuAddrBase();
    if (u32Width < 2 || u32Height < 2)
    {
        u32Width = 1920;
        u32Height = 1080;
    }
    if (bVifPatModeEn)
    {
        pRegTbl = VIF_PATTERN_GEN_INIT;
        u32TblSize = sizeof(VIF_PATTERN_GEN_INIT) / sizeof(TV_TOOL_SCRIPT_ARRAY_LIBCAMERA);
    }
    else
    {
        pRegTbl = VIF_PATTERN_GEN_DEINIT;
        u32TblSize = sizeof(VIF_PATTERN_GEN_DEINIT) / sizeof(TV_TOOL_SCRIPT_ARRAY_LIBCAMERA);
    }
    for (ulLoop = 0; ulLoop < u32TblSize; ulLoop++)
    {
        if (pRegTbl[ulLoop].uladdress == 0xFFFFFFFF)
        {
            CamOsMsSleep(pRegTbl[ulLoop].ulvalue);
            continue;
        }
        *(volatile u16 *)(ulmiubase + ((pRegTbl[ulLoop].uladdress & 0xFFFFFF) << 1)) = (u16)pRegTbl[ulLoop].ulvalue;
    }
    if (bVifPatModeEn)
    {
        *(volatile u16 *)(ulmiubase + (0x130442 << 1)) = u32Width - 1;
        *(volatile u16 *)(ulmiubase + (0x130444 << 1)) = u32Height - 1;
    }
}
