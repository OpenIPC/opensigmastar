#ifndef _CHIP_COMMON_MIPITX_HAL_INFINITY6E_PUB_MIPITX_CSI_DEBUG_H_
#define _CHIP_COMMON_MIPITX_HAL_INFINITY6E_PUB_MIPITX_CSI_DEBUG_H_

#define TRUE  1
#define FALSE 0
#define MIPITX_CSI_DBG_LEVEL_NONE   0x00000000
#define MIPITX_CSI_DBG_LEVEL_DRV    0x00000001
#define MIPITX_CSI_DBG_LEVEL_HAL    0x00000002
#define MIPITX_CSI_DBG_LEVEL_MODULE 0x00000004
#define MIPITX_CSI_DBG_LEVEL_CTX    0x00000008
#define MIPITX_CSI_DBG_LEVEL_MHAL   0x00000010
#define MIPITX_CSI_DBG_LEVEL_IRQ    0x00000020
#define PRINT_NONE "\33[m"
#define PRINT_RED  "\33[1;31m"
#define MIPITX_CSI_DBG(dbglv, _fmt, _args...)        \
    do                                               \
    {                                                \
        if (_gu32MipiTxCsiDbgLevel & (dbglv))        \
        {                                            \
            CamOsPrintf(_fmt, ##_args);              \
        }                                            \
    } while (0)
#define MIPITX_CSI_ERR(_fmt, _args...) CamOsPrintf(PRINT_RED _fmt PRINT_NONE, ##_args)
#define PARSING_HAL_QUERY_TYPE(x)                                  \
    (x == E_HAL_MIPITX_CSI_QUERY_PARAM             ? "PARAM"           \
     : x == E_HAL_MIPITX_CSI_QUERY_MIPI_TIMING_CFG ? "MIPI_TIMING_CFG" \
     : x == E_HAL_MIPITX_CSI_QUERY_PROCESS         ? "PROCESS"         \
                                                   : "UNKNOWN")
#define PARSING_HAL_QUERY_RET(x)                                    \
    (x == E_HAL_MIPITX_CSI_QUERY_RET_OK           ? "RET_OK"          \
     : x == E_HAL_MIPITX_CSI_QUERY_RET_CFGERR     ? "RET_CFGERR"      \
     : x == E_HAL_MIPITX_CSI_QUERY_RET_NOTSUPPORT ? "RET_NOT_SUPPORT" \
     : x == E_HAL_MIPITX_CSI_QUERY_RET_NONEED     ? "RET_NO_NEED"     \
                                                  : "UNKNOWN")
#define PARSING_HAL_DATA_TYPE(x)                                       \
    (x == E_HAL_MIPITX_CSI_DATA_TYPE_RGB565          ? "RGB565"        \
     : x == E_HAL_MIPITX_CSI_DATA_TYPE_YUV420        ? "YUV420"        \
     : x == E_HAL_MIPITX_CSI_DATA_TYPE_YUV420_LEGACY ? "YUV420_LEGACY" \
     : x == E_HAL_MIPITX_CSI_DATA_TYPE_YUV422        ? "YUV422"        \
     : x == E_HAL_MIPITX_CSI_DATA_TYPE_RAW8          ? "RAW8"          \
     : x == E_HAL_MIPITX_CSI_DATA_TYPE_RAW10         ? "RAW10"         \
     : x == E_HAL_MIPITX_CSI_DATA_TYPE_GENERIC_8BIT  ? "GENERIC_8BIT"  \
     : x == E_HAL_MIPITX_CSI_DATA_TYPE_RAW12         ? "RAW12"         \
     : x == E_HAL_MIPITX_CSI_DATA_TYPE_RAW14         ? "RAW14"         \
                                                     : "UNKNOWN")


extern long unsigned int _gu32MipiTxCsiDbgLevel;

#endif
