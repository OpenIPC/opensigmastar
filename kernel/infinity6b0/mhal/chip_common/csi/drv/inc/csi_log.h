#ifndef _MHAL_CHIP_COMMON_CSI_DRV_INC_CSI_LOG_H_
#define _MHAL_CHIP_COMMON_CSI_DRV_INC_CSI_LOG_H_

#define CSI_LOG_DBG  (0x1)
#define CSI_LOG_ERR  (0x2)
#define CSI_LOG_INFO (0x8)
#define CSI_DBG(fmt, args...)  do { if (CSILogGetEn() & CSI_LOG_DBG) CamOsPrintf(fmt, ##args); } while (0)
#define CSI_ERR(fmt, args...)  do { if (CSILogGetEn() & CSI_LOG_ERR) CamOsPrintf(fmt, ##args); } while (0)
#define CSI_INFO(fmt, args...) do { if (CSILogGetEn() & CSI_LOG_INFO) CamOsPrintf(fmt, ##args); } while (0)


unsigned int CSILogGetEn(void);

#endif
