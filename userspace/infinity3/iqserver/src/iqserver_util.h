#ifndef _IQSERVER_UTIL_H_
#define _IQSERVER_UTIL_H_

int iqserver_property_get(const char *key, char *value, const char *default_value);
int iqserver_property_set(const char *key, const char *value);
void iqserver_deinitProp(void);
int iqserver_getProp_S32(const char *key, int default_val);
void iqserver_setProp_S32(const char *key, int default_val);

#endif
