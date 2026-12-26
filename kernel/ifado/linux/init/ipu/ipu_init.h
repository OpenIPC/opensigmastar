#ifndef _LINUX_INIT_IPU_IPU_INIT_H_
#define _LINUX_INIT_IPU_IPU_INIT_H_


struct MI_IPU_Freq_Vol_s
{
    unsigned int freq_mhz;
    unsigned int voltage_mv;
};

typedef struct MI_IPU_Freq_Vol_s MI_IPU_Freq_Vol_t;

typedef int (*scaling_freq_func)(unsigned int);

struct MI_IPU_Common_Callback_s
{
    scaling_freq_func scaling_freq;
};

typedef struct MI_IPU_Common_Callback_s MI_IPU_Common_Callback_t;

int MI_IPU_ParseIrq(unsigned int *pu32Virq, int len);

int MI_IPU_GetPllClk(void **ppPll);
void MI_IPU_PutPllClk(void *pPll);

int MI_IPU_LinuxInit(MI_IPU_Common_Callback_t *pstCommonCallback);

void MI_IPU_Iounmap_Wrapper(void *addr);

#endif
