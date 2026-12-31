#include "AudioProcess.h"

#undef IaaAgc_GetBufferSize
#undef IaaAgc_GetLibVersion
#undef IaaAgc_Init
#undef IaaAgc_Release
#undef IaaAgc_Run

/* weak: libAPC_LINUX has functions of these names too */
#pragma weak IaaAgc_GetBufferSize
#pragma weak IaaAgc_GetLibVersion
#pragma weak IaaAgc_Init
#pragma weak IaaAgc_Release
#pragma weak IaaAgc_Run

unsigned int IaaAgc_GetBufferSize(void)
{
    return aed_agc_get_buffer_size();
}

AGC_HANDLE IaaAgc_Init(char *working_buffer, AudioAgcInit *init)
{
    return aed_agc_init(working_buffer, init);
}

int IaaAgc_Run(AGC_HANDLE handle, short *samples)
{
    return aed_agc_run(handle, samples);
}

void IaaAgc_Release(AGC_HANDLE handle)
{
    aed_agc_release(handle);
}

void IaaAgc_GetLibVersion(unsigned short *year, unsigned short *date, unsigned short *time)
{
    aed_agc_get_version(year, date, time);
}
