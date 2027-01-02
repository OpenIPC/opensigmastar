#include <dlfcn.h>
#include "mi_common.h"
#include "omx_wraper.h"

typedef struct _WraperContext
{
    BOOL loaded;
    void *omxLibHandle;
    OMX_ERRORTYPE (*Init)(void);
    OMX_ERRORTYPE (*Deinit)(void);
    OMX_ERRORTYPE (*ComponentNameEnum)(OMX_STRING, OMX_U32, OMX_U32);
    OMX_ERRORTYPE (*GetHandle)(OMX_HANDLETYPE *, OMX_STRING, OMX_PTR, OMX_CALLBACKTYPE *);
    OMX_ERRORTYPE (*FreeHandle)(OMX_HANDLETYPE);
    OMX_ERRORTYPE (*SetupTunnel)(OMX_HANDLETYPE, OMX_U32, OMX_HANDLETYPE, OMX_U32);
    OMX_ERRORTYPE (*GetContentPipe)(OMX_HANDLETYPE *, OMX_STRING);
    OMX_ERRORTYPE (*GetComponentsOfRole)(OMX_STRING, OMX_U32 *, OMX_U8 **);
    OMX_ERRORTYPE (*GetRolesOfComponent)(OMX_STRING, OMX_U32 *, OMX_U8 **);
} WraperContext;

WraperContext wraperContest;

static BOOL _Wraper_Init(void)
{
    if (wraperContest.loaded)
        return TRUE;

    wraperContest.omxLibHandle = dlopen("libOMX_BELA.so", RTLD_NOW);
    if (wraperContest.omxLibHandle == NULL)
    {
        LOG_ERROR(DBG_MODULE_WRAPER, " %s: load libOMX_BELA.so error \n", __func__);
        return FALSE;
    }

    wraperContest.Init = dlsym(wraperContest.omxLibHandle, "OMX_Init");
    if (wraperContest.Init == NULL)
    {
        LOG_ERROR(DBG_MODULE_WRAPER, " %s: dlsym OMX_Init failed, %s\n", __func__, dlerror());
        goto failed;
    }

    wraperContest.Deinit = dlsym(wraperContest.omxLibHandle, "OMX_Deinit");
    if (wraperContest.Deinit == NULL)
    {
        LOG_ERROR(DBG_MODULE_WRAPER, " %s: dlsym OMX_Deinit failed, %s\n", __func__, dlerror());
        goto failed;
    }

    wraperContest.ComponentNameEnum = dlsym(wraperContest.omxLibHandle, "OMX_ComponentNameEnum");
    if (wraperContest.ComponentNameEnum == NULL)
    {
        LOG_ERROR(DBG_MODULE_WRAPER, " %s: dlsym OMX_ComponentNameEnum failed, %s\n", __func__, dlerror());
        goto failed;
    }

    wraperContest.GetHandle = dlsym(wraperContest.omxLibHandle, "OMX_GetHandle");
    if (wraperContest.GetHandle == NULL)
    {
        LOG_ERROR(DBG_MODULE_WRAPER, " %s: dlsym OMX_GetHandle failed, %s\n", __func__, dlerror());
        goto failed;
    }

    wraperContest.FreeHandle = dlsym(wraperContest.omxLibHandle, "OMX_FreeHandle");
    if (wraperContest.FreeHandle == NULL)
    {
        LOG_ERROR(DBG_MODULE_WRAPER, " %s: dlsym OMX_FreeHandle failed, %s\n", __func__, dlerror());
        goto failed;
    }

    wraperContest.SetupTunnel = dlsym(wraperContest.omxLibHandle, "OMX_SetupTunnel");
    if (wraperContest.SetupTunnel == NULL)
    {
        LOG_ERROR(DBG_MODULE_WRAPER, " %s: dlsym OMX_SetupTunnel failed, %s\n", __func__, dlerror());
        goto failed;
    }

    wraperContest.GetContentPipe = dlsym(wraperContest.omxLibHandle, "OMX_GetContentPipe");
    if (wraperContest.GetContentPipe == NULL)
    {
        LOG_ERROR(DBG_MODULE_WRAPER, " %s: dlsym OMX_GetContentPipe failed, %s\n", __func__, dlerror());
        goto failed;
    }

    wraperContest.GetComponentsOfRole = dlsym(wraperContest.omxLibHandle, "OMX_GetComponentsOfRole");
    if (wraperContest.GetComponentsOfRole == NULL)
    {
        LOG_ERROR(DBG_MODULE_WRAPER, " %s: dlsym OMX_GetComponentsOfRole failed, %s\n", __func__, dlerror());
        goto failed;
    }

    wraperContest.GetRolesOfComponent = dlsym(wraperContest.omxLibHandle, "OMX_GetRolesOfComponent");
    if (wraperContest.GetRolesOfComponent == NULL)
    {
        LOG_ERROR(DBG_MODULE_WRAPER, " %s: dlsym OMX_GetRolesOfComponent failed, %s\n", __func__, dlerror());
        goto failed;
    }

    wraperContest.loaded = TRUE;
    LOG_DEBUG(DBG_MODULE_WRAPER, " %s: success\n", __func__);
    return TRUE;

failed:
    LOG_ERROR(DBG_MODULE_WRAPER, " %s: failed\n", __func__);
    if (wraperContest.omxLibHandle)
        dlclose(wraperContest.omxLibHandle);
    memset(&wraperContest, 0, sizeof(wraperContest));
    return FALSE;
}

void Wraper_Deinit(void)
{
    if (wraperContest.loaded == TRUE)
    {
        if (wraperContest.omxLibHandle)
            dlclose(wraperContest.omxLibHandle);
        memset(&wraperContest, 0, sizeof(wraperContest));
    }
}

static WraperContext *_Wraper_GetContext(void)
{
    if (!wraperContest.loaded)
    {
        if (!_Wraper_Init())
            return NULL;
    }
    return &wraperContest;
}

#define WRAPER_GET_CONTEXT(ctxt) \
    do \
    { \
        ctxt = _Wraper_GetContext(); \
        if (ctxt == NULL) \
        { \
            LOG_ERROR(DBG_MODULE_WRAPER, " %s: get openmax interface failed\n", __func__); \
            return OMX_ErrorInsufficientResources; \
        } \
    } while (0)

#define WRAPER_NOT_SUPPORT() \
    do \
    { \
        LOG_ERROR(DBG_MODULE_WRAPER, "not support %s now.\n", __func__); \
        return -1; \
    } while (0)

OMX_ERRORTYPE OMX_Wraper_Init(void)
{
    WraperContext *ctxt;

    WRAPER_GET_CONTEXT(ctxt);
    return ctxt->Init();
}

OMX_ERRORTYPE OMX_Wraper_Deinit(void)
{
    WraperContext *ctxt;

    WRAPER_GET_CONTEXT(ctxt);
    if (ctxt->Deinit == NULL)
        WRAPER_NOT_SUPPORT();
    return ctxt->Deinit();
}

OMX_ERRORTYPE OMX_Wraper_ComponentNameEnum(OMX_STRING cComponentName, OMX_U32 nNameLength, OMX_U32 nIndex)
{
    WraperContext *ctxt;

    WRAPER_GET_CONTEXT(ctxt);
    if (ctxt->ComponentNameEnum == NULL)
        WRAPER_NOT_SUPPORT();
    return ctxt->ComponentNameEnum(cComponentName, nNameLength, nIndex);
}

OMX_ERRORTYPE OMX_Wraper_GetHandle(OMX_HANDLETYPE *pHandle, OMX_STRING cComponentName, OMX_PTR pAppData, OMX_CALLBACKTYPE *pCallBacks)
{
    WraperContext *ctxt;

    WRAPER_GET_CONTEXT(ctxt);
    if (ctxt->GetHandle == NULL)
        WRAPER_NOT_SUPPORT();
    return ctxt->GetHandle(pHandle, cComponentName, pAppData, pCallBacks);
}

OMX_ERRORTYPE OMX_Wraper_FreeHandle(OMX_HANDLETYPE hComponent)
{
    WraperContext *ctxt;

    WRAPER_GET_CONTEXT(ctxt);
    if (ctxt->FreeHandle == NULL)
        WRAPER_NOT_SUPPORT();
    return ctxt->FreeHandle(hComponent);
}

OMX_ERRORTYPE OMX_Wraper_SetupTunnel(OMX_HANDLETYPE hOutput, OMX_U32 nPortOutput, OMX_HANDLETYPE hInput, OMX_U32 nPortInput)
{
    WraperContext *ctxt;

    WRAPER_GET_CONTEXT(ctxt);
    if (ctxt->SetupTunnel == NULL)
        WRAPER_NOT_SUPPORT();
    return ctxt->SetupTunnel(hOutput, nPortOutput, hInput, nPortInput);
}

OMX_ERRORTYPE OMX_Wraper_GetContentPipe(OMX_HANDLETYPE *hPipe, OMX_STRING szURI)
{
    WraperContext *ctxt;

    WRAPER_GET_CONTEXT(ctxt);
    if (ctxt->GetContentPipe == NULL)
        WRAPER_NOT_SUPPORT();
    return ctxt->GetContentPipe(hPipe, szURI);
}

OMX_ERRORTYPE OMX_Wraper_GetComponentsOfRole(OMX_STRING role, OMX_U32 *pNumComps, OMX_U8 **compNames)
{
    WraperContext *ctxt;

    WRAPER_GET_CONTEXT(ctxt);
    if (ctxt->GetComponentsOfRole == NULL)
        WRAPER_NOT_SUPPORT();
    return ctxt->GetComponentsOfRole(role, pNumComps, compNames);
}

OMX_ERRORTYPE OMX_Wraper_GetRolesOfComponent(OMX_STRING compName, OMX_U32 *pNumRoles, OMX_U8 **roles)
{
    WraperContext *ctxt;

    WRAPER_GET_CONTEXT(ctxt);
    if (ctxt->GetRolesOfComponent == NULL)
        WRAPER_NOT_SUPPORT();
    return ctxt->GetRolesOfComponent(compName, pNumRoles, roles);
}
