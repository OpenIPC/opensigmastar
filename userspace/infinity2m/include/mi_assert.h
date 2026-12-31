#ifndef _MI_ASSERT_H_
#define _MI_ASSERT_H_

#include <assert.h>

#define MI_ASSERT_FAIL(file, line, cond)                             \
    do                                                               \
    {                                                                \
        if (!(cond))                                                 \
        {                                                            \
            __assert_fail(#cond, file, line, __FUNCTION__);          \
        }                                                            \
    } while (0)

#endif
