#include <linux/types.h>
#include "../../hal/common/rgn_debug.h"

inline u8 DrvRgnGopClkRegister(void);
u8 DrvRgnGopClkUnregister(void);
u8 DrvGopClkDisable(void *pCtx, u8 bEn);
u8 DrvGopClkEnable(void *pCtx);

inline u8 DrvRgnGopClkRegister(void)
{
    return 1;
}

u8 DrvRgnGopClkUnregister(void)
{
    return 1;
}

u8 DrvGopClkDisable(void *pCtx, u8 bEn)
{
    return 1;
}

u8 DrvGopClkEnable(void *pCtx)
{
    return 1;
}
