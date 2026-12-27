#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"

void MI_COMMON_ModuleIdToPrefixName(MI_ModuleId_e eModuleId, char *prefix_name)
{
    switch (eModuleId)
    {
        case E_MI_MODULE_ID_IVE:
            CamOsStrncpy(prefix_name, "mi_ive", sizeof("mi_ive"));
            break;
        case E_MI_MODULE_ID_VDF:
            CamOsStrncpy(prefix_name, "mi_vdf", sizeof("mi_vdf"));
            break;
        case E_MI_MODULE_ID_VENC:
            CamOsStrncpy(prefix_name, "mi_venc", sizeof("mi_venc"));
            break;
        case E_MI_MODULE_ID_RGN:
            CamOsStrncpy(prefix_name, "mi_rgn", sizeof("mi_rgn"));
            break;
        case E_MI_MODULE_ID_AI:
            CamOsStrncpy(prefix_name, "mi_ai", sizeof("mi_ai"));
            break;
        case E_MI_MODULE_ID_AO:
            CamOsStrncpy(prefix_name, "mi_ao", sizeof("mi_ao"));
            break;
        case E_MI_MODULE_ID_VIF:
            CamOsStrncpy(prefix_name, "mi_vif", sizeof("mi_vif"));
            break;
        case E_MI_MODULE_ID_VPE:
            CamOsStrncpy(prefix_name, "mi_vpe", sizeof("mi_vpe"));
            break;
        case E_MI_MODULE_ID_VDEC:
            CamOsStrncpy(prefix_name, "mi_vdec", sizeof("mi_vdec"));
            break;
        case E_MI_MODULE_ID_SYS:
            CamOsStrncpy(prefix_name, "mi_sys", sizeof("mi_sys"));
            break;
        case E_MI_MODULE_ID_FB:
            CamOsStrncpy(prefix_name, "mi_fb", sizeof("mi_fb"));
            break;
        case E_MI_MODULE_ID_HDMI:
            CamOsStrncpy(prefix_name, "mi_hdmi", sizeof("mi_hdmi"));
            break;
        case E_MI_MODULE_ID_DIVP:
            CamOsStrncpy(prefix_name, "mi_divp", sizeof("mi_divp"));
            break;
        case E_MI_MODULE_ID_GFX:
            CamOsStrncpy(prefix_name, "mi_gfx", sizeof("mi_gfx"));
            break;
        case E_MI_MODULE_ID_VDISP:
            CamOsStrncpy(prefix_name, "mi_vdisp", sizeof("mi_vdisp"));
            break;
        case E_MI_MODULE_ID_DISP:
            CamOsStrncpy(prefix_name, "mi_disp", sizeof("mi_disp"));
            break;
        case E_MI_MODULE_ID_OS:
            CamOsStrncpy(prefix_name, "mi_os", sizeof("mi_os"));
            break;
        case E_MI_MODULE_ID_IAE:
            CamOsStrncpy(prefix_name, "mi_iae", sizeof("mi_iae"));
            break;
        case E_MI_MODULE_ID_MD:
            CamOsStrncpy(prefix_name, "mi_md", sizeof("mi_md"));
            break;
        case E_MI_MODULE_ID_OD:
            CamOsStrncpy(prefix_name, "mi_od", sizeof("mi_od"));
            break;
        case E_MI_MODULE_ID_SHADOW:
            CamOsStrncpy(prefix_name, "mi_shadow", sizeof("mi_shadow"));
            break;
        case E_MI_MODULE_ID_WARP:
            CamOsStrncpy(prefix_name, "mi_warp", sizeof("mi_warp"));
            break;
        case E_MI_MODULE_ID_UAC:
            CamOsStrncpy(prefix_name, "mi_uac", sizeof("mi_uac"));
            break;
        case E_MI_MODULE_ID_LDC:
            CamOsStrncpy(prefix_name, "mi_ldc", sizeof("mi_ldc"));
            break;
        case E_MI_MODULE_ID_SD:
            CamOsStrncpy(prefix_name, "mi_sd", sizeof("mi_sd"));
            break;
        case E_MI_MODULE_ID_PANEL:
            CamOsStrncpy(prefix_name, "mi_panel", sizeof("mi_panel"));
            break;
        case E_MI_MODULE_ID_CIPHER:
            CamOsStrncpy(prefix_name, "mi_cipher", sizeof("mi_cipher"));
            break;
        case E_MI_MODULE_ID_SNR:
            CamOsStrncpy(prefix_name, "mi_sensor", sizeof("mi_sensor"));
            break;
        case E_MI_MODULE_ID_WLAN:
            CamOsStrncpy(prefix_name, "mi_wlan", sizeof("mi_wlan"));
            break;
        case E_MI_MODULE_ID_IPU:
            CamOsStrncpy(prefix_name, "mi_ipu", sizeof("mi_ipu"));
            break;
        case E_MI_MODULE_ID_MIPITX:
            CamOsStrncpy(prefix_name, "mi_mipitx", sizeof("mi_mipitx"));
            break;
        case E_MI_MODULE_ID_GYRO:
            CamOsStrncpy(prefix_name, "mi_gyro", sizeof("mi_gyro"));
            break;
        case E_MI_MODULE_ID_JPD:
            CamOsStrncpy(prefix_name, "mi_jpd", sizeof("mi_jpd"));
            break;
        case E_MI_MODULE_ID_ISP:
            CamOsStrncpy(prefix_name, "mi_isp", sizeof("mi_isp"));
            break;
        case E_MI_MODULE_ID_SCL:
            CamOsStrncpy(prefix_name, "mi_scl", sizeof("mi_scl"));
            break;
        case E_MI_MODULE_ID_WBC:
            CamOsStrncpy(prefix_name, "mi_wbc", sizeof("mi_wbc"));
            break;
        case E_MI_MODULE_ID_DSP:
            CamOsStrncpy(prefix_name, "mi_dsp", sizeof("mi_dsp"));
            break;
        case E_MI_MODULE_ID_PCIE:
            CamOsStrncpy(prefix_name, "mi_pcie", sizeof("mi_pcie"));
            break;
        case E_MI_MODULE_ID_DUMMY:
            CamOsStrncpy(prefix_name, "mi_dummy", sizeof("mi_dummy"));
            break;
        case E_MI_MODULE_ID_NIR:
            CamOsStrncpy(prefix_name, "mi_nir", sizeof("mi_nir"));
            break;
        case E_MI_MODULE_ID_DPU:
            CamOsStrncpy(prefix_name, "mi_dpu", sizeof("mi_dpu"));
            break;
        case E_MI_MODULE_ID_HVP:
            CamOsStrncpy(prefix_name, "mi_hvp", sizeof("mi_hvp"));
            break;
        case E_MI_MODULE_ID_HDMIRX:
            CamOsStrncpy(prefix_name, "mi_hdmirx", sizeof("mi_hdmirx"));
            break;
        case E_MI_MODULE_ID_PSPI:
            CamOsStrncpy(prefix_name, "mi_pspi", sizeof("mi_pspi"));
            break;
        case E_MI_MODULE_ID_VGE:
            CamOsStrncpy(prefix_name, "mi_vge", sizeof("mi_vge"));
            break;
        default:
            CamOsPrintf("fail,error!!!  eModuleId is %d ,bigger than E_MI_MODULE_ID_MAX=%d\n", eModuleId,
                        E_MI_MODULE_ID_MAX);
            break;
    }
}
