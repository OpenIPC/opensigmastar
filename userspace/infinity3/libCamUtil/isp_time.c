#include <sys/time.h>
#include "isp_time.h"

unsigned int timeGetTime(void)
{
	struct timeval now;

	gettimeofday(&now, 0);
	return now.tv_sec * 1000 + now.tv_usec / 1000;
}

unsigned int utimeGetTime(void)
{
	struct timeval now;

	gettimeofday(&now, 0);
	return now.tv_sec * 1000000 + now.tv_usec;
}
