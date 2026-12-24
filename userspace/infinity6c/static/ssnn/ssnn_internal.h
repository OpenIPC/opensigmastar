#ifndef _SSNN_INTERNAL_H
#define _SSNN_INTERNAL_H

#include "net.h"
#include "ssnn.h"

#define SSNN_VERSION       "0da88b4"
#define SSNN_PLATFORM      "M6"
#define SSNN_PARAM_KEY     0x44
#define SSNN_MEMORY_MARGIN 0

enum
{
    MODEL_CLASSIFIER       = 0,
    MODEL_DETECTOR         = 2,
    MODEL_DETECTOR_ANCHORS = 3,
    MODEL_FEATURE          = 10
};

struct ModelConfig
{
    const unsigned char* param;
    const unsigned char* weight;
    const int* out_ids;
    int index;
    char param_path[128];
    char weight_path[128];
    const char** out_names;
    int input_height;
    int input_width;
    int max_area;
    int min_area;
    int input_channel;
    int num_outputs;
    int num_anchors;
    const short* num_boxes;
    const short* const* masks;
    const float* anchors;
    const float* means;
    const float* norms;
    int type;
    int num_classes;
    unsigned char align_bit;
    unsigned int model_size;
    unsigned int buffer_size;
};

struct ModelInfo
{
    const char* name;
    unsigned int* param;
    unsigned int* weight;
    const int* out_ids;
    int num_outputs;
    const short* num_boxes;
    const short* const* masks;
    const float* anchors;
    int num_anchors;
    const float* means;
    const float* norms;
    int input_channel;
    int num_classes;
    int type;
    unsigned char align_bit;
    unsigned int model_size;
    unsigned int buffer_size;
};

struct Model
{
    ncnn::Net* net;
    ncnn::Mat* outputs;
    ModelConfig cfg;
};

int Init_Network(NetworkHandle** phandle, network_config* cfg, void* model_cfg, int use_mem);
void Output_To_File(NetworkHandle* handle, char* path);
void Show_Version();
void Show_Options();
const char* Get_Model_Name(int index);

#endif
