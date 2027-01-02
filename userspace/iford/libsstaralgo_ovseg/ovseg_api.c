#include <stdlib.h>
#include <string.h>

#include "mi_ipu.h"
#include "sstar_ovseg_api.h"
#include "algo_common.h"

#define OVSEG_VERSION "ovseg#a02561"

/* The detector and the segmenter are libraries of their own */
typedef struct {
	char firmware[OVSEG_MAX_STRLEN];
	char model[OVSEG_MAX_STRLEN];
	char vocab[OVSEG_MAX_STRLEN];
	MI_BOOL has_device;
} OvdetInitInfo_t;

typedef struct {
	char firmware[OVSEG_MAX_STRLEN];
	char model[OVSEG_MAX_STRLEN];
	MI_BOOL has_device;
} MsamInitInfo_t;

typedef struct {
	void *p_vir_addr;
	MI_PHY phy_addr;
	MI_U32 buf_size;
} OvAlgo_Input_t;

typedef struct {
	MI_U32 x;
	MI_U32 y;
	MI_U32 width;
	MI_U32 height;
} MsamBox_t;

MI_S32 ALGO_OVDET_CreateHandle(void **handle);
MI_S32 ALGO_OVDET_InitHandle(void *handle, OvdetInitInfo_t *init_info);
MI_S32 ALGO_OVDET_GetInputAttr(void *handle, OvSegInputAttr_t *attr);
MI_S32 ALGO_OVDET_SetThreshold(void *handle, MI_FLOAT threshold);
MI_S32 ALGO_OVDET_Run(void *handle, const OvAlgo_Input_t *img_input, char *text, OvSegBox_t *bboxes, MI_S16 *num_boxes);
MI_S32 ALGO_OVDET_DeInitHandle(void *handle);
MI_S32 ALGO_OVDET_ReleaseHandle(void *handle);
MI_S32 ALGO_MSAM_CreateHandle(void **handle);
MI_S32 ALGO_MSAM_InitHandle(void *handle, MsamInitInfo_t *init_info);
MI_S32 ALGO_MSAM_GetInputAttr(void *handle, OvSegInputAttr_t *attr);
MI_S32 ALGO_MSAM_SetThreshold(void *handle, MI_FLOAT threshold);
MI_S32 ALGO_MSAM_Run(void *handle, const OvAlgo_Input_t *img_input, const MsamBox_t *in_box, MI_U8 *out_mask,
		     MI_S16 out_mask_w, MI_S16 out_mask_h, MI_S16 out_mask_stride);
MI_S32 ALGO_MSAM_DeInitHandle(void *handle);
MI_S32 ALGO_MSAM_ReleaseHandle(void *handle);

struct ovseg {
	void *det;
	void *seg;
};

static void variable_size_get(char *model, MI_U32 *size)
{
	MI_IPU_OfflineModelStaticInfo_t info = {0};

	if (MI_IPU_GetOfflineModeStaticInfo(NULL, model, &info))
		ALGO_ERR(180, "get Model variable buffer size failed! modelpath:%s\n", model);
	else
		*size = info.u32VariableBufferSize;
}

MI_S32 ALGO_OVSEG_CreateHandle(void **handle)
{
	struct ovseg *ov = malloc(sizeof(*ov));
	int ret;

	*handle = ov;
	ov->det = NULL;
	ov->seg = NULL;
	ret = ALGO_OVDET_CreateHandle(&ov->det);
	if (ret) {
		ALGO_ERR(201, "ALGO_OVDET_CreateHandle failed (error code = %d)\n", ret);
		return ret;
	}
	ret = ALGO_MSAM_CreateHandle(&ov->seg);
	if (ret)
		ALGO_ERR(214, "ALGO_MSAM_CreateHandle failed (error code = %d)\n", ret);
	return ret;
}

/* The model with the larger variable buffer creates the device */
MI_S32 ALGO_OVSEG_InitHandle(void *handle, OvSegInitInfo_t *init_info)
{
	struct ovseg *ov = handle;
	const char *firmware;
	OvdetInitInfo_t det;
	MsamInitInfo_t seg;
	MI_U32 det_size = 0;
	MI_U32 seg_size = 0;
	int ret;

	printf("OvSeg library release version: %s\n", OVSEG_VERSION);
	if (!init_info) {
		ALGO_ERR(228, "param invaild.\n\n");
		return 5;
	}
	memset(&seg, 0, sizeof(seg));
	memset(&det, 0, sizeof(det));
	firmware = init_info->ipu_firmware_path[0] ? init_info->ipu_firmware_path : ALGO_FIRMWARE;
	snprintf(det.firmware, sizeof(det.firmware), "%s", firmware);
	snprintf(seg.firmware, sizeof(seg.firmware), "%s", firmware);
	if (!init_info->det_model_path[0] || !init_info->seg_model_path[0]) {
		ALGO_ERR(259, "model path invalid.\n\n");
		return 7;
	}
	snprintf(det.model, sizeof(det.model), "%s", init_info->det_model_path);
	snprintf(det.vocab, sizeof(det.vocab), "%s", init_info->vocab_path);
	snprintf(seg.model, sizeof(seg.model), "%s", init_info->seg_model_path);
	variable_size_get(det.model, &det_size);
	variable_size_get(seg.model, &seg_size);
	if (det_size >= seg_size) {
		seg.has_device = 1;
		ret = ALGO_OVDET_InitHandle(ov->det, &det);
		if (ret) {
			ALGO_ERR(285, "ALGO_OVDET_InitHandle failed (error code = %d)\n", ret);
			return ret;
		}
		ret = ALGO_MSAM_InitHandle(ov->seg, &seg);
		if (ret)
			ALGO_ERR(294, "ALGO_MSAM_InitHandle failed (error code = %d)\n", ret);
	} else {
		det.has_device = 1;
		ret = ALGO_MSAM_InitHandle(ov->seg, &seg);
		if (ret) {
			ALGO_ERR(305, "ALGO_MSAM_InitHandle failed (error code = %d)\n", ret);
			return ret;
		}
		ret = ALGO_OVDET_InitHandle(ov->det, &det);
		if (ret)
			ALGO_ERR(313, "ALGO_OVDET_InitHandle failed (error code = %d)\n", ret);
	}
	return ret;
}

MI_S32 ALGO_OVSEG_GetInputAttr(void *handle, OvSegInputAttr_t *det_attr, OvSegInputAttr_t *seg_attr)
{
	struct ovseg *ov = handle;
	OvSegInputAttr_t det, seg;
	int ret;

	ret = ALGO_OVDET_GetInputAttr(ov->det, &det);
	if (ret) {
		ALGO_ERR(335, "get det model input attr failed (error code = %d)\n", ret);
		return ret;
	}
	ret = ALGO_MSAM_GetInputAttr(ov->seg, &seg);
	if (ret) {
		ALGO_ERR(345, "get seg model input attr failed (error code = %d)\n", ret);
		return ret;
	}
	*det_attr = det;
	*seg_attr = seg;
	return 0;
}

MI_S32 ALGO_OVSEG_SetThreshold(void *handle, OvSegThreshold_t threshold)
{
	struct ovseg *ov = handle;
	int ret;

	if (threshold.det_threshold < 0.0f || threshold.det_threshold > 1.0f || threshold.seg_threshold < 0.0f ||
	    threshold.seg_threshold > 1.0f)
		return 2;
	ret = ALGO_OVDET_SetThreshold(ov->det, threshold.det_threshold);
	if (ret) {
		ALGO_ERR(379, "set det threshold failed (error code = %d)\n", ret);
		return ret;
	}
	ret = ALGO_MSAM_SetThreshold(ov->seg, threshold.seg_threshold);
	if (ret)
		ALGO_ERR(387, "set seg threshold  failed (error code = %d)\n", ret);
	return ret;
}

MI_S32 ALGO_OVSEG_RunDet(void *handle, const OvSegAlgo_Input_t *img_input, char *text, OvSegBox_t *bboxes, MI_S16 *num_boxes)
{
	OvAlgo_Input_t in = {img_input->p_vir_addr, img_input->phy_addr, img_input->buf_size};
	OvSegBox_t box[OVSEG_MAX_DET_OBJECT];
	MI_S16 num = 0;
	int ret;

	*num_boxes = 0;
	ret = ALGO_OVDET_Run(((struct ovseg *)handle)->det, &in, text, box, &num);
	if (ret) {
		ALGO_ERR(416, "ALGO_OVSEG_RunDet failed (error code = %d)\n", ret);
		return ret;
	}
	if (num > 0) {
		*num_boxes = 1;
		*bboxes = box[0];
	}
	return 0;
}

MI_S32 ALGO_OVSEG_RunSeg(void *handle, const OvSegAlgo_Input_t *img_input, const OvSegBox_t *in_box, MI_U8 *out_mask,
			 MI_S16 out_mask_w, MI_S16 out_mask_h, MI_S16 out_mask_stride)
{
	OvAlgo_Input_t in = {img_input->p_vir_addr, img_input->phy_addr, img_input->buf_size};
	MsamBox_t box = {in_box->x, in_box->y, in_box->width, in_box->height};

	return ALGO_MSAM_Run(((struct ovseg *)handle)->seg, &in, &box, out_mask, out_mask_w, out_mask_h, out_mask_stride);
}

MI_S32 ALGO_OVSEG_DeInitHandle(void *handle)
{
	struct ovseg *ov = handle;
	int ret;

	ret = ALGO_OVDET_DeInitHandle(ov->det);
	if (ret) {
		ALGO_ERR(473, "ALGO_OVDET_DeInitHandle failed (error code = %d)\n", ret);
		return ret;
	}
	ret = ALGO_MSAM_DeInitHandle(ov->seg);
	if (ret)
		ALGO_ERR(481, "ALGO_MSAM_DeInitHandle failed (error code = %d)\n", ret);
	return ret;
}

MI_S32 ALGO_OVSEG_ReleaseHandle(void *handle)
{
	struct ovseg *ov = handle;
	int ret;

	if (!ov)
		return 0;
	ret = ALGO_OVDET_ReleaseHandle(ov->det);
	if (ret) {
		ALGO_ERR(500, "ALGO_OVDET_ReleaseHandle failed (error code = %d)\n", ret);
		return ret;
	}
	ret = ALGO_MSAM_ReleaseHandle(ov->seg);
	if (ret) {
		ALGO_ERR(508, "ALGO_MSAM_ReleaseHandle failed (error code = %d)\n", ret);
		return ret;
	}
	free(ov);
	return 0;
}
