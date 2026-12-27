#ifndef _CJSON_H_
#define _CJSON_H_

#include <linux/kernel.h>
#include "mi_common_cjson.h"

struct cJSON_Hooks
{
    void *(*malloc_fn)(long unsigned int);
    void (*free_fn)(void *);
};

typedef struct cJSON_Hooks cJSON_Hooks;

void cJSON_InitHooks(cJSON_Hooks *hooks);

cJSON *cJSON_Parse(const char *value);

char *cJSON_Print(const cJSON *item);

void cJSON_Delete(cJSON *item);

int cJSON_GetArraySize(const cJSON *array);

cJSON *cJSON_GetArrayItem(const cJSON *array, int index);

cJSON *cJSON_GetObjectItem(const cJSON *const object, const char *const string);

cJSON_bool cJSON_HasObjectItem(const cJSON *object, const char *string);

#endif
