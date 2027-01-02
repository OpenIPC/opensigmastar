#ifndef _INTERFACE_INCLUDE_COMMON_MI_COMMON_CJSON_H_
#define _INTERFACE_INCLUDE_COMMON_MI_COMMON_CJSON_H_

#include "common/cjson.h"
#include "mi_common_datatype.h"

cJSON *mi_common_CjsonLoad(const char *filename);

cJSON_bool mi_common_CjsonHasObjectItem(const cJSON *object, const char *string);

cJSON *mi_common_CjsonGetObjectItem(const cJSON *const object, const char *const string);

int mi_common_CjsonGetArraySize(const cJSON *array);

cJSON *mi_common_CjsonGetArrayItem(const cJSON *array, int index);

void mi_common_CjsonDelete(cJSON *c);

char *mi_common_CjsonPrint(const cJSON *item);

MI_S32 mi_common_CjsonInitCustomerCjson(void);

void mi_common_CjsonDeInitCustomerCjson(void);

#endif
