#include <sys/time.h>
#include <time.h>

#include "algo_log.h"

void algo_log_prefix(const char *level, int line)
{
	struct timeval tv;
	struct tm *t;
	time_t now;

	gettimeofday(&tv, NULL);
	time(&now);
	t = localtime(&now);
	printf("[%d-%02d-%02d %02d:%02d:%02d %.04f] %s, LINE: %d. ", t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
	       t->tm_hour, t->tm_min, t->tm_sec, (int)tv.tv_usec / 1000.0, level, line);
}
