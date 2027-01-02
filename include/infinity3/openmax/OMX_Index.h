/*
 * Copyright (c) 2008 The Khronos Group Inc.
 *
 * Permission is hereby granted, free of charge, to any person obtaining
 * a copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject
 * to the following conditions:
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 * OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 * IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
 * CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 */

/** @file OMX_Index.h - OpenMax IL version 1.1.2
 *  The OMX_Index header file contains the definitions for both applications
 *  and components .
 */


#ifndef OMX_Index_h
#define OMX_Index_h

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


/* Each OMX header must include all required header files to allow the
 *  header to compile without errors.  The includes below are required
 *  for this header file to compile successfully
 */
#include <OMX_Types.h>


/** The OMX_INDEXTYPE enumeration is used to select a structure when either
 *  getting or setting parameters and/or configuration data.  Each entry in
 *  this enumeration maps to an OMX specified structure.  When the
 *  OMX_GetParameter, OMX_SetParameter, OMX_GetConfig or OMX_SetConfig methods
 *  are used, the second parameter will always be an entry from this enumeration
 *  and the third entry will be the structure shown in the comments for the entry.
 *  For example, if the application is initializing a cropping function, the
 *  OMX_SetConfig command would have OMX_IndexConfigCommonInputCrop as the second parameter
 *  and would send a pointer to an initialized OMX_RECTTYPE structure as the
 *  third parameter.
 *
 *  The enumeration entries named with the OMX_Config prefix are sent using
 *  the OMX_SetConfig command and the enumeration entries named with the
 *  OMX_PARAM_ prefix are sent using the OMX_SetParameter command.
 */
typedef enum OMX_INDEXTYPE {

    OMX_IndexComponentStartUnused = 0x01000000,
    OMX_IndexParamPriorityMgmt,             /**< reference: OMX_PRIORITYMGMTTYPE */
    OMX_IndexParamAudioInit,                /**< reference: OMX_PORT_PARAM_TYPE */
    OMX_IndexParamImageInit,                /**< reference: OMX_PORT_PARAM_TYPE */
    OMX_IndexParamVideoInit,                /**< reference: OMX_PORT_PARAM_TYPE */
    OMX_IndexParamOtherInit,                /**< reference: OMX_PORT_PARAM_TYPE */
    OMX_IndexParamNumAvailableStreams,      /**< reference: OMX_PARAM_U32TYPE */
    OMX_IndexParamActiveStream,             /**< reference: OMX_PARAM_U32TYPE */
    OMX_IndexParamSuspensionPolicy,         /**< reference: OMX_PARAM_SUSPENSIONPOLICYTYPE */
    OMX_IndexParamComponentSuspended,       /**< reference: OMX_PARAM_SUSPENSIONTYPE */
    OMX_IndexConfigCapturing,               /**< reference: OMX_CONFIG_BOOLEANTYPE */
    OMX_IndexConfigCaptureMode,             /**< reference: OMX_CONFIG_CAPTUREMODETYPE */
    OMX_IndexAutoPauseAfterCapture,         /**< reference: OMX_CONFIG_BOOLEANTYPE */
    OMX_IndexParamContentURI,               /**< reference: OMX_PARAM_CONTENTURITYPE */
    OMX_IndexParamCustomContentPipe,        /**< reference: OMX_PARAM_CONTENTPIPETYPE */
    OMX_IndexParamDisableResourceConcealment, /**< reference: OMX_RESOURCECONCEALMENTTYPE */
    OMX_IndexConfigMetadataItemCount,       /**< reference: OMX_CONFIG_METADATAITEMCOUNTTYPE */
    OMX_IndexConfigContainerNodeCount,      /**< reference: OMX_CONFIG_CONTAINERNODECOUNTTYPE */
    OMX_IndexConfigMetadataItem,            /**< reference: OMX_CONFIG_METADATAITEMTYPE */
    OMX_IndexConfigCounterNodeID,           /**< reference: OMX_CONFIG_CONTAINERNODEIDTYPE */
    OMX_IndexParamMetadataFilterType,       /**< reference: OMX_PARAM_METADATAFILTERTYPE */
    OMX_IndexParamMetadataKeyFilter,        /**< reference: OMX_PARAM_METADATAFILTERTYPE */
    OMX_IndexConfigPriorityMgmt,            /**< reference: OMX_PRIORITYMGMTTYPE */
    OMX_IndexParamStandardComponentRole,    /**< reference: OMX_PARAM_COMPONENTROLETYPE */

    OMX_IndexPortStartUnused = 0x02000000,
    OMX_IndexParamPortDefinition,           /**< reference: OMX_PARAM_PORTDEFINITIONTYPE */
    OMX_IndexParamCompBufferSupplier,       /**< reference: OMX_PARAM_BUFFERSUPPLIERTYPE */
    OMX_IndexReservedStartUnused = 0x03000000,

    /* Audio parameters and configurations */
    OMX_IndexAudioStartUnused = 0x04000000,
    OMX_IndexParamAudioPortFormat,          /**< reference: OMX_AUDIO_PARAM_PORTFORMATTYPE */
    OMX_IndexParamAudioPcm,                 /**< reference: OMX_AUDIO_PARAM_PCMMODETYPE */
    OMX_IndexParamAudioAac,                 /**< reference: OMX_AUDIO_PARAM_AACPROFILETYPE */
    OMX_IndexParamAudioRa,                  /**< reference: OMX_AUDIO_PARAM_RATYPE */
    OMX_IndexParamAudioMp3,                 /**< reference: OMX_AUDIO_PARAM_MP3TYPE */
    OMX_IndexParamAudioAdpcm,               /**< reference: OMX_AUDIO_PARAM_ADPCMTYPE */
    OMX_IndexParamAudioG723,                /**< reference: OMX_AUDIO_PARAM_G723TYPE */
    OMX_IndexParamAudioG729,                /**< reference: OMX_AUDIO_PARAM_G729TYPE */
    OMX_IndexParamAudioAmr,                 /**< reference: OMX_AUDIO_PARAM_AMRTYPE */
    OMX_IndexParamAudioWma,                 /**< reference: OMX_AUDIO_PARAM_WMATYPE */
    OMX_IndexParamAudioSbc,                 /**< reference: OMX_AUDIO_PARAM_SBCTYPE */
    OMX_IndexParamAudioMidi,                /**< reference: OMX_AUDIO_PARAM_MIDITYPE */
    OMX_IndexParamAudioGsm_FR,              /**< reference: OMX_AUDIO_PARAM_GSMFRTYPE */
    OMX_IndexParamAudioMidiLoadUserSound,   /**< reference: OMX_AUDIO_PARAM_MIDILOADUSERSOUNDTYPE */
    OMX_IndexParamAudioG726,                /**< reference: OMX_AUDIO_PARAM_G726TYPE */
    OMX_IndexParamAudioGsm_EFR,             /**< reference: OMX_AUDIO_PARAM_GSMEFRTYPE */
    OMX_IndexParamAudioGsm_HR,              /**< reference: OMX_AUDIO_PARAM_GSMHRTYPE */
    OMX_IndexParamAudioPdc_FR,              /**< reference: OMX_AUDIO_PARAM_PDCFRTYPE */
    OMX_IndexParamAudioPdc_EFR,             /**< reference: OMX_AUDIO_PARAM_PDCEFRTYPE */
    OMX_IndexParamAudioPdc_HR,              /**< reference: OMX_AUDIO_PARAM_PDCHRTYPE */
    OMX_IndexParamAudioTdma_FR,             /**< reference: OMX_AUDIO_PARAM_TDMAFRTYPE */
    OMX_IndexParamAudioTdma_EFR,            /**< reference: OMX_AUDIO_PARAM_TDMAEFRTYPE */
    OMX_IndexParamAudioQcelp8,              /**< reference: OMX_AUDIO_PARAM_QCELP8TYPE */
    OMX_IndexParamAudioQcelp13,             /**< reference: OMX_AUDIO_PARAM_QCELP13TYPE */
    OMX_IndexParamAudioEvrc,                /**< reference: OMX_AUDIO_PARAM_EVRCTYPE */
    OMX_IndexParamAudioSmv,                 /**< reference: OMX_AUDIO_PARAM_SMVTYPE */
    OMX_IndexParamAudioVorbis,              /**< reference: OMX_AUDIO_PARAM_VORBISTYPE */

    OMX_IndexConfigAudioMidiImmediateEvent, /**< reference: OMX_AUDIO_CONFIG_MIDIIMMEDIATEEVENTTYPE */
    OMX_IndexConfigAudioMidiControl,        /**< reference: OMX_AUDIO_CONFIG_MIDICONTROLTYPE */
    OMX_IndexConfigAudioMidiSoundBankProgram, /**< reference: OMX_AUDIO_CONFIG_MIDISOUNDBANKPROGRAMTYPE */
    OMX_IndexConfigAudioMidiStatus,         /**< reference: OMX_AUDIO_CONFIG_MIDISTATUSTYPE */
    OMX_IndexConfigAudioMidiMetaEvent,      /**< reference: OMX_AUDIO_CONFIG_MIDIMETAEVENTTYPE */
    OMX_IndexConfigAudioMidiMetaEventData,  /**< reference: OMX_AUDIO_CONFIG_MIDIMETAEVENTDATATYPE */
    OMX_IndexConfigAudioVolume,             /**< reference: OMX_AUDIO_CONFIG_VOLUMETYPE */
    OMX_IndexConfigAudioBalance,            /**< reference: OMX_AUDIO_CONFIG_BALANCETYPE */
    OMX_IndexConfigAudioChannelMute,        /**< reference: OMX_AUDIO_CONFIG_CHANNELMUTETYPE */
    OMX_IndexConfigAudioMute,               /**< reference: OMX_AUDIO_CONFIG_MUTETYPE */
    OMX_IndexConfigAudioLoudness,           /**< reference: OMX_AUDIO_CONFIG_LOUDNESSTYPE */
    OMX_IndexConfigAudioEchoCancelation,    /**< reference: OMX_AUDIO_CONFIG_ECHOCANCELATIONTYPE */
    OMX_IndexConfigAudioNoiseReduction,     /**< reference: OMX_AUDIO_CONFIG_NOISEREDUCTIONTYPE */
    OMX_IndexConfigAudioBass,               /**< reference: OMX_AUDIO_CONFIG_BASSTYPE */
    OMX_IndexConfigAudioTreble,             /**< reference: OMX_AUDIO_CONFIG_TREBLETYPE */
    OMX_IndexConfigAudioStereoWidening,     /**< reference: OMX_AUDIO_CONFIG_STEREOWIDENINGTYPE */
    OMX_IndexConfigAudioChorus,             /**< reference: OMX_AUDIO_CONFIG_CHORUSTYPE */
    OMX_IndexConfigAudioEqualizer,          /**< reference: OMX_AUDIO_CONFIG_EQUALIZERTYPE */
    OMX_IndexConfigAudioReverberation,      /**< reference: OMX_AUDIO_CONFIG_REVERBERATIONTYPE */
    OMX_IndexConfigAudioChannelVolume,      /**< reference: OMX_AUDIO_CONFIG_CHANNELVOLUMETYPE */

    /* Image specific parameters and configurations */
    OMX_IndexImageStartUnused = 0x05000000,
    OMX_IndexParamImagePortFormat,          /**< reference: OMX_IMAGE_PARAM_PORTFORMATTYPE */
    OMX_IndexParamFlashControl,             /**< reference: OMX_IMAGE_PARAM_FLASHCONTROLTYPE */
    OMX_IndexConfigFocusControl,            /**< reference: OMX_IMAGE_CONFIG_FOCUSCONTROLTYPE */
    OMX_IndexParamQFactor,                  /**< reference: OMX_IMAGE_PARAM_QFACTORTYPE */
    OMX_IndexParamQuantizationTable,        /**< reference: OMX_IMAGE_PARAM_QUANTIZATIONTABLETYPE */
    OMX_IndexParamQuality,                  /**< reference: OMX_IMAGE_PARAM_QUALITYTYPE */
    OMX_IndexParamHuffmanTable,             /**< reference: OMX_IMAGE_PARAM_HUFFMANTTABLETYPE */
    OMX_IndexConfigFlashControl,            /**< reference: OMX_IMAGE_PARAM_FLASHCONTROLTYPE */

    /* Video specific parameters and configurations */
    OMX_IndexVideoStartUnused = 0x06000000,
    OMX_IndexParamVideoPortFormat,          /**< reference: OMX_VIDEO_PARAM_PORTFORMATTYPE */
    OMX_IndexParamVideoQuantization,        /**< reference: OMX_VIDEO_PARAM_QUANTIZATIONTYPE */
    OMX_IndexParamVideoFastUpdate,          /**< reference: OMX_VIDEO_PARAM_VIDEOFASTUPDATETYPE */
    OMX_IndexParamVideoBitrate,             /**< reference: OMX_VIDEO_PARAM_BITRATETYPE */
    OMX_IndexParamVideoMotionVector,        /**< reference: OMX_VIDEO_PARAM_MOTIONVECTORTYPE */
    OMX_IndexParamVideoIntraRefresh,        /**< reference: OMX_VIDEO_PARAM_INTRAREFRESHTYPE */
    OMX_IndexParamVideoErrorCorrection,     /**< reference: OMX_VIDEO_PARAM_ERRORCORRECTIONTYPE */
    OMX_IndexParamVideoVBSMC,               /**< reference: OMX_VIDEO_PARAM_VBSMCTYPE */
    OMX_IndexParamVideoMpeg2,               /**< reference: OMX_VIDEO_PARAM_MPEG2TYPE */
    OMX_IndexParamVideoMpeg4,               /**< reference: OMX_VIDEO_PARAM_MPEG4TYPE */
    OMX_IndexParamVideoWmv,                 /**< reference: OMX_VIDEO_PARAM_WMVTYPE */
    OMX_IndexParamVideoRv,                  /**< reference: OMX_VIDEO_PARAM_RVTYPE */
    OMX_IndexParamVideoAvc,                 /**< reference: OMX_VIDEO_PARAM_AVCTYPE */
    OMX_IndexParamVideoH263,                /**< reference: OMX_VIDEO_PARAM_H263TYPE */
    OMX_IndexParamVideoProfileLevelQuerySupported, /**< reference: OMX_VIDEO_PARAM_PROFILELEVELTYPE */
    OMX_IndexParamVideoProfileLevelCurrent, /**< reference: OMX_VIDEO_PARAM_PROFILELEVELTYPE */
    OMX_IndexConfigVideoBitrate,            /**< reference: OMX_VIDEO_CONFIG_BITRATETYPE */
    OMX_IndexConfigVideoFramerate,          /**< reference: OMX_CONFIG_FRAMERATETYPE */
    OMX_IndexConfigVideoIntraVOPRefresh,    /**< reference: OMX_CONFIG_INTRAREFRESHVOPTYPE */
    OMX_IndexConfigVideoIntraMBRefresh,     /**< reference: OMX_CONFIG_MACROBLOCKERRORMAPTYPE */
    OMX_IndexConfigVideoMBErrorReporting,   /**< reference: OMX_CONFIG_MBERRORREPORTINGTYPE */
    OMX_IndexParamVideoMacroblocksPerFrame, /**< reference: OMX_PARAM_MACROBLOCKSTYPE */
    OMX_IndexConfigVideoMacroBlockErrorMap, /**< reference: OMX_CONFIG_MACROBLOCKERRORMAPTYPE */
    OMX_IndexParamVideoSliceFMO,            /**< reference: OMX_VIDEO_PARAM_AVCSLICEFMO */
    OMX_IndexConfigVideoAVCIntraPeriod,     /**< reference: OMX_VIDEO_CONFIG_AVCINTRAPERIOD */
    OMX_IndexConfigVideoNalSize,            /**< reference: OMX_VIDEO_CONFIG_NALSIZE */
    OMX_IndexConfigPreciseFramerate,

    /* Image & Video common Configurations */
    OMX_IndexCommonStartUnused = 0x07000000,
    OMX_IndexParamCommonDeblocking,         /**< reference: OMX_PARAM_DEBLOCKINGTYPE */
    OMX_IndexParamCommonSensorMode,         /**< reference: OMX_PARAM_SENSORMODETYPE */
    OMX_IndexParamCommonInterleave,         /**< reference: OMX_PARAM_INTERLEAVETYPE */
    OMX_IndexConfigCommonColorFormatConversion, /**< reference: OMX_CONFIG_COLORCONVERSIONTYPE */
    OMX_IndexConfigCommonScale,             /**< reference: OMX_CONFIG_SCALEFACTORTYPE */
    OMX_IndexConfigCommonImageFilter,       /**< reference: OMX_CONFIG_IMAGEFILTERTYPE */
    OMX_IndexConfigCommonColorEnhancement,  /**< reference: OMX_CONFIG_COLORENHANCEMENTTYPE */
    OMX_IndexConfigCommonColorKey,          /**< reference: OMX_CONFIG_COLORKEYTYPE */
    OMX_IndexConfigCommonColorBlend,        /**< reference: OMX_CONFIG_COLORBLENDTYPE */
    OMX_IndexConfigCommonFrameStabilisation,/**< reference: OMX_CONFIG_FRAMESTABTYPE */
    OMX_IndexConfigCommonRotate,            /**< reference: OMX_CONFIG_ROTATIONTYPE */
    OMX_IndexConfigCommonMirror,            /**< reference: OMX_CONFIG_MIRRORTYPE */
    OMX_IndexConfigCommonOutputPosition,    /**< reference: OMX_CONFIG_POINTTYPE */
    OMX_IndexConfigCommonInputCrop,         /**< reference: OMX_CONFIG_RECTTYPE */
    OMX_IndexConfigCommonOutputCrop,        /**< reference: OMX_CONFIG_RECTTYPE */
    OMX_IndexConfigCommonDigitalZoom,       /**< reference: OMX_CONFIG_SCALEFACTORTYPE */
    OMX_IndexConfigCommonOpticalZoom,       /**< reference: OMX_CONFIG_SCALEFACTORTYPE*/
    OMX_IndexConfigCommonWhiteBalance,      /**< reference: OMX_CONFIG_WHITEBALCONTROLTYPE */
    OMX_IndexConfigCommonExposure,          /**< reference: OMX_CONFIG_EXPOSURECONTROLTYPE */
    OMX_IndexConfigCommonContrast,          /**< reference: OMX_CONFIG_CONTRASTTYPE */
    OMX_IndexConfigCommonBrightness,        /**< reference: OMX_CONFIG_BRIGHTNESSTYPE */
    OMX_IndexConfigCommonBacklight,         /**< reference: OMX_CONFIG_BACKLIGHTTYPE */
    OMX_IndexConfigCommonGamma,             /**< reference: OMX_CONFIG_GAMMATYPE */
    OMX_IndexConfigCommonGammaLUT,             /**< reference: OMX_CONFIG_GAMMA_LUT_TYPE */
    OMX_IndexConfigCommonSaturation,        /**< reference: OMX_CONFIG_SATURATIONTYPE */
    OMX_IndexConfigCommonLightness,         /**< reference: OMX_CONFIG_LIGHTNESSTYPE */
    OMX_IndexConfigCommonExclusionRect,     /**< reference: OMX_CONFIG_RECTTYPE */
    OMX_IndexConfigCommonDithering,         /**< reference: OMX_CONFIG_DITHERTYPE */
    OMX_IndexConfigCommonPlaneBlend,        /**< reference: OMX_CONFIG_PLANEBLENDTYPE */
    OMX_IndexConfigCommonExposureValue,     /**< reference: OMX_CONFIG_EXPOSUREVALUETYPE */
    OMX_IndexConfigCommonOutputSize,        /**< reference: OMX_FRAMESIZETYPE */
    OMX_IndexParamCommonExtraQuantData,     /**< reference: OMX_OTHER_EXTRADATATYPE */
    OMX_IndexConfigCommonFocusRegion,       /**< reference: OMX_CONFIG_FOCUSREGIONTYPE */
    OMX_IndexConfigCommonFocusStatus,       /**< reference: OMX_PARAM_FOCUSSTATUSTYPE */
    OMX_IndexConfigCommonTransitionEffect,  /**< reference: OMX_CONFIG_TRANSITIONEFFECTTYPE */
    OMX_IndexConfigCommonSharpness,         /**< reference: OMX_CONFIG_SHARPNESS*/
    OMX_IndexConfigCommonAWBAttr,           /**< reference: OMX_CONFIG_AWBATTR*/
    OMX_IndexConfigCommonMWBAttr,           /**< reference: OMX_CONFIG_MWBATTR */
    OMX_IndexConfigCommonFlicker,           /**< reference: OMX_CONFIG_FLICKERTYPE*/
	OMX_IndexConfigCommonColorTone,         /**< reference: OMX_IndexConfigCommonColorTone */
	OMX_IndexConfigCommonRGBMatrix,         /**< reference: OMX_CONFIG_RGBMARIX_TYPE */
	OMX_IndexConfigCommonFalseColor,        /**< reference: OMX_CONFIG_FALSECOLOR_TYPE */
	OMX_IndexConfigCommonCrossTalk,         /**< reference: OMX_CONFIG_CROSSTALK_TYPE */
	OMX_IndexConfigCommonDynamicDP,         /**< reference: OMX_CONFIG_DYNAMIC_DP_TYPE */
	OMX_IndexConfigCommonOBC,               /**< reference: OMX_CONFIG_OBC_TYPEE */
	OMX_IndexConfigCommonDeFog,             /**< reference: OMX_CONFIG_DEFOGTYPE */
	OMX_IndexConfigCommonSensorID,          /**< reference: OMX_CONFIG_SENSOR_IDTYPE */
	OMX_IndexConfigCommonWBAttr,            /**< reference: OMX_CONFIG_ISP_WB_ATTR_S */
	OMX_IndexConfigCommonAWBexAttr,         /**< reference: OMX_CONFIG_ISP_AWB_ATTR_EX_S */
	OMX_IndexConfigCommonQueryAWBAttr,      /**< reference: OMX_CONFIG_ISP_AWB_INFO_S */
	OMX_IndexConfigCommonExpAttr,           /**< reference: OMX_CONFIG_ISP_EXPOSURE_ATTR_S */
	OMX_IndexConfigCommonQueryExpAttr,      /**< reference: OMX_CONFIG_ISP_EXP_INFO_S */
	OMX_IndexConfigCommonDRC,               /**< reference: OMX_CONFIG_CAM_DRCTYPE */
	OMX_IndexConfigCommon3DNR,              /**< reference: OMX_CONFIG_NR3D_TYPE */
	OMX_IndexConfigCommon2DNR,              /**< reference: OMX_CONFIG_NR2D_TYPE */
	OMX_IndexConfigCommonCSA,               /**< reference: OMX_CONFIG_CSA_TYPE */
    OMX_IndexConfigCommonSensorRawSize,     /**< reference: OMX_CONFIG_SENSORRAWSIZE*/

    /* Reserved Configuration range */
    OMX_IndexOtherStartUnused = 0x08000000,
    OMX_IndexParamOtherPortFormat,          /**< reference: OMX_OTHER_PARAM_PORTFORMATTYPE */
    OMX_IndexConfigOtherPower,              /**< reference: OMX_OTHER_CONFIG_POWERTYPE */
    OMX_IndexConfigOtherStats,              /**< reference: OMX_OTHER_CONFIG_STATSTYPE */


    /* Reserved Time range */
    OMX_IndexTimeStartUnused = 0x09000000,
    OMX_IndexConfigTimeScale,               /**< reference: OMX_TIME_CONFIG_SCALETYPE */
    OMX_IndexConfigTimeClockState,          /**< reference: OMX_TIME_CONFIG_CLOCKSTATETYPE */
    OMX_IndexConfigTimeActiveRefClock,      /**< reference: OMX_TIME_CONFIG_ACTIVEREFCLOCKTYPE */
    OMX_IndexConfigTimeCurrentMediaTime,    /**< reference: OMX_TIME_CONFIG_TIMESTAMPTYPE (read only) */
    OMX_IndexConfigTimeCurrentWallTime,     /**< reference: OMX_TIME_CONFIG_TIMESTAMPTYPE (read only) */
    OMX_IndexConfigTimeCurrentAudioReference, /**< reference: OMX_TIME_CONFIG_TIMESTAMPTYPE (write only) */
    OMX_IndexConfigTimeCurrentVideoReference, /**< reference: OMX_TIME_CONFIG_TIMESTAMPTYPE (write only) */
    OMX_IndexConfigTimeMediaTimeRequest,    /**< reference: OMX_TIME_CONFIG_MEDIATIMEREQUESTTYPE (write only) */
    OMX_IndexConfigTimeClientStartTime,     /**<reference:  OMX_TIME_CONFIG_TIMESTAMPTYPE (write only) */
    OMX_IndexConfigTimePosition,            /**< reference: OMX_TIME_CONFIG_TIMESTAMPTYPE */
    OMX_IndexConfigTimeSeekMode,            /**< reference: OMX_TIME_CONFIG_SEEKMODETYPE */


    OMX_IndexKhronosExtensions = 0x6F000000, /**< Reserved region for introducing Khronos Standard Extensions */
    /* Vendor specific area */
    OMX_IndexVendorStartUnused = 0x7F000000,

    /* Mstar Scaler range -- Param */
    OMX_IndexParamVideoScalerMin = OMX_IndexVendorStartUnused + 0x100,
    OMX_IndexParamVideoScalerCfg,
    OMX_IndexParamVideoScalerInput,
    OMX_IndexParamVideoScalerOutput,
    OMX_IndexParamVideoScalerScaling,
    OMX_IndexParamVideoScalerDMAOut,
    OMX_IndexParamCameraDebugInfoSize,
    OMX_IndexParamCameraDebugInfoConfig,
    OMX_IndexParamVideoScalerMax = OMX_IndexParamVideoScalerMin + 0x100,

    /* Mstar Scaler range -- Config */
    OMX_IndexConfigVideoScalerMin = OMX_IndexParamVideoScalerMax,
    OMX_IndexConfigCameraTuningCommand,
    OMX_IndexConfigVideoDropFrameCount,  /**< reference: OMX_CONFIG_DROPFRAME  */
    OMX_IndexConfigPrivacyMask,
    OMX_IndexConfigSnapshotToggle,
    OMX_IndexConfigMaskScaler,
    OMX_IndexConfigVideoScalerMax = OMX_IndexConfigVideoScalerMin + 0x100,

    /* Mstar VideoEncoder range -- Param */
    OMX_IndexParamVideoEncoderMin = OMX_IndexConfigVideoScalerMax,
    OMX_IndexParamVideoH264Gop,                 /**< reference: OMX_VIDEO_PARAM_AVCTYPE  OMX_S32 nPFrames*/
    OMX_IndexParamVideoH264Dblk,                /**< reference: OMX_VIDEO_PARAM_H264_DBLOCKING */
    OMX_IndexParamVideoH264Poc,                 /**< reference: OMX_VIDEO_PARAM_AVCTYPE  OMX_S32 nPocType*/
    OMX_IndexParamVideoH264Entropy,             /**< reference: OMX_VIDEO_PARAM_AVCTYPE  OMX_BOOL bEntropyCodingCABAC   */
    OMX_IndexParamVideoH264IntraPred,           /**< reference: OMX_VIDEO_PARAM_AVCTYPE  OMX_BOOL bconstIpred    */
    OMX_IndexParamVideoH264InterPred,           /**< reference: OMX_VIDEO_PARAM_H264_INTER_PRED */
    OMX_IndexParamVideoH264Disposable,          /**< reference: OMX_VIDEO_PARAM_H264_DISPOSABLE */
    OMX_IndexParamVideoReference,
    OMX_IndexParamVideoH265Gop,                 /**< reference: OMX_VIDEO_PARAM_AVCTYPE  OMX_S32 nPFrames*/
    OMX_IndexParamVideoH265Dblk,                /**< reference: OMX_VIDEO_PARAM_H265_DBLOCKING */
    OMX_IndexParamVideoH265Sao,                 /**< reference: OMX_VIDEO_PARAM_H265_SAO */
    OMX_IndexParamVideoH265Entropy,             /**< reference: OMX_VIDEO_PARAM_H265_ENTROPY */
    OMX_IndexParamVideoH265Trans,               /**< reference: OMX_VIDEO_PARAM_H265_TRANS */
    OMX_IndexParamVideoH265PredUnit,            /**< reference: OMX_VIDEO_PARAM_H265_PU */
    OMX_IndexParamVideoH265Disposable,          /**< reference: OMX_VIDEO_PARAM_H265_DISPOSABLE */
    OMX_IndexParamVideoVui,                     /**< reference: OMX_VIDEO_PARAM_VUI */
    OMX_IndexParamVideoEncoderMemShrink,        /**< reference: OMX_VIDEO_PARAM_MemShrink */
    OMX_IndexConfigVideoH264SliceSplit,         /**< reference: OMX_VIDEO_PARAM_H264_MSLICE  */
    OMX_IndexConfigVideoH264ROICfg,             /**< reference: OMX_VIDEO_PARAM_H264_ROI  */
    OMX_IndexConfigVideoH264Color2Grey,         /**< reference: OMX_CONFIG_H264_COLOR2GREY  */
    OMX_IndexConfigVideoH264InsertUserData,     /**< reference: OMX_CONFIG_H264_SEI  */
    OMX_IndexConfigVideoH264FPS,                /**< reference: OMX_CONFIG_H264_FPS  */
    OMX_IndexConfigVideoH264Bitrate,            /**< reference: OMX_VIDEO_PARAM_BITRATETYPE  */
    OMX_IndexConfigVideoH264Disposable,         /**< reference: OMX_VIDEO_PARAM_H264_DISPOSABLE */
    OMX_IndexConfigVideoH264NewSeq,             /**< reference: OMX_CONFIG_H264_NEWSEQ*/
    OMX_IndexConfigVideoReference,
    OMX_IndexConfigVideoH265Entropy,            /**< reference: OMX_VIDEO_PARAM_H265_ENTROPY  */
    OMX_IndexConfigVideoH265Dblk,               /**< reference: OMX_VIDEO_PARAM_H265_DBLOCKING */
    OMX_IndexConfigVideoH265SliceSplit,         /**< reference: OMX_VIDEO_PARAM_H265_MSLICE  */
    OMX_IndexConfigVideoH265ROICfg,             /**< reference: OMX_VIDEO_PARAM_H265_ROI  */
    OMX_IndexConfigVideoH265Color2Grey,         /**< reference: OMX_CONFIG_H265_COLOR2GREY  */
    OMX_IndexConfigVideoH265InsertUserData,     /**< reference: OMX_CONFIG_H265_SEI  */
    OMX_IndexConfigVideoH265FPS,                /**< reference: OMX_CONFIG_H265_FPS  */
    OMX_IndexConfigVideoH265Bitrate,            /**< reference: OMX_VIDEO_PARAM_BITRATETYPE  */
    OMX_IndexConfigVideoH265Disposable,         /**< reference: OMX_VIDEO_PARAM_H265_DISPOSABLE */
    OMX_IndexConfigVideoH265NewSeq,             /**< reference: OMX_CONFIG_H265_NEWSEQ*/
    OMX_IndexConfigVideoNightScene,             /**< reference: OMX_CONFIG_VIDEO_NIGHTSCENE*/
    OMX_IndexConfigVideoAdvancedRC,             /**< reference: OMX_CONFIG_VIDEO_Advanced_RC*/
    OMX_IndexParamVideoEncoderMax = OMX_IndexParamVideoEncoderMin + 0x100,

    /* Mstar JPEG encoder range -- Config */
    OMX_IndexParamJpegEncoderMin = OMX_IndexParamVideoEncoderMax,
    OMX_IndexConfigJpegIspDebugMode,        /**< reference: OMX_CONFIG_BOOLEANTYPE */
    OMX_IndexConfigJpegIspDebugData,        /**< reference: OMX_CONFIG_JPEGISPDEBUGDATA */
    OMX_IndexConfigJpegBypassStatus,        /**< reference: OMX_CONFIG_JPEGBYPASSSTAUTSTYPE */
    OMX_IndexConfigJpegNewSeq,              /**< reference: OMX_CONFIG_JPEG_NEWSEQ */
    OMX_IndexConfigVideoMJPGFPS,            /**< reference: OMX_CONFIG_MJPG_FPS  */
    OMX_IndexParamJpegEncoderMax = OMX_IndexParamJpegEncoderMin + 0x100,

    /* Mstar Audio range -- Config */
    OMX_IndexParamAudioMin = OMX_IndexParamJpegEncoderMax,
    OMX_IndexConfigAudioHWVolume,
    OMX_IndexParamAudioAbsTimeMode,
    OMX_IndexConfigAudioAutoGainControl,
    OMX_IndexParamAudioAecRefPcm,
    OMX_IndexConfigAudioWindNoiseReduction,     /**< reference: OMX_AUDIO_CONFIG_WINDNOISEREDUCTIONTYPE */
    OMX_IndexParamAudioOpus,
    OMX_IndexParamAudioOneFrmaeMode,
    OMX_IndexConfigAudioRecordingVolume,
    OMX_IndexConfigAudioAdcControl,
    OMX_IndexParamAudioMax = OMX_IndexParamAudioMin + 0x100,

	/* Mstar VSPL range -- Config */
    OMX_IndexParamVSPLMin = OMX_IndexParamAudioMax,
    OMX_IndexConfigVSPLReuseType,
    OMX_IndexConfigVSPLReuseSrcBuf,
    OMX_IndexConfigVSPLCapability,
    OMX_IndexParamVSPLMax = OMX_IndexParamVSPLMin + 0x100,

    OMX_IndexParamGopMin = OMX_IndexParamVSPLMax,
    OMX_IndexConfigGopInit,
    OMX_IndexConfigGopDeinit,
    OMX_IndexConfigGopVScreenInfo,
    OMX_IndexConfigGopFrameBuffer,
    OMX_IndexConfigGopAlpha,
    OMX_IndexConfigGopColorKeyIndex,
    OMX_IndexConfigGopPalette,
    OMX_IndexConfigGopEnableInvColor,
    OMX_IndexConfigGopInvColorThreshold,
    OMX_IndexConfigGopSCLConfig,
    OMX_IndexParamGopMax = OMX_IndexParamGopMin + 0x100,

    /* Vendor specific structures should be in the range of 0x7F000000
       to 0x7FFFFFFE.  This range is not broken out by vendor, so
       private indexes are not guaranteed unique and therefore should
       only be sent to the appropriate component. */

    OMX_IndexMax = 0x7FFFFFFF

} OMX_INDEXTYPE;

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif
/* File EOF */
