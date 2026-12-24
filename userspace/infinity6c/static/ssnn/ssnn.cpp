#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ssnn_internal.h"
#include "ssnn_model.h"

#define NUM_MODELS ((int)(sizeof(models) / sizeof(models[0])))

static const char MSG_INIT[]    = "Error: Please use Init_Network() first.";
static const char MSG_FORWARD[] = "Error: Please use Forward_Network() first.";
static const char MSG_STRIDE[]  = "Error: mask_stride cannot be less than mask_width.";

static int use_memory = 1;
static const ModelConfig* custom_config;
static bool param_decoded[sizeof(models) / sizeof(models[0])];

struct DetectorOutput
{
    short type;
    short num_outputs;
    int img_width;
    int img_height;
    short input_height;
    short input_width;
    const short* num_boxes;
    const short* const* masks;
    short num_classes;
    const float* anchors;
    float prob_thresh;
    float nms_thresh;
};

static bool is_memory_enough(unsigned int size, float factor)
{
    const unsigned int margin = SSNN_MEMORY_MARGIN;
    unsigned int required = (unsigned int)((float)size * factor);
    unsigned long available = 0;
    char line[64];
    FILE* fp = fopen("/proc/meminfo", "r");

    if (!fp)
    {
        puts("Warning: Cannot open /proc/meminfo, the amount of free memory is unknown.");
        return true;
    }
    fseek(fp, 0, SEEK_SET);
    while (!feof(fp))
    {
        if (fgets(line, sizeof(line) - 1, fp) && strstr(line, "MemAvailable:"))
        {
            strtok(line, " ");
            const char* value = strtok(NULL, " ");
            if (value)
                available = strtoul(value, NULL, 10);
            break;
        }
    }
    fclose(fp);
    if (available > UINT_MAX / 1024)
        available = UINT_MAX / 1024;
    if (required + margin * 1024 > available * 1024)
    {
        printf("Error: Require %u KB + %u KB margin, but only %u KB are available.\n", required / 1024, margin,
               (unsigned int)available);
        return false;
    }
    return true;
}

static inline float sigmoid(float x)
{
    return (float)(1.0 / (1.0 + (double)expf(-x)));
}

static inline int min_int(int a, int b)
{
    return a < b ? a : b;
}

static inline int max_int(int a, int b)
{
    return a > b ? a : b;
}

static short to_coordinate(double value)
{
    if (value >= SHRT_MAX)
        return SHRT_MAX;
    if (value <= SHRT_MIN)
        return SHRT_MIN;
    return (short)value;
}

static int count_candidates(const ncnn::Mat* outputs, const DetectorOutput& param, float logit)
{
    int count = 0;

    for (int i = 0; i < param.num_outputs; i++)
    {
        const ncnn::Mat& out = outputs[i];
        for (int j = 0; j < param.num_boxes[i]; j++)
        {
            const float* p = (const float*)out.data + out.cstep * (j * (param.num_classes + 5) + 4);
            for (int k = 0; k < out.w * out.h; k++)
            {
                if (p[k] >= logit)
                    count++;
            }
        }
    }
    return count;
}

static float best_class(const float* src, size_t cstep, const DetectorOutput& param, float* scores, short* class_idx)
{
    const int num = param.num_classes;

    *class_idx = 0;
    for (int c = 0; c < num; c++)
        scores[c] = src[c * cstep];

    if (param.type == MODEL_DETECTOR_ANCHORS)
    {
        for (int c = 0; c < num; c++)
            scores[c] = sigmoid(scores[c]);
    }
    else
    {
        float sum = 0.f;
        for (int c = 0; c < num; c++)
        {
            scores[c] = expf(scores[c]);
            sum += scores[c];
        }
        const float scale = 1.0f / sum;
        for (int c = 0; c < num; c++)
            scores[c] *= scale;
    }

    float best = scores[0];
    for (int c = 1; c < num; c++)
    {
        if (scores[c] > best)
        {
            best = scores[c];
            *class_idx = c;
        }
    }
    return best;
}

static int decode_boxes(const ncnn::Mat* outputs, const DetectorOutput& param, float logit, float* scores, BBox* boxes)
{
    const float input_scale_x = 1.0f / (float)param.input_width;
    const float input_scale_y = 1.0f / (float)param.input_height;
    int count = 0;

    for (int i = 0; i < param.num_outputs; i++)
    {
        const ncnn::Mat& out = outputs[i];
        const size_t cstep = out.cstep;
        const float cell_w = 1.0f / (float)out.w;
        const float cell_h = 1.0f / (float)out.h;

        for (int j = 0; j < param.num_boxes[i]; j++)
        {
            const float* box = (const float*)out.data + cstep * (j * (param.num_classes + 5));
            float anchor_w, anchor_h;

            if (param.type == MODEL_DETECTOR_ANCHORS)
            {
                const float* anchor = param.anchors + 2 * param.masks[i][j];
                anchor_w = input_scale_x * anchor[0];
                anchor_h = input_scale_y * anchor[1];
            }
            else
            {
                anchor_w = cell_w * param.anchors[2 * j];
                anchor_h = cell_h * param.anchors[2 * j + 1];
            }

            for (int y = 0; y < out.h; y++)
            {
                for (int x = 0; x < out.w; x++, box++)
                {
                    if (!(box[4 * cstep] >= logit))
                        continue;

                    short class_idx = 0;
                    float prob = sigmoid(box[4 * cstep]);
                    if (param.num_classes > 1)
                        prob *= best_class(box + 5 * cstep, cstep, param, scores, &class_idx);
                    if (!(prob >= param.prob_thresh))
                        continue;

                    const float cx = (sigmoid(box[0]) + (float)x) * cell_w;
                    const float cy = (sigmoid(box[cstep]) + (float)y) * cell_h;
                    const float w = expf(box[2 * cstep]) * anchor_w;
                    const float h = expf(box[3 * cstep]) * anchor_h;
                    BBox* dst = &boxes[count++];

                    dst->x_min = to_coordinate(((double)cx - (double)w * 0.5) * (double)param.img_width + 0.5);
                    dst->y_min = to_coordinate(((double)cy - (double)h * 0.5) * (double)param.img_height + 0.5);
                    dst->x_max = to_coordinate(((double)cx + (double)w * 0.5) * (double)param.img_width + 0.5);
                    dst->y_max = to_coordinate(((double)cy + (double)h * 0.5) * (double)param.img_height + 0.5);
                    dst->class_idx = class_idx;
                    dst->prob = prob;
                }
            }
        }
    }
    return count;
}

static float overlap(const BBox& a, const BBox& b)
{
    const int w = min_int(a.x_max, b.x_max) - max_int(a.x_min, b.x_min);
    const int h = min_int(a.y_max, b.y_max) - max_int(a.y_min, b.y_min);
    const long long area_a = (long long)(a.x_max - a.x_min) * (a.y_max - a.y_min);
    const long long area_b = (long long)(b.x_max - b.x_min) * (b.y_max - b.y_min);
    const float common = w >= 0 && h >= 0 ? (float)((long long)w * h) : 0.f;

    return common / ((float)(area_a + area_b) - common);
}

static int suppress_overlaps(BBox* boxes, int count, float thresh)
{
    BBox* kept = (BBox*)calloc(count ? count : 1, sizeof(BBox));
    int num = 0;

    if (!kept)
    {
        puts("Error: cannot allocate buffer in NMS().");
        return 0;
    }
    for (int i = 0; i < count; i++)
    {
        int j;
        for (j = 0; j < count; j++)
        {
            if (i != j && boxes[i].class_idx == boxes[j].class_idx && overlap(boxes[i], boxes[j]) > thresh &&
                (boxes[i].prob < boxes[j].prob || (boxes[i].prob == boxes[j].prob && j < i)))
                break;
        }
        if (j == count)
            kept[num++] = boxes[i];
    }
    memcpy(boxes, kept, num * sizeof(BBox));
    free(kept);
    return num;
}

static inline void swap_boxes(BBox* a, BBox* b)
{
    BBox tmp = *a;
    *a = *b;
    *b = tmp;
}

static void select_best(BBox* boxes, int count, int num)
{
    int first = 0;
    int last = count - 1;

    for (;;)
    {
        const float pivot = boxes[first].prob;
        int i = first + 1;
        int j = last;

        for (;;)
        {
            while (i <= last && boxes[i].prob >= pivot)
                i++;
            while (j > first && boxes[j].prob <= pivot)
                j--;
            if (i > j)
                break;
            swap_boxes(&boxes[i], &boxes[j]);
        }
        swap_boxes(&boxes[first], &boxes[j]);
        if (j == num)
            break;
        if (j < num)
            first = j + 1;
        else
            last = j - 1;
    }
}

static int get_boxes(const ncnn::Mat* outputs, const DetectorOutput& param, BBox* boxes, int max_detection)
{
    if (!boxes || max_detection == 0)
    {
        puts("No result obtained because boxes == NULL or max_detection == 0.");
        return 0;
    }

    const double odds = (double)(1.0f - param.prob_thresh) / ((double)param.prob_thresh + 1e-16);
    const float logit = -(float)log(odds);
    int count = count_candidates(outputs, param, logit);
    if (count == 0)
        return 0;

    BBox* found = (BBox*)calloc(count, sizeof(BBox));
    float* scores = (float*)calloc(param.num_classes > 0 ? param.num_classes : 1, sizeof(float));
    if (!found || !scores)
    {
        puts("Error: Cannot allocate buffer in GetBBox().");
        free(found);
        free(scores);
        return 0;
    }

    count = decode_boxes(outputs, param, logit, scores, found);
    count = suppress_overlaps(found, count, param.nms_thresh);
    if (count > max_detection)
    {
        select_best(found, count, max_detection);
        count = max_detection;
    }
    memcpy(boxes, found, count * sizeof(BBox));

    for (int i = 0; i < count; i++)
    {
        if (boxes[i].x_min < 0)
            boxes[i].x_min = 0;
        if (boxes[i].y_min < 0)
            boxes[i].y_min = 0;
        if (boxes[i].x_max >= param.img_width)
            boxes[i].x_max = param.img_width - 1;
        if (boxes[i].y_max >= param.img_height)
            boxes[i].y_max = param.img_height - 1;
    }
    free(found);
    free(scores);
    return count;
}

static Model* get_model(const NetworkHandle* handle)
{
    if (!handle)
    {
        puts(MSG_INIT);
        return NULL;
    }
    return (Model*)handle->net;
}

static bool has_outputs(const Model* model)
{
    for (int i = 0; i < model->cfg.num_outputs; i++)
    {
        if (model->outputs[i].empty())
        {
            puts(MSG_FORWARD);
            return false;
        }
    }
    return true;
}

static void set_model(ModelConfig* cfg, int index)
{
    const ModelInfo* info = &models[index];

    cfg->index = index;
    cfg->param = (const unsigned char*)info->param;
    cfg->weight = (const unsigned char*)info->weight;
    cfg->out_ids = info->out_ids;
    cfg->input_channel = info->input_channel;
    cfg->num_outputs = info->num_outputs;
    cfg->num_anchors = info->num_anchors;
    cfg->num_boxes = info->num_boxes;
    cfg->masks = info->masks;
    cfg->anchors = info->anchors;
    cfg->means = info->means;
    cfg->norms = info->norms;
    cfg->type = info->type;
    cfg->num_classes = info->num_classes;
    cfg->align_bit = info->align_bit;
    cfg->model_size = info->model_size;
    cfg->buffer_size = info->buffer_size;
}

static bool load_model(ncnn::Net* net, ModelConfig* cfg)
{
    if (!cfg->param || !cfg->weight)
        return false;

    const unsigned char key = param_decoded[cfg->index] ? 0 : SSNN_PARAM_KEY;
    const int param_size = net->load_param(cfg->param, key);
    param_decoded[cfg->index] = true;
    const int weight_size = net->load_model(cfg->weight);
    cfg->param = NULL;
    cfg->weight = NULL;
    return param_size != 0 || weight_size != 0;
}

static bool activate(Model* model, const network_config* cfg)
{
    if (!use_memory)
    {
        const int param_ret = model->net->load_param(model->cfg.param_path);
        const int weight_ret = model->net->load_model(model->cfg.weight_path);
        return param_ret == 0 && weight_ret == 0;
    }
    if (cfg->init_network_index < 0 || cfg->init_network_index >= NUM_MODELS)
    {
        puts("Error: wrong network_index, keep using previous network.");
        return false;
    }
    set_model(&model->cfg, cfg->init_network_index);
    if (!is_memory_enough(model->cfg.model_size, 1.0f))
    {
        puts("Error: Memory is not enough to activate model.");
        return false;
    }
    return load_model(model->net, &model->cfg);
}

void Output_To_File(NetworkHandle* handle, char* path)
{
    if (!path)
    {
        puts("Error: Cannot output to file without given filename.");
        return;
    }

    const Model* model = (const Model*)handle->net;
    FILE* fp = fopen(path, "wb");
    if (!fp)
    {
        printf("Error: Cannot open %s\n", path);
        return;
    }
    for (int i = 0; i < model->cfg.num_outputs; i++)
    {
        const ncnn::Mat& out = model->outputs[i];
        for (int c = 0; c < out.c; c++)
            fwrite((const float*)out.data + out.cstep * c, out.elemsize, out.w * out.h, fp);
    }
    fclose(fp);
    printf("Output file: %s\n", path);
}

void Release_Network(NetworkHandle** phandle)
{
    if (!phandle || !*phandle)
    {
        puts("Error: Cannot release NULL handle.");
        return;
    }

    NetworkHandle* handle = *phandle;
    Model* model = (Model*)handle->net;

    delete model->net;
    delete[] model->outputs;
    delete model;
    delete[] handle->boxes;
    delete[] handle->probs;
    delete[] handle->feature;
    printf("Network handle (%p) is successfully released.\n", (void*)handle);
    delete handle;
    *phandle = NULL;
}

int Init_Network(NetworkHandle** phandle, network_config* cfg)
{
    if (*phandle)
        puts("Warning: The handle is not NULL, it may be already initialized before.");

    NetworkHandle* handle = new NetworkHandle();
    Model* model = new Model();

    model->net = new ncnn::Net;
    if (custom_config)
        model->cfg = *custom_config;
    model->cfg.max_area = 0;
    model->cfg.min_area = 0;
    handle->cfg = cfg;
    handle->net = model;
    if (cfg->max_detection > 0)
        handle->boxes = new BBox[cfg->max_detection];

    if (!activate(model, cfg))
    {
        puts("Error: Failed to activate model.");
        Release_Network(&handle);
        return -1;
    }

    model->outputs = new ncnn::Mat[model->cfg.num_outputs];
    const int num_probs = model->cfg.type == MODEL_CLASSIFIER ? model->cfg.num_classes : 0;
    if (num_probs > 0 || SSNN_MAX_PROBS > 0)
        handle->probs = new float[num_probs > SSNN_MAX_PROBS ? num_probs : SSNN_MAX_PROBS];
    if (model->cfg.type == MODEL_FEATURE && model->cfg.num_classes > 0)
        handle->feature = new float[model->cfg.num_classes];
    *phandle = handle;
    printf("Network handle (%p) is successfully created.\n", (void*)handle);
    return 0;
}

int Init_Network(NetworkHandle** phandle, network_config* cfg, void* model_cfg, int use_mem)
{
    custom_config = (const ModelConfig*)model_cfg;
    use_memory = use_mem;
    const int ret = Init_Network(phandle, cfg);
    custom_config = NULL;
    return ret;
}

static int pixel_type(int channel, int color)
{
    if (channel == 1)
    {
        if (color == 1)
            return ncnn::Mat::PIXEL_GRAY;
        if (color == 3)
            return ncnn::Mat::PIXEL_RGB2GRAY;
    }
    else
    {
        if (color == 1)
            return ncnn::Mat::PIXEL_GRAY2RGB;
        if (color == 3)
            return ncnn::Mat::PIXEL_RGB;
    }
    return 0;
}

static void set_input_size(ModelConfig* cfg, const network_config* user)
{
    const float area = (float)(user->target_height * user->target_width);
    const int align = cfg->align_bit;
    int height = user->target_height;
    int width = user->target_width;
    float ratio = 1.0f;

    if (cfg->min_area > 0 && (float)cfg->min_area > area)
        ratio = sqrtf((float)cfg->min_area / area);
    if (cfg->max_area > 0 && (float)cfg->max_area < area)
        ratio = sqrtf((float)cfg->max_area / area);
    height = (int)(ratio * (float)height);
    width = (int)(ratio * (float)width);
    if (ratio < 1.0f)
    {
        height = (height >> align) << align;
        width = (width >> align) << align;
    }

    const int round = (1 << align) - 1;
    cfg->input_height = ((height + round) >> align) << align;
    cfg->input_width = ((width + round) >> align) << align;
}

int Forward_Network_Stride(NetworkHandle* handle, unsigned char* data, int height, int width, int color, int stride)
{
    Model* model = get_model(handle);
    if (!model)
        return -1;
    if (stride < width)
    {
        puts("Error: stride CANNOT be less than width.");
        return -1;
    }

    ModelConfig* cfg = &model->cfg;
    const network_config* user = handle->cfg;

    for (int i = 0; i < cfg->num_outputs; i++)
        model->outputs[i].release();

    const int type = pixel_type(cfg->input_channel, color);
    if (!type)
    {
        puts("Error: Only support input color = 1 (Gray) or 3 (RGB/BGR).");
        return -1;
    }

    set_input_size(cfg, user);
    if (!is_memory_enough(cfg->buffer_size, (float)(cfg->input_height * cfg->input_width) / 16384.0f))
    {
        printf("Error: Memory is not enough to inference %dx%d image by current model.\n", cfg->input_width,
               cfg->input_height);
        return -1;
    }

    ncnn::Mat in = ncnn::Mat::from_pixels_resize(data, type, width, height, stride * color, cfg->input_width,
                                                 cfg->input_height);
    if (in.empty())
    {
        puts("Error: Target size is too large for current memory space.");
        return -1;
    }
    in.substract_mean_normalize(cfg->means, cfg->norms);

    int ret = 0;
    ncnn::Extractor ex = model->net->create_extractor();
    if (user->num_threads != 0)
        ex.set_num_threads(user->num_threads);
    ex.set_light_mode(true);
    if (use_memory)
        ex.input(0, in);
    else
        ex.input("data", in);

    for (int i = 0; i < cfg->num_outputs && ret == 0; i++)
    {
        if (!use_memory)
        {
            ret = ex.extract(cfg->out_names[i], model->outputs[i]);
        }
        else if (cfg->out_ids)
        {
            ret = ex.extract(cfg->out_ids[i], model->outputs[i]);
        }
        else
        {
            puts("Error: Failed to do Foward_Network(), something wrong in the library.");
            ret = -1;
        }
    }
    return ret;
}

int Forward_Network(NetworkHandle* handle, unsigned char* data, int height, int width, int color)
{
    return Forward_Network_Stride(handle, data, height, width, color, width);
}

static bool can_detect(const Model* model)
{
    const ModelConfig& cfg = model->cfg;

    if (cfg.type == MODEL_CLASSIFIER)
    {
        puts("Error: It's a classification model. Please use Get_Prob().");
        return false;
    }
    if (cfg.type != MODEL_DETECTOR && cfg.type != MODEL_DETECTOR_ANCHORS)
    {
        puts("Error: Unknown detector.");
        return false;
    }
    if ((cfg.type == MODEL_DETECTOR_ANCHORS && !cfg.masks) || !cfg.anchors || !cfg.num_boxes || !cfg.num_anchors ||
        !cfg.num_classes)
    {
        puts("Error: Cannot get detection without given related information.");
        return false;
    }
    return has_outputs(model);
}

static int detect(NetworkHandle* handle, const Model* model, int img_height, int img_width)
{
    const ModelConfig& cfg = model->cfg;
    DetectorOutput param;

    param.type = cfg.type;
    param.num_outputs = cfg.num_outputs;
    param.img_width = img_width;
    param.img_height = img_height;
    param.input_height = cfg.input_height;
    param.input_width = cfg.input_width;
    param.num_boxes = cfg.num_boxes;
    param.masks = cfg.masks;
    param.num_classes = cfg.num_classes;
    param.anchors = cfg.anchors;
    param.prob_thresh = handle->cfg->prob_thresh;
    param.nms_thresh = handle->cfg->nms_thresh;
    return get_boxes(model->outputs, param, handle->boxes, handle->cfg->max_detection);
}

int Get_Detection(NetworkHandle* handle, int img_height, int img_width)
{
    const Model* model = get_model(handle);
    if (!model)
        return -1;
    if (!can_detect(model))
        return 0;
    handle->num_detection = detect(handle, model, img_height, img_width);
    return handle->num_detection;
}

static bool is_masked(const BBox& box, const unsigned char* mask, int mask_height, int mask_width, int mask_stride,
                      float scale_x, float scale_y, float thresh)
{
    const float x_min = (float)box.x_min * scale_x;
    const float y_min = (float)box.y_min * scale_y;
    float x_max = (float)box.x_max * scale_x;
    float y_max = (float)box.y_max * scale_y;
    int total = 0;
    int set = 0;

    if (x_max >= (float)mask_width)
        x_max = (float)(mask_width - 1);
    if (y_max >= (float)mask_height)
        y_max = (float)(mask_height - 1);

    for (int y = (int)y_min; (float)y <= y_max; y++)
    {
        const float cy = (float)(y + 0.5);
        if (cy < y_min || cy > y_max)
            continue;
        for (int x = (int)x_min; (float)x <= x_max; x++)
        {
            const float cx = (float)(x + 0.5);
            if (cx < x_min || cx > x_max)
                continue;
            total++;
            if (mask[y * mask_stride + x])
                set++;
        }
    }
    return (float)set >= (float)total * thresh;
}

int Get_Detection_with_Mask(NetworkHandle* handle, int img_height, int img_width, unsigned char* mask, int mask_height,
                            int mask_width, int mask_stride, float mask_thresh)
{
    const Model* model = get_model(handle);
    if (!model)
        return -1;
    if (!can_detect(model))
        return 0;
    if (mask && mask_width > mask_stride)
    {
        puts(MSG_STRIDE);
        return -1;
    }

    int count = detect(handle, model, img_height, img_width);
    if (mask)
    {
        const float scale_x = (float)mask_width / (float)img_width;
        const float scale_y = (float)mask_height / (float)img_height;
        int kept = 0;

        for (int i = 0; i < count; i++)
        {
            if (is_masked(handle->boxes[i], mask, mask_height, mask_width, mask_stride, scale_x, scale_y, mask_thresh))
                swap_boxes(&handle->boxes[i], &handle->boxes[kept++]);
        }
        count = kept;
    }
    handle->num_detection = count;
    return count;
}

static Model* get_classifier(NetworkHandle* handle)
{
    Model* model = get_model(handle);
    if (!model || !has_outputs(model))
        return NULL;
    if (model->cfg.type != MODEL_CLASSIFIER)
    {
        puts("Error: Current model is not a classifier, cannot use Get_Prob().");
        return NULL;
    }
    return model;
}

static void copy_values(float* dst, const ncnn::Mat& src, int count)
{
    for (int i = 0; i < count; i++)
        dst[i] = ((const float*)src.data)[i];
}

int Get_Prob(NetworkHandle* handle)
{
    const Model* model = get_classifier(handle);
    if (!model)
        return -1;
    copy_values(handle->probs, model->outputs[0], model->cfg.num_classes);
    return 0;
}

int Get_Prob_with_Mask(NetworkHandle* handle, unsigned char* mask, int mask_height, int mask_width, int mask_stride)
{
    const Model* model = get_classifier(handle);
    if (!model)
        return -1;

    const int num_classes = model->cfg.num_classes;
    if (!mask)
    {
        copy_values(handle->probs, model->outputs[0], num_classes);
        return 0;
    }
    if (model->cfg.num_outputs <= 1)
    {
        puts("Error: Current classifer model cannot work with mask.");
        return -1;
    }
    if (mask_width > mask_stride)
    {
        puts(MSG_STRIDE);
        return -1;
    }

    const ncnn::Mat& map = model->outputs[1];
    const float scale_x = (float)map.w / (float)mask_width;
    const float scale_y = (float)map.h / (float)mask_height;

    memset(handle->probs, 0, num_classes * sizeof(float));
    for (int y = 0; y < mask_height; y++)
    {
        const int map_y = (int)((double)((float)y * scale_y) + 0.5);
        if (map_y >= map.h)
            continue;
        for (int x = 0; x < mask_width; x++)
        {
            if (!mask[y * mask_stride + x])
                continue;
            const int map_x = (int)((double)((float)x * scale_x) + 0.5);
            if (map_x >= map.w)
                continue;
            for (int c = 0; c < num_classes; c++)
            {
                const float value = ((const float*)map.data)[map.cstep * c + map_y * map.w + map_x];
                if (value > handle->probs[c])
                    handle->probs[c] = value;
            }
        }
    }
    return 0;
}

int Get_Feature(NetworkHandle* handle)
{
    const Model* model = get_model(handle);
    if (!model)
        return -1;
    if (model->cfg.type != MODEL_FEATURE || model->cfg.num_outputs > 1)
    {
        puts("Error: Current model is not a feature extractor, cannot use Get_Feature().");
        return -1;
    }
    if (model->outputs[0].empty())
    {
        puts(MSG_FORWARD);
        return -1;
    }
    copy_values(handle->feature, model->outputs[0], model->cfg.num_classes);
    return 0;
}

int Change_Model(NetworkHandle* handle, int network_index)
{
    Model* model = get_model(handle);
    if (!model)
        return -1;
    if (model->cfg.index == network_index)
        return 0;
    if (network_index < 0 || network_index >= NUM_MODELS)
    {
        puts("Error: wrong network_index, keep using previous network.");
        return -1;
    }

    ModelConfig cfg = model->cfg;
    set_model(&cfg, network_index);
    if (!is_memory_enough(cfg.model_size, 1.0f))
    {
        puts("Error: Memory is not enough to changle and activate the specified model.");
        return -1;
    }

    ncnn::Net* net = new ncnn::Net;
    if (!load_model(net, &cfg))
    {
        puts("Error: Failed to change model.");
        delete net;
        return -1;
    }
    printf("Successfully changed to model #%d\n", network_index);
    delete model->net;
    delete[] model->outputs;
    model->net = net;
    model->cfg = cfg;
    model->outputs = new ncnn::Mat[cfg.num_outputs];
    return 0;
}

int Get_Num_Classes(NetworkHandle* handle)
{
    const Model* model = get_model(handle);
    if (!model)
        return 0;
    if (model->cfg.type == MODEL_FEATURE)
    {
        puts("Error: Only classifier and detector have the number of classes.");
        return 0;
    }
    return model->cfg.num_classes;
}

int Get_Network_Type(NetworkHandle* handle)
{
    const Model* model = get_model(handle);
    if (!model)
        return -1;
    switch (model->cfg.type)
    {
    case MODEL_CLASSIFIER:
        return CLASSIFIER;
    case MODEL_DETECTOR:
    case MODEL_DETECTOR_ANCHORS:
        return DETECTOR;
    case MODEL_FEATURE:
        return FEATURE;
    default:
        return -1;
    }
}

int Get_Size_Alignment(NetworkHandle* handle)
{
    const Model* model = get_model(handle);
    if (!model)
        return 0;
    return 1 << model->cfg.align_bit;
}

int Get_Feature_Size(NetworkHandle* handle)
{
    const Model* model = get_model(handle);
    if (!model)
        return 0;
    if (model->cfg.type != MODEL_FEATURE)
    {
        puts("Error: Only feature extractor can use Get_Feature_Size().");
        return 0;
    }
    return model->cfg.num_classes;
}

int Set_Input_Min_Max_Area(NetworkHandle* handle, int min_area, int max_area)
{
    Model* model = get_model(handle);
    if (!model)
        return -1;
    if (min_area < 0 || max_area < 0)
    {
        puts("Error: area must be positive or zero (no constraint).");
        return -1;
    }
    if (max_area > 0 && min_area > max_area)
    {
        puts("Error: if max_area > 0 and min_area > 0, then it should be max_area >= min_area.");
        return -1;
    }
    model->cfg.min_area = min_area;
    model->cfg.max_area = max_area;
    return 0;
}

void Show_Version()
{
    printf("#SSNN_VERSION=" SSNN_VERSION "#");
    printf("#PLATFORM=" SSNN_PLATFORM "#");
}

void Show_Options()
{
    printf("#OPTION_AVOID_OOM=ON#");
    printf("#OPTION_MEMORY_MARGIN=%d#", SSNN_MEMORY_MARGIN);
    printf("#OPTION_INPUT_FORMAT=RGB#");
}

const char* Get_Model_Name(int index)
{
    return index >= 0 && index < NUM_MODELS ? models[index].name : NULL;
}
