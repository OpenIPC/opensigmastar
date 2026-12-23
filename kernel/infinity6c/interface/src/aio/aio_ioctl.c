#include <linux/init.h>

#include "cam_os_wrapper.h"

void MHAL_AUDIO_Module_Init(void);
void MHAL_AUDIO_Module_DeInit(void);

int __init mhal_aio_insmod(void)
{
    CamOsPrintf("mhal module [%s] init\n", "aio");
    MHAL_AUDIO_Module_Init();
    return 0;
}

void __exit mhal_aio_rmmod(void)
{
    CamOsPrintf("mhal module [%s] deinit\n", "aio");
    MHAL_AUDIO_Module_DeInit();
}
