/*
Copyright (c) 2009-2017 Dave Gamble and cJSON contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
*/
#ifndef _MI_COMMON_CJSON_H_
#define _MI_COMMON_CJSON_H_

#define CJSON_CDECL
#define CJSON_STDCALL
#define CJSON_PUBLIC(type) type
#define CJSON_VERSION_MAJOR 1
#define CJSON_VERSION_MINOR 7
#define CJSON_VERSION_PATCH 12
#define cJSON_Invalid (0)
#define cJSON_False (1 << 0)
#define cJSON_True (1 << 1)
#define cJSON_NULL (1 << 2)
#define cJSON_Number (1 << 3)
#define cJSON_String (1 << 4)
#define cJSON_Array (1 << 5)
#define cJSON_Object (1 << 6)
#define cJSON_Raw (1 << 7)

typedef struct cJSON
{
    struct cJSON *next;
    struct cJSON *prev;
    struct cJSON *child;
    int type;
    char *valuestring;
    int valueint;
    char *string;
} cJSON;

typedef int cJSON_bool;

#ifdef __cplusplus
extern "C" {
#endif

cJSON *MI_COMMON_CJSON_Load(const char *filename);
cJSON *MI_COMMON_CJSON_Parse(const char *value);
cJSON_bool MI_COMMON_CJSON_HasObjectItem(const cJSON *object, const char *string);
cJSON *MI_COMMON_CJSON_GetObjectItem(const cJSON *const object, const char *const string);
int MI_COMMON_CJSON_GetArraySize(const cJSON *array);
cJSON *MI_COMMON_CJSON_GetArrayItem(const cJSON *array, int index);
void MI_COMMON_CJSON_Delete(cJSON *c);
char *MI_COMMON_CJSON_Print(const cJSON *item);

#ifdef __cplusplus
}
#endif

#endif
