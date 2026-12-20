#include "../inc/MsCommon.h"
#include "../inc/osalJPD.h"

#undef inline
#define inline inline __attribute__((unused)) notrace

#ifndef TRUE
#define TRUE    1
#endif
#ifndef FALSE
#define FALSE   0
#endif

MS_S32 OSAL_NJPD_MutexCreate(MS_U8 *pu8Name);
MS_BOOL OSAL_NJPD_MutexObtain(MS_S32 s32MutexId, MS_U32 u32Timeout);
inline MS_BOOL OSAL_NJPD_MutexRelease(MS_S32 s32MutexId);
MS_BOOL OSAL_NJPD_MutexDelete(MS_S32 s32MutexId);
inline MS_BOOL OSAL_NJPD_ISR_Disable(void);
MS_BOOL OSAL_NJPD_ISR_Enable(void);
MS_BOOL OSAL_NJPD_ISR_Attach(OSAL_NJPD_IsrFuncCb pfnISRCB);
MS_BOOL OSAL_NJPD_ISR_Detach(void);

MS_S32 OSAL_NJPD_MutexCreate(MS_U8 *pu8Name)
{
    return 0;
}

MS_BOOL OSAL_NJPD_MutexObtain(MS_S32 s32MutexId, MS_U32 u32Timeout)
{
    return FALSE;
}

inline MS_BOOL OSAL_NJPD_MutexRelease(MS_S32 s32MutexId)
{
    return FALSE;
}

MS_BOOL OSAL_NJPD_MutexDelete(MS_S32 s32MutexId)
{
    return FALSE;
}

inline MS_BOOL OSAL_NJPD_ISR_Disable(void)
{
    return FALSE;
}

MS_BOOL OSAL_NJPD_ISR_Enable(void)
{
    return FALSE;
}

MS_BOOL OSAL_NJPD_ISR_Attach(OSAL_NJPD_IsrFuncCb pfnISRCB)
{
    return FALSE;
}

MS_BOOL OSAL_NJPD_ISR_Detach(void)
{
    return FALSE;
}
