#ifndef _SSNN_H
#define _SSNN_H

#ifdef __cplusplus
extern "C" {
#endif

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
    short int x_min, y_min;
    short int x_max, y_max;
    short int class_idx;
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
    FEATURE
};

int Init_Network(NetworkHandle **phandle, network_config *cfg);
void Release_Network(NetworkHandle **phandle);
int Change_Model(NetworkHandle *handle, int network_index);
int Set_Input_Min_Max_Area(NetworkHandle *handle, int min_area, int max_area);

int Forward_Network(NetworkHandle *handle, unsigned char *data, int height, int width, int color);
int Forward_Network_Stride(NetworkHandle *handle, unsigned char *data, int height, int width, int color, int stride);

int Get_Detection(NetworkHandle *handle, int img_height, int img_width);
int Get_Detection_with_Mask(NetworkHandle *handle, int img_height, int img_width, unsigned char *mask, int mask_height,
                            int mask_width, int mask_stride, float mask_thresh);
int Get_Prob(NetworkHandle *handle);
int Get_Prob_with_Mask(NetworkHandle *handle, unsigned char *mask, int mask_height, int mask_width, int mask_stride);
int Get_Feature(NetworkHandle *handle);

int Get_Num_Classes(NetworkHandle *handle);
int Get_Network_Type(NetworkHandle *handle);
int Get_Size_Alignment(NetworkHandle *handle);
int Get_Feature_Size(NetworkHandle *handle);

#ifdef __cplusplus
}
#endif

#endif
