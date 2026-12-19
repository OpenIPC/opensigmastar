#ifndef _CHIP_COMMON_DISP_DRV_DISP_INC_LINUX_DRV_DISP_OS_HEADER_H_
#define _CHIP_COMMON_DISP_DRV_DISP_INC_LINUX_DRV_DISP_OS_HEADER_H_

#include "cam_os_wrapper.h"
#include "int-ll64.h"
#include <linux/fs.h>

typedef void *(*TaskEntryCb)(void *);

typedef struct
{
    s32 s32Id;
    CamOsThread stThreadCfg;
} DrvDispOsTaskConfig_t;

typedef struct
{
    struct file *pFile;
} DrvDispOsFileConfig_t;

typedef struct
{
    s32 argc;
    u8 *argv[256];
} DrvDispOsStrConfig_t;

typedef struct
{
    u8 pu8Name[64];
    u8 pu8Value[64];
} DrvDispOsTextItemConfig_t;

typedef struct
{
    DrvDispOsTextItemConfig_t *pstItem;
    u32 u32Size;
} DrvDispOsTextConfig_t;

typedef struct
{
    s32 s32Id;
    CamOsMutex_t stMutxCfg;
} DrvDispOsMutexConfig_t;

#include "ms_platform.h"

#define DISP_IO_OFFSET MS_IO_OFFSET

#define DISP_IO_ADDRESS(x) ((x) + DISP_IO_OFFSET)

#define disp_readb(a) (*(volatile u8 *)DISP_IO_ADDRESS(a))

#define disp_readw(a) (*(volatile u16 *)DISP_IO_ADDRESS(a))

#define disp_readl(a) (*(volatile u32 *)DISP_IO_ADDRESS(a))

#define disp_writeb(v, a) (*(volatile u8 *)DISP_IO_ADDRESS(a) = (v))

#define disp_writew(v, a) (*(volatile u16 *)DISP_IO_ADDRESS(a) = (v))

#define disp_writel(v, a) (*(volatile u32 *)DISP_IO_ADDRESS(a) = (v))

#define READ_BYTE(x)     disp_readb(x)
#define READ_WORD(x)     disp_readw(x)
#define READ_LONG(x)     disp_readl(x)
#define WRITE_BYTE(x, y) disp_writeb((u8)(y), x)
#define WRITE_WORD(x, y) disp_writew((u16)(y), x)
#define WRITE_LONG(x, y) disp_writel((u32)(y), x)

#define HAL_DISP_VGA_HPD_ISR_SUPPORT_LINUX 0

#define DISP_VGA_HPD_ISR_SUPPORT HAL_DISP_VGA_HPD_ISR_SUPPORT_LINUX

#endif
