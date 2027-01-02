/* Copyright (c) 2013, Robert Wang, email: robertwgh (at) gmail.com
   All rights reserved. https://github.com/robertwgh/ezSIFT

   Description:
   This image class is a helper class designed for image related operations.
   There is definitely room to optimize these functions.

   Revision history:
      September, 15, 2013: initial version.
      July 8th, 2014: fixed arrary access bug in sample_2x(). Thanks Kyungmo
   Koo.
*/
/* Changed for libgdl: without the file functions and what is not used here. */
#ifndef EZSIFT_IMAGE_H
#define EZSIFT_IMAGE_H

#include <string.h>

namespace ezsift {

template <typename T>
class Image {
  public:
    int w;
    int h;
    T *data;

    Image();

    Image(int _w, int _h);

    // Copy construction function
    Image(const Image<T> &img);

    ~Image();

    Image<T> &operator=(const Image<T> &img);

    void init(int _w, int _h);

    Image<float> to_float() const;

    // Upsample the image by 2x, linear interpolation.
    Image<T> upsample_2x() const;

    // Downsample the image by 2x, nearest neighbor interpolation.
    Image<T> downsample_2x() const;
};

// Member function definition
template <typename T>
Image<T>::Image()
{
    w = 0;
    h = 0;
    data = NULL;
}

template <typename T>
Image<T>::Image(int _w, int _h)
{
    w = _w;
    h = _h;
    data = new T[w * h];
}

// Copy construction function
template <typename T>
Image<T>::Image(const Image<T> &img)
{
    w = img.w;
    h = img.h;
    data = new T[w * h];
    memcpy(data, img.data, w * h * sizeof(T));
}

template <typename T>
Image<T>::~Image()
{
    if (data) {
        delete[] data;
        data = NULL;
    }
}

template <typename T>
Image<T> &Image<T>::operator=(const Image<T> &img)
{
    init(img.w, img.h);
    memcpy(data, img.data, img.w * img.h * sizeof(T));
    return *this;
}

template <typename T>
void Image<T>::init(int _w, int _h)
{
    w = _w;
    h = _h;
    data = new T[w * h];
}

template <typename T>
Image<float> Image<T>::to_float() const
{
    Image<float> dstImage(w, h);

    for (int i = 0; i < h; i++) {
        for (int j = 0; j < w; j++) {
            dstImage.data[i * w + j] = (float)this->data[i * w + j];
        }
    }
    return dstImage;
}

// Upsample the image by 2x, linear interpolation.
template <typename T>
Image<T> Image<T>::upsample_2x() const
{
    float scale = 2.0f;

    int srcW = w, srcH = h;
    int dstW = srcW << 1, dstH = srcH << 1;
    Image<T> out_image(dstW, dstH);

    T *srcData = data;
    T *dstData = out_image.data;

    for (int r = 0; r < dstH; r++) {
        for (int c = 0; c < dstW; c++) {
            float ori_r = r / scale;
            float ori_c = c / scale;
            int r1 = (int)ori_r;
            int c1 = (int)ori_c;
            float dr = ori_r - r1;
            float dc = ori_c - c1;

            int idx = r1 * srcW + c1;
            dstData[r * dstW + c] =
                (unsigned char)((1 - dr) * (1 - dc) * srcData[idx] +
                                dr * (1 - dc) *
                                    (r1 < srcH - 1 ? srcData[idx + srcW]
                                                   : srcData[idx]) +
                                (1 - dr) * dc *
                                    (c1 < srcW - 1 ? srcData[idx + 1]
                                                   : srcData[idx]) +
                                dr * dc *
                                    ((c1 < srcW - 1 && r1 < srcH - 1)
                                         ? srcData[idx + srcW + 1]
                                         : srcData[idx]));
        }
    }
    return out_image;
}

// Downsample the image by 2x, nearest neighbor interpolation.
template <typename T>
Image<T> Image<T>::downsample_2x() const
{
    int srcW = w, srcH = h;
    int dstW = srcW >> 1, dstH = srcH >> 1;
    Image<T> out_image(dstW, dstH);

    T *srcData = data;
    T *dstData = out_image.data;

    for (int r = 0; r < dstH; r++) {
        for (int c = 0; c < dstW; c++) {
            int ori_r = r << 1;
            int ori_c = c << 1;
            dstData[r * dstW + c] = srcData[ori_r * srcW + ori_c];
        }
    }
    return out_image;
}

} // end namespace ezsift

#endif
