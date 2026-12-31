#ifndef _VERSION_INFO_H_
#define _VERSION_INFO_H_

#include <string.h>

/* The copy starts at the pointer, not at the string: kept as in SigmaStar's libraries. */
#define ISP_VERSION_INFO \
static const char *ISP_version = "MVX2##I3g0ce3886M_ISP#######[BR:I3_sz1109]#XVM"; \
void get_version_info(void *data, int data_len) \
{ \
    int n; \
    char *src = (char *)&ISP_version; \
    char *dest = data; \
    int len = strlen(ISP_version) + 1; \
\
    __asm__("" : "+r"(src)); \
    if (data_len < len) \
        len = data_len; \
    for (n = 0; n < len; n++) \
        dest[n] = src[n]; \
    dest[len - 1] = 0; \
}

#endif
