#ifndef _MI_AIO_INTERNAL_H_
#define _MI_AIO_INTERNAL_H_

#include <stdint.h>

typedef struct MI_AUDIO_AecLibInfo_s
{
    void *pAecLibHandle;
    unsigned int (*IaaAec_GetBufferSize)(void);
    AEC_HANDLE (*IaaAec_Init)(char *, AudioAecInit *);
    int (*IaaAec_Config)(AEC_HANDLE, AudioAecConfig *);
    AEC_HANDLE (*IaaAec_Reset)(char *, AudioAecInit *);
    int (*IaaAec_Free)(AEC_HANDLE);
    int (*IaaAec_Run)(AEC_HANDLE, short int *, short int *);
    int (*IaaAec_GetLibVersion)(short unsigned int *, short unsigned int *, short unsigned int *);
    void (*IaaAec_GenKey)(char *);
    void (*IaaAec_VerifyKey)(char *);
    int (*IaaAec_GetKeyLen)(void);
} MI_AUDIO_AecLibInfo_t;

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

typedef struct MI_AUDIO_AedLibInfo_s
{
    void *pAedLibHandle;
    MI_AED_HANDLE (*MI_AED_Init)(AedParams *, int32_t *);
    MI_AED_RET (*MI_AED_Uninit)(MI_AED_HANDLE);
    MI_AED_RET (*MI_AED_Run)(MI_AED_HANDLE, int16_t *);
    MI_AED_RET (*MI_AED_GetResult)(MI_AED_HANDLE);
    MI_AED_RET (*MI_AED_SetSensitivity)(MI_AED_HANDLE, AedSensitivity);
    MI_AED_RET (*MI_AED_SetOperatingPoint)(MI_AED_HANDLE, int32_t);
    MI_AED_RET (*MI_AED_SetVadThreshold)(MI_AED_HANDLE, int32_t);
    MI_AED_RET (*MI_AED_RunLsd)(MI_AED_HANDLE, int16_t *, int32_t);
    MI_AED_RET (*MI_AED_SetLsdThreshold)(MI_AED_HANDLE, int32_t);
    MI_AED_RET (*MI_AED_GetLsdResult)(MI_AED_HANDLE);
} MI_AUDIO_AedLibInfo_t;

typedef struct MI_AUDIO_SslLibInfo_s
{
    void *pSslLibHandle;
    unsigned int (*IaaSsl_GetBufferSize)(void);
    SSL_HANDLE (*IaaSsl_Init)(char *, AudioSslInit *);
    SSL_HANDLE (*IaaSsl_Config)(SSL_HANDLE, AudioSslConfig *);
    int (*IaaSsl_Get_Config)(SSL_HANDLE, AudioSslConfig *);
    int (*IaaSsl_Run)(SSL_HANDLE, short int *);
    int (*IaaSsl_Get_Direction)(SSL_HANDLE);
    SSL_HANDLE (*IaaSsl_Reset)(SSL_HANDLE, AudioSslInit *);
    int (*IaaSsl_Free)(SSL_HANDLE);
} MI_AUDIO_SslLibInfo_t;

typedef struct MI_AUDIO_BfLibInfo_s
{
    void *pBfLibHandle;
    unsigned int (*IaaBf_GetBufferSize)(void);
    BF_HANDLE (*IaaBf_Init)(char *, AudioBfInit *);
    BF_HANDLE (*IaaBf_Config)(BF_HANDLE, AudioBfConfig *);
    int (*IaaBf_Get_Config)(BF_HANDLE, AudioBfConfig *);
    int (*IaaBf_Run)(BF_HANDLE, short int *, int *);
    BF_HANDLE (*IaaBf_Reset)(BF_HANDLE, AudioBfInit *);
    int (*IaaBf_Free)(BF_HANDLE);
} MI_AUDIO_BfLibInfo_t;

#endif
