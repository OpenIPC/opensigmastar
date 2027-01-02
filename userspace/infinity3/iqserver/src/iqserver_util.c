#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>

#include "iqserver_util.h"

static void *iqAtLibHandle;
static int (*iqdlsym_property_get)(const char *key, char *value, const char *default_value);
static int (*iqdlsym_property_set)(const char *key, const char *value);

int iqserver_property_get(const char *key, char *value, const char *default_value)
{
	if (iqdlsym_property_get == NULL) {
		iqAtLibHandle = dlopen("libat.so", RTLD_NOW);
		if (iqAtLibHandle == NULL) {
			printf("[%s][%s] load libat.so error \n", __FILE__, __func__);
			return 0;
		}
		iqdlsym_property_get = dlsym(iqAtLibHandle, "property_get");
		if (iqdlsym_property_get == NULL) {
			printf("[%s][%s] dlsym property_get failed, %s\n", __FILE__, __func__, dlerror());
			return 0;
		}
	}

	return iqdlsym_property_get(key, value, default_value);
}

int iqserver_property_set(const char *key, const char *value)
{
	if (iqdlsym_property_set == NULL) {
		if (iqAtLibHandle == NULL)
			iqAtLibHandle = dlopen("libat.so", RTLD_NOW);
		if (iqAtLibHandle == NULL) {
			printf("[%s][%s] load libat.so error \n", __FILE__, __func__);
			return 0;
		}
		iqdlsym_property_set = dlsym(iqAtLibHandle, "property_set");
		if (iqdlsym_property_set == NULL) {
			printf("[%s][%s] dlsym property_set failed, %s\n", __FILE__, __func__, dlerror());
			return 0;
		}
	}

	return iqdlsym_property_set(key, value);
}

void iqserver_deinitProp(void)
{
	if (iqAtLibHandle != NULL) {
		dlclose(iqAtLibHandle);
		iqAtLibHandle = NULL;
	}
	iqdlsym_property_get = NULL;
	iqdlsym_property_set = NULL;
}

int iqserver_getProp_S32(const char *key, int default_val)
{
	char strProp[128];
	char strDefault[128];

	sprintf(strDefault, "%d", default_val);
	iqserver_property_get(key, strProp, strDefault);
	return atoi(strProp);
}

void iqserver_setProp_S32(const char *key, int default_val)
{
	char strDefault[128];

	sprintf(strDefault, "%d", default_val);
	iqserver_property_set(key, strDefault);
}
