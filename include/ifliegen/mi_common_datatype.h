#ifndef _MI_COMMON_DATATYPE_H_
#define _MI_COMMON_DATATYPE_H_

#define MI_HANDLE_NULL (0)
#define MI_SUCCESS (0)
#define MI_BIT(_bit_) (1 << (_bit_))
#define MI_IVE_INITIAL_ERROR_CODE (0x80)
#define MI_VDF_INITIAL_ERROR_CODE (0xA0)
#define MI_VENC_INITIAL_ERROR_CODE (0xC0)
#define MI_RGN_INITIAL_ERROR_CODE (0xE0)
#define MI_AI_INITIAL_ERROR_CODE (0x100)
#define MI_AO_INITIAL_ERROR_CODE (0x120)
#define MI_VIF_INITIAL_ERROR_CODE (0x140)
#define MI_VPE_INITIAL_ERROR_CODE (0x160)
#define MI_VDEC_INITIAL_ERROR_CODE (0x180)
#define MI_SYS_INITIAL_ERROR_CODE (0x1A0)
#define MI_FB_INITIAL_ERROR_CODE (0x1C0)
#define MI_HDMI_INITIAL_ERROR_CODE (0x1E0)
#define MI_PCIE_INITIAL_ERROR_CODE (0x200)
#define MI_GFX_INITIAL_ERROR_CODE (0x220)
#define MI_VDISP_INITIAL_ERROR_CODE (0x240)
#define MI_DISP_INITIAL_ERROR_CODE (0x260)
#define MI_WARP_INITIAL_ERROR_CODE (0x280)
#define MI_CV_INITIAL_ERROR_CODE (0x2A0)
#define MI_CEVA_INITIAL_ERROR_CODE (0x2C0)
#define MI_UAC_INITIAL_ERROR_CODE (0x2E0)
#define MI_LDC_INITIAL_ERROR_CODE (0x300)
#define MI_HVP_INITIAL_ERROR_CODE (0x320)
#define MI_IQSERVER_INITIAL_ERROR_CODE (0x340)
#ifndef UNUSED
#define UNUSED(var) (void)((var) = (var))
#endif
#define MI_ERR_ID ((-((MI_S32)(~0U >> 1)) - 1) + 0x20000000)
#define MI_DEF_ERR(module, level, errid) ((MI_S32)((MI_ERR_ID) | ((module) << 16) | ((level) << 12) | (errid)))
#define TO_STR_NATIVE(e) #e
#define TO_STR_PROXY(m, e) m(e)
#define MACRO_TO_STRING(e) TO_STR_PROXY(TO_STR_NATIVE, e)
#define ASCII_COLOR_RED "\033[1;31m"
#define ASCII_COLOR_GRAY "\033[0;37m"
#define ASCII_COLOR_WHITE "\033[1;37m"
#define ASCII_COLOR_YELLOW "\033[1;33m"
#define ASCII_COLOR_BLUE "\033[1;36m"
#define ASCII_COLOR_GREEN "\033[1;32m"
#define ASCII_COLOR_END "\033[0m"
#ifdef MI_BUILD_TIME
#define COMPILE_DATE_TIME() MACRO_TO_STRING(MI_BUILD_TIME)
#else
#define COMPILE_DATE_TIME() __DATE__ __TIME__
#endif
#define INIT_ST(st)                         \
    do {                                    \
        memset(&st, 0, sizeof(st));         \
        st.u16SizeofStructure = sizeof(st); \
    } while (0)
#define MI_PTR_ARRAYS_HOLD(a, ta, b, tb, n)                                                     \
    ((n) > 0 && (n) <= sizeof(a) / sizeof((a)[0]) && (n) <= sizeof(b) / sizeof((b)[0])          \
     && TYPECHECK(ta, (a)[0]) && TYPECHECK(tb, (b)[0]))
#define MI_ConvertPtrArrayToPtr64Aarray(ptr64, ptr, num)                                        \
    ({                                                                                          \
        MI_U32 __n = (num);                                                                     \
        MI_S32 __err = 0;                                                                       \
        if (sizeof(MI_PTR) != sizeof(MI_PTR64)) {                                               \
            if (!MI_PTR_ARRAYS_HOLD(ptr64, MI_PTR64, ptr, MI_PTR, __n))                         \
                __err = -1;                                                                     \
            else                                                                                \
                while (__n--)                                                                   \
                    (ptr64)[__n] = (MI_PTR64)(MI_VIRT)(ptr)[__n];                               \
        }                                                                                       \
        __err;                                                                                  \
    })
#define MI_ConvertPtr64ArrayToPtrAarray(ptr, ptr64, num)                                        \
    ({                                                                                          \
        MI_U32 __n = (num), __k;                                                                \
        MI_S32 __err = 0;                                                                       \
        if (sizeof(MI_PTR) != sizeof(MI_PTR64)) {                                               \
            if (!MI_PTR_ARRAYS_HOLD(ptr, MI_PTR, ptr64, MI_PTR64, __n))                         \
                __err = -1;                                                                     \
            else                                                                                \
                for (__k = 0; __k < __n; __k++)                                                 \
                    (ptr)[__k] = (MI_PTR)(MI_VIRT)(ptr64)[__k];                                 \
        }                                                                                       \
        __err;                                                                                  \
    })

#ifndef __KERNEL__
#undef NULL
#define NULL 0
#if !defined(__cplusplus) && !defined(true)
#define true 1
#define false 0
#endif
#if !defined(TRUE) && !defined(FALSE)
#define TRUE 1
#define FALSE 0
#endif
#endif

typedef unsigned char MI_U8;

typedef unsigned short MI_U16;

typedef unsigned int MI_U32;

typedef unsigned long long MI_U64;

typedef signed char MI_S8;

typedef short MI_S16;

typedef int MI_S32;

typedef long long MI_S64;

typedef float MI_FLOAT;

typedef unsigned long long MI_PHY;

typedef unsigned long MI_VIRT;

typedef unsigned char MI_BOOL;

#ifdef __SIZEOF_INT128__
typedef __uint128_t MI_VIRTx2;
#else
typedef MI_U64 MI_VIRTx2;
#endif

typedef void *MI_PTR;

typedef MI_U64 MI_PTR64;

typedef MI_S32 MI_AI_CHN;

typedef MI_S32 MI_AO_CHN;

typedef MI_S32 MI_AUDIO_DEV;

typedef MI_S32 MI_DISP_DEV;

typedef MI_S32 MI_DISP_WBC;

typedef MI_S32 MI_DISP_LAYER;

typedef MI_S32 MI_DISP_CHN;

typedef MI_S32 MI_VENC_DEV;

typedef MI_S32 MI_VENC_CHN;

typedef MI_S32 MI_VDEC_DEV;

typedef MI_S32 MI_VDEC_CHN;

typedef MI_S32 MI_JPD_DEV;

typedef MI_S32 MI_JPD_CHN;

typedef MI_S32 MI_IVE_HANDLE;

typedef MI_S32 MI_VPE_DEV;

typedef MI_U32 MI_RGN_HANDLE;

typedef MI_U32 MI_SED_CHN;

typedef MI_U64 MI_HANDLE;

typedef MI_S32 MI_PCIE_DEV;

typedef MI_S32 MI_PCIE_CHN;

typedef MI_S32 MI_HVP_DEV;

typedef MI_S32 MI_HVP_CHN;

typedef MI_S32 MI_VGE_DEV;

typedef enum
{
    E_MI_MODULE_ID_IVE,
    E_MI_MODULE_ID_VDF,
    E_MI_MODULE_ID_VENC,
    E_MI_MODULE_ID_RGN,
    E_MI_MODULE_ID_AI,
    E_MI_MODULE_ID_AO,
    E_MI_MODULE_ID_VIF,
    E_MI_MODULE_ID_VPE,
    E_MI_MODULE_ID_VDEC,
    E_MI_MODULE_ID_SYS,
    E_MI_MODULE_ID_FB,
    E_MI_MODULE_ID_HDMI,
    E_MI_MODULE_ID_DIVP,
    E_MI_MODULE_ID_GFX,
    E_MI_MODULE_ID_VDISP,
    E_MI_MODULE_ID_DISP,
    E_MI_MODULE_ID_OS,
    E_MI_MODULE_ID_IAE,
    E_MI_MODULE_ID_MD,
    E_MI_MODULE_ID_OD,
    E_MI_MODULE_ID_SHADOW,
    E_MI_MODULE_ID_WARP,
    E_MI_MODULE_ID_UAC,
    E_MI_MODULE_ID_LDC,
    E_MI_MODULE_ID_SD,
    E_MI_MODULE_ID_PANEL,
    E_MI_MODULE_ID_CIPHER,
    E_MI_MODULE_ID_SNR,
    E_MI_MODULE_ID_WLAN,
    E_MI_MODULE_ID_IPU,
    E_MI_MODULE_ID_MIPITX,
    E_MI_MODULE_ID_GYRO,
    E_MI_MODULE_ID_JPD,
    E_MI_MODULE_ID_ISP,
    E_MI_MODULE_ID_SCL,
    E_MI_MODULE_ID_WBC,
    E_MI_MODULE_ID_DSP,
    E_MI_MODULE_ID_PCIE,
    E_MI_MODULE_ID_DUMMY,
    E_MI_MODULE_ID_NIR,
    E_MI_MODULE_ID_DPU,
    E_MI_MODULE_ID_HVP,
    E_MI_MODULE_ID_HDMIRX,
    E_MI_MODULE_ID_PSPI,
    E_MI_MODULE_ID_IQSERVER,
    E_MI_MODULE_ID_DEBUG,
    E_MI_MODULE_ID_VGE,
    E_MI_MODULE_ID_MAX,
} MI_ModuleId_e;

typedef enum
{
    E_MI_ERR_LEVEL_INFO,
    E_MI_ERR_LEVEL_WARNING,
    E_MI_ERR_LEVEL_ERROR,
    E_MI_ERR_LEVEL_BUTT,
} MI_ErrLevel_e;

typedef enum
{
    E_MI_ERR_INVALID_DEVID = 1,
    E_MI_ERR_INVALID_CHNID,
    E_MI_ERR_ILLEGAL_PARAM,
    E_MI_ERR_EXIST,
    E_MI_ERR_UNEXIST,
    E_MI_ERR_NULL_PTR,
    E_MI_ERR_NOT_CONFIG,
    E_MI_ERR_NOT_SUPPORT,
    E_MI_ERR_NOT_PERM,
    E_MI_ERR_NOMEM = 12,
    E_MI_ERR_NOBUF,
    E_MI_ERR_BUF_EMPTY,
    E_MI_ERR_BUF_FULL,
    E_MI_ERR_SYS_NOTREADY,
    E_MI_ERR_BADADDR,
    E_MI_ERR_BUSY,
    E_MI_ERR_CHN_NOT_STARTED,
    E_MI_ERR_CHN_NOT_STOPED,
    E_MI_ERR_NOT_INIT,
    E_MI_ERR_INITED,
    E_MI_ERR_NOT_ENABLE,
    E_MI_ERR_NOT_DISABLE,
    E_MI_ERR_SYS_TIMEOUT,
    E_MI_ERR_DEV_NOT_STARTED,
    E_MI_ERR_DEV_NOT_STOPED,
    E_MI_ERR_CHN_NO_CONTENT,
    E_MI_ERR_NOVASPACE,
    E_MI_ERR_NOITEM,
    E_MI_ERR_FAILED,
    E_MI_ERR_MAX = 127,
} MI_ErrCode_e;

typedef enum
{
    MI_DBG_NONE,
    MI_DBG_ERR,
    MI_DBG_WRN,
    MI_DBG_API,
    MI_DBG_KMSG,
    MI_DBG_INFO,
    MI_DBG_DEBUG,
    MI_DBG_TRACE,
    MI_DBG_ALL,
} MI_DBG_LEVEL_e;

#ifndef __KERNEL__
__attribute__((weak)) char sgs_mi_so_version_string[] = MACRO_TO_STRING(SGS_MODULE_VERSION);
#endif

#endif
