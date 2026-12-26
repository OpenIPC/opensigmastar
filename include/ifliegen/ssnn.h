#ifndef _SSNN_H
#define _SSNN_H

typedef struct
{
    int target_height;
    int target_width;
    float prob_thresh;
    float nms_thresh;
    int num_threads;
    int max_detection;
    int init_network_index;
} network_config;

typedef struct
{
    short x_min;
    short y_min;
    short x_max;
    short y_max;
    short class_idx;
    float prob;
} BBox;

typedef struct
{
    network_config *cfg;
    void *net;
    BBox *boxes;
    float *probs;
    float *feature;
    int num_detection;
} NetworkHandle;

enum E_NETWORK_TYPE
{
    CLASSIFIER,
    DETECTOR,
    FEATURE,
};

#ifdef __cplusplus
extern "C" {
#endif

int Init_Network(NetworkHandle **phandle, network_config *cfg);
void Release_Network(NetworkHandle **phandle);
int Forward_Network(NetworkHandle *handle, unsigned char *data, int height, int width, int color);
int Get_Detection(NetworkHandle *handle, int img_height, int img_width);
int Get_Prob(NetworkHandle *handle);
int Get_Feature(NetworkHandle *handle);
int Change_Model(NetworkHandle *handle, int network_index);
int Get_Num_Classes(NetworkHandle *handle);
int Get_Network_Type(NetworkHandle *handle);
int Get_Size_Alignment(NetworkHandle *handle);
int Get_Feature_Size(NetworkHandle *handle);

#ifdef __cplusplus
}
#endif

#endif
