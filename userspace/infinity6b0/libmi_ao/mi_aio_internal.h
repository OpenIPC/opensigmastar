#ifndef _MI_AIO_INTERNAL_H_
#define _MI_AIO_INTERNAL_H_

#include <stdint.h>

typedef struct MI_AUDIO_VqeLibInfo_s
{
    void *pApcLibHandle;
    unsigned int (*IaaApc_GetBufferSize)(AudioApcBufferConfig *);
    APC_HANDLE (*IaaApc_Init)(char *const, AudioProcessInit *, AudioApcBufferConfig *);
    unsigned int (*IaaApc_Config)(APC_HANDLE, AudioAnrConfig *, AudioEqConfig *, AudioHpfConfig *, AudioVadConfig *, AudioDereverbConfig *, AudioAgcConfig *);
    int (*IaaApc_Run)(APC_HANDLE, short int *);
    void (*IaaApc_Free)(APC_HANDLE);
    int (*IaaApc_GetLibVersion)(short unsigned int *, short unsigned int *, short unsigned int *);
    int (*IaaApc_GetVadOut)(APC_HANDLE);
    unsigned int (*IaaApc_GetConfig)(APC_HANDLE, AudioProcessInit *, AudioAnrConfig *, AudioEqConfig *, AudioHpfConfig *, AudioVadConfig *, AudioDereverbConfig *, AudioAgcConfig *);
} MI_AUDIO_VqeLibInfo_t;

typedef struct MI_AUDIO_SrcLibInfo_s
{
    void *pSrcLibHandle;
    unsigned int (*IaaSrc_GetBufferSize)(SrcConversionMode);
    SRC_HANDLE (*IaaSrc_Init)(char *, SRCStructProcess *);
    int (*IaaSrc_Run)(SRC_HANDLE, short int *, short int *, int);
    int (*IaaSrc_Release)(SRC_HANDLE);
} MI_AUDIO_SrcLibInfo_t;

typedef struct MI_AUDIO_G711LibInfo_s
{
    void *pG711LibHandle;
    void (*G711Encoder)(short int *, unsigned char *, int, int);
    void (*G711Decoder)(short int *, unsigned char *, int, int);
    void (*G711Covert)(unsigned char *, unsigned char *, int, int);
} MI_AUDIO_G711LibInfo_t;

typedef struct MI_AUDIO_G726LibInfo_s
{
    void *pG726LibHandle;
    stG726State_t *(*g726_init)(stG726State_t *, int);
    int (*g726_decode)(stG726State_t *, short int *, const unsigned char *, int);
    int (*g726_encode)(stG726State_t *, unsigned char *, const short int *, int);
} MI_AUDIO_G726LibInfo_t;

#endif
