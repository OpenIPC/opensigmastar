#include "cam_os_wrapper.h"
#include "libcamera_fpga.h"
#include "../../../common/mhal_common.h"
#include "../../../cmdq/drv/pub/mhal_cmdq.h"
#include "../../../isp/common/drv_ms_isp_general.h"
#include "../../../mload/hal/infinity6c/inc/hal_mload.h"
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../common/mhal_earlyinit_para.h"
#include "../../pub/libcamera.h"

extern unsigned long IspGetRiuAddrBase(void);

#define LIBCAMERA_REG(base, addr) (*(volatile u16 *)((base) + (((addr) & 0xFFFFFF) << 1)))
#define LIBCAMERA_RREG(base, addr) LIBCAMERA_REG(base, addr)
#define LIBCAMERA_WREG(base, addr, val) (LIBCAMERA_REG(base, addr) = (u16)(val))

void CameraSetSCL2TTL(int ispmid_scl_ttl_1920x1080_800x480_en);
inline int CameraGetSCL2TTL(void);
int CameraSCL2TTL_Init(u32 nDevId, CameraOpenAttr_t *pAttr);
void CameraConfig_VIF_Pattern_Gen_Interface(u32 nDevId, MS_BOOL bVifPatModeEn, u32 u32Width, u32 u32Height, u32 nFmt);

TV_TOOL_SCRIPT_ARRAY_LIBCAMERA isp_to_sc_interface[15] =
{
    {0x00133920, 0x00000001},
    {0x00133924, 0x00000001},
    {0x00133926, 0x00000011},
    {0x0013392a, 0x000001c2},
    {0x0013392c, 0x00001e87},
    {0x0013392e, 0x00001fb7},
    {0x00133930, 0x00000107},
    {0x00133932, 0x00000204},
    {0x00133934, 0x00000064},
    {0x00133936, 0x00001f68},
    {0x00133938, 0x00001ed6},
    {0x0013393a, 0x000001c2},
    {0x00133ed0, 0x00000006},
    {0x00132500, 0x00000001},
    {0x00130228, 0x00000201},
};

TV_TOOL_SCRIPT_ARRAY_LIBCAMERA isp1_to_sc_interface[15] =
{
    {0x00173920, 0x00000001},
    {0x00173924, 0x00000001},
    {0x00173926, 0x00000011},
    {0x0017392a, 0x000001c2},
    {0x0017392c, 0x00001e87},
    {0x0017392e, 0x00001fb7},
    {0x00173930, 0x00000107},
    {0x00173932, 0x00000204},
    {0x00173934, 0x00000064},
    {0x00173936, 0x00001f68},
    {0x00173938, 0x00001ed6},
    {0x0017393a, 0x000001c2},
    {0x00173ed0, 0x00000006},
    {0x00172500, 0x00000001},
    {0x00170228, 0x00000201},
};

TV_TOOL_SCRIPT_ARRAY_LIBCAMERA VIF_PATTERN_GEN_BT656_INIT[24] =
{
    {0x00101ea0, 0x00000000},
    {0x001038c2, 0x00000400},
    {0x00130440, 0x00000003},
    {0x00130442, 0x0000077f},
    {0x00130444, 0x00000437},
    {0x00130446, 0x00000202},
    {0x00130448, 0x000020ff},
    {0x0013044a, 0x0000001f},
    {0x0013044c, 0x0000001f},
    {0x0013044e, 0x00000000},
    {0x00130450, 0x00000000},
    {0x00130456, 0x00000000},
    {0x00130458, 0x00000000},
    {0x00130484, 0x00000024},
    {0x00130480, 0x00000300},
    {0x00130496, 0x00000001},
    {0x00130484, 0x00000000},
    {0x00130486, 0x0000077f},
    {0x00130488, 0x00000000},
    {0x0013048a, 0x00000437},
    {0x00130480, 0x00000500},
    {0x0013040c, 0x00000200},
    {0x0013040e, 0x00001340},
    {0x00130400, 0x00009f05},
};

TV_TOOL_SCRIPT_ARRAY_LIBCAMERA VIF_PATTERN_GEN_INIT[47] =
{
    {0x00101ea0, 0x00000000},
    {0x001038c2, 0x00000400},
    {0x00130400, 0x00008301},
    {0x00130440, 0x00000013},
    {0x00130442, 0x000002cf},
    {0x00130444, 0x000000ef},
    {0x00130446, 0x00000202},
    {0x00130448, 0x000020ff},
    {0x0013044a, 0x0000003f},
    {0x0013044c, 0x0000003f},
    {0x0013044e, 0x00000000},
    {0x00130450, 0x00000000},
    {0x00130456, 0x00000000},
    {0x00130458, 0x00000000},
    {0x00130496, 0x00000000},
    {0x00130484, 0x00000096},
    {0x00130486, 0x00000815},
    {0x00130488, 0x00000021},
    {0x0013048a, 0x00000458},
    {0x00130480, 0x00000500},
    {0x00130484, 0x00000024},
    {0x00130480, 0x00000300},
    {0x0013047c, 0x00000000},
    {0x0013047c, 0x00000000},
    {0x0013047c, 0x00000000},
    {0x0013047c, 0x00000000},
    {0x0013047c, 0x00000000},
    {0x0013047c, 0x00000000},
    {0x0013047c, 0x00000000},
    {0x0013047c, 0x00000000},
    {0x0013047c, 0x00000000},
    {0x0013047c, 0x00000000},
    {0x0013040c, 0x00000000},
    {0x0013040e, 0x00001340},
    {0x00130400, 0x00009f05},
    {0x00130484, 0x00000024},
    {0x00130480, 0x00000300},
    {0x0013047c, 0x00000000},
    {0x0013047c, 0x00000000},
    {0x0013047c, 0x00000000},
    {0x0013047c, 0x00000000},
    {0x0013047c, 0x00000000},
    {0x0013047c, 0x00000000},
    {0x0013047c, 0x00000000},
    {0x0013047c, 0x00000000},
    {0x0013047c, 0x00000000},
    {0x0013047c, 0x00000000},
};

TV_TOOL_SCRIPT_ARRAY_LIBCAMERA VIF_PATTERN_GEN_DEINIT[8] =
{
    {0xffffffff, 0x0000000a},
    {0x0013040c, 0x00001f00},
    {0x0013040e, 0x00000000},
    {0x00130460, 0x00000000},
    {0x00130462, 0x00000000},
    {0x00130466, 0x00000000},
    {0x00130440, 0x00000000},
    {0x00130400, 0x00008001},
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

int CameraSCL2TTL_Init(u32 nDevId, CameraOpenAttr_t *pAttr)
{
    if (pAttr == NULL)
        return 1;

    if (CameraGetSCL2TTL())
    {
        if (CameraGetSCL2TTL() == 0x10)
            CameraConfig_VIF_Pattern_Gen_Interface(nDevId, 1, pAttr->nCropWidth, pAttr->nCropHeight, 0);

        if (CameraGetSCL2TTL() == 0x11)
            CameraConfig_VIF_Pattern_Gen_Interface(nDevId, 1, pAttr->nCropWidth, pAttr->nCropHeight, 1);
    }

    return 0;
}

void CameraConfig_VIF_Pattern_Gen_Interface(u32 nDevId, MS_BOOL bVifPatModeEn, u32 u32Width, u32 u32Height, u32 nFmt)
{
    unsigned long ulmiubase, ulcuraddr, ulLoop;
    TV_TOOL_SCRIPT_ARRAY_LIBCAMERA *pRegTbl;
    u32 u32TblSize;
    u16 nTempValue;

    ulmiubase = IspGetRiuAddrBase();

    if (u32Width < 2 || u32Height < 2)
    {
        u32Width = 1920;
        u32Height = 1080;
    }

    if (bVifPatModeEn)
    {
        if (nFmt == 0)
        {
            pRegTbl = VIF_PATTERN_GEN_INIT;
            u32TblSize = sizeof(VIF_PATTERN_GEN_INIT) / sizeof(TV_TOOL_SCRIPT_ARRAY_LIBCAMERA);
        }
        else
        {
            pRegTbl = VIF_PATTERN_GEN_BT656_INIT;
            u32TblSize = sizeof(VIF_PATTERN_GEN_BT656_INIT) / sizeof(TV_TOOL_SCRIPT_ARRAY_LIBCAMERA);
        }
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

        ulcuraddr = pRegTbl[ulLoop].uladdress;
        if (nDevId == 1 && (ulcuraddr & 0xFF0000) == 0x130000)
            ulcuraddr += 0x40000;
        LIBCAMERA_WREG(ulmiubase, ulcuraddr, pRegTbl[ulLoop].ulvalue);
    }

    if (bVifPatModeEn)
    {
        ulcuraddr = (nDevId == 1) ? 0x170000 : 0x130000;

        LIBCAMERA_WREG(ulmiubase, ulcuraddr + 0x442, u32Width - 1);
        LIBCAMERA_WREG(ulmiubase, ulcuraddr + 0x444, u32Height - 1);
        LIBCAMERA_WREG(ulmiubase, ulcuraddr + 0x484, 0);
        LIBCAMERA_WREG(ulmiubase, ulcuraddr + 0x486, u32Width - 1);
        LIBCAMERA_WREG(ulmiubase, ulcuraddr + 0x488, 0);
        LIBCAMERA_WREG(ulmiubase, ulcuraddr + 0x48A, u32Height - 1);
        LIBCAMERA_WREG(ulmiubase, ulcuraddr + 0x480, 0x0500);

        nTempValue = LIBCAMERA_RREG(ulmiubase, ulcuraddr + 0x440) & ~0x0030;
        if (nFmt == 0)
            nTempValue |= 0x0020;
        LIBCAMERA_WREG(ulmiubase, ulcuraddr + 0x440, nTempValue);
        LIBCAMERA_WREG(ulmiubase, ulcuraddr + 0x484, (nFmt == 0) ? 0x34 : 0x24);
        LIBCAMERA_WREG(ulmiubase, ulcuraddr + 0x480, 0x0300);

        nTempValue = LIBCAMERA_RREG(ulmiubase, ulcuraddr + 0x40C) & ~0x1000;
        nTempValue |= (nFmt == 0) ? 0x1200 : 0x0200;
        LIBCAMERA_WREG(ulmiubase, ulcuraddr + 0x40C, nTempValue);

        nTempValue = LIBCAMERA_RREG(ulmiubase, ulcuraddr + 0x40E) & ~0x0040;
        nTempValue |= 0x0040;
        LIBCAMERA_WREG(ulmiubase, ulcuraddr + 0x40E, nTempValue);
    }
}
