#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "omxcore.h"
#include "omx_jpegenc_component.h"
#include "omx_jpegenc_component_utility.h"
#include "omx_jpegenc_port.h"
#include "procfs.h"

#define MAX_COMPONENT_INSTANCE 4
#define COMPONENT_ROLE "JPE"
#define PORT_NUM 2
#define DEFAULT_WIDTH 1920
#define DEFAULT_HEIGHT 1080
#define DEFAULT_QFACTOR 50
#define RAW_BUFFER_SIZE (DEFAULT_WIDTH * DEFAULT_HEIGHT * 2)

#define ALIGN_UP(n, a) (((n) % (a)) ? ((a) - (n) % (a)) : 0)
#define IS_SEMI_PLANAR(f) ((f) == OMX_COLOR_FormatYUV420SemiPlanar || (f) == OMX_COLOR_FormatYVU420SemiPlanar)

static OMX_U32 g_ComponentInstance = 0;
extern const char *OMX_IJPE_version;

static const OMX_U8 g_ImageQTableLuma[64] =
{
     16,  11,  10,  16,  24,  40,  51,  61,
     12,  12,  14,  19,  26,  58,  60,  55,
     14,  13,  16,  24,  40,  57,  69,  56,
     14,  17,  22,  29,  51,  87,  80,  62,
     18,  22,  37,  56,  68, 109, 103,  77,
     24,  35,  55,  64,  81, 104, 113,  92,
     49,  64,  78,  87, 103, 121, 120, 101,
     72,  92,  95,  98, 112, 100, 103,  99,
};

static const OMX_U8 g_ImageQTableChroma[64] =
{
     17,  18,  24,  47,  99,  99,  99,  99,
     18,  21,  26,  66,  99,  99,  99,  99,
     24,  26,  56,  99,  99,  99,  99,  99,
     47,  66,  99,  99,  99,  99,  99,  99,
     99,  99,  99,  99,  99,  99,  99,  99,
     99,  99,  99,  99,  99,  99,  99,  99,
     99,  99,  99,  99,  99,  99,  99,  99,
     99,  99,  99,  99,  99,  99,  99,  99,
};

OMX_ERRORTYPE omx_jpegenc_component_image_Destructor(OMX_COMPONENTTYPE *pOmxStandComp);
OMX_ERRORTYPE omx_jpegenc_component_image_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_jpegenc_component_image_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_jpegenc_component_image_ComponentRoleEnum(OMX_HANDLETYPE hComponent, OMX_U8 *cRole, OMX_U32 nIndex);

static OMX_ERRORTYPE omx_jpegenc_component_image_ProcfsCreateAttr(MS_PROC_DEV hDevice)
{
    OMX_S32 i;
    MS_PROC_DEV _hSubDev;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    for (i = 0; i < PORT_NUM; i++)
    {
        if (i == 0)
        {
            _hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "iPort");
            OMX_Procfs_CreateAttribute(_hSubDev, "nOffset", offsetof(JPE_PROCFS_MMAP, sPortParam[0].nOffset), MS_PROC_ATTR_UINT);
            OMX_Procfs_CreateAttribute(_hSubDev, "nBufferAlignment", offsetof(JPE_PROCFS_MMAP, sPortParam[0].nBufferAlignment), MS_PROC_ATTR_UINT);
            OMX_Procfs_CreateAttribute(_hSubDev, "nBufferAddrOffset", offsetof(JPE_PROCFS_MMAP, sPortParam[0].nBufferAddrOffset), MS_PROC_ATTR_UINT);
        }
        else
        {
            _hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "oPort");
        }
        OMX_Procfs_CreateAttribute(_hSubDev, "nBufferCountActual", offsetof(JPE_PROCFS_MMAP, sPortParam[i].nBufferCountActual), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(_hSubDev, "nBufferSize", offsetof(JPE_PROCFS_MMAP, sPortParam[i].nBufferSize), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(_hSubDev, "cMIMEType", offsetof(JPE_PROCFS_MMAP, sPortParam[i].cMIMEType), MS_PROC_ATTR_STRING);
        OMX_Procfs_CreateAttribute(_hSubDev, "nFrameWidth", offsetof(JPE_PROCFS_MMAP, sPortParam[i].nFrameWidth), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(_hSubDev, "nFrameHeight", offsetof(JPE_PROCFS_MMAP, sPortParam[i].nFrameHeight), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(_hSubDev, "eColorFormat", offsetof(JPE_PROCFS_MMAP, sPortParam[i].eColorFormat), MS_PROC_ATTR_INT);
        OMX_Procfs_CreateAttribute(_hSubDev, "nFrameCount", offsetof(JPE_PROCFS_MMAP, sPortParam[i].nFrameCount), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(_hSubDev, "eCompressionFormat", offsetof(JPE_PROCFS_MMAP, sPortParam[i].eCompressionFormat), MS_PROC_ATTR_INT);
    }
    _hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "priv");
    OMX_Procfs_CreateAttribute(_hSubDev, "bIspDebugMode", offsetof(JPE_PROCFS_MMAP, sEncParam.bIspDebugMode), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(_hSubDev, "nQFactor", offsetof(JPE_PROCFS_MMAP, sEncParam.nQFactor), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(_hSubDev, "eBypassStatus", offsetof(JPE_PROCFS_MMAP, sEncParam.eBypassStatus), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(_hSubDev, "nAlignWidth", offsetof(JPE_PROCFS_MMAP, sEncParam.nAlignWidth), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(_hSubDev, "nAlignHeight", offsetof(JPE_PROCFS_MMAP, sEncParam.nAlignHeight), MS_PROC_ATTR_INT);

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s\n", __func__);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_jpegenc_component_image_ProcfsUpdateAttr(omx_jpegenc_component_PrivateType *pCompPriv)
{
    OMX_S32 i;
    JPE_PROCFS_MMAP *pProcData = pCompPriv->pProcfsData;
    struct PORT_PARAM *pProcfsPortParam;
    omx_base_PortType *pPort;
    omx_base_image_PortType *pImageport;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (pCompPriv->pProcfsData == NULL)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Out %s, procfs not initialize\n", __func__);
        return OMX_ErrorBadParameter;
    }

    for (i = 0; i < PORT_NUM; i++)
    {
        pProcfsPortParam = &pProcData->sPortParam[i];
        pPort = pCompPriv->ports[i];
        pProcfsPortParam->nBufferCountActual = pPort->sPortParam.nBufferCountActual;
        pProcfsPortParam->nBufferSize = pPort->sPortParam.nBufferSize;
        strncpy(pProcfsPortParam->cMIMEType, pPort->sPortParam.format.image.cMIMEType, sizeof(pProcfsPortParam->cMIMEType));
        pProcfsPortParam->nFrameWidth = pPort->sPortParam.format.image.nFrameWidth;
        pProcfsPortParam->nFrameHeight = pPort->sPortParam.format.image.nFrameHeight;
        if (i == 0)
        {
            pProcfsPortParam->nFrameCount = pCompPriv->nInputFrameCount;
            pProcfsPortParam->nOffset = pPort->sPortParam.nBufferAddrOffset;
            pProcfsPortParam->nBufferAlignment = pPort->sPortParam.nBufferAddrOffset;
            pProcfsPortParam->nBufferAddrOffset = pPort->sPortParam.nBufferAddrOffset;
        }
        else
        {
            pProcfsPortParam->nFrameCount = pCompPriv->nOutputFrameCount;
        }
        pImageport = (omx_base_image_PortType *)pCompPriv->ports[i];
        pProcfsPortParam->eCompressionFormat.eImageCompressionFormat = pImageport->sImageParam.eCompressionFormat;
        pProcfsPortParam->eColorFormat = pImageport->sImageParam.eColorFormat;
    }

    pProcData->sEncParam.nQFactor = pCompPriv->nQFactor;
    pProcData->sEncParam.nAlignWidth = pCompPriv->nAlignWidth;
    pProcData->sEncParam.nAlignHeight = pCompPriv->nAlignHeight;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s\n", __func__);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_jpegenc_component_image_Constructor(OMX_COMPONENTTYPE *pOmxStandComp, OMX_STRING cComponentName)
{
    OMX_ERRORTYPE eError = OMX_ErrorNone;
    OMX_U32 i;
    omx_jpegenc_component_PrivateType *pCompPriv;
    omx_base_image_PortType *pInport;
    omx_base_image_PortType *pOutport;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for component %p\n", __func__, pOmxStandComp);
    DEBUG(DEFAULT_MESSAGES | IJPE_MESSAGES, "%s\n", OMX_IJPE_version);

    if (g_ComponentInstance >= MAX_COMPONENT_INSTANCE)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s, Too many components are created\n", __func__);
        return OMX_ErrorInsufficientResources;
    }

    if (pOmxStandComp->pComponentPrivate == NULL)
    {
        pOmxStandComp->pComponentPrivate = calloc(1, sizeof(omx_jpegenc_component_PrivateType));
        if (pOmxStandComp->pComponentPrivate == NULL)
        {
            return OMX_ErrorInsufficientResources;
        }
        DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d _OMX_Calloc: %p, size=%u\n", __func__, __LINE__, pOmxStandComp->pComponentPrivate, sizeof(omx_jpegenc_component_PrivateType));
    }
    else
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s, component private %p Already Allocated\n", __func__, pOmxStandComp->pComponentPrivate);
    }

    pCompPriv = pOmxStandComp->pComponentPrivate;
    pCompPriv->ports = NULL;
    pCompPriv->nCompId = g_ComponentInstance;

    eError = omx_jpegenc_component_Constructor(pOmxStandComp, cComponentName);
    if (eError != OMX_ErrorNone)
    {
        return eError; /* it has freed everything */
    }
    g_ComponentInstance++; /* the destructor lowers it, after a failure too */
    DEBUG(IJPE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s constructor of JPEG encoder component is called\n", __func__);

    memcpy(pCompPriv->pbyQTable[0], g_ImageQTableLuma, sizeof(g_ImageQTableLuma));
    memcpy(pCompPriv->pbyQTable[1], g_ImageQTableChroma, sizeof(g_ImageQTableChroma));
    pCompPriv->nQFactor = DEFAULT_QFACTOR;
    pCompPriv->nCodingType = OMX_IMAGE_CodingJPEG;
    pCompPriv->sPortTypesParam[OMX_PortDomainImage].nStartPortNumber = 0;
    pCompPriv->sPortTypesParam[OMX_PortDomainImage].nPorts = PORT_NUM;

    pCompPriv->ports = calloc(pCompPriv->sPortTypesParam[OMX_PortDomainImage].nPorts, sizeof(omx_base_PortType *));
    if (pCompPriv->ports == NULL)
    {
        eError = OMX_ErrorInsufficientResources;
        goto EXIT_FAIL;
    }
    DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d _OMX_Calloc: %p, size=%u\n", __func__, __LINE__, pCompPriv->ports, sizeof(omx_base_PortType *));
    for (i = 0; i < pCompPriv->sPortTypesParam[OMX_PortDomainImage].nPorts; i++)
    {
        pCompPriv->ports[i] = calloc(1, sizeof(omx_base_image_PortType));
        if (pCompPriv->ports[i] == NULL)
        {
            eError = OMX_ErrorInsufficientResources;
            goto EXIT_FAIL;
        }
        DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d _OMX_Calloc: %p, size=%u\n", __func__, __LINE__, pCompPriv->ports[i], sizeof(omx_base_image_PortType));
    }

    eError = jpegenc_image_port_Constructor(pOmxStandComp, &pCompPriv->ports[OMX_BASE_FILTER_INPUTPORT_INDEX], OMX_BASE_FILTER_INPUTPORT_INDEX, OMX_TRUE);
    if (eError != OMX_ErrorNone)
    {
        goto EXIT_FAIL;
    }
    eError = jpegenc_image_port_Constructor(pOmxStandComp, &pCompPriv->ports[OMX_BASE_FILTER_OUTPUTPORT_INDEX], OMX_BASE_FILTER_OUTPUTPORT_INDEX, OMX_FALSE);
    if (eError != OMX_ErrorNone)
    {
        goto EXIT_FAIL;
    }
    DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "In %s, Component %p create port %p, %p as input & output port\n", __func__, pOmxStandComp, pCompPriv->ports[0], pCompPriv->ports[1]);

    pInport = (omx_base_image_PortType *)pCompPriv->ports[OMX_BASE_FILTER_INPUTPORT_INDEX];
    pInport->sPortParam.nBufferSize = RAW_BUFFER_SIZE;
    strcpy(pInport->sPortParam.format.image.cMIMEType, "image/yuv");
    pInport->sPortParam.format.image.nFrameWidth = DEFAULT_WIDTH;
    pInport->sPortParam.format.image.nFrameHeight = DEFAULT_HEIGHT;
    pInport->sPortParam.format.image.eCompressionFormat = OMX_IMAGE_CodingUnused;
    pInport->sPortParam.format.image.eColorFormat = OMX_COLOR_FormatYCbYCr;
    pInport->sImageParam.eCompressionFormat = OMX_IMAGE_CodingUnused;
    pInport->sImageParam.eColorFormat = OMX_COLOR_FormatYCbYCr;
    pInport->sPortParam.nBufferCountActual = 1;
    pInport->sPortParam.nBufferCountMin = 1;

    pOutport = (omx_base_image_PortType *)pCompPriv->ports[OMX_BASE_FILTER_OUTPUTPORT_INDEX];
    pOutport->sPortParam.nBufferSize = omx_jpegenc_component_EstimateJpegSize(RAW_BUFFER_SIZE, 100, DEFAULT_QFACTOR);
    strcpy(pOutport->sPortParam.format.image.cMIMEType, "image/jpeg");
    pOutport->sPortParam.format.image.nFrameWidth = DEFAULT_WIDTH;
    pOutport->sPortParam.format.image.nFrameHeight = DEFAULT_HEIGHT;
    pOutport->sPortParam.format.image.eCompressionFormat = OMX_IMAGE_CodingJPEG;
    pOutport->sPortParam.format.image.eColorFormat = OMX_COLOR_FormatUnused;
    pOutport->sImageParam.eCompressionFormat = OMX_IMAGE_CodingJPEG;
    pOutport->sImageParam.eColorFormat = OMX_COLOR_FormatUnused;
    pOutport->sPortParam.nBufferCountActual = 1;
    pOutport->sPortParam.nBufferCountMin = 1;

    pCompPriv->destructor = omx_jpegenc_component_image_Destructor;
    pOmxStandComp->SetParameter = omx_jpegenc_component_image_SetParameter;
    pOmxStandComp->GetParameter = omx_jpegenc_component_image_GetParameter;
    pOmxStandComp->ComponentRoleEnum = omx_jpegenc_component_image_ComponentRoleEnum;

    pCompPriv->pProcfsData = OMX_Procfs_Init(pOmxStandComp, sizeof(JPE_PROCFS_MMAP), omx_jpegenc_component_image_ProcfsCreateAttr);

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s for component %p\n", __func__, pOmxStandComp);
    return OMX_ErrorNone;

EXIT_FAIL:
    omx_jpegenc_component_image_Destructor(pOmxStandComp);
    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s for component %p, eError(%d)\n", __func__, pOmxStandComp, eError);
    return eError;
}

OMX_ERRORTYPE omx_jpegenc_component_image_Destructor(OMX_COMPONENTTYPE *pOmxStandComp)
{
    OMX_U32 i;
    omx_jpegenc_component_PrivateType *pCompPriv = pOmxStandComp->pComponentPrivate;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for component %p\n", __func__, pOmxStandComp);

    if (pCompPriv->ports)
    {
        for (i = 0; i < pCompPriv->sPortTypesParam[OMX_PortDomainImage].nPorts; i++)
        {
            if (pCompPriv->ports[i] && pCompPriv->ports[i]->PortDestructor)
            {
                pCompPriv->ports[i]->PortDestructor(pCompPriv->ports[i]);
            }
            else
            {
                free(pCompPriv->ports[i]);
            }
        }
        free(pCompPriv->ports);
        DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d free: %p\n", __func__, __LINE__, pCompPriv->ports);
        pCompPriv->ports = NULL;
    }

    OMX_Procfs_Deinit(pOmxStandComp, pCompPriv->pProcfsData);
    omx_jpegenc_component_Destructor(pOmxStandComp);
    g_ComponentInstance--;

    if (pOmxStandComp->pComponentPrivate)
    {
        free(pOmxStandComp->pComponentPrivate);
        DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d free: %p\n", __func__, __LINE__, pOmxStandComp->pComponentPrivate);
        pOmxStandComp->pComponentPrivate = NULL;
    }

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s for component %p\n", __func__, pOmxStandComp);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_jpegenc_component_image_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    OMX_ERRORTYPE err = OMX_ErrorNone;
    OMX_U32 portIndex;
    OMX_COMPONENTTYPE *pOmxStandComp = hComponent;
    omx_jpegenc_component_PrivateType *pPrivateComp = pOmxStandComp->pComponentPrivate;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for component %p setting parameter 0x%X\n", __func__, hComponent, nParamIndex);

    if (ComponentParameterStructure == NULL)
    {
        err = OMX_ErrorBadParameter;
        goto EXIT;
    }

    switch (nParamIndex)
    {
    case OMX_IndexParamImagePortFormat:
    {
        OMX_IMAGE_PARAM_PORTFORMATTYPE *pPortFormat = ComponentParameterStructure;
        omx_base_image_PortType *port;

        portIndex = pPortFormat->nPortIndex;
        err = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pPortFormat, sizeof(OMX_IMAGE_PARAM_PORTFORMATTYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            break;
        }
        if (portIndex == 0)
        {
            if (pPortFormat->eCompressionFormat != OMX_IMAGE_CodingUnused || !pPrivateComp->pEncoder->pfIsSupportedFormat(pPortFormat->eColorFormat))
            {
                DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s inpot does not supportPEG=%d\n", __func__, pPortFormat->eColorFormat);
                err = OMX_ErrorUnsupportedSetting;
                break;
            }
        }
        else if (portIndex == 1)
        {
            if (pPortFormat->eCompressionFormat != OMX_IMAGE_CodingJPEG)
            {
                DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s outport only support OMX_IMAGE_CodingJPEG\n", __func__);
                err = OMX_ErrorUnsupportedSetting;
                break;
            }
        }
        else
        {
            err = OMX_ErrorUnsupportedSetting;
            break;
        }
        port = (omx_base_image_PortType *)pPrivateComp->ports[portIndex];
        memcpy(&port->sImageParam, pPortFormat, sizeof(OMX_IMAGE_PARAM_PORTFORMATTYPE));
        port->sPortParam.format.image.eCompressionFormat = pPortFormat->eCompressionFormat;
        port->sPortParam.format.image.eColorFormat = pPortFormat->eColorFormat;
        break;
    }
    case OMX_IndexParamStandardComponentRole:
    {
        OMX_PARAM_COMPONENTROLETYPE *pComponentRole = ComponentParameterStructure;

        if (pPrivateComp->state != OMX_StateLoaded && pPrivateComp->state != OMX_StateWaitForResources)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s Incorrect State=%x lineno=%d\n", __func__, pPrivateComp->state, __LINE__);
            err = OMX_ErrorIncorrectStateOperation;
            break;
        }
        err = checkHeader(pComponentRole, sizeof(OMX_PARAM_COMPONENTROLETYPE));
        if (err != OMX_ErrorNone)
        {
            break;
        }
        if (!strcmp((char *)pComponentRole->cRole, COMPONENT_ROLE))
        {
            pPrivateComp->nCodingType = OMX_IMAGE_CodingJPEG;
        }
        else
        {
            err = OMX_ErrorBadParameter;
        }
        break;
    }
    case OMX_IndexParamPortDefinition:
    {
        OMX_PARAM_PORTDEFINITIONTYPE *pPortDefine = ComponentParameterStructure;
        omx_base_image_PortType *pInport = (omx_base_image_PortType *)pPrivateComp->ports[0];
        omx_base_image_PortType *pOutport = (omx_base_image_PortType *)pPrivateComp->ports[1];
        OMX_U32 nAlign, nPadding;

        if (pPortDefine->eDomain != OMX_PortDomainImage)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s eDomain %d is assigned but only OMX_PortDomainImage is supported\n", __func__, pPortDefine->eDomain);
            err = OMX_ErrorPortsNotCompatible;
            break;
        }
        if (pPortDefine->nPortIndex == 1)
        {
            if (pPortDefine->format.image.eCompressionFormat != OMX_IMAGE_CodingJPEG)
            {
                DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s output port only support OMX_IMAGE_CodingJPEG\n", __func__);
                err = OMX_ErrorUnsupportedSetting;
                break;
            }
            err = omx_base_component_SetParameter(hComponent, OMX_IndexParamPortDefinition, ComponentParameterStructure);
            if (err != OMX_ErrorNone)
            {
                DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s omx_base_component_SetParameter() return failed, 0x%X\n", __func__, err);
                break;
            }
            pOutport->sImageParam.eCompressionFormat = pOutport->sPortParam.format.image.eCompressionFormat;
            pOutport->sImageParam.eColorFormat = pOutport->sPortParam.format.image.eColorFormat;
            pOutport->sPortParam.nBufferSize = pPortDefine->nBufferSize;
            DEBUG(IJPE_MESSAGES | DEB_LEV_FULL_SEQ, "%s jpeg output port buffer size=%lu\n", __func__, pPortDefine->nBufferSize);
        }
        else if (pPortDefine->nPortIndex == 0)
        {
            if (!pPrivateComp->pEncoder->pfIsSupportedFormat(pPortDefine->format.image.eColorFormat))
            {
                DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s color format %d is not supported\n", __func__, pPortDefine->format.image.eColorFormat);
                err = OMX_ErrorUnsupportedSetting;
                break;
            }
            err = omx_base_component_SetParameter(hComponent, OMX_IndexParamPortDefinition, ComponentParameterStructure);
            if (err != OMX_ErrorNone)
            {
                DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s omx_base_component_SetParameter() return failed, 0x%X\n", __func__, err);
                break;
            }
            pInport->sImageParam.eCompressionFormat = pInport->sPortParam.format.image.eCompressionFormat;
            pInport->sImageParam.eColorFormat = pInport->sPortParam.format.image.eColorFormat;
            pInport->sPortParam.nBufferAlignment = pPortDefine->nBufferAlignment;
            pInport->sPortParam.nBufferAddrOffset = pPortDefine->nBufferAddrOffset;
            pPrivateComp->sNewSeq.nWidth = pInport->sPortParam.format.image.nFrameWidth;
            pPrivateComp->sNewSeq.nHeight = pInport->sPortParam.format.image.nFrameHeight;
            nAlign = IS_SEMI_PLANAR(pInport->sImageParam.eColorFormat) ? 16 : 8;
            pPrivateComp->nAlignWidth = pInport->sPortParam.format.image.nFrameWidth;
            pPrivateComp->nAlignHeight = pInport->sPortParam.format.image.nFrameHeight;
            pPrivateComp->nAlignWidth += ALIGN_UP(pInport->sPortParam.format.image.nFrameWidth, nAlign);
            pPrivateComp->nAlignHeight += ALIGN_UP(pInport->sPortParam.format.image.nFrameHeight, nAlign);
            DEBUG(IJPE_MESSAGES | DEB_LEV_FULL_SEQ, "In %s, align resolution %ldx%ld\n", __func__, pPrivateComp->nAlignWidth, pPrivateComp->nAlignHeight);

            pInport->sPortParam.nBufferSize = pPrivateComp->pEncoder->pCalculateRawSize(pInport->sPortParam.format.image.eColorFormat,
                pInport->sPortParam.format.image.nFrameWidth, pInport->sPortParam.format.image.nFrameHeight) + pPortDefine->nBufferAddrOffset;
            nPadding = pPrivateComp->nAlignWidth * pPrivateComp->nAlignHeight -
                       pInport->sPortParam.format.image.nFrameWidth * pInport->sPortParam.format.image.nFrameHeight;
            if (IS_SEMI_PLANAR(pInport->sImageParam.eColorFormat))
            {
                /* the start of the chroma plane moves too */
                pInport->sPortParam.nBufferSize += (nPadding > pPortDefine->nBufferAddrOffset / 2 ? nPadding : pPortDefine->nBufferAddrOffset / 2) + nPadding / 2;
            }
            else
            {
                pInport->sPortParam.nBufferSize += nPadding * 2;
            }
            if (pInport->sPortParam.nBufferSize > pPortDefine->nBufferSize)
            {
                DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s, buffer too small(%ld) resize to %ld\n", __func__, pPortDefine->nBufferSize, pInport->sPortParam.nBufferSize);
                pPortDefine->nBufferSize = pInport->sPortParam.nBufferSize;
            }
            else
            {
                pInport->sPortParam.nBufferSize = pPortDefine->nBufferSize;
                if (pInport->sPortParam.format.image.nFrameWidth == 1088 && pInport->sPortParam.format.image.nFrameHeight == 1920)
                {
                    pInport->sPortParam.nBufferSize += 1920 * 16;
                }
            }
        }
        else
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s Bad port index %ld\n", __func__, pPortDefine->nPortIndex);
            err = OMX_ErrorBadPortIndex;
        }
        break;
    }
    case OMX_IndexParamQuantizationTable:
    {
        OMX_IMAGE_PARAM_QUANTIZATIONTABLETYPE *pQTableParam = ComponentParameterStructure;

        portIndex = pQTableParam->nPortIndex;
        err = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pQTableParam, sizeof(OMX_IMAGE_PARAM_QUANTIZATIONTABLETYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            break;
        }
        if (portIndex != 1)
        {
            err = OMX_ErrorBadPortIndex;
            break;
        }
        if (pQTableParam->eQuantizationTable > OMX_IMAGE_QuantizationTableChroma)
        {
            err = OMX_ErrorBadParameter;
            break;
        }
        memcpy(pPrivateComp->pbyQTable[pQTableParam->eQuantizationTable], pQTableParam->nQuantizationMatrix, sizeof(pQTableParam->nQuantizationMatrix));
        break;
    }
    case OMX_IndexParamQFactor:
    {
        OMX_IMAGE_PARAM_QFACTORTYPE *pQFactParam = ComponentParameterStructure;

        portIndex = pQFactParam->nPortIndex;
        err = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pQFactParam, sizeof(OMX_IMAGE_PARAM_QFACTORTYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            break;
        }
        if (portIndex != 1)
        {
            err = OMX_ErrorBadPortIndex;
            break;
        }
        pPrivateComp->nQFactor = pQFactParam->nQFactor;
        break;
    }
    case OMX_IndexParamQuality:
    {
        OMX_IMAGE_PARAM_QUALITYTYPE *pQualityParam = ComponentParameterStructure;

        portIndex = pQualityParam->nPortIndex;
        err = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pQualityParam, sizeof(OMX_IMAGE_PARAM_QUALITYTYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            break;
        }
        if (portIndex != 1)
        {
            err = OMX_ErrorBadPortIndex;
            break;
        }
        if (pQualityParam->nQuality < 1 || pQualityParam->nQuality > 100)
        {
            err = OMX_ErrorBadParameter;
            break;
        }
        pPrivateComp->nQFactor = omx_jpegenc_component_utility_Quality2Scaling(pQualityParam->nQuality);
        break;
    }
    default:
        err = omx_base_component_SetParameter(hComponent, nParamIndex, ComponentParameterStructure);
        break;
    }

    if (err == OMX_ErrorNone)
    {
        omx_jpegenc_component_image_ProcfsUpdateAttr(pPrivateComp);
    }

EXIT:
    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for component %p with return 0x%X\n", __func__, hComponent, err);
    return err;
}

OMX_ERRORTYPE omx_jpegenc_component_image_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    omx_base_image_PortType *port;
    OMX_ERRORTYPE err = OMX_ErrorNone;
    OMX_COMPONENTTYPE *pOmxStandComp = hComponent;
    omx_jpegenc_component_PrivateType *pPrivateComp = pOmxStandComp->pComponentPrivate;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for component %p getting parametr 0x%X\n", __func__, hComponent, nParamIndex);

    if (ComponentParameterStructure == NULL)
    {
        err = OMX_ErrorBadParameter;
        goto EXIT;
    }

    switch (nParamIndex)
    {
    case OMX_IndexParamImageInit:
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_PORT_PARAM_TYPE));
        if (err == OMX_ErrorNone)
        {
            memcpy(ComponentParameterStructure, &pPrivateComp->sPortTypesParam[OMX_PortDomainImage], sizeof(OMX_PORT_PARAM_TYPE));
        }
        break;
    case OMX_IndexParamImagePortFormat:
    {
        OMX_IMAGE_PARAM_PORTFORMATTYPE *pPortFormat = ComponentParameterStructure;

        err = checkHeader(pPortFormat, sizeof(OMX_IMAGE_PARAM_PORTFORMATTYPE));
        if (err != OMX_ErrorNone)
        {
            break;
        }
        if (pPortFormat->nPortIndex > 1)
        {
            err = OMX_ErrorBadPortIndex;
            break;
        }
        port = (omx_base_image_PortType *)pPrivateComp->ports[pPortFormat->nPortIndex];
        memcpy(pPortFormat, &port->sImageParam, sizeof(OMX_IMAGE_PARAM_PORTFORMATTYPE));
        break;
    }
    case OMX_IndexParamStandardComponentRole:
    {
        OMX_PARAM_COMPONENTROLETYPE *pComponentRole = ComponentParameterStructure;

        err = checkHeader(pComponentRole, sizeof(OMX_PARAM_COMPONENTROLETYPE));
        if (err != OMX_ErrorNone)
        {
            break;
        }
        if (pPrivateComp->nCodingType == OMX_IMAGE_CodingJPEG)
        {
            strcpy((char *)pComponentRole->cRole, COMPONENT_ROLE);
        }
        else
        {
            pComponentRole->cRole[0] = '\0';
        }
        break;
    }
    case OMX_IndexParamQuantizationTable:
    {
        OMX_IMAGE_PARAM_QUANTIZATIONTABLETYPE *pQTableParam = ComponentParameterStructure;

        err = checkHeader(pQTableParam, sizeof(OMX_IMAGE_PARAM_QUANTIZATIONTABLETYPE));
        if (err != OMX_ErrorNone)
        {
            break;
        }
        if (pQTableParam->nPortIndex != 1)
        {
            err = OMX_ErrorBadPortIndex;
            break;
        }
        if (pQTableParam->eQuantizationTable > OMX_IMAGE_QuantizationTableChroma)
        {
            err = OMX_ErrorBadParameter;
            break;
        }
        memcpy(pQTableParam->nQuantizationMatrix, pPrivateComp->pbyQTable[pQTableParam->eQuantizationTable], sizeof(pQTableParam->nQuantizationMatrix));
        break;
    }
    case OMX_IndexParamQFactor:
    {
        OMX_IMAGE_PARAM_QFACTORTYPE *pQFactParam = ComponentParameterStructure;

        err = checkHeader(pQFactParam, sizeof(OMX_IMAGE_PARAM_QFACTORTYPE));
        if (err != OMX_ErrorNone)
        {
            break;
        }
        if (pQFactParam->nPortIndex != 1)
        {
            err = OMX_ErrorBadPortIndex;
            break;
        }
        pQFactParam->nQFactor = pPrivateComp->nQFactor;
        break;
    }
    case OMX_IndexParamQuality:
    {
        OMX_IMAGE_PARAM_QUALITYTYPE *pQualityParam = ComponentParameterStructure;

        err = checkHeader(pQualityParam, sizeof(OMX_IMAGE_PARAM_QUALITYTYPE));
        if (err != OMX_ErrorNone)
        {
            break;
        }
        if (pQualityParam->nPortIndex != 1)
        {
            err = OMX_ErrorBadPortIndex;
            break;
        }
        pQualityParam->nQuality = omx_jpegenc_component_utility_Scaling2Quality(pPrivateComp->nQFactor);
        break;
    }
    default:
        err = omx_base_component_GetParameter(hComponent, nParamIndex, ComponentParameterStructure);
        break;
    }

EXIT:
    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s nParamIndex = %d, err = 0x%X\n", __func__, nParamIndex, err);
    return err;
}

OMX_ERRORTYPE omx_jpegenc_component_image_ComponentRoleEnum(OMX_HANDLETYPE hComponent, OMX_U8 *cRole, OMX_U32 nIndex)
{
    if (nIndex == 0)
    {
        strcpy((char *)cRole, COMPONENT_ROLE);
    }
    else
    {
        return OMX_ErrorUnsupportedIndex;
    }
    return OMX_ErrorNone;
}
